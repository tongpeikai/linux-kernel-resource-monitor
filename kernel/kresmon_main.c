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
#include <linux/timekeeping.h>
#include <trace/events/sched.h>

#define PROC_DIR "kresmon"
#define EVENT_CAP 256
struct kresmon_event { u64 ts_ns; pid_t pid, ppid; char comm[TASK_COMM_LEN]; char type; };
static struct proc_dir_entry *proc_dir;
static struct kresmon_event events[EVENT_CAP];
static unsigned int event_head, event_count;
static u64 event_dropped;
static DEFINE_SPINLOCK(event_lock);

static void record_event(char type, struct task_struct *task, pid_t ppid)
{
	unsigned long flags; struct kresmon_event *e;
	spin_lock_irqsave(&event_lock, flags);
	if (event_count == EVENT_CAP) { event_dropped++; event_head = (event_head + 1) % EVENT_CAP; event_count--; }
	e = &events[(event_head + event_count) % EVENT_CAP];
	e->ts_ns = ktime_get_ns(); e->pid = task_pid_nr(task); e->ppid = ppid; e->type = type;
	strscpy(e->comm, task->comm, sizeof(e->comm)); event_count++;
	spin_unlock_irqrestore(&event_lock, flags);
}
static void on_fork(void *unused, struct task_struct *parent, struct task_struct *child) { record_event('F', child, task_pid_nr(parent)); }
static void on_exit(void *unused, struct task_struct *p) { record_event('E', p, task_ppid_nr(p)); }

static int processes_show(struct seq_file *m, void *v)
{
	struct task_struct *p; struct mm_struct *mm; unsigned long rss;
	seq_puts(m, "pid tgid state threads vm_kb rss_kb comm\n");
	rcu_read_lock();
	for_each_process(p) {
		mm = get_task_mm(p); rss = mm ? get_mm_rss(mm) : 0;
		seq_printf(m, "%d %d %c %d %lu %lu %s\n", task_pid_nr(p), task_tgid_nr(p), task_state_to_char(p), get_nr_threads(p), mm ? (mm->total_vm << (PAGE_SHIFT - 10)) : 0, rss << (PAGE_SHIFT - 10), p->comm);
		if (mm) mmput(mm);
	}
	rcu_read_unlock(); return 0;
}
static int memory_show(struct seq_file *m, void *v)
{ struct sysinfo i; si_meminfo(&i); seq_printf(m, "total_kb %lu\nfree_kb %lu\nbuffers_kb %lu\ncached_kb %lu\n", i.totalram << (PAGE_SHIFT-10), i.freeram << (PAGE_SHIFT-10), i.bufferram << (PAGE_SHIFT-10), global_node_page_state(NR_FILE_PAGES) << (PAGE_SHIFT-10)); return 0; }
static int events_show(struct seq_file *m, void *v)
{ unsigned long flags; unsigned int i, n, start; u64 dropped; struct kresmon_event e;
	spin_lock_irqsave(&event_lock, flags); n=event_count; start=event_head; dropped=event_dropped;
	seq_printf(m, "timestamp_ns type pid ppid comm\ndropped %llu\n", dropped);
	for (i=0;i<n;i++) { e=events[(start+i)%EVENT_CAP]; seq_printf(m, "%llu %c %d %d %s\n", e.ts_ns,e.type,e.pid,e.ppid,e.comm); }
	spin_unlock_irqrestore(&event_lock, flags); return 0; }
#define KRESMON_OPEN(name) static int name##_open(struct inode *i, struct file *f) { return single_open(f, name##_show, NULL); }
KRESMON_OPEN(processes) KRESMON_OPEN(memory) KRESMON_OPEN(events)
static const struct proc_ops processes_ops={.proc_open=processes_open,.proc_read=seq_read,.proc_lseek=seq_lseek,.proc_release=single_release};
static const struct proc_ops memory_ops={.proc_open=memory_open,.proc_read=seq_read,.proc_lseek=seq_lseek,.proc_release=single_release};
static const struct proc_ops events_ops={.proc_open=events_open,.proc_read=seq_read,.proc_lseek=seq_lseek,.proc_release=single_release};
static int __init kresmon_init(void)
{ proc_dir=proc_mkdir(PROC_DIR,NULL); if(!proc_dir) return -ENOMEM; if(!proc_create("processes",0444,proc_dir,&processes_ops)||!proc_create("memory",0444,proc_dir,&memory_ops)||!proc_create("events",0444,proc_dir,&events_ops)) return -ENOMEM; if(register_trace_sched_process_fork(on_fork,NULL)||register_trace_sched_process_exit(on_exit,NULL)){ unregister_trace_sched_process_fork(on_fork,NULL); remove_proc_subtree(PROC_DIR,NULL); return -EINVAL; } pr_info("kresmon loaded\n"); return 0; }
static void __exit kresmon_exit(void) { unregister_trace_sched_process_fork(on_fork,NULL); unregister_trace_sched_process_exit(on_exit,NULL); remove_proc_subtree(PROC_DIR,NULL); pr_info("kresmon unloaded\n"); }
module_init(kresmon_init); module_exit(kresmon_exit); MODULE_LICENSE("GPL"); MODULE_DESCRIPTION("Kernel resource and process event monitor");
