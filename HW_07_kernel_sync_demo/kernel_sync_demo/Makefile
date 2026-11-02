obj-m := kernel_sync_demo.o
kernel_sync_demo-objs := src/main.o src/params.o src/worker.o src/sync.o
ccflags-y += -I$(src)/inc

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD  := $(shell pwd)
BUILD_DIR := $(PWD)/build

.PHONY: all clean

all:
	$(MAKE) -C $(KDIR) M=$(PWD) MO=$(BUILD_DIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) MO=$(BUILD_DIR) clean
	rm -rf $(BUILD_DIR)
