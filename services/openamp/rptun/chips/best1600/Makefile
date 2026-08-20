
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(RPTUN_BTH2M55), 1)
ifeq ($(RPTUN_BTH2M55_MASTER), 1)
ccflags-y += -DRPTUN_BTH2M55_MASTER
else
ccflags-y += -DRPTUN_BTH2M55_SLAVE
endif
obj-y += rptun_bth2m55.o
endif

ifeq ($(RPTUN_MCU2SENS), 1)
ifeq ($(RPTUN_MCU2SENS_MASTER), 1)
ccflags-y += -DRPTUN_MCU2SENS_MASTER
else
ccflags-y += -DRPTUN_MCU2SENS_SLAVE
endif
obj-y += rptun_mcu2sens.o
endif

ifeq ($(RPTUN_MCU2HIFI4), 1)
ifeq ($(RPTUN_MCU2HIFI4_MASTER), 1)
ccflags-y += -DRPTUN_MCU2HIFI4_MASTER
else
ccflags-y += -DRPTUN_MCU2HIFI4_SLAVE
endif
obj-y += rptun_mcu2hifi4.o
endif

obj-y += rptun_shmem_config.o

ccflags-y += -Iplatform/hal \
           	 -Iservices/openamp

