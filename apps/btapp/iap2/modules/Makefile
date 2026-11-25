cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y += iap2_i2c/

ifeq ($(IOS_IAP2_BES_OTA_SUPPORT),1)
obj-y += iap2_ota/
endif
ifeq ($(BT_SVC_MODULE_TWS_ENABLED),1)
obj-y += custom_proto/
endif

