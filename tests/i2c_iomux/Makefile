cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iutils/boot_struct

JTAG_ENABLE ?= 1
ifeq ($(JTAG_ENABLE),1)
ccflags-y += -DJTAG_ENABLE
$(info !!!!!!)
$(info CAUTION: JTAG mode is enabled, but SWD mode still needs manual PMU configuration on early chips)
$(info !!!!!!)
endif

ifeq ($(SINGLE_WIRE_UART_PMU),1)
ccflags-y += -DSINGLE_WIRE_UART_PMU
endif
