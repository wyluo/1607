
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(RPTUN_MCU2SENS), 1)
ifeq ($(RPTUN_MCU2SENS_MASTER), 1)
ccflags-y += -DRPTUN_MCU2SENS_MASTER
else
ccflags-y += -DRPTUN_MCU2SENS_SLAVE
endif
obj-y += rptun_mcu2sens.o
endif

subdir-ccflags-y += -Iplatform/hal \
					-Iservices/openamp

