
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(RPTUN_MCU2HIFI4), 1)
ifeq ($(RPTUN_MCU2HIFI4_MASTER), 1)
ccflags-y += -DRPTUN_MCU2HIFI4_MASTER
else
ccflags-y += -DRPTUN_MCU2HIFI4_SLAVE
endif
obj-y += rptun_mcu2hifi4.o
endif

ifeq ($(RPTUN_MCU2HIFI4), 1)
obj-y += rptun_m55c0_2_dspc0.o
endif

obj-y += rptun_shmem_config.o

ccflags-y += -Iplatform/hal \
			 -Iplatform/drivers/hifi4 \
			 -Iservices/openamp

