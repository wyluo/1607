cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(TAKE_PHOTO_MODE),1)
CFLAGS_app_uvc_photo_cmd.o += -DTAKE_PHOTO_MODE
endif

ifeq ($(DIRECT_STREAM_MODE),1)
CFLAGS_app_uvc_photo_cmd.o += -DDIRECT_STREAM_MODE
endif

ccflags-y += -Iplatform/drivers/usb/usb_host/inc \
             -Iplatform/drivers/ana/ \
             -Iplatform/drivers/bt/ \
             -Iutils/hwtimer_list/ \
             -Iapps/btapp/iap2/modules/custom_proto \
             -Iservices/bt_sync \
             -Ibthost/host/inc/bta/tws \
             -Ibthost/host/src/service/module/ibrt/inc