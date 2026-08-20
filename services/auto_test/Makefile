
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
	-Iservices/audio_bt \
	-Iservices/audio_process \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/overlay \
	-Iservices/resources \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	$(CODEC_DSP_INCLUDES) \
	-Iservices/osif\
	-Iservices/nv_section/aud_section \
    -Iservices/nv_section/include   \
	-Iplatform/drivers/uarthci \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/bt \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iservices/audioflinger \
	-Iservices/audio_manager \
	-Iutils/lockcqueue \
	-Iapps/key \
	-Iapps/main \
	-Iapps/common \
	-Iapps/audioplayers \
	-Iapps/audioplayers/rbplay \
	-Iapps/battery \
	-Iapps/factory \
	-Iservices/tws/inc \
	-Iutils/hwtimer_list  \
    -Iservices/norflash_api






