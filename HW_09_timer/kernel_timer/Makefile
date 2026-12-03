obj-m := hw_timer.o

KDIR ?= /lib/modules/$(shell uname -r)/build
PWD := $(CURDIR)
BUILD_DIR := $(PWD)/build

.PHONY: all make clean load unload format check

all: make

make:
	$(MAKE) -C $(KDIR) M=$(PWD) MO=$(BUILD_DIR) modules

clean:
	$(MAKE) -C $(KDIR) M=$(PWD) MO=$(BUILD_DIR) clean
	rm -rf $(BUILD_DIR)

load:
	sudo insmod $(BUILD_DIR)/hw_timer.ko

unload:
	sudo rmmod hw_timer

format:
	clang-format -i hw_timer.c

check:
	$(KDIR)/scripts/checkpatch.pl --no-tree --file hw_timer.c
