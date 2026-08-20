#cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(CHIP)_fw_loader.o
obj_c += boot_info.o

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

A55PLL_ENABLE        ?= 1
DSIPLL_ENABLE        ?= 1
SYS_USE_SDMMC_DEVICE ?= 1
AP_EXEC_IN_SRAM      ?= 0

ifeq ($(SLEEP_TEST),1)
ccflags-y += -DSLEEP_TEST
endif

ifeq ($(RPMSG_MBTEST), 1)
ccflags-y += -DRPMSG_MBTEST
endif

ifeq ($(LOAD_LINUX), 1)
ccflags-y += -DLOAD_LINUX
endif

ifneq ($(FW_LOAD_KERNEL),)
ccflags-y += -DFW_LOAD_KERNEL
endif

ifneq ($(RPMSG_DEV_TEST),)
ccflags-y += -DRPMSG_DEV_TEST
endif

ifeq ($(AP_BOOTLOADER_IN_FLASH), 1)
ccflags-y += -DAP_BOOTLOADER_IN_FLASH
endif

ifeq ($(AP_BOOTLOADER_IN_EMMC), 1)
ccflags-y += -DAP_BOOTLOADER_IN_EMMC
obj-y += $(CHIP)_emmc_loader.o
obj-y += ../drivers/partition/
obj-y += ../../emmc/
obj-y += ../../../../utils/secure_boot/mincrypt/
endif

ifeq ($(VERIFY_SIGN_ENABLE), 1)
ccflags-y += -DVERIFY_SIGN_ENABLE
endif

ifeq ($(EMMC_USE_PLL), 1)
ccflags-y += -DEMMC_USE_PLL
endif

ifeq ($(AP_EXEC_IN_SRAM),1)
ccflags-y += -DAP_EXEC_IN_SRAM
endif

ifeq ($(DDR_ENABLE), 1)
ccflags-y += -DDDR_ENABLE
endif

ifeq ($(SYS_USE_USB_DEVICE), 1)
ccflags-y += -DSYS_USE_USB_DEVICE
endif

ifeq ($(SYS_USE_SDMMC_DEVICE), 1)
ccflags-y += -DSYS_USE_SDMMC_DEVICE
endif

ifeq ($(A55PLL_ENABLE),1)
ccflags-y += -DA55PLL_ENABLE
endif

ifneq ($(A55PLL_MHZ),)
ccflags-y += -DA55PLL_MHZ=$(A55PLL_MHZ)
endif

ifeq ($(DSIPLL_ENABLE),1)
ccflags-y += -DDSIPLL_ENABLE
endif

ifneq ($(DSIPLL_MHZ),)
ccflags-y += -DDSIPLL_MHZ=$(DSIPLL_MHZ)
endif

ifneq ($(BOOT_INFO_DDR_LOC),)
ccflags-y += -DBOOT_INFO_DDR_LOC=$(BOOT_INFO_DDR_LOC)
endif

ifeq ($(USB_HIGH_SPEED),1)
ccflags-y += -DUSB_HIGH_SPEED
endif

subdir-ccflags-y += \
				   -Iplatform/drivers/ana \
				   -Iplatform/drivers/ddr/inc \
				   -Iplatform/drivers/emmc/host/inc \
				   -Iplatform/drivers/emmc/host/card \
				   -Iplatform/drivers/emmc/host/core \
				   -Iplatform/drivers/emmc/host/hci \
				   -Iplatform/drivers/fw_linux/inc \
				   -Iutils/heap \
				   -Iplatform/drivers/fw_linux/drivers/partition/inc \
				   -Iplatform/drivers/fw_linux/drivers/rpmsg/mbox \
				   -Iplatform/drivers/fw_linux/drivers/rpmsg/rpmsg_dev/inc \
				   -Itests/hwtest \
				   -Iutils/hwtimer_list \
				   -Iutils/boot_struct \
				   -Iutils/secure_boot/mincrypt \
				   -Iutils/hwtimer_list/ \

ifeq ($(RPMSG_SND_CARD_SUPPORT),1)
subdir-ccflags-y += -DRPMSG_SND_CARD_SUPPORT
subdir-ccflags-y += -Iservices/audio_rpmsg
endif
