cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
    -Iservices/voice_assist/inc \
    -Iservices/multimedia/speech/inc \
    -Iservices/mcx \
    -Iservices/mcx/transports \
    -Iservices/mcx/transports/corebridge \
    -Iservices/mcx/transports/ipc \
    -Iservices/app_utils \
    -Iservices/audio_dump/include \
    -Iutils/simo_fifo \
    -Iutils/list \
    -Iutils/heap \
    -Iplatform/hal \
    -Iinclude

ifdef ANC_ASSIST_MAIN_CORE
subdir-ccflags-y += -DANC_ASSIST_MAIN_CORE=APP_ANC_ASSIST_CORE_$(ANC_ASSIST_MAIN_CORE)
endif

# Set this to '1' to move FIFO to DSP
ANC_ASSIST_FIFO_CORE ?= 0
ifeq ($(ANC_ASSIST_FIFO_CORE),1)
subdir-ccflags-y += -DANC_ASSIST_FIFO_CORE
endif

ifneq ($(ANC_ASSIST_SAMPLE_RATE_MAX),)
CFLAGS_anc_assist_dsp.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
CFLAGS_anc_assist_heap.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
endif

ifneq ($(VOICE_ASSIST_ALGO_FRAME_CNT),)
CFLAGS_anc_assist_dsp.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
CFLAGS_anc_assist_heap.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
endif

ifneq ($(VOICE_ASSIST_ALGO_FIFO_CNT),)
CFLAGS_anc_assist_dsp.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
CFLAGS_anc_assist_heap.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
endif
