cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(BLE_APP_INCLUDES) \
    $(BT_SERVICE_UX_INCLUDES) \
    -Iapps/audioplayers/ \
    -Iapps/common/ \
    -Iapps/main/ \
    -Iapps/pwl/ \
    -Iutils/heap/ \
    -Iutils/list/ \
    -Iutils/cqueue/ \
    -Iplatform/drivers/bt \
    -Iservices/audio_manager \
    -Iapps/key


