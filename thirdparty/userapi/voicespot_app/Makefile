cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

# CMSIS-NN should be under platform/cmsis/ not in aid_nn:
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../../bes_lib/aid_nn/src/*.c))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y +=  \
	-Ithirdparty/voicespot_lib/include/ \
	-Ithirdparty/bes_lib/aid_nn/inc \
	-Iapps/audioplayers \
	-Iapps/common \
	-Iapps/key \
	-Iutils/heap \
	-Irtos/rtx/TARGET_CORTEX_M \
	-Iservices/ai_voice/manager \
    -Iservices/app_ai/inc \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/audio_dump/include \
	-Iplatform/drivers/ana \
	-Iservices/resources \
	-Iutils/cqueue \
	-Ithirdparty/userapi \
	-Imultimedia/inc/speech/inc \
	-DARM_MATH_CM4 -D__FPU_PRESENT -DFLOATING_POINT \
	-mfpu=fpv4-sp-d16 -mfloat-abi=hard -fsingle-precision-constant 

ifeq ($(VOICE_DETECTOR_EN),1)
subdir-ccflags-y += -Iapps/voice_detector
endif
