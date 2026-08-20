cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
ifneq ($(ANC_ASSIST_SAMPLE_RATE_MAX), 16000)
obj-y += ../../anc_assist/src/assist/anc_assist_resample.c
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
    -Iplatform/hal_trace \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iapps/common \
    -Iapps/anc/inc \
    -Iapps/anc/src \
    -Iservice/mcx \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/src \
    -Iapps/anc_assist/src/assist \
    -Iservices/audio_dump/include \
    -Iservices/mcx \
    -Iapps/dsp_m55 \
    -Iapps/voice_assist/inc \
    -Iapps/anc/src/assist \
    -Iapps/voice_assist/src \
    -Iutils/simo_fifo \
    -Iutils/list \
    -Iutils/heap \
    -Iapps/cross_core_common

ifdef ANC_ASSIST_MAIN_CORE
subdir-ccflags-y += -DANC_ASSIST_MAIN_CORE=APP_ANC_ASSIST_CORE_$(ANC_ASSIST_MAIN_CORE)
endif

#TODO: should set be equal to ANC_ASSIST_FIFO_CORE in src/Makefile
# Set this to '1' to move FIFO to DSP (Can not use this function)
ANC_ASSIST_FIFO_CORE ?= 0
ifeq ($(ANC_ASSIST_FIFO_CORE),1)
subdir-ccflags-y += -DANC_ASSIST_FIFO_CORE
endif

ifneq ($(ANC_ASSIST_SAMPLE_RATE_MAX),)
CFLAGS_anc_assist_dsp.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
endif

ifneq ($(VOICE_ASSIST_ALGO_FRAME_CNT),)
CFLAGS_anc_assist_dsp.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
endif

ifneq ($(VOICE_ASSIST_ALGO_FIFO_CNT),)
CFLAGS_anc_assist_dsp.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
endif
