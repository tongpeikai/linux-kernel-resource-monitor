# Event tracing

The module registers `sched_process_fork` and `sched_process_exit`. Callbacks only copy fixed-size fields and update a 256-entry ring under a spinlock. Readers take a bounded snapshot and format after unlocking. A ring buffer is appropriate because it keeps a bounded recent history and overwrites the oldest event under bursts, unlike an unbounded queue that can grow without limit.
