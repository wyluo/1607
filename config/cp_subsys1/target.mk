CHIP		?= best1702

DEBUG		?= 1

DEBUG_PORT	?= 2

FAULT_DUMP	?= 1

NOSTD		?= 1

NOAPP		?= 1

export NOAPP
export CHIP_ROLE_CP ?= 1

ifneq ($(NOSTD),1)
RTOS 		?= 1
#KERNEL 		:=  FREERTOS
export DSP_LIB ?= 1
endif

ifeq ($(RTOS),1)
USE_MEM_CFG ?= 1
else
endif

AUDIO_RESAMPLE ?= 1

export OSC_26M_X4_AUD2BB ?= 1

export ULTRA_LOW_POWER ?= 1

export SLEEP_TEST	?= 1

ifeq ($(PSAP_SW_APP),1)
export DSP_LIB := 0
export CMSIS_M55_LIB ?= 1
export SPEECH_LIB ?= 1
export DMA_AUDIO_APP ?= 1
endif

ifeq ($(VOICE_ASSIST_LL),1)
export SPEECH_LIB ?= 1
export DMA_AUDIO_APP ?= 1
export DMA_AUDIO_APP_DYN_ON ?= 1
endif

export DMA_AUDIO_APP ?= 0
ifeq ($(DMA_AUDIO_APP),1)
export DMA_RPC_SVR ?=1
export DMA_RPC_SVR_CORE ?= CP1
KBUILD_CPPFLAGS += -DDMA_AUDIO_APP
include $(srctree)/config/$(CHIP)/dma_aud_cfg.mk
endif

ifeq ($(DMA_POLLING),1)
KBUILD_CPPFLAGS +=  -DDMA_POLLING
KBUILD_CPPFLAGS +=  -DDMA_POLLING_ON_DSP
ifneq ($(DMA_POLLING_ALGO),)
KBUILD_CPPFLAGS += -DDMA_POLLING_ALGO=$(DMA_POLLING_ALGO)
endif
export APP_RPC_ENABLE := 1
endif

export NO_OVERLAY ?= 1

init-y		:=
core-y		:= platform/cmsis/ platform/hal/ utils/hwtimer_list/

ifneq ($(NUTTX_BUILD),1)
core-y		+= utils/heap/ utils/cqueue/ utils/kfifo/
ifeq ($(RTOS),1)
core-y		+= utils/list/
endif
endif

ifneq ($(NOAPP),1)
core-y      += multimedia/ multimedia/algorithms/ platform/drivers/codec_dsp/
endif

export RPMSG_SERVER_NAME ?= \"ap\"

export FHOST_RPMSG_DEVICE ?= 0
ifeq ($(FHOST_RPMSG_DEVICE),1)
export RPMSG_PMU_CLIENT ?= 1
export RPMSG_FLASH_CLIENT ?= 1
export CP_SUBSYS1_TRC_TO_MCU ?= 1
export ISPI_ACCESS_IN_SAME_SUBSYS := 1
export NO_ISPI := 0
export NO_MPU_DEFAULT_MAP := 0

ifeq ($(CP_SUBSYS1_TRC_TO_MCU), 1)
export CP_SUBSYS1_TEST := 1
else
export CP_SUBSYS1_TEST := 0
endif

KBUILD_CPPFLAGS += -DISPI_ACCESS_IN_SAME_SUBSYS=$(ISPI_ACCESS_IN_SAME_SUBSYS)
KBUILD_CPPFLAGS += -DFHOST_RPMSG_DEVICE=$(FHOST_RPMSG_DEVICE)
KBUILD_CPPFLAGS += -DRPMSG_PMU_SERVER_NAME=$(RPMSG_SERVER_NAME)
KBUILD_CPPFLAGS += -DRPMSG_WIFI_SERVER_NAME=$(RPMSG_SERVER_NAME)
KBUILD_CPPFLAGS += -DRPMSG_PMU_CLIENT=$(RPMSG_PMU_CLIENT) -DRPMSG_PMU -DOPENAMP_RPTUN
ifneq ($(filter 1,$(RPMSG_FLASH_SERVER) $(RPMSG_FLASH_CLIENT) $(RPMSG_PMU_SERVER) $(RPMSG_PMU_CLIENT)),)
core-y += platform/drivers/rpmsg/
endif
core-y += platform/drivers/wifi/
core-y += services/aiot/factory/
include config/nx_bestbsp_base/nx_best1700_base/wifi_cfg/fullmac.mk
endif #FHOST_RPMSG_DEVICE

export CP_SUBSYS1_TEST ?= 1
ifeq ($(CP_SUBSYS1_TEST),1)
core-y		+= tests/cp_subsys1/
endif

ifeq ($(COMPILE_APP_SRCS),1)
core-y += apps/common/
else
ifeq ($(UTILS_ESHELL_EN), 1)
ifneq ($(NOAPP),0)
core-y += apps/common/
endif
endif
endif

ifeq ($(DMA_POLLING),1)
core-y += services/dma_polling/dsp/
core-y += apps/dma_polling_algo/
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
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
core-y		+= platform/drivers/norflash/
LDS_FILE	:= best1000.lds
else
LDS_FILE	:= subsys.lds
endif

include config/$(T)/anc_assist.mk

ifeq ($(ANC_ASSIST_DSP),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_DSP
core-y += apps/voice_assist/
core-y += apps/anc_assist/
core-y += utils/simo_fifo/
export SPEECH_LIB := 1
MCX_ENABLE := 1
endif

ifneq ($(SPEECH_ALGO_DSP),)
export MCPP_SPEECH_ALGO ?= $(SPEECH_ALGO_DSP)
export APP_MCPP_CLI := CP_SUBSYS1
export APP_MCPP_SRV := 1
endif

ifneq ($(FIR_ADAPT_ANC_DSP),)
export VOICE_ASSIST_FIR_LMS_ENABLED := 1
export APP_MCPP_CLI := CP_SUBSYS1
export APP_MCPP_SRV := 1
export APP_MCPP_M55_CP_SUBSYS1 := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_FF_FIR_LMS_M55
KBUILD_CPPFLAGS += -DFIR_ADAPT_ANC_DSP
endif

ifneq ($(VOICE_ASSIST_ASC_DSP),)
export VOICE_ASSIST_ASC_ENABLED := 1
export APP_MCPP_CLI := CP_SUBSYS1
export APP_MCPP_SRV ?= bes
export APP_MCPP_M55_CP_SUBSYS1 := 1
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

ifeq ($(AUDIO_DSP_ACCEL_USE_CP_SUBSYS1),1)
KBUILD_CPPFLAGS += -DAUDIO_DSP_ACCEL_USE_CP_SUBSYS1
export MCPP_AUDIO_ALGO ?= thirdparty
export APP_MCPP_CLI := CP_SUBSYS1
export APP_MCPP_SRV := 1
endif

ifeq ($(APP_MCPP_CLI),CP_SUBSYS1)
core-y		+= services/mcpp/ utils/stream_mcps/
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI
KBUILD_CPPFLAGS += -DAPP_MCPP_CLI_CP_SUBSYS1
export MCPP_SRV_CORE_SIMPLE_COMPILATION := 1
export MCPP_DSP_CORE := 1
ifeq ($(BTH_AS_MAIN_MCU),1)
export APP_MCPP_BTH_CP_SUBSYS1 := 1
else
export APP_MCPP_M55_CP_SUBSYS1 := 1
export MCX_ENABLE := 1
endif
endif

ifneq ($(APP_MCPP_SRV),)
core-y		+= apps/mcpp_algo/
KBUILD_CPPFLAGS += -DAPP_MCPP_SRV
endif

ifeq ($(MCX_ENABLE),1)
core-y		+= services/mcx/
export MCX_TARGET_NODE := CP_SUBSYS1
export MCX_DSP_NODE := 1
ifeq ($(RTOS),1)
export MCX_M55_CP_SUBSYS1 ?= 1
else
export MCX_M55_CP_SUBSYS1 ?= ipc
endif
ifeq ($(MCX_M55_CP_SUBSYS1),1)
export APP_RPC_ENABLE := 1
endif
endif

export CP_SUBSYS1_TRC_TO_MCU ?= 1
ifeq ($(CP_SUBSYS1_TRC_TO_MCU),1)
export TRACE_BUF_SIZE ?= 0
export TRACE_GLOBAL_TAG ?= 1
export DUMP_LOG_ENABLE ?= 1
export LOG_DUMP_SECTION_SIZE ?= 0
endif

ifneq ($(filter 1,$(SENS_TRC_TO_MCU) $(BTH_TRC_TO_SYS) \
				$(DSP_M55_TRC_TO_MCU) $(DSP_HIFI4_TRC_TO_MCU) \
				$(CP_SUBSYS1_TRC_TO_MCU) $(A7_TRC_TO_MCU) \
				$(LTE_TRC_TO_SYS)),)
core-y += platform/drivers/rmt_trace/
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
KBUILD_CPPFLAGS += -DAPP_RPC_ENABLE
core-y += apps/app_rpc/
endif

ifeq ($(PSAP_SW_APP),1)
core-y += apps/psap_sw/dsp/
endif

ifeq ($(VOICE_ASSIST_LL_HOWLING),1)
export VOICE_ASSIST_LL := 1
export USE_CMSIS_FFT_LEN_32 := 1
KBUILD_CPPFLAGS += -DVOICE_ASSIST_LL_HOWLING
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
core-y += apps/app_rpc/
endif

ifeq ($(SMF_PLAYER_EN),1)
KBUILD_CPPFLAGS += -DCHIP_DMA_CFG_IDX=1
KBUILD_CPPFLAGS += -DSMF_PLAYER_EN
ifeq ($(SMF),1)
core-y += multimedia/
endif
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
ifeq ($(A2DP_LHDC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LHDC_ON
KBUILD_CPPFLAGS += -DA2DP_LHDC_V3
KBUILD_CFLAGS += -DA2DP_LHDC_ON
KBUILD_CFLAGS += -DA2DP_LHDC_V3
ifeq ($(A2DP_LHDCV5_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LHDCV5_ON
KBUILD_CFLAGS += -DA2DP_LHDCV5_ON
endif
core-y += thirdparty/audio_codec_lib/liblhdc-dec/
endif

export A2DP_LDAC_ON ?= 0
ifeq ($(A2DP_LDAC_ON),1)
KBUILD_CPPFLAGS += -DA2DP_LDAC_ON
core-y += thirdparty/audio_codec_lib/ldac/
endif

export A2DP_SCALABLE_ON ?= 1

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
core-y          += apps/audioplayers/a2dp_encoder_off_bth/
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

# CP_SUBSYS1 XIP
ifeq ($(SUBSYS_FLASH_BOOT),1)
export NO_FLASH_INIT ?= 1
endif

KBUILD_CFLAGS +=

ifeq ($(CONFIG_HAVE_CXX),1)
LIB_LDFLAGS += -lstdc++ -lsupc++
else
LIB_LDFLAGS +=
endif

CFLAGS_IMAGE +=

LDFLAGS_IMAGE +=

#CFLAGS_IMAGE += -u _printf_float -u _scanf_float

ifeq ($(SUBSYS_IMAGE_SEGMENT),1)
KBUILD_CPPFLAGS += -DSUBSYS_IMAGE_SEGMENT
endif

ifneq ($(PSRAMCP_REGION_SIZE), )
KBUILD_CPPFLAGS += -DPSRAMCP_REGION_SIZE=$(PSRAMCP_REGION_SIZE)
endif

ifneq ($(OS_DYNAMIC_MEM_SIZE), )
KBUILD_CPPFLAGS += -DOS_DYNAMIC_MEM_SIZE=$(OS_DYNAMIC_MEM_SIZE)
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

export AEC_OUT_BUF_CHAN_NUM ?= 1
KBUILD_CPPFLAGS += -DAEC_OUT_BUF_CHAN_NUM=$(AEC_OUT_BUF_CHAN_NUM)
