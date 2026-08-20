cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := platform_info.o
obj-y += rsc_table.o
obj-y += bes_bth2m55_rproc.o

subdir-ccflags-y += -Iplatform/hal \
					-Iplatform/drivers/dsp_m55 \
					-Iutils/cqueue

