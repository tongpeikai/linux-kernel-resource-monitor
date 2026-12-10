// SPDX-License-Identifier: GPL-2.0
#include <linux/init.h>
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/mm.h>
#include <linux/sysinfo.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/timekeeping.h>
#include <trace/events/sched.h>

#define PROC_DIR "kresmon"
#define EVENT_CAP 256
enum kresmon_event_type { KRESMON_FORK = 1, KRESMON_EXIT = 2 };
struct kresmon_event { u64 sequence, timestamp_ns; pid_t pid, ppid; char comm[TASK_COMM_LEN]; u8 type; };
struct process_snapshot { pid_t pid, tgid, ppid; char state; int threads; unsigned long vm_kb, rss_kb; u64 cpu_ns, start_ns; char comm[TASK_COMM_LEN]; };
static struct proc_dir_entry *proc_dir;
static struct kresmon_event events[EVENT_CAP];
static unsigned int event_head, event_count;
static u64 next_sequence, total_events, fork_events, exit_events, overwritten;
static DEFINE_SPINLOCK(event_lock);

static void record_event(u8 type, struct task_struct *task, pid_t ppid)
{
	unsigned long flags; struct kresmon_event *e;
	spin_lock_irqsave(&event_lock, flags);
	if (event_count == EVENT_CAP) { overwritten++; event_head = (event_head + 1) % EVENT_CAP; event_count--; }
	e = &events[(event_head + event_count) % EVENT_CAP];
	e->sequence = ++next_sequence; e->timestamp_ns = ktime_get_ns(); e->pid = task_pid_nr(task); e->ppid = ppid; e->type = type;
	strscpy(e->comm, task->comm, sizeof(e->comm)); event_count++; total_events++;
	if (type == KRESMON_FORK) fork_events++; else exit_events++;
	spin_unlock_irqrestore(&event_lock, flags);
}
static void on_fork(void *unused, struct task_struct *parent, struct task_struct *child) { record_event(KRESMON_FORK, child, task_pid_nr(parent)); }
static void on_exit(void *unused, struct task_struct *p) { record_event(KRESMON_EXIT, p, task_ppid_nr(p)); }

static int processes_show(struct seq_file *m, void *v)
{
	struct task_struct *p; struct mm_struct *mm; struct process_snapshot s; u64 utime, stime;
	seq_puts(m, "pid tgid ppid state threads vm_kb rss_kb cpu_ns start_ns comm\n");
	rcu_read_lock();
	for_each_process(p) {
		memset(&s, 0, sizeof(s));
		task_lock(p); s.pid=task_pid_nr(p); s.tgid=task_tgid_nr(p); s.ppid=task_ppid_nr(p); s.state=task_state_to_char(p); s.threads=get_nr_threads(p); s.start_ns=p->start_time; strscpy(s.comm,p->comm,sizeof(s.comm)); task_cputime_adjusted(p,&utime,&stime); s.cpu_ns=utime+stime; task_unlock(p);
		mm = get_task_mm(p); if (mm) { s.vm_kb = mm->total_vm << (PAGE_SHIFT - 10); s.rss_kb = get_mm_rss(mm) << (PAGE_SHIFT - 10); }
		rcu_read_unlock();
		if (mm) mmput(mm);
		seq_printf(m, "%d %d %d %c %d %lu %lu %llu %llu %s\n", s.pid,s.tgid,s.ppid,s.state,s.threads,s.vm_kb,s.rss_kb,s.cpu_ns,s.start_ns,s.comm);
		rcu_read_lock();
	}
	rcu_read_unlock(); return 0;
}
static int memory_show(struct seq_file *m, void *v)
{ struct sysinfo i, sw; si_meminfo(&i); si_swapinfo(&sw); seq_printf(m,"total_kb %lu\nfree_kb %lu\navailable_kb %lu\nbuffers_kb %lu\ncached_kb %lu\nswap_total_kb %lu\nswap_free_kb %lu\n",i.totalram<<(PAGE_SHIFT-10),i.freeram<<(PAGE_SHIFT-10),si_mem_available()<<(PAGE_SHIFT-10),i.bufferram<<(PAGE_SHIFT-10),global_node_page_state(NR_FILE_PAGES)<<(PAGE_SHIFT-10),sw.totalswap<<(PAGE_SHIFT-10),sw.freeswap<<(PAGE_SHIFT-10)); return 0; }
static int events_show(struct seq_file *m, void *v)
{ struct kresmon_event *copy; unsigned long flags; unsigned int i,n,start; u64 dropped;
	copy=kmalloc_array(EVENT_CAP,sizeof(*copy),GFP_KERNEL); if(!copy) return -ENOMEM;
	spin_lock_irqsave(&event_lock,flags); n=event_count; start=event_head; dropped=overwritten; for(i=0;i<n;i++) copy[i]=events[(start+i)%EVENT_CAP]; spin_unlock_irqrestore(&event_lock,flags);
	seq_printf(m,"sequence timestamp_ns type pid ppid comm\ndropped %llu\n",dropped); for(i=0;i<n;i++) seq_printf(m,"%llu %llu %s %d %d %s\n",copy[i].sequence,copy[i].timestamp_ns,copy[i].type==KRESMON_FORK?"FORK":"EXIT",copy[i].pid,copy[i].ppid,copy[i].comm); kfree(copy); return 0; }
static int stats_show(struct seq_file *m, void *v)
{ unsigned long flags; u64 total,forks,exits,drop,last; unsigned int count; spin_lock_irqsave(&event_lock,flags); total=total_events; forks=fork_events; exits=exit_events; drop=overwritten; last=next_sequence; count=event_count; spin_unlock_irqrestore(&event_lock,flags); seq_printf(m,"total_events %llu\nfork_events %llu\nexit_events %llu\ncurrent_events %u\noverwritten %llu\nlast_sequence %llu\n",total,forks,exits,count,drop,last); return 0; }
#define KRESMON_OPEN(name) static int name##_open(struct inode *i, struct file *f) { return single_open(f, name##_show, NULL); }
KRESMON_OPEN(processes) KRESMON_OPEN(memory) KRESMON_OPEN(events) KRESMON_OPEN(stats)
#define KRESMON_OPS(name) static const struct proc_ops name##_ops={.proc_open=name##_open,.proc_read=seq_read,.proc_lseek=seq_lseek,.proc_release=single_release}
KRESMON_OPS(processes); KRESMON_OPS(memory); KRESMON_OPS(events); KRESMON_OPS(stats);
static int __init kresmon_init(void)
{ if (!(proc_dir=proc_mkdir(PROC_DIR,NULL))) return -ENOMEM; if(!proc_create("processes",0444,proc_dir,&processes_ops)||!proc_create("memory",0444,proc_dir,&memory_ops)||!proc_create("events",0444,proc_dir,&events_ops)||!proc_create("stats",0444,proc_dir,&stats_ops)){ remove_proc_subtree(PROC_DIR,NULL); proc_dir=NULL; return -ENOMEM; } if(register_trace_sched_process_fork(on_fork,NULL)){ remove_proc_subtree(PROC_DIR,NULL); proc_dir=NULL; return -EINVAL; } if(register_trace_sched_process_exit(on_exit,NULL)){ unregister_trace_sched_process_fork(on_fork,NULL); tracepoint_synchronize_unregister(); remove_proc_subtree(PROC_DIR,NULL); proc_dir=NULL; return -EINVAL; } pr_info("kresmon loaded\n"); return 0; }
static void __exit kresmon_exit(void) { unregister_trace_sched_process_exit(on_exit,NULL); unregister_trace_sched_process_fork(on_fork,NULL); tracepoint_synchronize_unregister(); remove_proc_subtree(PROC_DIR,NULL); pr_info("kresmon unloaded\n"); }
module_init(kresmon_init); module_exit(kresmon_exit); MODULE_LICENSE("GPL"); MODULE_DESCRIPTION("Kernel resource and process event monitor");
