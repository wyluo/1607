cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ifeq ($(WIFI_BT_COEX_ESHELL_SUPPORT),1)
ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BLE_APP_INCLUDES) \
    -Iapps/common/ \
    -Iapps/example/app_spp/ \
    -Iutils/heap/ \
    -Iutils/list/ \
    -Iutils/cqueue/ \
    -Iservices/audio_manager \
    -Iapps/key
endif
