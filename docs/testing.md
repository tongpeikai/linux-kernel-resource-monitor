# Testing

`make test` runs the standard-library unittest suite for process, memory, event, and diagnostic parsing. CI also runs Python compilation and shell syntax checks.

The integration script requires a loaded module and checks all procfs endpoints. It is not a mock: when the module is unavailable it fails or is marked blocked. In the current WSL2 environment module build and runtime integration are BLOCKED because matching headers lack the Kbuild top-level files.
