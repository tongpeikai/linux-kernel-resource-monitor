# Procfs interface

All files are read-only snapshots under `/proc/kresmon`. Memory values are KB. CPU is cumulative nanoseconds, suitable for userspace delta sampling. Event timestamps are monotonic nanoseconds and sequences are strictly increasing while the module is loaded.

- `processes`: `pid tgid ppid state threads vm_kb rss_kb cpu_ns start_ns comm`
- `memory`: total, free, available, buffers, cached, swap total/free in KB
- `events`: sequence, timestamp, type, pid, ppid, comm; bounded to 256 records
- `stats`: total, fork, exit, current, overwritten, and last sequence counters

Each reader receives an independent seq_file snapshot. A future Netlink or character-device interface would be appropriate for streaming events or high-rate consumers; procfs is sufficient for this preview.
