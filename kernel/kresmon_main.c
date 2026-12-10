// SPDX-License-Identifier: GPL-2.0
#include "../include/kresmon.h"
struct proc_dir_entry *kresmon_proc_dir;
struct kresmon_event kresmon_events[EVENT_CAP];
unsigned int kresmon_event_head, kresmon_event_count;
u64 kresmon_next_sequence, kresmon_total_events, kresmon_fork_events, kresmon_exit_events, kresmon_overwritten;
DEFINE_SPINLOCK(kresmon_event_lock);
static int __init kresmon_init(void); static void __exit kresmon_exit(void);
module_init(kresmon_init); module_exit(kresmon_exit); MODULE_LICENSE("GPL"); MODULE_DESCRIPTION("Kernel resource and process event monitor");
static int __init kresmon_init(void){kresmon_proc_dir=proc_mkdir(PROC_DIR,NULL);if(!kresmon_proc_dir)return -ENOMEM;if(!proc_create("processes",0444,kresmon_proc_dir,&kresmon_processes_ops)||!proc_create("memory",0444,kresmon_proc_dir,&kresmon_memory_ops)||!proc_create("events",0444,kresmon_proc_dir,&kresmon_events_ops)||!proc_create("stats",0444,kresmon_proc_dir,&kresmon_stats_ops)){remove_proc_subtree(PROC_DIR,NULL);kresmon_proc_dir=NULL;return -ENOMEM;}if(kresmon_events_register()){remove_proc_subtree(PROC_DIR,NULL);kresmon_proc_dir=NULL;return -EINVAL;}pr_info("kresmon loaded\n");return 0;}
static void __exit kresmon_exit(void){kresmon_events_unregister();remove_proc_subtree(PROC_DIR,NULL);pr_info("kresmon unloaded\n");}
