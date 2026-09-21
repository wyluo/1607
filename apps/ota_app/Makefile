cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iapps/ota_app \
    -Ibthost/apps/bta_apps/config/le \
    -Iservices/norflash_api \
    -Iservices/ota \
    -Iservices/ota/bes_ota/inc \
    -Iservices/tota_v2 \
    -Itests/anc_usb \
    -Iutils/cqueue
