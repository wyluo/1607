cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj-y := $(obj-y:.c=.o)

subdir-ccflags-y += \
    -Iapps/voice_assist/inc \
    -Iservices/voice_assist/inc \
    -Iservices/mcx \
    -Iservices/mcx/transports \
    -Iservices/mcx/transports/corebridge \
    -Iservices/mcx/transports/ipc \
    -Iutils/simo_fifo \
    -Iutils/list \
    -Iutils/heap \
    -Iplatform/hal \
    -Iinclude \
    -Imultimedia/algorithms/inc/speech/inc

# DSP-side demo user
subdir-ccflags-y += -DVOICE_ASSIST_DEMO_DSP_ENABLED

ifdef ANC_ASSIST_MAIN_CORE
subdir-ccflags-y += -DANC_ASSIST_MAIN_CORE=APP_ANC_ASSIST_CORE_$(ANC_ASSIST_MAIN_CORE)
endif

ifneq ($(ANC_ASSIST_SAMPLE_RATE_MAX),)
subdir-ccflags-y += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
endif

ifneq ($(VOICE_ASSIST_ALGO_FRAME_CNT),)
subdir-ccflags-y += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
endif

ifneq ($(VOICE_ASSIST_ALGO_FIFO_CNT),)
subdir-ccflags-y += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
endif
