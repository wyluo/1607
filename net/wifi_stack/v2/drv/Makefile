cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

obj-y += rwnx_drv/

ifeq ($(MAIN_CPU_SLEEP_TEST), 1)
subdir-ccflags-y += -DMAIN_CPU_SLEEP_TEST
endif
ifeq ($(POWER_SAVE_TEST), 1)
subdir-ccflags-y += -DPOWER_SAVE_TEST
endif
