cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iplatform/drivers/usb/usb_host/inc \
             -Iplatform/drivers/ana/ \
             -Iplatform/drivers/bt/ \
             -Iutils/hwtimer_list/ \
             -Iapps/btapp/iap2/modules/custom_proto \
             -Iservices/bt_sync \
             -Ibthost/host/inc/bta/tws \
             -Ibthost/host/src/service/module/ibrt/inc