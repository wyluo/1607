
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(NUTTX_BUILD),1)
obj-y := dsp_irqc.c hal_sram.c
else
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
endif

obj-y := $(filter-out nmi-vector.S, $(obj-y))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)
