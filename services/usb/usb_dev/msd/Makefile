cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)

ifeq ($(EMMC_ENABLE), 1)
ccflags-y += -DEMMC_ENABLE
endif

ifeq ($(SDMMC_ENABLE), 1)
ccflags-y += -DSDMMC_ENABLE
endif

ccflags-y += \
        -Iplatform/drivers/usb/usb_dev/inc \
        -Iplatform/drivers/emmc/host/inc \
        -Iplatform/drivers/emmc/host/hci \
        -Iplatform/drivers/emmc/host/card \
        -Iutils/heap \
        -Iutils/cqueue
