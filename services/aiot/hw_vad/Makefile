cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
	-Iservices/bt_app \
	-Iplatform/drivers/ana \
	-Iservices/audio_dump/include \
	-Iutils/hwtimer_list \
	$(AUDIO_ALGORITHMS_INCLUDES)
	-Iservices/wifi_app/hw_vad \
	-Iapps/common
ccflags-y += -Iservices/audioflinger
