cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += iap2_i2c/

ifeq ($(IOS_IAP2_BES_OTA_SUPPORT),1)
obj-y += iap2_ota/
endif
obj-y += custom_proto/

subdir-ccflags-y += $(BLUETOOTH_ADAPTER_INCLUDES)
