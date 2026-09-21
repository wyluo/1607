cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(PSAP_SW_ALGO),)
PSAP_SW_ALGO := bes
endif

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
	-Iplatform/drivers/dsp_m55 \
	-Iplatform/drivers/stream_dma_rpc \
	-Iapps/dsp_m55 \
	-Iapps/cross_core_common \
	-Iapps/dsp_hifi4 \
	-Iapps/cross_core_common \
	-Iservices/audioflinger \
	-Iservices/dma_audio/common \
	-Iservices/dma_audio/app \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Iapps/cross_core_common

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP
endif

ifeq ($(DMA_AUDIO_APP_DYN_ON),1)
ccflags-y += -DDMA_AUDIO_APP_DYN_ON
endif

ifeq ($(DMA_AUDIO_DBG_SYNC),1)
ccflags-y += -DDMA_AUDIO_DBG_SYNC
endif

ifeq ($(DMA_RPC_CLI),1)
ccflags-y += -DDMA_RPC_CLI
endif

ifeq ($(CODEC_SW_SYNC),1)
ccflags-y += -DCODEC_SW_SYNC
endif

ifeq ($(DMA_AUDIO_INIT_LOOP_ON),1)
ccflags-y += -DDMA_AUDIO_INIT_LOOP_ON
endif

ifneq ($(AUD_DATA_MEMCPY_SAMP_INC),)
ccflags-y += -DAUD_DATA_MEMCPY_SAMP_INC=$(AUD_DATA_MEMCPY_SAMP_INC)
endif

ifeq ($(ANC_APP),1)
ccflags-y += -DANC_APP
endif

ifeq ($(CODEC_SW_SYNC),1)
ccflags-y += -DCODEC_SW_SYNC
endif

ifeq ($(PSAP_SW_ALGO),thirdparty)
ccflags-y += -DPSAP_SW_THIRDPARTY
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_psap_sw_app.o += -D__AUDIO_RESAMPLE__
endif

ifeq ($(DMA_AUDIO_APP),1)
P_SUFFIX :=$(DMA_AUDIO_PLAY_ROLE)
C_SUFFIX :=$(DMA_AUDIO_CAP_ROLE)

daud_flag_name = $(if $(filter $(2)1 $(2)2 $(2)3,$(DMA_AUDIO_$(1)_DEVICE)),\
    DMA_AUDIO_$(1)_USE_$(DMA_AUDIO_$(1)_DEVICE),\
    DMA_AUDIO_$(1)_USE_$(DMA_AUDIO_$(1)_DEVICE)_$(3))

ccflags-y += -D$(strip $(call daud_flag_name,PLAY,DAC,$(P_SUFFIX)))
ccflags-y += -D$(strip $(call daud_flag_name,CAP,ADC,$(C_SUFFIX)))
endif
