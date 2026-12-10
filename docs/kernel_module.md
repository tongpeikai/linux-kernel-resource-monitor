# Kernel module

`kresmon_main.c` is an out-of-tree module using `task_struct`, `mm_struct`, `task_cputime_adjusted`, scheduler process tracepoints, `proc_ops`, and `seq_file`. Process rows are copied to a local snapshot before output; event rows are copied out of the spinlock before formatting. Tracepoint registration is rolled back on partial failure and synchronized on unload.
