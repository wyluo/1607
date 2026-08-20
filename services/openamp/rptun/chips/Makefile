cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += bes_start.o
obj-y += bes_shmem.o
obj-y += bes_rpmsg_rawdatatrans.o
ifeq ($(SYSLOG_RPMSG), 1)
obj-y += bes_rpmsg_syslog.o
obj-y += bes_rpmsg_syslog_server.o
endif

obj-y += $(CHIP)/

subdir-ccflags-y += -Iplatform/hal \
					-Iplatform/drivers/dsp_m55 \
					-Iplatform/drivers/hifi4 \
					-Iplatform/drivers/sensor_hub \
					-Iservices/openamp \
					-Iservices/openamp/open-amp/apps/machine/bes

