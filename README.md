# Linux Kernel Resource Monitor

An out-of-tree Linux kernel module and Python CLI for practical process diagnostics. It exposes process metrics, system memory, and fork/exit events through read-only procfs files.

## Architecture

```text
task_struct/mm_struct + sched tracepoints
              │
       kresmon kernel module
       ├─ /proc/kresmon/processes
       ├─ /proc/kresmon/memory
       └─ /proc/kresmon/events (256-entry ring buffer)
              │
       userspace/kresmon_cli.py
```

The personal implementation is the `kresmon` module: process enumeration with safe `mm_struct` references, memory accounting, tracepoint callbacks, a spinlock-protected fixed ring buffer, drop counting, procfs/seq_file readers, and cleanup on unload. Linux kernel source code is used only as the build interface and is not included here.

## Build and run

On WSL2 or a Linux host with matching headers:

```bash
make
sudo insmod kresmon.ko
python3 userspace/kresmon_cli.py list --sort rss_kb
python3 userspace/kresmon_cli.py memory
python3 userspace/kresmon_cli.py events
python3 userspace/kresmon_cli.py watch --count 3
sudo rmmod kresmon
```

The module requires root to load/unload. The CLI reports missing or inaccessible procfs interfaces clearly.

## Validation

Validated in the target WSL2 environment: kernel `6.18.58.1-microsoft-standard-WSL2`, GCC 13.3, Make, Python 3.12, and matching kernel build headers were present. Build and runtime results are recorded only after execution; module loading requires the host to permit unsigned module insertion.

## Limitations

This is a focused internship project: no CPU utilization, long-running stress benchmark, persistence, GUI, or multi-kernel compatibility layer is included. Event storage is bounded; overflow increments `dropped`.

## License

GPL-2.0-only.
