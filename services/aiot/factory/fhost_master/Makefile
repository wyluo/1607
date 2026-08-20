cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(UTILS_ESHELL_EN),1)
ifneq ($(WIFI_RF_TEST_ONLY),1)
obj-y := eshell_wifi_rf_test.o
ifeq ($(BWIFI_RF_TEST_API),1)
obj-y += bwifi_rf_test.o
ccflags-y += -Iservices/aiot/factory/fhost_device/$(CHIP)/
endif
ifeq ($(WIFI_POWER_OFFSET_CFG), 1)
obj-y += eshell_wifi_power_cfg.o
ifeq ($(SDIO_WIFI_HOST),1)
export FHOST_DEVICE_CHIP ?= BEST2007P
ccflags-y += -DFHOST_DEVICE_CHIP_$(FHOST_DEVICE_CHIP)
endif # SDIO_WIFI_HOST
ifeq ($(WIFI_HOST_RPMSG), 1)
export FHOST_DEVICE_CHIP ?= BEST1700
endif # WIFI_HOST_RPMSG
ccflags-y += -Iplatform/drivers/wifi/$(shell echo $(FHOST_DEVICE_CHIP) | tr A-Z a-z)/rf_cali_v$(WFRF_VER)/
ifeq ($(WIFI_CALI_FIXED), 1)
ccflags-y += -Iplatform/drivers/wifi/$(shell echo $(FHOST_DEVICE_CHIP) | tr A-Z a-z)/rf_cali_v$(WFRF_VER)/fixed/
else
ccflags-y += -Iplatform/drivers/wifi/$(shell echo $(FHOST_DEVICE_CHIP) | tr A-Z a-z)/rf_cali_v$(WFRF_VER)/float/
endif #WIFI_CALI_FIXED
endif # WIFI_POWER_OFFSET_CFG
endif # WIFI_RF_TEST_ONLY
ifeq ($(BT_TEST),1)
obj-y += eshell_bt_rf_test.o
endif
endif # UTILS_ESHELL_EN
