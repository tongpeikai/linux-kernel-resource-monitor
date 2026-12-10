#!/usr/bin/env python3
import argparse, json, pathlib, time
BASE = pathlib.Path('/proc/kresmon')

def read(name):
    try: return (BASE / name).read_text()
    except OSError as e: raise SystemExit(f'cannot read {BASE/name}: {e}')
def rows(name):
    lines = read(name).splitlines(); header = lines.pop(0).split(); out=[]
    for line in lines:
        if line.startswith('dropped '): continue
        values=line.split(None,len(header)-1)
        if len(values)==len(header): out.append(dict(zip(header,values)))
    return out
def ints(items):
    for row in items:
        for key in ('pid','tgid','ppid','threads','vm_kb','rss_kb','cpu_ns','start_ns','sequence','timestamp_ns'):
            if key in row:
                try: row[key]=int(row[key])
                except ValueError: pass
    return items
def _meminfo():
    try:
        values = {}
        for line in pathlib.Path('/proc/meminfo').read_text().splitlines():
            key, value = line.split(':', 1)
            fields = value.split()
            if fields:
                values[key] = int(fields[0])
        return values
    except OSError:
        return {}
def memory():
    result = dict(line.split(None,1) for line in read('memory').splitlines())
    meminfo = _meminfo()
    if 'SwapTotal' in meminfo:
        result['swap_total_kb'] = str(meminfo['SwapTotal'])
    if 'SwapFree' in meminfo:
        result['swap_free_kb'] = str(meminfo['SwapFree'])
    return result
def output(value, as_json):
    if as_json: print(json.dumps(value,ensure_ascii=False,indent=2)); return
    if isinstance(value,list): print('\n'.join(' '.join(map(str,row.values())) for row in value))
    elif isinstance(value,dict): print('\n'.join(f'{k}: {v}' for k,v in value.items()))
    else: print(value)
def findings(processes, threshold):
    return [{'pid':p['pid'],'rss_kb':p['rss_kb'],'reason':'high RSS'} for p in processes if p.get('rss_kb',0)>=threshold]
def cpu_percent(previous, current, wall_ns):
    if not previous or wall_ns <= 0 or previous.get('start_ns') != current.get('start_ns'): return None
    delta = current.get('cpu_ns',0) - previous.get('cpu_ns',0)
    return round(max(0, delta) / wall_ns * 100, 2)
def rss_growth(previous, current, wall_ns):
    if not previous or wall_ns <= 0 or previous.get('start_ns') != current.get('start_ns'): return None
    delta = current.get('rss_kb',0) - previous.get('rss_kb',0)
    return {'delta_kb':delta,'rate_kb_s':round(delta/(wall_ns/1_000_000_000),2)}
def enrich_samples(previous, current, wall_ns):
    old={(p.get('pid'),p.get('start_ns')):p for p in previous}
    result=[]
    for row in current:
        prior=old.get((row.get('pid'),row.get('start_ns')))
        growth=rss_growth(prior,row,wall_ns)
        row=dict(row)
        row['cpu_percent']=cpu_percent(prior,row,wall_ns)
        row['rss_delta_kb']=growth['delta_kb'] if growth else None
        row['rss_rate_kb_s']=growth['rate_kb_s'] if growth else None
        result.append(row)
    return result
def main():
    parser=argparse.ArgumentParser(description='Linux kernel resource monitor')
    parser.add_argument('--json',action='store_true'); sub=parser.add_subparsers(dest='command',required=True)
    p=sub.add_parser('list'); p.add_argument('--name'); p.add_argument('--sort',choices=['pid','rss_kb','cpu_ns'],default='pid')
    p=sub.add_parser('top'); p.add_argument('-n','--limit',type=int,default=10); p.add_argument('--sort',choices=['rss_kb','cpu_ns'],default='cpu_ns')
    p=sub.add_parser('process'); p.add_argument('pid',type=int)
    p=sub.add_parser('events'); p.add_argument('--pid',type=int); p.add_argument('--type',choices=['FORK','EXIT']); p.add_argument('-n','--limit',type=int)
    sub.add_parser('memory'); sub.add_parser('report')
    p=sub.add_parser('diagnose'); p.add_argument('--rss-threshold-kb',type=int,default=262144)
    p=sub.add_parser('watch'); p.add_argument('--interval',type=float,default=2); p.add_argument('--count',type=int,default=0)
    args=parser.parse_args()
    def snapshot():
        processes=ints(rows('processes'))
        if args.command=='list':
            if args.name: processes=[p for p in processes if args.name in p['comm']]
            return sorted(processes,key=lambda p:p.get(args.sort,0))
        if args.command=='top': return sorted(processes,key=lambda p:p.get(args.sort,0),reverse=True)[:args.limit]
        if args.command=='process': return [p for p in processes if p.get('pid')==args.pid]
        if args.command=='memory': return memory()
        if args.command=='events':
            events=ints(rows('events')); events=[e for e in events if (not args.pid or e.get('pid')==args.pid) and (not args.type or e.get('type')==args.type)]
            return events[-args.limit:] if args.limit else events
        if args.command=='diagnose': return {'findings':findings(processes,args.rss_threshold_kb),'note':'Possible growth is a heuristic, not proof of a leak.'}
        if args.command=='report': return {'sample_time_ns':time.time_ns(),'processes':processes,'memory':memory(),'events':rows('events'),'diagnostics':findings(processes,262144)}
    if args.command!='watch': output(snapshot(),args.json); return
    count=0; previous=[]; previous_time=None
    while not args.count or count<args.count:
        now=time.monotonic_ns(); current=snapshot()
        if isinstance(current,list) and previous_time is not None:
            current=enrich_samples(previous,current,now-previous_time)
        output(current,args.json); previous=current if isinstance(current,list) else []; previous_time=now
        count+=1
        if not args.count or count<args.count: time.sleep(max(0,args.interval))
if __name__=='__main__': main()
