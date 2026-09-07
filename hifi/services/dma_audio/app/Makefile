cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)../common/*.c $(cur_dir)../common/*.cpp $(cur_dir)../common/*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
	-Iutils/cqueue  \
	-Iutils/heap \
	-Iutils/kfifo \
	-Iutils/hwtimer_list \
	-Iplatform/hal \
	-Iplatform/drivers/dsp_m55 \
	-Iplatform/drivers/sensor_hub \
	-Iplatform/drivers/cp_subsys \
	-Iplatform/drivers/stream_dma_rpc \
	-Iservices/audioflinger \
	-Itests/dsp_m55 \
	-Iservices/dma_audio/common \
	-Iapps/dsp_m55 \
	-Iservices/mcpp

ifeq ($(NOAPP),1)
ccflags-y += -DNOAPP
endif

ifeq ($(SENSOR_HUB),1)
ccflags-y += -DSENSOR_HUB
endif

ifeq ($(SLEEP_TEST),1)
ccflags-y += -DSLEEP_TEST
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP
endif

ifeq ($(DMA_AUDIO_TEST),1)
ccflags-y += -DDMA_AUDIO_TEST
endif

ifeq ($(DMA_AUDIO_COMPLEX_PSAP_SCO),1)
ccflags-y += -DDMA_AUDIO_COMPLEX_PSAP_SCO
endif

ifeq ($(DMA_AUDIO_COMPLEX_PSAP_A2DP),1)
ccflags-y += -DDMA_AUDIO_COMPLEX_PSAP_A2DP
endif

ifeq ($(DMA_AUDIO_COMPLEX_PSAP_ANC),1)
ccflags-y += -DDMA_AUDIO_COMPLEX_PSAP_ANC
endif

ifeq ($(DMA_AUDIO_DELAY_TEST),1)
ccflags-y += -DDMA_AUDIO_DELAY_TEST
endif

DMA_AUDIO_MAX_DELAY_MS ?= 80
ifneq ($(DMA_AUDIO_MAX_DELAY_MS),)
ccflags-y += -DDMA_AUDIO_MAX_DELAY_MS=$(DMA_AUDIO_MAX_DELAY_MS)
endif

ifeq ($(DMA_AUDIO_ALWAYS_ON),1)
ccflags-y += -DDMA_AUDIO_ALWAYS_ON
endif

ifeq ($(DMA_AUDIO_INIT_ON),1)
ccflags-y += -DDMA_AUDIO_INIT_ON
endif

ifeq ($(DMA_AUDIO_KEY),1)
ccflags-y += -DDMA_AUDIO_KEY
endif

ifeq ($(DMA_RPC_CLI),1)
ccflags-y += -DDMA_RPC_CLI
endif

ifeq ($(CODEC_SW_SYNC),1)
ccflags-y += -DCODEC_SW_SYNC
endif

ifeq ($(DMA_AUDIO_USE_TDM0_SLAVE),1)
ccflags-y += -DDMA_AUDIO_USE_TDM0_SLAVE
else ifeq ($(DMA_AUDIO_USE_TDM1_SLAVE),1)
ccflags-y += -DDMA_AUDIO_USE_TDM1_SLAVE
else ifeq ($(DMA_AUDIO_USE_TDM0_MASTER),1)
ccflags-y += -DDMA_AUDIO_USE_TDM0_MASTER
else ifeq ($(DMA_AUDIO_USE_TDM1_MASTER),1)
ccflags-y += -DDMA_AUDIO_USE_TDM1_MASTER
endif
