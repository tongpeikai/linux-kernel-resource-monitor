// SPDX-License-Identifier: GPL-2.0
#include "../include/kresmon.h"
static void kresmon_on_fork(void *unused,struct task_struct *parent,struct task_struct *child){kresmon_buffer_record(KRESMON_FORK,child,task_pid_nr(parent));}
static void kresmon_on_exit(void *unused, struct task_struct *p, bool group_dead){
	(void)group_dead;
	kresmon_buffer_record(KRESMON_EXIT, p, task_ppid_nr(p));
}
int kresmon_events_register(void){int ret=register_trace_sched_process_fork(kresmon_on_fork,NULL);if(ret)return ret;ret=register_trace_sched_process_exit(kresmon_on_exit,NULL);if(ret){unregister_trace_sched_process_fork(kresmon_on_fork,NULL);tracepoint_synchronize_unregister();}return ret;}
void kresmon_events_unregister(void){unregister_trace_sched_process_exit(kresmon_on_exit,NULL);unregister_trace_sched_process_fork(kresmon_on_fork,NULL);tracepoint_synchronize_unregister();}
