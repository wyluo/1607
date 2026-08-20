
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

oby-y :=

# main core config
ifeq ($(ANC_ASSIST_ENABLED),1)
obj-y += anc_assist_cmd.o
obj-y += app_anc_assist_core.o app_anc_assist.o app_anc_assist_trigger.o anc_assist_heap.o
obj-y += assist/anc_assist_mic.o assist/anc_assist_resample.o assist/anc_assist_utils.o assist/app_anc_assist_tws_sync.o
# Set this to '0' to move FIFO to DSP
ANC_ASSIST_FIFO_CORE ?= 1
endif

#dsp core config
ifeq ($(ANC_ASSIST_DSP),1)
obj-y += anc_assist_cmd.o anc_assist_heap.o
#TODO: should set be equal to ANC_ASSIST_FIFO_CORE in dsp_src/Makefile
# Set this to '1' to move FIFO to DSP (Can not use this function)
ANC_ASSIST_FIFO_CORE ?= 0
$(info ANC_ASSIST_FIFO_CORE=$(ANC_ASSIST_FIFO_CORE))
endif

ifeq ($(ANC_ASSIST_FIFO_CORE),1)
subdir-ccflags-y += -DANC_ASSIST_FIFO_CORE
ifeq ($(ANC_ASSIST_DSP),1)
# use aon because of 1700
ifeq ($(CHIP), 1700)
# $(info CHIP=$(CHIP))
subdir-ccflags-y += -DUSE_AON_HEAP
endif
endif
endif

ifeq ($(ANC_ASSIST_PROCESS_THREAD),1)
CFLAGS_app_anc_assist.o += -DANC_ASSIST_PROCESS_THREAD
endif

ifeq ($(ANC_ASSIST_USE_INT_CODEC),1)
CFLAGS_app_anc_assist.o += -DANC_ASSIST_USE_INT_CODEC
endif

ifeq ($(ANC_ASSIST_PILOT_TONE_ALWAYS_ON),1)
CFLAGS_app_anc_assist.o += -DANC_ASSIST_PILOT_TONE_ALWAYS_ON
endif

ifeq ($(ANC_ASSIST_ALGO_ON_DSP),1)
ccflags-y += -DANC_ASSIST_ALGO_ON_DSP
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/hifi4 \
    -Iutils/cqueue \
    -Iutils/audio_monitor \
    -Iutils/simo_fifo \
    -Iutils/heap \
    -Iapps/anc/inc \
    -Iapps/anc/src \
    -Iapps/anc_assist/src/assist \
    -Iservices/mcx \
    -Iservices/bone_sensor \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/dsp_src \
    -Iapps/voice_assist/inc \
    -Iapps/cross_core_common \
    -Iapps/dsp_m55 \
    -Iapps/common \
    -Iapps/dsp_hifi4 \
    -Iapps/earbuds/conn \
    -Iapps/voice_detector \
    -Iservices/nv_section/aud_section \
    -Iservices/nv_section/include   \
    -Iservices/audio_manager/inc \
    -Iutils/hwtimer_list \
    $(CMSIS_DSP_INCLUDE) \
    -Iservices/audio_dump/include/ \
    -Iutils/heap \
    -Iapps/voice_assist/inc \
    $(NN_INCLUDES) \
    -Iplatform/drivers/codec_dsp \
    -Iservices/audioflinger

ifeq ($(ENABLE_CALCU_CPU_FREQ_LOG),1)
CFLAGS_app_anc_assist.o += -DENABLE_CALCU_CPU_FREQ_LOG
endif

ifeq ($(ENABLE_CALCU_CPU_FREQ_LOG),1)
CFLAGS_app_anc_assist.o += -DENABLE_CALCU_CPU_FREQ_LOG
endif

ifneq ($(ANC_ASSIST_SAMPLE_RATE_MAX),)
CFLAGS_app_anc_assist.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
CFLAGS_anc_assist_heap.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
endif

ifneq ($(VOICE_ASSIST_USE_ADCX),)
CFLAGS_app_anc_assist.o += -DVOICE_ASSIST_USE_ADCX=$(VOICE_ASSIST_USE_ADCX)
endif

ifneq ($(VOICE_ASSIST_ALGO_FRAME_CNT),)
CFLAGS_app_anc_assist.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
CFLAGS_anc_assist_heap.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
endif

ifneq ($(VOICE_ASSIST_ALGO_FIFO_CNT),)
CFLAGS_app_anc_assist.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
CFLAGS_anc_assist_heap.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
endif

ifeq ($(APP_DEBUG_TOOL), TOTA)
CFLAGS_app_anc_assist.o += -DAPP_DEBUG_TOOL_TOTA
endif
