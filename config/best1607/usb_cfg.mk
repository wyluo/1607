### USB CONFIG #####
# Current support usb dev mtp & usb dev msd and usb audio

ifeq ($(USB_TEST_ENABLE),1)
export EMMC_ENABLE ?= 0
export SDMMC_ENABLE ?= 1
core-y += services/usb/usb_dev/msd/
endif

ifneq ($(USB_TEST_ENABLE)_$(BTUSB_DUAL_MODE_SUPPORT),0_0)
core-y += platform/drivers/usb/
endif

ifeq ($(EMMC_ENABLE),1)
export CHIP_HAS_EMMC ?= 1
ifeq ($(CHIP_HAS_EMMC),1)
core-y += platform/drivers/emmc/
endif
endif

ifeq ($(MTP_ENABLE),1)
core-y += utils/string_convert/
ifeq ($(NANDFLASH_SUPPORT),1)
core-y += platform/drivers/nandflash/
endif
endif

##### USB CONFIG END ######
