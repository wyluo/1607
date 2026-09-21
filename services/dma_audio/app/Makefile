cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../common/*.c $(cur_dir)../common/*.cpp $(cur_dir)../common/*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
	-Iutils/cqueue \
	-Iutils/heap \
	-Iutils/kfifo \
	-Iutils/hwtimer_list \
	-Iplatform/hal \
	-Iplatform/drivers/dsp_m55 \
	-Iplatform/drivers/dsp_m55c1 \
	-Iplatform/drivers/bt_host \
	-Iplatform/drivers/hifi4 \
	-Iplatform/drivers/sensor_hub \
	-Iplatform/drivers/cp_subsys \
	-Iplatform/drivers/stream_dma_rpc \
	-Iservices/audioflinger \
	-Iservices/dma_audio/common \
	-Iservices/mcpp \
	-Itests/dsp_m55 \
	-Itests/dsp_common \
	-Itests/bt_host \
	-Itests/cp_subsys \
	-Itests/sensor_hub \
	-Itests/sensor_hub/core \
	-Iapps/dsp_hifi4 \
	-Iapps/dsp_m55 \
	-Iapps/cross_core_common \
	-Iapps/sensorhub \
	-Iplatform/drivers/cp_subsys2 \
	-Itests/cp_subsys2  \
	-Iplatform/drivers/cp_subsys1 \
	-Itests/cp_subsys1 \
	-Iapps/common \
	-Iplatform/drivers/ana

ifeq ($(AUDIO_RESAMPLE),1)
ccflags-y += -D__AUDIO_RESAMPLE__
endif
include $(srctree)/services/dma_audio/common/daud_common.mk

ifeq ($(NOAPP),1)
ccflags-y += -DNOAPP
endif

ifeq ($(PLAYBACK2_SIGNAL_TEST),1)
SIGNAL_GEN_SRCS ?= 1
ccflags-y += -DPLAYBACK2_SIGNAL_TEST
endif

ifeq ($(PLAYBACK1_SIGNAL_TEST),1)
SIGNAL_GEN_SRCS ?= 1
ccflags-y += -DPLAYBACK1_SIGNAL_TEST
endif

ifeq ($(SIGNAL_GEN_SRCS),1)
obj-y += ../../../utils/signal_generator/
endif

ifeq ($(SLEEP_TEST),1)
ccflags-y += -DSLEEP_TEST
endif

ifeq ($(DMA_AUDIO_TEST),1)
ccflags-y += -DDMA_AUDIO_TEST
endif

ifeq ($(DMA_AUDIO_DELAY_TEST),1)
ccflags-y += -DDMA_AUDIO_DELAY_TEST
endif

DMA_AUDIO_MAX_DELAY_MS ?= 80
ifneq ($(DMA_AUDIO_MAX_DELAY_MS),)
ccflags-y += -DDMA_AUDIO_MAX_DELAY_MS=$(DMA_AUDIO_MAX_DELAY_MS)
endif

ifeq ($(DMA_AUDIO_INIT_ON),1)
ccflags-y += -DDMA_AUDIO_INIT_ON
endif

ifeq ($(DMA_AUDIO_KEY),1)
ccflags-y += -DDMA_AUDIO_KEY
endif

ifeq ($(I2S_SW_SYNC),1)
ccflags-y += -DI2S_SW_SYNC
endif

ifeq ($(PSAP_SW_APP),1)
ccflags-y += -DPSAP_SW_APP
endif

ifeq ($(APP_RPC_ENABLE),1)
ccflags-y += -DAPP_RPC_ENABLE
endif

ifeq ($(DSP_COMBINE_BIN),1)
ccflags-y += -DDSP_COMBINE_BIN
endif

ifeq ($(CODEC_DYN_SEL_DMA_ACK),1)
ccflags-y += -DCODEC_DYN_SEL_DMA_ACK
endif

ifeq ($(CODEC_WITH_ADC2),1)
ccflags-y += -DCODEC_WITH_ADC2
endif

ifeq ($(CODEC_WITH_ADC3),1)
ccflags-y += -DCODEC_WITH_ADC3
endif

ifeq ($(CODEC_WITH_DAC3),1)
ccflags-y += -DCODEC_WITH_DAC3
endif

ifeq ($(CODEC_WITH_DAC4),1)
ccflags-y += -DCODEC_WITH_DAC4
endif

