CHIP        ?= best1702

DEBUG        ?= 1

RMT_TRACE   ?= 1

FPGA        ?= 0

DEBUG_PORT    ?= 1

FLASH_CHIP    ?= ALL

NOAPP        ?= 1

WATCHER_DOG ?= 1

ifneq ($(NOSTD),1)

RTOS		?= 1

endif # NOSTD != 1

include $(srctree)/config/$(CHIP)/mem_cfg.mk

export NO_ISPI ?= 1

export NO_CMU_INIT ?= 1

export TRACE_GLOBAL_TAG ?= 1

export DUMP_LOG_ENABLE ?= 1

export NOAPP

export XTENSA_CORE := hifi5s_bes_asic_dtcmbank2

export OSC_26M_X4_AUD2BB ?= 1

ifeq ($(PSAP_SW_APP),1)
export SPEECH_LIB ?= 1
export DMA_AUDIO_APP ?= 1
export DMA_AUDIO_APP_DYN_ON ?= 1
endif

export DMA_AUDIO_APP ?= 0
ifeq ($(DMA_AUDIO_APP),1)
export APP_MCPP_CLI := HIFI
export APP_MCPP_M55_HIFI := 1
export DMA_RPC_SVR ?= 1
include $(srctree)/config/$(CHIP)/dma_aud_cfg.mk
endif

ifeq ($(AUDIO_DEBUG),1)
KBUILD_CPPFLAGS += -DAUDIO_DEBUG
endif

include $(srctree)/config/$(CHIP)/voice_assist_cfg.mk

ifeq ($(MBED)-$(RTOS),1-1)
init-y        :=
core-y        := platform/
else
init-y        :=
core-y        := platform/main/ platform/cmsis/ platform/hal/ services/ utils/cqueue/ utils/kfifo/
core-y        += platform/drivers/
core-y        += bsp/ test/ porting/ utils/hwtimer_list/
endif

ifeq ($(ANC_ASSIST_DSP),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_DSP
export MCX_ENABLE := 1
core-y += apps/voice_assist/
core-y += utils/simo_fifo/
endif

ifeq ($(AUDIO_DSP_ACCEL_USE_HIFI),1)
KBUILD_CPPFLAGS +=  -DAUDIO_DSP_ACCEL_USE_HIFI
export MCPP_AUDIO_ALGO ?= thirdparty
export APP_MCPP_CLI := HIFI
export APP_MCPP_SRV := 1
endif

ifeq ($(DMA_POLLING),1)
KBUILD_CPPFLAGS +=  -DDMA_POLLING
KBUILD_CPPFLAGS +=  -DDMA_POLLING_ON_DSP
ifneq ($(DMA_POLLING_ALGO),)
KBUILD_CPPFLAGS += -DDMA_POLLING_ALGO=$(DMA_POLLING_ALGO)
endif
export APP_RPC_ENABLE := 1
endif

ifneq ($(SPEECH_ALGO_DSP),)
export MCPP_SPEECH_ALGO ?= $(SPEECH_ALGO_DSP)
export APP_MCPP_CLI := HIFI
export APP_MCPP_SRV := 1
endif

ifeq ($(APP_MCPP_CLI),HIFI)
core-y		+= utils/stream_mcps/
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI_HIFI
export MCPP_SRV_CORE_SIMPLE_COMPILATION := 1
export MCPP_DSP_CORE := 1
export APP_MCPP_M55_HIFI := 1

ifneq ($(APP_MCPP_BTH_HIFI_NO_RTOS),1)
export MCX_ENABLE := 1
endif
endif

ifneq ($(APP_MCPP_SRV),)
KBUILD_CPPFLAGS += -DAPP_MCPP_SRV
endif

ifeq ($(MCX_ENABLE),1)
export MCX_TARGET_NODE := HIFI
export MCX_DSP_NODE := 1
ifeq ($(RTOS),1)
export MCX_M55_HIFI ?= 1
else
export MCX_M55_HIFI ?= ipc
endif
ifeq ($(MCX_M55_HIFI),1)
export APP_RPC_ENABLE := 1
endif
endif

ifeq ($(OPENAMP_ENABLE),1)
export RPMSG_ROLE_MASTER := 0
export RPTUN_BTH2HIFI4   := 1
# openamp io.c = -O1
export HIFI4_MSG_TEST    ?= 1
# core-y += services/openamp/
# core-y += utils/heap/
endif

ifeq ($(MM_SPEECH_ENABLED),1)
export MM_ENABLED ?= 1
HIFI_DSP_LIB ?= 1
# export SPEECH_ALGO_DSP_TEST ?= bes
# thirdparty
endif

ifeq ($(MM_AUDIO_ENABLED),1)
HIFI_DSP_LIB ?= 1
endif

ifeq ($(GEN_LIB), 1)
ifeq ($(MM_AUDIO_ENABLED), 1)
HIFI_DSP_LIB := 0
endif
ifeq ($(MM_SPEECH_ENABLED), 1)
HIFI_DSP_LIB := 0
endif
endif

ifeq ($(HIFI_DSP_LIB),1)
core-y        += platform/hifi/
endif

export AUDIO_BUFFER_SIZE ?= 0
ifneq ($(AUDIO_BUFFER_SIZE),)
KBUILD_CPPFLAGS += -DAUDIO_BUFFER_SIZE=$(AUDIO_BUFFER_SIZE)
endif

ifeq ($(RMT_TRACE),1)
export TRACE_BUF_SIZE ?= 0
export DSP_HIFI4_TRC_TO_MCU ?= 1
ifeq ($(DSP_HIFI4_TRC_TO_MCU),1)
KBUILD_CPPFLAGS += -DDSP_HIFI4_TRC_TO_MCU
endif
export DSP_HIFI4_RMT_TRC_IN_MSG_CHAN ?= 0
ifeq ($(DSP_HIFI4_RMT_TRC_IN_MSG_CHAN),1)
KBUILD_CPPFLAGS += -DDSP_HIFI4_RMT_TRC_IN_MSG_CHAN
endif
export RMT_TRC_INTVL_MS ?= 0
else
KBUILD_CPPFLAGS += -DFORCE_TRACE_UART1
#-DTRACE_CPU_IMM_OUTPUT
export TRACE_CPU_IDLE_OUTPUT ?= 1
endif

KBUILD_CPPFLAGS += -Iplatform/cmsis/inc -Iplatform/hal -Iporting

ifeq ($(RTOS_TEST)-$(RTOS),1-1)
export configTOTAL_HEAP_SIZE := 128*1024
KBUILD_CPPFLAGS += -DRTOS_TEST
endif

export MASTER_CTRL_DSP_HIFI_SYSFREQ ?= 1
ifeq ($(MASTER_CTRL_DSP_HIFI_SYSFREQ)-$(APP_RPC_ENABLE),1-1)
KBUILD_CPPFLAGS += -DMASTER_CTRL_DSP_HIFI_SYSFREQ -DAPP_RPC_ENABLE -Iservices/corebridge
endif

KBUILD_CFLAGS += -DCQ_FUNC_ATTR=

#lsp config file
ifeq ($(PSRAM_ENABLE),1)
KBUILD_CPPFLAGS += -DXTOS_UNPACK
LSP_TARGET := $(KBUILD_SRC)/scripts/lsp/hifi_bes_asic_dtcmbank2_psram
else
LSP_TARGET := $(KBUILD_SRC)/scripts/lsp/hifi_bes_asic_dtcmbank2
endif
export LSP_TARGET

export DMA_APPLIED_ON_HIFI ?= 0

ifeq ($(DMA_APPLIED_ON_HIFI),1)
export CHIP_DMA_CFG_IDX              := 3
endif

export HIFI_FOR_MI_PARTNER ?= 0
ifeq ($(HIFI_FOR_MI_PARTNER),1)
KBUILD_CPPFLAGS +=-DHIFI_FOR_MI_PARTNER
endif

export TRACE_CPU_IDLE_OUTPUT ?= 1

export UART0_RX_IOMUX_INDEX ?= 32
KBUILD_CPPFLAGS += -DUART0_RX_IOMUX_INDEX=$(UART0_RX_IOMUX_INDEX)

export DRIVER_CODEC_DSP_ON_HIFI ?= 1
ifeq ($(DRIVER_CODEC_DSP_ON_HIFI),1)
KBUILD_CPPFLAGS += -DDRIVER_CODEC_DSP_ON_HIFI
export ANC_FIR_WITH_FADE_ON_HIFI ?= 0
ifeq ($(ANC_FIR_WITH_FADE_ON_HIFI),1)
KBUILD_CPPFLAGS += -DANC_FIR_WITH_FADE_ON_HIFI
endif
endif

ifeq ($(SBC_TEST),1)
KBUILD_CPPFLAGS += -DSBC_TEST
endif

export A2DP_DECODER_CROSS_CORE ?= 0
ifeq ($(A2DP_DECODER_CROSS_CORE),1)
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE
endif

export A2DP_DECODER_CROSS_CORE_USE_HIFI ?= 0
ifeq ($(A2DP_DECODER_CROSS_CORE_USE_HIFI),1)
KBUILD_CPPFLAGS += -DA2DP_DECODER_CROSS_CORE_USE_HIFI
endif

export GAF_CODEC_CROSS_CORE ?= 0
ifeq ($(GAF_CODEC_CROSS_CORE),1)
KBUILD_CPPFLAGS += -DGAF_CODEC_CROSS_CORE

export GAF_DECODER_CROSS_CORE_USE_HIFI ?= 0
ifeq ($(GAF_DECODER_CROSS_CORE_USE_HIFI),1)
KBUILD_CPPFLAGS += -DGAF_DECODER_CROSS_CORE_USE_HIFI
endif

export GAF_ENCODER_CROSS_CORE_USE_HIFI ?= 0
ifeq ($(GAF_ENCODER_CROSS_CORE_USE_HIFI),1)
KBUILD_CPPFLAGS += -DGAF_ENCODER_CROSS_CORE_USE_HIFI
endif

export LC3_CODEC_ON ?= 0
ifeq ($(LC3_CODEC_ON),1)
KBUILD_CPPFLAGS += -DLC3_CODEC_ON
endif
endif

export A2DP_AAC_ON ?= 0
ifeq ($(A2DP_AAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_AAC_ON
export FDKAAC_VERSION ?= 2
endif

export APP_AIRPLAY_ALGORITHM_SUPPORT ?= 0
ifeq ($(APP_AIRPLAY_ALGORITHM_SUPPORT),1)
core-y += utils/mbedtls/ services/airplay/
endif
