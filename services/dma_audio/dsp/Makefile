cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../common/*.c $(cur_dir)../common/*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
	-Iplatform/hal \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/dsp_m55 \
	-Iplatform/drivers/dsp_m55c1 \
	-Iplatform/drivers/bt_host \
	-Iplatform/drivers/cp_subsys \
	-Iplatform/drivers/sensor_hub \
	-Iplatform/drivers/stream_dma_rpc \
	-Iservices/dma_audio/dsp \
	-Iservices/dma_audio/common \
	-Iservices/communication \
	-Iservices/audioflinger \
	-Iutils/hwtimer_list \
	-Iutils/heap \
	-Iapps/dsp_m55 \
	-Iapps/psap_sw \
	-Iapps/common \
	-Itests/dsp_m55 \
	-Itests/dsp_common \
	-Itests/bt_host \
	-Itests/cp_subsys \
	-Itests/sensor_hub \
	-Itests/sensor_hub/core \
	-Iapps/dsp_hifi4 \
	-Iapps/dsp_m55 \
	-Iapps/cross_core_common \
	-Iplatform/drivers/cp_subsys2 \
	-Itests/cp_subsys2 \
	-Iplatform/drivers/cp_subsys1 \
	-Itests/cp_subsys1 \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Iservices/dma_audio/app \
	-Iapps/voice_assist_ll

include $(srctree)/services/dma_audio/common/daud_common.mk

ifeq ($(AUDIO_DOWN_MIXER),1)
ccflags-y += -DAUDIO_DOWN_MIXER
DMA_AUDIO_ALGO      ?= 1
DMA_AUDIO_NO_MEMCPY ?= 1
DAUD_USE_HEAP       ?= 1
DAUD_HEAP_SIZE      ?= 0x6000
endif

ifeq ($(PSAP_SW_APP),1)
ccflags-y += -DPSAP_SW_APP
DMA_AUDIO_ALGO      ?= 1
DMA_AUDIO_NO_MEMCPY ?= 1
DAUD_USE_HEAP       ?= 1
DAUD_HEAP_SIZE      ?= 0x6000
endif

ifeq ($(VOICE_ASSIST_LL),1)
ccflags-y += -DVOICE_ASSIST_LL
DMA_AUDIO_ALGO      ?= 1
DMA_AUDIO_NO_MEMCPY ?= 1
DAUD_USE_HEAP       ?= 1
DAUD_HEAP_SIZE      ?= 0x6000
endif

ifeq ($(DMA_AUDIO_SW_RESAMPLE),1)
DAUD_USE_HEAP ?= 1
ccflags-y += -DDMA_AUDIO_SW_RESAMPLE
DMA_AUDIO_RESAMPLE_EX ?= 1
ifeq ($(DMA_AUDIO_RESAMPLE_EX),1)
ccflags-y += -DDMA_AUDIO_RESAMPLE_EX
endif
endif

ifeq ($(DMA_AUDIO_DELAY_TEST), 1)
DAUD_HEAP_SIZE      ?= 0x80000
ccflags-y += -DDMA_AUDIO_DELAY_TEST
endif

DAUD_USE_HEAP       ?= 1
ifeq ($(DAUD_USE_HEAP),1)
ccflags-y += -DDAUD_USE_HEAP
ifneq ($(DAUD_HEAP_SIZE),)
ccflags-y += -DDAUD_HEAP_SIZE=$(DAUD_HEAP_SIZE)
endif
endif

ifeq ($(DMA_AUDIO_STREAM_DATA_COPY1),1)
ccflags-y += -DDMA_AUDIO_STREAM_DATA_COPY1
endif

ifneq ($(AUD_DATA_MEMCPY_SAMP_INC),)
ccflags-y += -DAUD_DATA_MEMCPY_SAMP_INC=$(AUD_DATA_MEMCPY_SAMP_INC)
endif

ifeq ($(AUDIO_ANC_FB_MC),1)
ccflags-y += -DAUDIO_ANC_FB_MC
endif

ifeq ($(DAUD_DEBUG),1)
ccflags-y += -DDAUD_DEBUG
endif

ifneq ($(DAUD_DEBUG_VERBOSE),)
ccflags-y += -DDAUD_DEBUG_VERBOSE=$(DAUD_DEBUG_VERBOSE)
endif

ifeq ($(DAUD_WARNING),1)
ccflags-y += -DDAUD_WARNING
endif

ifeq ($(DMA_AUDIO_APP_DYN_ON),1)
ccflags-y += -DDMA_AUDIO_APP_DYN_ON
endif

ifeq ($(AUDIO_OUTPUT_DATA_SUM),1)
ccflags-y += -DAUDIO_OUTPUT_DATA_SUM
endif

ifneq ($(DSP_LOAD_TEST_CNT),)
ccflags-y += -DDSP_LOAD_TEST_CNT=$(DSP_LOAD_TEST_CNT)
endif

ifeq ($(DMA_AUDIO_SYNC_CLOCK),1)
ccflags-y += -DDMA_AUDIO_SYNC_CLOCK
endif

ifneq ($(DMA_AUDIO_SYNC_DEBUG_VERBOSE),)
ccflags-y += -DDMA_AUDIO_SYNC_DEBUG_VERBOSE=$(DMA_AUDIO_SYNC_DEBUG_VERBOSE)
endif

ifeq ($(DMA_AUDIO_NO_MEMCPY),1)
ccflags-y += -DDMA_AUDIO_NO_MEMCPY
endif

DMA_AUDIO_ALGO ?= 1
ifeq ($(DMA_AUDIO_ALGO),1)
ccflags-y += -DDMA_AUDIO_ALGO
endif # DMA_AUDIO_ALGO

# PSAP_SW_APP == bes
ifeq ($(PSAP_SW_APP),1)
ccflags-y += -DPSAP_SW_APP
ifeq ($(PSAP_SW_ALGO),)
PSAP_SW_ALGO := bes
endif
ccflags-y += -Iapps/psap_sw/dsp/$(PSAP_SW_ALGO)
endif

ifeq ($(AUDIO_DOWN_MIXER),1)
ccflags-y += -DAUDIO_DOWN_MIXER
ccflags-y += -Iapps/audio_down_mixer/dsp
endif

ifneq ($(DMA_AUDIO_SLOW_BEEP),)
ccflags-y += -DDMA_AUDIO_SLOW_BEEP=$(DMA_AUDIO_SLOW_BEEP)
endif

ifeq ($(DMA_AUDIO_DATA_SW_MERGE),1)
ccflags-y += -DDMA_AUDIO_DATA_SW_MERGE
endif

ifeq ($(DMA_RPC_SVR),1)
ccflags-y += -DDMA_RPC_SVR
endif