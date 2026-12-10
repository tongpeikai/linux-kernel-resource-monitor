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

The target environment was checked on 2026-12-10:

- Running kernel: `6.18.58.1-microsoft-standard-WSL2`.
- GCC 13.3, Make, and Python 3.12 are available.
- `/lib/modules/6.18.58.1-microsoft-standard-WSL2/build` is a valid symlink, but its target contains only exported headers. It has no top-level Kbuild `Makefile`, `.config`, generated build files, or `scripts/` directory.
- The attempted external-module command therefore stops with `No rule to make target 'modules'`. This is a missing/incomplete WSL header package, not a source error in this project.
- The checked-in `linux-master` tree is Linux `7.4.0-rc6` without a `.config`, so it is not a matching build tree for the running 6.18 WSL kernel.
- No QEMU binary or alternative matching build tree was available. Consequently, `.ko` creation, module insertion, procfs runtime checks, fork/exit capture, and unload cleanup could not be honestly claimed in this environment.
- Python CLI syntax and help-path checks pass; the CLI correctly reports a missing `/proc/kresmon/processes` interface when the module is absent.

Microsoft publishes the matching WSL kernel source line (`linux-msft-wsl-6.18.58.1`), but preparing it would require obtaining a large source tree and generating a kernel build configuration. That was intentionally not performed because this task excludes a full kernel build and large environment setup.

## Limitations

This is a focused internship project: no CPU utilization, long-running stress benchmark, persistence, GUI, or multi-kernel compatibility layer is included. Event storage is bounded; overflow increments `dropped`.

## License

GPL-2.0-only.
