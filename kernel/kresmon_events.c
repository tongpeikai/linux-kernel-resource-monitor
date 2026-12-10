// SPDX-License-Identifier: GPL-2.0
#include "../include/kresmon.h"

static struct tracepoint *kresmon_fork_tp;
static struct tracepoint *kresmon_exit_tp;

static void kresmon_find_tracepoint(struct tracepoint *tp, void *priv)
{
	struct tracepoint **target = priv;

	if (!strcmp(tp->name, "sched_process_fork") && !kresmon_fork_tp)
		kresmon_fork_tp = tp;
	if (!strcmp(tp->name, "sched_process_exit") && !kresmon_exit_tp)
		kresmon_exit_tp = tp;
	(void)target;
}

static void kresmon_on_fork(void *unused, struct task_struct *parent,
				    struct task_struct *child)
{
	kresmon_buffer_record(KRESMON_FORK, child, task_pid_nr(parent));
}

static void kresmon_on_exit(void *unused, struct task_struct *p)
{
	kresmon_buffer_record(KRESMON_EXIT, p, task_ppid_nr(p));
}

int kresmon_events_register(void)
{
	int ret;

	kresmon_fork_tp = NULL;
	kresmon_exit_tp = NULL;
	for_each_kernel_tracepoint(kresmon_find_tracepoint, NULL);
	if (!kresmon_fork_tp || !kresmon_exit_tp)
		return -ENOENT;

	ret = tracepoint_probe_register(kresmon_fork_tp,
					       (void *)kresmon_on_fork, NULL);
	if (ret)
		return ret;
	ret = tracepoint_probe_register(kresmon_exit_tp,
					       (void *)kresmon_on_exit, NULL);
	if (ret) {
		tracepoint_probe_unregister(kresmon_fork_tp,
						    (void *)kresmon_on_fork, NULL);
		tracepoint_synchronize_unregister();
		return ret;
	}
	return 0;
}

void kresmon_events_unregister(void)
{
	if (kresmon_exit_tp)
		tracepoint_probe_unregister(kresmon_exit_tp,
						    (void *)kresmon_on_exit, NULL);
	if (kresmon_fork_tp)
		tracepoint_probe_unregister(kresmon_fork_tp,
						    (void *)kresmon_on_fork, NULL);
	tracepoint_synchronize_unregister();
	kresmon_exit_tp = NULL;
	kresmon_fork_tp = NULL;
}
