cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)


subdir-ccflags-y +=  \
    -Ithirdparty/soundplus_lib/soundplus_voice_ai/ \
	-Iapps/audioplayers \
	-Iapps/common \
	-Iapps/key \
	-Iutils/heap \
	-Irtos/rtx/TARGET_CORTEX_M \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/audio_dump/include \
	-Iplatform/drivers/ana \
	-Iservices/resources \
	-Iutils/cqueue \
	-Ithirdparty/userapi \
	-Imultimedia/inc/speech/inc \
	-Imultimedia/inc/audio/codec/sbc/inc/

ifeq ($(VOICE_DETECTOR_EN),1)
subdir-ccflags-y += -Iapps/voice_detector
endif
