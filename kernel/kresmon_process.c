// SPDX-License-Identifier: GPL-2.0
#include "../include/kresmon.h"

struct kresmon_process_row {
	pid_t pid, tgid, ppid;
	char state;
	int threads;
	unsigned long vm_kb, rss_kb;
	u64 cpu_ns, start_ns;
	char comm[TASK_COMM_LEN];
};

int kresmon_processes_show(struct seq_file *m, void *v)
{
	struct task_struct *task;

	seq_puts(m, "pid tgid ppid state threads vm_kb rss_kb cpu_ns start_ns comm\n");
	rcu_read_lock();
	for_each_process(task) {
		struct kresmon_process_row row = {0};
		struct mm_struct *mm;
		u64 utime, stime;

		task_lock(task);
		row.pid = task_pid_nr(task);
		row.tgid = task_tgid_nr(task);
		row.ppid = task_ppid_nr(task);
		row.state = task_state_to_char(task);
		row.threads = get_nr_threads(task);
		row.start_ns = timespec64_to_ns(&task->start_time);
		strscpy(row.comm, task->comm, sizeof(row.comm));
		task_cputime_adjusted(task, &utime, &stime);
		row.cpu_ns = utime + stime;
		task_unlock(task);

		mm = get_task_mm(task);
		rcu_read_unlock();
		if (mm) {
			row.vm_kb = mm->total_vm << (PAGE_SHIFT - 10);
			row.rss_kb = get_mm_rss(mm) << (PAGE_SHIFT - 10);
			mmput(mm);
		}
		seq_printf(m, "%d %d %d %c %d %lu %lu %llu %llu %s\n",
			row.pid, row.tgid, row.ppid, row.state, row.threads,
			row.vm_kb, row.rss_kb, row.cpu_ns, row.start_ns, row.comm);
		rcu_read_lock();
	}
	rcu_read_unlock();
	return 0;
}

int processes_open(struct inode *inode, struct file *file)
{
	return single_open(file, kresmon_processes_show, NULL);
}
