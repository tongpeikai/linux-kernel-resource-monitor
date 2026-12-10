# Testing

`make test` runs the standard-library unittest suite for process, memory, event, and diagnostic parsing. CI also runs Python compilation and shell syntax checks.

The integration script requires a loaded module and checks all procfs endpoints. It is not a mock: when the module is unavailable it fails or is marked blocked. GitHub Actions runtime smoke testing passed on the runner's matching kernel: module load, all four procfs endpoints, FORK/EXIT capture, 256-entry overwrite behavior, and unload cleanup. WSL2-specific integration remains blocked because its matching headers lack the Kbuild top-level files.
