#!/usr/bin/env python3
import argparse, json, pathlib, time
BASE = pathlib.Path('/proc/kresmon')
def read(name):
    try: return (BASE/name).read_text()
    except OSError as e: raise SystemExit(f'cannot read {BASE/name}: {e}')
def records(name):
    lines=read(name).splitlines(); header=lines.pop(0).split(); out=[]
    for line in lines:
        vals=line.split(None,len(header)-1)
        if len(vals)==len(header): out.append(dict(zip(header,vals)))
    return out
def main():
    ap=argparse.ArgumentParser(description='Linux kernel resource monitor')
    ap.add_argument('--json',action='store_true'); sub=ap.add_subparsers(dest='cmd',required=True)
    p=sub.add_parser('list'); p.add_argument('--name'); p.add_argument('--sort',choices=['pid','rss_kb','vm_kb'],default='pid')
    sub.add_parser('memory'); sub.add_parser('events'); w=sub.add_parser('watch'); w.add_argument('--interval',type=float,default=2); w.add_argument('--count',type=int,default=0)
    a=ap.parse_args()
    def show():
        if a.cmd=='list' or a.cmd=='watch':
            data=records('processes');
            if getattr(a,'name',None): data=[x for x in data if a.name in x['comm']]
            data.sort(key=lambda x:int(x.get(getattr(a,'sort','pid'),'0')))
        elif a.cmd=='memory': data=dict(x.split(None,1) for x in read('memory').splitlines())
        else: data=read('events').splitlines()
        if a.json:
            print(json.dumps(data, ensure_ascii=False, indent=2))
        elif isinstance(data, list) and data and isinstance(data[0], dict):
            print('\n'.join(' '.join(x.values()) for x in data))
        elif isinstance(data, dict):
            print('\n'.join(f'{k}: {v}' for k, v in data.items()))
        else:
            print(data)
    if a.cmd!='watch': show(); return
    n=0
    while not a.count or n<a.count: print('\033[2J\033[H',end=''); show(); n+=1; time.sleep(a.interval)
if __name__=='__main__': main()
