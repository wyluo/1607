CHIP		?= best1700

DEBUG		?= 1

DEBUG_PORT	?= 2

FAULT_DUMP	?= 1

NOSTD		?= 1

export CHIP_ROLE_CP ?= 1

ifneq ($(NOSTD),1)
RTOS 		?= 1
#KERNEL 		:=  FREERTOS
export DSP_LIB ?= 1
endif

ifeq ($(RTOS),1)
USE_MEM_CFG ?= 1
else
NOAPP		?= 1
export NOAPP
endif

AUDIO_RESAMPLE ?= 1

export OSC_26M_X4_AUD2BB ?= 1

export ULTRA_LOW_POWER ?= 1

ifeq ($(PSAP_SW_APP),1)
export SPEECH_LIB ?= 1
export DMA_AUDIO_APP ?= 1
endif

ifeq ($(DMA_POLLING),1)
KBUILD_CPPFLAGS +=  -DDMA_POLLING
KBUILD_CPPFLAGS +=  -DDMA_POLLING_ON_DSP
ifneq ($(DMA_POLLING_ALGO),)
KBUILD_CPPFLAGS += -DDMA_POLLING_ALGO=$(DMA_POLLING_ALGO)
endif
export APP_RPC_ENABLE := 1
endif

ifeq ($(VOICE_ASSIST_LL_HOWLING),1)
export VOICE_ASSIST_LL := 1
export USE_CMSIS_FFT_LEN_32 := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL_HOWLING
endif

ifeq ($(VOICE_ASSIST_LL),1)
export SPEECH_LIB ?= 1
export DMA_AUDIO_APP ?= 1
export DMA_AUDIO_APP_DYN_ON ?= 1
endif

export DMA_AUDIO_APP ?= 0
ifeq ($(DMA_AUDIO_APP),1)
export DMA_RPC_SVR ?=1
export DMA_RPC_SVR_CORE ?= CP
ifeq ($(CHIP),best1600)
DMA_AUD_CFG_PATH := best1600
else ifeq ($(CHIP),best1502x)
DMA_AUD_CFG_PATH := best1502x_ibrt
else
DMA_AUD_CFG_PATH := $(CHIP)
endif
include $(srctree)/config/$(DMA_AUD_CFG_PATH)/dma_aud_cfg.mk
endif

export NO_OVERLAY ?= 1

init-y  :=
core-y  := platform/cmsis/ platform/hal/ utils/hwtimer_list/ utils/cfifo/

ifneq ($(NOAPP),1)
core-y  += utils/heap/ utils/cqueue/ utils/kfifo/ utils/list/
core-y  += multimedia/ multimedia/algorithms/ platform/drivers/codec_dsp/
endif

export CP_SUBSYS_TEST ?= 1
ifeq ($(CP_SUBSYS_TEST),1)
core-y		+= tests/cp_subsys/
endif

ifeq ($(UTILS_ESHELL_EN), 1)
ifneq ($(NOAPP),0)
core-y += apps/common/
endif
endif

ifeq ($(IMS_SUPPORT),1)
export NET_OPENSSL_VER := openssl-1.1.1i
export WIFI_RF_TEST_ONLY :=1
export IMS_ON_CP :=1
ifeq ($(SMF),1)
core-y += multimedia/
KBUILD_CPPFLAGS += -DSMF_NUTTX_INIT
endif
endif

ifneq ($(EXT_SRC_DIR),)
core-y += $(EXT_SRC_DIR)
else
ifneq ($(NOAPP),0)
core-y  += utils/heap/ utils/cqueue/
endif
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
core-y		+= platform/drivers/norflash/
LDS_FILE	:= best1000.lds
else
LDS_FILE	:= subsys.lds
endif

include config/cp_subsys/anc_assist.mk

ifeq ($(ANC_ASSIST_DSP),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_DSP
core-y += apps/voice_assist/
core-y += apps/anc_assist/
core-y += utils/simo_fifo/
export SPEECH_LIB := 1
MCX_ENABLE := 1
endif

ifneq ($(FIR_ADAPT_ANC_DSP),)
export VOICE_ASSIST_FIR_LMS_ENABLED := 1
export APP_MCPP_CLI := CP_SUBSYS
export APP_MCPP_SRV := 1
export APP_MCPP_M55_CP_SUBSYS := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_M55
KBUILD_CPPFLAGS += -DFIR_ADAPT_ANC_DSP
endif

ifneq ($(VOICE_ASSIST_ASC_DSP),)
export VOICE_ASSIST_ASC_ENABLED := 1
export APP_MCPP_CLI := CP_SUBSYS
export APP_MCPP_SRV ?= bes
export APP_MCPP_M55_CP_SUBSYS := 1
export SPEECH_LIB := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_DSP
endif

ifeq ($(VOICE_ASSIST_ASC_ENABLED),1)
export NN_ASC := 1

KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_ENABLED
endif # VOICE_ASSIST_ASC_ENABLED

export VOICE_ASSIST_STEREO ?= 0
ifeq ($(VOICE_ASSIST_STEREO),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_STEREO
endif

export VOICE_ASSIST_FIR_LMS_ENABLED ?= 0
ifeq ($(VOICE_ASSIST_FIR_LMS_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FIR_LMS_ENABLED
export SPEECH_LIB := 1
ifneq ($(ANC_ASSIST_DSP),1)
core-y += apps/voice_assist/
endif
# core-y += multimedia/speech/src/
endif # VOICE_ASSIST_FIR_LMS_ENABLED

export VOICE_ASSIST_ASC_ENABLED ?= 0
ifeq ($(VOICE_ASSIST_ASC_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_ENABLED
endif # VOICE_ASSIST_ASC_ENABLED

ifeq ($(VOICE_ASSIST_VPU_VAD_DSP),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_VPU_VAD
endif

ifeq ($(VOICE_ASSIST_CONVERSATION_AWARENESS_DSP),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_CONVERSATION_AWARENESS
export NN_VAD := 1
endif

ifeq ($(NN_VAD),1)
export NN_LIB := 1
export DSP_LIB ?= 1
export BECO ?= 1
KBUILD_CFLAGS += -DNN_VAD
ifeq ($(BECO),1)
KBUILD_CPPFLAGS += -DUSE_BECO_NN
endif
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_CMSIS_FFT
endif

ifneq ($(SPEECH_ALGO_DSP),)
export MCPP_SPEECH_ALGO ?= $(SPEECH_ALGO_DSP)
export APP_MCPP_CLI := CP_SUBSYS
export APP_MCPP_SRV := 1
endif

ifeq ($(AUDIO_DSP_ACCEL_USE_CP_SUBSYS),1)
KBUILD_CPPFLAGS += -DAUDIO_DSP_ACCEL_USE_CP_SUBSYS
export MCPP_AUDIO_ALGO ?= thirdparty
export APP_MCPP_CLI := CP_SUBSYS
export APP_MCPP_SRV := 1
endif

ifeq ($(APP_MCPP_CLI),CP_SUBSYS)
core-y		+= services/mcpp/ utils/stream_mcps/
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI_CP_SUBSYS
export MCPP_SRV_CORE_SIMPLE_COMPILATION := 1
export MCPP_DSP_CORE := 1
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_BTH_CP_SUBSYS := 1
else
export APP_MCPP_M55_CP_SUBSYS := 1
export MCX_ENABLE := 1
endif
endif

ifneq ($(APP_MCPP_SRV),)
core-y		+= apps/mcpp_algo/
KBUILD_CPPFLAGS += -DAPP_MCPP_SRV
ifeq ($(MCPP_SPEECH_ALGO),bes)
# BES Call Algo
export SPEECH_TX_DC_FILTER ?= 1
export SPEECH_TX_NS ?= 0
export SPEECH_TX_AEC ?= 0
export SPEECH_TX_2MIC_NS8 ?= 0
export SPEECH_TX_3MIC_NS ?= 0
export SPEECH_TX_EQ ?= 1
export SPEECH_RX_NS2FLOAT ?= 1
export SPEECH_RX_EQ ?= 1
export SPEECH_RX_POST_GAIN ?= 1

export SPEECH_LIB := 1
endif
endif

ifeq ($(SPEECH_TX_3MIC_NS),1)
export BECO := 1
endif

export CP_SUBSYS_AUDIO_DUMP ?= 0
ifeq ($(CP_SUBSYS_AUDIO_DUMP),1)
KBUILD_CPPFLAGS += -DCP_SUBSYS_AUDIO_DUMP
export DEBUG_PORT := 1
export CP_SUBSYS_TRC_TO_MCU := 0
export AUDIO_DEBUG := 1
export CP_SUBSYS_HIGH_AUDIO_DUMP ?= 0
ifeq ($(CP_SUBSYS_HIGH_AUDIO_DUMP),1)
export TRACE_BAUD_RATE := 6000000
export UART_CLK_DIV := 8
endif
endif

ifeq ($(MCX_ENABLE),1)
core-y		+= services/mcx/
export MCX_TARGET_NODE := CP_SUBSYS
ifeq ($(BTH_AS_MAIN_MCU),1)
export MCX_BTH_CP_SUBSYS := 1
else
export MCX_M55_CP_SUBSYS := 1
endif
export MCX_DSP_NODE := 1
export APP_RPC_ENABLE := 1
endif

export CP_SUBSYS_TRC_TO_MCU ?= 1
ifeq ($(CP_SUBSYS_TRC_TO_MCU),1)
export TRACE_BUF_SIZE ?= 0
export TRACE_GLOBAL_TAG ?= 1
export DUMP_LOG_ENABLE ?= 1
export LOG_DUMP_SECTION_SIZE ?= 0
endif

export LEA_LHDC ?= 0
ifeq ($(LEA_LHDC),1)
KBUILD_CPPFLAGS += -DLEA_LHDC
endif

export NEW_LEA_PLAYER ?= 1
ifeq ($(NEW_LEA_PLAYER),1)
export CROSS_CORE_COMMON :=1
KBUILD_CPPFLAGS += -DNEW_LEA_PLAYER
KBUILD_CPPFLAGS += -DCROSS_CORE_COMMON
export LEA_PLAYER_PATH = shared_apps/lea_player
endif

export GAF_CODEC_CROSS_CORE ?=0
ifeq ($(GAF_CODEC_CROSS_CORE),1)
KBUILD_CPPFLAGS += -DGAF_CODEC_CROSS_CORE
export LC3_CODEC_ON ?= 1
ifeq ($(LC3_CODEC_ON),1)
LIB_LDFLAGS += -lstdc++ -lsupc++
KBUILD_CPPFLAGS += -DLC3_CODEC_ON
endif

export BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT ?=0
ifeq ($(BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT),1)
KBUILD_CPPFLAGS += -DBLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT
endif

export BLE_CONNECTION_MAX ?= 2
export BLE_AUDIO_CONNECTION_CNT ?= $(BLE_CONNECTION_MAX)
KBUILD_CPPFLAGS += -DBLE_AUDIO_CONNECTION_CNT=$(BLE_AUDIO_CONNECTION_CNT)

export ISO_USE_INTERSYS2 ?=0
ifeq ($(ISO_USE_INTERSYS2),1)
KBUILD_CPPFLAGS += -DISO_USE_INTERSYS2
endif

export GAF_DECODER_CROSS_CORE_USE_M55 ?=0
ifeq ($(GAF_DECODER_CROSS_CORE_USE_M55),1)
KBUILD_CPPFLAGS += -DGAF_DECODER_CROSS_CORE_USE_M55
endif

export GAF_ENCODER_CROSS_CORE_USE_M55 ?=0
ifeq ($(GAF_ENCODER_CROSS_CORE_USE_M55),1)
KBUILD_CPPFLAGS += -DGAF_ENCODER_CROSS_CORE_USE_M55
endif
core-y  += services/overlay/
core-y  += $(LEA_PLAYER_PATH)/gaf_m55/
endif

ifeq ($(APP_RPC_ENABLE),1)
core-y += apps/app_rpc/
endif

ifeq ($(PSAP_SW_APP),1)
core-y += apps/psap_sw/dsp/
endif

ifeq ($(DMA_POLLING),1)
core-y += services/dma_polling/dsp/
core-y += apps/dma_polling_algo/
endif

ifeq ($(VOICE_ASSIST_LL),1)
core-y += apps/voice_assist_ll/
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL
endif

KBUILD_CPPFLAGS += -Iplatform/cmsis/inc -Iplatform/hal

ifeq ($(USE_MEM_CFG),1)
-include $(srctree)/config/$(CHIP)/mem_cfg.mk
endif

ifeq ($(APP_RPC_MCU_CP_EN),1)
KBUILD_CPPFLAGS += -DAPP_RPC_ENABLE
KBUILD_CPPFLAGS += -DAPP_RPC_MCU_CP_EN
ifneq ($(APP_RPC_ENABLE),1)
core-y += apps/app_rpc/
endif
endif

ifeq ($(SMF_PLAYER_EN),1)
KBUILD_CPPFLAGS += -DCHIP_DMA_CFG_IDX=1
KBUILD_CPPFLAGS += -DSMF_PLAYER_EN
ifeq ($(SMF),1)
core-y += multimedia/
core-y += utils/kfifo/
endif
endif

export A2DP_DECODER_CROSS_CORE_USE_M55  ?= 0
ifeq ($(A2DP_DECODER_CROSS_CORE_USE_M55),1)
core-y  += apps/audioplayers/a2dp_decoder_off_bth/
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE_USE_M55
export A2DP_AAC_ON ?= 1
ifeq ($(A2DP_AAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_ON
endif

export A2DP_LHDC_ON ?= 0
ifeq ($(A2DP_LHDC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LHDC_ON
KBUILD_CPPFLAGS += -DA2DP_LHDC_V3
KBUILD_CFLAGS += -DA2DP_LHDC_ON
KBUILD_CFLAGS += -DA2DP_LHDC_V3
ifeq ($(A2DP_LHDCV5_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LHDCV5_ON
KBUILD_CFLAGS += -DA2DP_LHDCV5_ON
core-y += thirdparty/audio_codec_lib/liblhdcv5-dec/
endif
core-y += thirdparty/audio_codec_lib/liblhdc-dec/
endif

export A2DP_LDAC_ON ?= 0
ifeq ($(A2DP_LDAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LDAC_ON
core-y += thirdparty/audio_codec_lib/ldac/
endif

export A2DP_MIHC_ON ?= 0
ifeq ($(A2DP_MIHC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_MIHC_ON
core-y += thirdparty/audio_codec_lib/libmihc-dec/
endif

export A2DP_SCALABLE_ON ?= 0

export A2DP_AUDIO_STEREO_MIX_CTRL ?= 1

ifeq ($(A2DP_SCALABLE_ON),1)
KBUILD_CPPFLAGS += -DA2DP_SCALABLE_ON
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_KISS_FFT
core-y += thirdparty/audio_codec_lib/scalable/
endif

export A2DP_SBC_PLC_ENABLED ?= 1
ifeq ($(A2DP_SBC_PLC_ENABLED),1)
KBUILD_CPPFLAGS += -DA2DP_SBC_PLC_ENABLED
endif

export A2DP_AAC_PLC_ENABLED ?= 1
ifeq ($(A2DP_AAC_PLC_ENABLED),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_PLC_ENABLED
endif

#KBUILD_CPPFLAGS += -DA2DP_SCALABLE_UHQ_SUPPORT
endif

export A2DP_ENCODER_CROSS_CORE_USE_M55  ?= 0
ifeq ($(A2DP_ENCODER_CROSS_CORE_USE_M55),1)
core-y  += apps/audioplayers/a2dp_encoder_off_bth/
KBUILD_CPPFLAGS += -DA2DP_ENCODER_CROSS_CORE
KBUILD_CPPFLAGS += -DA2DP_ENCODER_CROSS_CORE_USE_M55

export A2DP_LHDC_ON ?= 0
ifeq ($(A2DP_LHDC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LHDC_ON
KBUILD_CPPFLAGS += -DA2DP_LHDC_V3
KBUILD_CFLAGS += -DA2DP_LHDC_ON
KBUILD_CFLAGS += -DA2DP_LHDC_V3
ifeq ($(A2DP_LHDCV5_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LHDCV5_ON
KBUILD_CFLAGS += -DA2DP_LHDCV5_ON
core-y += thirdparty/audio_codec_lib/liblhdcv5-enc/
else
core-y += thirdparty/audio_codec_lib/liblhdc-enc/
endif # A2DP_LHDCV5_ON
endif # A2DP_LHDC_ON

export A2DP_AAC_ON ?= 0
ifeq ($(A2DP_AAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_ON
KBUILD_CFLAGS += -DA2DP_AAC_ON
endif # A2DP_AAC_ON
endif # A2DP_ENCODER_CROSS_CORE_USE_M55

# CP_SUBSYS XIP
ifeq ($(SUBSYS_FLASH_BOOT),1)
export NO_FLASH_INIT ?= 1
ifneq ($(XIP_BOOT_OFFSET),)
KBUILD_CPPFLAGS += -DOTA_CODE_OFFSET=$(XIP_BOOT_OFFSET)
endif
endif

ifeq ($(AUDIO_ALGO_DSP),1)
core-y += services/audio_algo_dsp/
KBUILD_CPPFLAGS += -DAUDIO_ALGO_DSP
export AUDIO_ALGO_DSP_DEBUG ?= 0
ifeq ($(AUDIO_ALGO_DSP_DEBUG),1)
KBUILD_CPPFLAGS += -DAUDIO_ALGO_DSP_DEBUG
export M55_AUDIO_DUMP ?= 1
endif
endif

ifeq ($(APP_CUST_IPC),1)
core-y += apps/app_cust_ipc/
endif

ifeq ($(AUDIO_DEBUG),1)
core-y += services/audio_dump/
KBUILD_CPPFLAGS += -DAUDIO_DEBUG
endif

ifeq ($(BISTO_ENABLE)-$(GSOUND_HOTWORD_ON_CORE),1-DSP)
core-y += services/ai_voice/
KBUILD_CFLAGS += -DBISTO_ENABLED
KBUILD_CFLAGS += -DGSOUND_HOTWORD_ENABLED
KBUILD_CFLAGS += -DGSOUND_HOTWORD_EXTERNAL
KBUILD_CFLAGS += -DGSOUND_HOTWORD_ON_DSP
endif

ifeq ($(FREEMAN_ENABLED_STERO),1)
export VOICE_ASSIST_STEREO ?= 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_STEREO
KBUILD_CPPFLAGS += -DFREEMAN_ENABLED_STERO
endif

ifeq ($(DISABLE_OPTIMAL_TF),1)
KBUILD_CPPFLAGS += -DDISABLE_OPTIMAL_TF
endif

ifeq ($(ENABLE_EVENT_DETECTION_VPU_AEC),1)
KBUILD_CPPFLAGS += -DENABLE_EVENT_DETECTION_VPU_AEC
endif

ifeq ($(ENABLE_ADAPTIVE_FF_IIR),1)
KBUILD_CPPFLAGS += -DENABLE_ADAPTIVE_FF_IIR
endif

ifeq ($(ENABLE_SERIES_FIR),1)
KBUILD_CPPFLAGS += -DENABLE_SERIES_FIR
endif

ifeq ($(ENABLE_DUAL_ADAPT_FIR),1)
KBUILD_CPPFLAGS += -DENABLE_DUAL_ADAPT_FIR
endif

ifeq ($(ENABLE_ADAPT_ANC_TEST_MODE),1)
KBUILD_CPPFLAGS += -DENABLE_ADAPT_ANC_TEST_MODE
endif

LDFLAGS_IMAGE += --print-memory-usage

KBUILD_CFLAGS +=

ifeq ($(CONFIG_HAVE_CXX),1)
LIB_LDFLAGS += -lstdc++ -lsupc++
else
LIB_LDFLAGS +=
endif

CFLAGS_IMAGE +=

LDFLAGS_IMAGE +=

#CFLAGS_IMAGE += -u _printf_float -u _scanf_float
