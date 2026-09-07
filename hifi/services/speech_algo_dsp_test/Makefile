cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifneq ($(SPEECH_ALGO_DSP_TEST),)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../speech_algo_dsp/speech_algo_utils.c))
SPEECH_ALGO := $(SPEECH_ALGO_DSP_TEST)
endif

$(info SPEECH_ALGO is $(SPEECH_ALGO))

ifeq ($(SPEECH_ALGO),SolomonVoice)
LIB_BIN_DIR := ../libs/ss-libs
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../../../libs/ss-libs/SolomonVoice/*.c))
subdir-ccflags-y += -I$(LIB_BIN_DIR)/SolomonVoice
else
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../speech_algo_dsp/$(SPEECH_ALGO)/*.c))
subdir-ccflags-y += -Iservices/speech_algo_dsp/$(SPEECH_ALGO)
endif

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

ifeq ($(SPEECH_ALGO),SolomonVoice)
obj-y += SolomonVoice/libInEar_DNN_HiFi.a
endif

subdir-ccflags-y += -Iplatform/hal \
                    -Iservices/multimedia/speech/inc \
                    -Iservices/multimedia/speech/src/process/common/inc \
                    -Iplatform/hifi/include/ \
                    -Iplatform/drivers/hifi4 \
                    -Iplatform/drivers/rmt_trace \
                    -Iutils/heap \
                    -Iutils/kfifo \
                    -Iservices/speech_algo_dsp
