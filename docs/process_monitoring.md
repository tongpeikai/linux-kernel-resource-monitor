# Process monitoring

The process snapshot exports PID/TGID/PPID, command, state, thread count, VM, RSS, cumulative CPU nanoseconds, and start timestamp. `get_task_mm()` supplies a reference; `mmput()` runs outside the RCU read section. The start timestamp is also the userspace identity component used to reject PID reuse during delta calculations.
