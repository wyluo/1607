ifeq ($(RTOS), 1)
obj-y += app_utils/
endif

ifeq ($(SMF), 1)
MM_ENABLED ?= 1
MM_AUDIO_ENABLED ?=1
endif

ifeq ($(MM_ENABLED), 1)
obj-y += multimedia/
endif

ifeq ($(TEST_SPEECH_SCO_3RD_RPC),1)
obj-y += rpc_app/speech_sco_chain_3rd/
endif

ifeq ($(APP_RPC_ENABLE),1)
obj-y += corebridge/
else 
ifeq ($(APP_IPC_ENABLE),1)
obj-y += app_ipc/
endif
endif

ifneq ($(APP_MCPP_CLI),)
obj-y += mcpp/
endif

ifneq ($(APP_MCPP_SRV),)
obj-y += mcpp_algo/
endif

ifeq ($(MCX_ENABLE),1)
obj-y += mcx/
endif

ifeq ($(ANC_ASSIST_DSP),1)
obj-y += voice_assist/
endif

ifneq ($(PSAP_SW_APP),)
obj-y += psap_sw/
endif

ifneq ($(DMA_POLLING),)
obj-y += dma_polling/dsp/
obj-y += dma_polling_algo/
endif

ifeq ($(AUDIO_DEBUG),1)
obj-y += audio_dump/
endif

ifneq ($(SPEECH_ALGO_DSP_TEST),)
obj-y += speech_algo_dsp_test/
endif

ifeq ($(HEARING_AID_DSP_ACCEL),1)
obj-y += ha_algo_dsp/
endif

ifeq ($(RPC_SUPPORT),1)
obj-y += rpc/
endif

HEAP_ADD_LIB ?= 0
ifeq ($(GEN_LIB), 1)
ifeq ($(MM_AUDIO_ENABLED), 1)
HEAP_ADD_LIB := 1
endif
ifeq ($(MM_SPEECH_ENABLED), 1)
HEAP_ADD_LIB := 1
endif
endif

ifeq ($(HEAP_ADD_LIB), 0)
obj-y += ../utils/heap/
endif

ifeq ($(DMA_AUDIO_APP),1)
ifeq ($(DMA_RPC_CLI),1)
obj-y += dma_audio/app/
else
obj-y += dma_audio/dsp/
endif
endif

ifeq ($(A2DP_DECODER_CROSS_CORE),1)
obj-y += a2dp_decoder_off_bth/
endif

ifeq ($(GAF_CODEC_CROSS_CORE),1)
obj-y += gaf_codec_off_bth/
endif

ifneq ($(filter 1,$(A2DP_DECODER_CROSS_CORE) $(GAF_CODEC_CROSS_CORE)),)
obj-y += ../utils/list/
endif