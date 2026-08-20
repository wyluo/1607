cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += -Iapps/audioplayers \
                    -Iapps/common \
                    -Iapps/key \
                    -Iapps/main \
                    -Iapps/earbuds/conn \
                    -Iplatform/drivers/bt \
                    -Iplatform/drivers/cp_accel \
                    -Iplatform/hal \
                    -Iservices/ai_voice/audio \
                    -Iservices/ai_voice/transport \
                    -Iservices/ai_voice/manager \
                    -Iservices/ai_voice/protocol/ama/ama_stream \
                    -Iservices/audio_dump/include \
                    -Iservices/audio_manager/inc \
                    -Iservices/app_ai/inc \
                    $(BLUETOOTH_ADAPTER_INCLUDES) \
                    $(AUDIO_ALGORITHMS_INCLUDES) \
                    -Iservices/norflash_api \
                    -Iservices/resources \
                    -Iservices/through_put \
                    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
                    -Iservices/ai_voice/protocol/gva/gsound_target \
                    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only \
                    -Ithirdparty/userapi \
                    -Iutils/cqueue \
                    -Iutils/heap \
                    -Iutils/hsm

subdir-ccflags-y += $(SMF_DEFINES) \
                    -Imultimedia/inc/

ifeq ($(BIXBY_VOICE),1)
subdir-ccflags-y += \
                    -Iservices/ai_voice/protocol/bixbyvoice/ \
                    -Iservices/ai_voice/protocol/bixbyvoice/bixbyvoice_manager
endif

ifeq ($(DUAL_MIC_RECORDING),1)
subdir-ccflags-y += -Iservices/ai_voice/protocol/dual_mic_recording/voice_manager
endif
