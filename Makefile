KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(shell pwd)

obj-m += kresmon.o
kresmon-y := kernel/kresmon_main.o kernel/kresmon_buffer.o kernel/kresmon_events.o kernel/kresmon_process.o kernel/kresmon_memory.o kernel/kresmon_procfs.o
ccflags-y += -I$(PWD)/include

all:
	$(MAKE) -C "$(KDIR)" M="$(PWD)" modules
clean:
	$(MAKE) -C "$(KDIR)" M="$(PWD)" clean
test:
	python3 -m unittest discover -s tests -p 'test_*.py'
install: all
	sudo install -D -m 0644 kresmon.ko /lib/modules/$(shell uname -r)/extra/kresmon.ko
	sudo depmod -a
.PHONY: all clean test install
