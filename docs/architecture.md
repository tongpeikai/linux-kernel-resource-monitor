# Architecture

The out-of-tree `kresmon` module reads process and memory state from kernel APIs, records scheduler fork/exit tracepoints into a fixed 256-entry spinlock-protected ring, and exposes three read-only `procfs` files. The Python CLI consumes only these files.
