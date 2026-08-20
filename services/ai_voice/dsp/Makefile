cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifeq ($(GSOUND_HOTWORD_ON_CORE),DSP)
ifeq ($(CHIP_CORE_IS_MAIN),1)
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/src/ai_manager_dsp.cpp))
else
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/src/*.cpp))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)/src/*.c))
endif
endif

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    -Irtos/rtx/TARGET_CORTEX_M \
    -Iservices/ai_voice/algorithm \
    -Iservices/ai_voice/codec/sbc \
    -Iservices/ai_voice/codec/compression \
    -Iservices/ai_voice/codec/opus121/include \
    -Iservices/ai_voice/manager \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only \
    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
    -Iservices/ai_voice/protocol/gva/gsound_hotword \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iutils/kfifo \
    -Iutils/lockcqueue \
    -Iutils/retention_ram \
    -Iplatform/drivers/dsp_m55 \
    -Iapps/dsp_m55 \
    -Iservices/ai_voice/dsp/inc \
    -Iapps/cross_core_common