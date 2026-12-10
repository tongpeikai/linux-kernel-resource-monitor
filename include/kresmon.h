// SPDX-License-Identifier: GPL-2.0
#ifndef KRESMON_H
#define KRESMON_H
#include <linux/kernel.h>
#include <linux/module.h>
#include <linux/proc_fs.h>
#include <linux/seq_file.h>
#include <linux/sched/signal.h>
#include <linux/sched/task.h>
#include <linux/sched/cputime.h>
#include <linux/mm.h>
#include <linux/sysinfo.h>
#include <linux/swap.h>
#include <linux/spinlock.h>
#include <linux/slab.h>
#include <linux/timekeeping.h>
#include <trace/events/sched.h>
#define PROC_DIR "kresmon"
#define EVENT_CAP 256
enum kresmon_event_type { KRESMON_FORK = 1, KRESMON_EXIT = 2 };
struct kresmon_event { u64 sequence, timestamp_ns; pid_t pid, ppid; char comm[TASK_COMM_LEN]; u8 type; };
extern struct proc_dir_entry *kresmon_proc_dir;
extern struct kresmon_event kresmon_events[EVENT_CAP];
extern unsigned int kresmon_event_head, kresmon_event_count;
extern u64 kresmon_next_sequence, kresmon_total_events, kresmon_fork_events, kresmon_exit_events, kresmon_overwritten;
extern spinlock_t kresmon_event_lock;
int kresmon_processes_show(struct seq_file *m, void *v);
int kresmon_memory_show(struct seq_file *m, void *v);
int kresmon_events_show(struct seq_file *m, void *v);
int kresmon_stats_show(struct seq_file *m, void *v);
int processes_open(struct inode *i,struct file *f); int memory_open(struct inode *i,struct file *f); int events_open(struct inode *i,struct file *f); int stats_open(struct inode *i,struct file *f);
extern const struct proc_ops kresmon_processes_ops, kresmon_memory_ops, kresmon_events_ops, kresmon_stats_ops;
int kresmon_events_register(void); void kresmon_events_unregister(void);
void kresmon_buffer_record(u8 type, struct task_struct *task, pid_t ppid);
#endif
