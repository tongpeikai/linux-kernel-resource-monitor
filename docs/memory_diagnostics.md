# Memory diagnostics

The CLI sorts RSS/VM data and reports high-RSS findings. RSS growth is computed as a delta and rate between samples. `POSSIBLE_MEMORY_GROWTH` is intentionally a heuristic and does not prove a leak. The kernel's file-page counter is documented as a file-page indicator rather than an exact `/proc/meminfo` Cached equivalent.
