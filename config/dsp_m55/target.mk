CHIP		?= best1700

ifeq ($(SLEEP_PD_CURRENT_TEST),1)
KBUILD_CPPFLAGS += -DSLEEP_PD_CURRENT_TEST
NOSTD						?= 1
CORE_SLEEP_POWER_DOWN 		?= 1
export SLEEP_TEST			?= 1
export NO_TIMER				?= 1
export FLASH_DEEP_SLEEP		?= 1
export NO_OVERLAY 			?= 1
endif

DEBUG		?= 1

DEBUG_PORT	?= 2

FAULT_DUMP	?= 1

NO_ISPI ?= 1
export NO_ISPI

ifneq ($(NOSTD),1)
RTOS		?= 1
export DSP_LIB ?= 1
endif

ifeq ($(RTOS),1)
USE_MEM_CFG ?= 1
else
NOAPP		?= 1
export NOAPP
endif

ifeq ($(PT_APP),1)
USE_MEM_CFG ?= 1
endif

AUDIO_RESAMPLE ?= 1

BTHOST_CONFIG  ?= 1

export DMA_APPLIED_ON_M55 ?= 1

export BTH_AS_MAIN_MCU ?= 1

export OSC_26M_X4_AUD2BB ?= 1

export ULTRA_LOW_POWER ?= 1

ifneq ($(filter best1600 best1603 best1605,$(CHIP)),)
ifeq ($(BTH_AS_MAIN_MCU),1)
export BTH_USE_SYS_FLASH := 1
export BTH_USE_SYS_PERIPH := 1
endif
endif

ifeq ($(BTH_AS_MAIN_MCU),1)
export NO_CMU_INIT ?= 1
endif

ifeq ($(PSAP_SW_APP),1)
export SPEECH_LIB ?= 1
export DMA_AUDIO_APP ?= 1
export DMA_AUDIO_APP_DYN_ON ?= 1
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

ifeq ($(DMA_AUDIO_APP),1)
export DMA_RPC_SVR ?= 1
export DMA_RPC_SVR_CORE ?= M55
include $(srctree)/config/$(CHIP)/dma_aud_cfg.mk
endif

init-y      :=
core-y      := tests/dsp_m55/ platform/cmsis/ platform/hal/ utils/heap/ utils/hwtimer_list/ utils/stream_mcps/ utils/cfifo/

ifneq ($(NOAPP),1)
core-y      += utils/cqueue/ utils/kfifo/ utils/list/
core-y      += multimedia/ multimedia/algorithms/ platform/drivers/codec_dsp/
endif

ifeq ($(ANC_ASSIST_VPU),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_VPU
endif

include config/dsp_m55/anc_assist.mk

ifeq ($(ANC_ASSIST_DSP),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_DSP
core-y += apps/voice_assist/
core-y += apps/anc_assist/
core-y += utils/simo_fifo/
export SPEECH_LIB := 1
MCX_ENABLE := 1
endif

export VOICE_ASSIST_FIR_LMS_ENABLED ?= 0
ifeq ($(VOICE_ASSIST_FIR_LMS_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FIR_LMS_ENABLED
endif

ifeq ($(AUDIO_DSP_ACCEL_USE_M55),1)
KBUILD_CPPFLAGS += -DAUDIO_DSP_ACCEL_USE_M55
export MCPP_AUDIO_ALGO ?= thirdparty
export APP_MCPP_CLI := M55
export APP_MCPP_SRV := 1
endif

ifneq ($(SPEECH_ALGO_DSP),)
export MCPP_SPEECH_ALGO ?= $(SPEECH_ALGO_DSP)
export APP_MCPP_CLI := M55
export APP_MCPP_SRV := 1
endif

ifneq ($(FIR_ADAPT_ANC_DSP),)
export VOICE_ASSIST_FIR_LMS_ENABLED := 1
export APP_MCPP_CLI := M55
export APP_MCPP_SRV := 1
export APP_MCPP_BTH_M55 := 1
KBUILD_CPPFLAGS += -DFIR_ADAPT_ANC_DSP
endif

ifneq ($(VOICE_ASSIST_ASC_DSP),)
export VOICE_ASSIST_ASC_ENABLED := 1
export APP_MCPP_CLI := M55
export APP_MCPP_SRV ?= bes
export APP_MCPP_BTH_M55 := 1
export SPEECH_LIB := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_DSP
endif

ifeq ($(VOICE_ASSIST_ASC_ENABLED),1)
export NN_ASC := 1

KBUILD_CPPFLAGS += -DVOICE_ASSIST_ASC_ENABLED
endif # VOICE_ASSIST_ASC_ENABLED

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

export VOICE_ASSIST_FIR_LMS_ENABLED ?= 0
ifeq ($(VOICE_ASSIST_FIR_LMS_ENABLED),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FIR_LMS_ENABLED
core-y += apps/voice_assist/
endif # VOICE_ASSIST_FIR_LMS_ENABLED

ifeq ($(APP_MCPP_CLI),M55)
core-y += services/mcpp/
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI_M55
export APP_MCPP_BTH_M55 := 1
# export MCPP_SRV_CORE_SIMPLE_COMPILATION := 1
export MCPP_DSP_CORE := 1
export MCX_ENABLE := 1
export SPEECH_LIB := 1
endif

ifeq ($(APP_MCPP_CLI),M55)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_M55
else ifeq ($(APP_MCPP_CLI),SENS)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_SENS
export BECO ?= 1
else ifeq ($(APP_MCPP_CLI),HIFI)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_HIFI
endif

ifneq ($(APP_MCPP_SRV),)
core-y		+= apps/mcpp_algo/
KBUILD_CPPFLAGS += -DAPP_MCPP_SRV
endif

ifeq ($(MCX_ENABLE),1)
core-y		+= services/mcx/
export MCX_TARGET_NODE := M55
export MCX_BTH_M55 := 1
export MCX_DSP_NODE := 1
export APP_RPC_ENABLE := 1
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

export M55_AUDIO_DUMP ?= 0
ifeq ($(M55_AUDIO_DUMP),1)
KBUILD_CPPFLAGS += -DM55_AUDIO_DUMP
export DSP_M55_TRC_TO_MCU := 0
export DEBUG_PORT := 1
export AUDIO_DEBUG := 1
export TRACE_BAUD_RATE := 3000000
endif

ifeq ($(PSAP_SW_APP),1)
core-y += apps/psap_sw/dsp/
endif

ifeq ($(AUDIO_DOWN_MIXER),1)
core-y += apps/audio_down_mixer/
endif

ifeq ($(VOICE_ASSIST_LL),1)
core-y += apps/voice_assist_ll/
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL
endif

ifeq ($(SPEECH_TUNING_CALL_VIA_CMD),1)
KBUILD_CPPFLAGS += -DSPEECH_TUNING_CALL_VIA_CMD
endif

ifeq ($(SMF_RPC_M55),1)
ifneq ($(APP_RPC_ENABLE),1)
core-y += apps/app_rpc/
endif
endif

ifeq ($(APP_RPC_ENABLE),1)
core-y += apps/app_rpc/
endif

ifeq ($(OPENAMP_ENABLE),1)
#if the channel is only served as the slave
export VIRTIO_DEVICE_ONLY	?= 1
export RPTUN_BTH2M55		?= 1
export RPTUN_BTH2M55_MASTER	?= 0
core-y += services/openamp/
endif

ifeq ($(USE_MEM_CFG),1)
-include $(srctree)/config/$(CHIP)/mem_cfg.mk
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
core-y		+= platform/drivers/norflash/
LDS_FILE	:= best1000.lds
else
LDS_FILE	:= subsys.lds
endif

export DSP_M55_TRC_TO_MCU ?= 1

ifeq ($(DSP_M55_TRC_TO_MCU),1)
ifneq ($(filter best1600 best1603 best1605,$(CHIP)),)
export RMT_TRC_IN_MSG_CHAN ?= 1
endif
export RMT_TRC_BUF_SIZE ?= 4096
export TRACE_BUF_SIZE ?= 0
export TRACE_GLOBAL_TAG ?= 1
export DUMP_LOG_ENABLE ?= 1
export LOG_DUMP_SECTION_SIZE ?= 0
endif

KBUILD_CPPFLAGS += -Iplatform/cmsis/inc -Iplatform/hal -Iservices/audio_dump/include

ifneq ($(NOAPP),1)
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
KBUILD_CPPFLAGS += -DLC3_CODEC_ON
endif

export BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT ?=0
ifeq ($(BLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT),1)
KBUILD_CPPFLAGS += -DBLE_AUDIO_STEREO_CHAN_OVER_CIS_CNT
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

export BLE_AUDIO_ENABLED ?=0
ifeq ($(BLE_AUDIO_ENABLED),1)
KBUILD_CPPFLAGS += DBLE_AUDIO_ENABLED
endif

export A2DP_DECODER_CROSS_CORE_USE_M55  ?= 0
ifeq ($(A2DP_DECODER_CROSS_CORE_USE_M55),1)
core-y          += apps/audioplayers/a2dp_decoder_off_bth/
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE_USE_M55
export A2DP_AAC_ON ?= 1
ifeq ($(A2DP_AAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_ON
endif

export A2DP_LHDC_ON ?= 0

export A2DP_LDAC_ON ?= 0

export A2DP_SCALABLE_ON ?= 0
ifeq ($(A2DP_SCALABLE_ON),1)
KBUILD_CPPFLAGS += -DA2DP_SCALABLE_ON
KBUILD_CPPFLAGS += -DGLOBAL_SRAM_KISS_FFT
KBUILD_CPPFLAGS += -DA2DP_SCALABLE_SSC_SUPPORT
#KBUILD_CPPFLAGS += -DA2DP_SCALABLE_UHQ_SUPPORT
core-y += thirdparty/audio_codec_lib/scalable/
endif

export A2DP_AUDIO_STEREO_MIX_CTRL ?= 1

export A2DP_SBC_PLC_ENABLED ?= 1
ifeq ($(A2DP_SBC_PLC_ENABLED),1)
KBUILD_CPPFLAGS += -DA2DP_SBC_PLC_ENABLED
endif

export A2DP_AAC_PLC_ENABLED ?= 0
ifeq ($(A2DP_AAC_PLC_ENABLED),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_PLC_ENABLED
endif

endif


export A2DP_ENCODER_CROSS_CORE_USE_M55  ?= 0
ifeq ($(A2DP_ENCODER_CROSS_CORE_USE_M55),1)
core-y          += apps/audioplayers/a2dp_encoder_off_bth/
KBUILD_CPPFLAGS += -DA2DP_ENCODER_CROSS_CORE
KBUILD_CPPFLAGS += -DA2DP_ENCODER_CROSS_CORE_USE_M55

export A2DP_LHDC_ON ?= 0

export A2DP_AAC_ON ?= 0
ifeq ($(A2DP_AAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_ON
KBUILD_CFLAGS += -DA2DP_AAC_ON
endif # A2DP_AAC_ON
endif # A2DP_ENCODER_CROSS_CORE_USE_M55

endif # NOAPP != 1

KBUILD_CFLAGS +=

LIB_LDFLAGS += -lstdc++ -lsupc++

CFLAGS_IMAGE +=

LDFLAGS_IMAGE +=

#CFLAGS_IMAGE += -u _printf_float -u _scanf_float

# AUDIO_DEBUG
ifeq ($(AUDIO_DEBUG_CMD),1)
export AUDIO_DEBUG_CMD
endif

ifeq ($(AUDIO_DEBUG),1)
export AUDIO_DEBUG
export AUDIO_DEBUG_CMD ?= 1
KBUILD_CPPFLAGS += -DAUDIO_DEBUG
endif
# AUDIO_DEBUG END

export FREEMAN_ENABLED_STERO ?= 0
ifeq ($(FREEMAN_ENABLED_STERO),1)
export VOICE_ASSIST_STEREO ?= 1
KBUILD_CPPFLAGS += -DFREEMAN_ENABLED_STERO
endif

export VOICE_ASSIST_STEREO ?= 0
ifeq ($(VOICE_ASSIST_STEREO),1)
KBUILD_CPPFLAGS += -DVOICE_ASSIST_STEREO
endif

export DEMO_MODEL_TEST ?= 0
ifeq ($(DEMO_MODEL_TEST),1)
KBUILD_CPPFLAGS += -DDEMO_MODEL_TEST
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
endif


ifeq ($(MCU_SPI_SLAVE), 1)
LDS_CPPFLAGS += -DMCU_SPI_SLAVE
export MCU_SPI_SLAVE_SPECIFY_MEM ?= 1
ifeq ($(MCU_SPI_SLAVE_SPECIFY_MEM), 1)
LDS_CPPFLAGS += -DMCU_SPI_SLAVE_SPECIFY_MEM
KBUILD_CPPFLAGS += -DMCU_SPI_SLAVE_SPECIFY_MEM
export MCU_SPI_SLAVE_BUF_SIZE ?= 10240
ifneq ($(MCU_SPI_SLAVE_BUF_SIZE),)
LDS_CPPFLAGS += -DMCU_SPI_SLAVE_BUF_SIZE= \
                $(MCU_SPI_SLAVE_BUF_SIZE)
KBUILD_CPPFLAGS += -DMCU_SPI_SLAVE_BUF_SIZE= \
                    $(MCU_SPI_SLAVE_BUF_SIZE)
endif
endif
endif

export CAMERA_ENABLE ?= 0
ifeq ($(CAMERA_ENABLE),1)
    KBUILD_CPPFLAGS += -DCAMERA_ENABLE
    core-y += services/camera/
endif

ifeq ($(GSOUND_HOTWORD_ON_CORE),DSP)
KBUILD_CPPFLAGS += -DGSOUND_HOTWORD_ON_DSP
core-y += services/ai_voice/
endif

ifeq ($(ENABLE_FIR_HEAP_FROM_AXIRAM),1)
KBUILD_CPPFLAGS += -DENABLE_FIR_HEAP_FROM_AXIRAM
endif