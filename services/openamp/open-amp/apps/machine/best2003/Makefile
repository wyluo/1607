cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := platform_info.o
obj-y += rsc_table.o
obj-y += bes_bth2ca7_rproc.o

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue \
					-Iservices/aiot/transq_msg \
					-Iservices/aiot/a7_dsp/common/

