# Userspace CLI

The standard-library CLI separates procfs parsing from presentation. `list` and `top` sort process rows, `process` selects a PID, `events` filters type/PID/count, `diagnose` reports high RSS heuristics, and `report --json` combines process, memory, event, and diagnostic snapshots. CPU deltas require two rows with the same PID and start timestamp; multi-threaded processes may exceed 100% because the denominator is wall time.
