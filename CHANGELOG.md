# Changelog

## [0.2.0] - Development Preview

- Added PPID, cumulative CPU nanoseconds, process start timestamp, and richer memory data.
- Added sequence-numbered FORK/EXIT events and `/proc/kresmon/stats`.
- Reworked event reads to snapshot under the spinlock and format after unlocking.
- Added CLI `top`, `process`, `diagnose`, and `report` commands.
- Added unittest coverage, GitHub Actions, interface documentation, and explicit validation status.

The WSL2 runtime remains blocked by incomplete matching Kbuild headers; no module runtime success is claimed.

## [0.3.0] - Development branch

- Added CPU/RSS sampling helpers with PID-reuse protection.
- Corrected GitHub Actions header installation to build against an installed generic header tree.
- Added kernel/process/memory/event/CLI implementation notes.
- Added nine user-space tests covering parsing, filtering, swap merging, CPU deltas, PID reuse, and RSS growth.
- Added dynamic scheduler tracepoint lookup through exported tracepoint registration APIs.
- Added an exact-runner-kernel runtime smoke job covering module load, procfs, FORK/EXIT events, ring-buffer overwrite, and unload cleanup.

The matching Ubuntu GitHub Runner runtime smoke test passed. WSL2-specific loading remains blocked by incomplete matching Kbuild headers.
