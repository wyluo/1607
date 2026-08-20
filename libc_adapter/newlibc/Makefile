cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

OS_KERNEL := $(shell echo $(KERNEL) | tr '[A-Z]' '[a-z]')

obj-y :=
libc-y :=
LIBC_ADAPT_KERNEL_EN ?= 1
LIBC_ADAPT_FS_EN ?= 0
LIBC_ADAPT_NET_EN ?= $(NET)
LIBC_ADAPT_MACHINE_EN ?= 1

ifneq ($(SDK), 1)
ifeq ($(LIBC_ADAPT_KERNEL_EN),1)
libc-y += os/$(OS_KERNEL)/
endif
ifeq ($(LIBC_ADAPT_NET_EN),1)
libc-y += net/
endif
ifeq ($(LIBC_ADAPT_MACHINE_EN),1)
libc-y += machine/
endif
ifeq ($(LIBC_ADAPT_FS_EN),1)
libc-y += fs/
endif
endif

obj-y += libc.a


subdir-ccflags-y += -Ilibc_adapter/newlibc/os/$(OS_KERNEL)/include/
subdir-ccflags-y += -Iplatform/cmsis/inc/
subdir-ccflags-y += -Iplatform/hal/
