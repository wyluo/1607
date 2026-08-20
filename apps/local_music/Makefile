cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iplatform/drivers/usb/usb_host/inc \
             -Iplatform/drivers/ana/ \
             -Iutils/hwtimer_list/ \
             -Iservices/fs/fatfs/ \
             -Iservices/bt_app/inc/ \
             -Iservices/audio_manager/audio_policy/local_audio \
             -Imbed/api \
             -Iapps/main \
             -Iplatform/hal \
             -Iservices/usb/usb_dev/msd \
             -Iplatform/drivers/usb/usb_dev/inc \
             $(BLUETOOTH_ADAPTER_INCLUDES) \
             $(SMF_DEFINES) \
             -Iservices/audio_process
