#!/bin/sh
set -eu
sudo insmod ./kresmon.ko
cat /proc/kresmon/memory
