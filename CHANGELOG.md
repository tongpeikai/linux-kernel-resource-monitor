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
- Added six user-space tests covering parsing, filtering, CPU deltas, PID reuse, and RSS growth.

Release is gated on real module compilation, loading, tracepoint capture, and unload verification.
