#!/bin/sh
set -eu
test -r /proc/kresmon/processes; test -r /proc/kresmon/memory; test -r /proc/kresmon/events
python3 userspace/kresmon_cli.py list >/dev/null
python3 userspace/kresmon_cli.py memory >/dev/null
echo integration-ok
