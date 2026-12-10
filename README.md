# Linux Kernel Resource Monitor

Development Preview of an out-of-tree Linux kernel resource monitor and process diagnostic CLI. The project demonstrates practical kernel work with `task_struct`, `mm_struct`, scheduler tracepoints, procfs, seq_file, and a lock-protected ring buffer.

## Architecture and features

```text
task_struct/mm_struct + sched tracepoints
        -> kresmon module
           /proc/kresmon/{processes,memory,events,stats}
        -> userspace/kresmon_cli.py
```

- Process monitoring: PID, TGID, PPID, state, threads, VM, RSS, cumulative CPU nanoseconds, and start timestamp.
- Memory monitoring: total/free/available, buffers, cached, and swap totals in KB.
- Event tracing: FORK and EXIT callbacks with sequence, monotonic timestamp, PID, PPID, and command name.
- Ring buffer: fixed 256 entries, overwrite accounting, snapshot reads, and statistics.
- CLI: `list`, `top`, `process`, `memory`, `events`, `watch`, `diagnose`, and `report`; JSON output is available with `--json`.

The memory diagnostic reports high RSS heuristics and explicitly does not prove a memory leak. CPU is exported as cumulative nanoseconds; userspace can calculate deltas between samples without a fabricated kernel-side percentage.

## Build and usage

```bash
make
sudo insmod kresmon.ko
python3 userspace/kresmon_cli.py list --sort rss_kb
python3 userspace/kresmon_cli.py top --sort cpu_ns -n 5
python3 userspace/kresmon_cli.py process $$
python3 userspace/kresmon_cli.py memory
python3 userspace/kresmon_cli.py events --type FORK --limit 20
python3 userspace/kresmon_cli.py diagnose --rss-threshold-kb 262144
python3 userspace/kresmon_cli.py report --json
sudo rmmod kresmon
```

`make test` runs the user-space unittest suite. `make clean` removes module build output. `make install` installs the module into `/lib/modules/$(uname -r)/extra` and runs `depmod`.

## Testing and compatibility

GitHub Actions runs Python syntax checks, unittest, shell syntax checks, an Ubuntu external-module build, and an exact-runner-kernel runtime smoke test. The runtime job rebuilds for `uname -r`, loads the matching module, reads all procfs endpoints, captures process events, checks ring-buffer overwrite behavior, and unloads the module.

The target WSL2 kernel is `6.18.58.1-microsoft-standard-WSL2`. Its matching `/usr/src/linux-headers-*` directory contains exported headers but lacks the top-level Kbuild Makefile, generated configuration, and scripts required for external-module compilation. Therefore WSL2-specific module compilation and insertion remain **BLOCKED**; the verified runtime result is from the matching Ubuntu GitHub Runner kernel. The existing `linux-master` tree is Linux `7.4.0-rc6` and is not used as a substitute.

See [docs/interface.md](docs/interface.md), [docs/architecture.md](docs/architecture.md), and [docs/testing.md](docs/testing.md) for interface and validation details. The project is GPL-2.0-only.
