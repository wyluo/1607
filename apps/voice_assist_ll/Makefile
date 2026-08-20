cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += \
	-Iplatform/drivers/dsp_m55 \
	-Iplatform/drivers/stream_dma_rpc \
	-Iapps/dsp_m55 \
	-Iapps/common \
	-Iapps/dsp_hifi4 \
	-Iservices/audioflinger \
	-Iservices/dma_audio/common \
	-Iservices/dma_audio/app \
	-$(AUDIO_ALGORITHMS_INCLUDES) \
	-Iplatform/drivers/hifi4 \
	-Iapps/app_rpc \
	-Iapps/app_rpc/rpc_bth_dsp \
	-Iservices/audio_dump/include \
	-Iservices/dma_audio/dsp \
	-Iutils/stream_mcps \
	-Iutils/kfifo

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP
endif

ifeq ($(DMA_AUDIO_APP_DYN_ON),1)
ccflags-y += -DDMA_AUDIO_APP_DYN_ON
endif

ifeq ($(DMA_RPC_CLI),1)
ccflags-y += -DDMA_RPC_CLI
endif

ifeq ($(DMA_RPC_SVR),1)
ccflags-y += -DDMA_RPC_SVR
endif

ifeq ($(CODEC_SW_SYNC),1)
ccflags-y += -DCODEC_SW_SYNC
endif

ifeq ($(DMA_RPC_SVR_CORE),HIFI)
ccflags-y += -DDMA_RPC_SVR_CORE_HIFI
else ifeq ($(DMA_RPC_SVR_CORE),CP)
ccflags-y += -DDMA_RPC_SVR_CORE_CP
else ifeq ($(DMA_RPC_SVR_CORE),SENS)
ccflags-y += -DDMA_RPC_SVR_CORE_SENS
else
ccflags-y += -DDMA_RPC_SVR_CORE_M55
endif

# TODO: Need to clean up.
ifeq ($(DMA_AUDIO_8BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_8BIT
else ifeq ($(DMA_AUDIO_16BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_16BIT
else ifeq ($(DMA_AUDIO_24BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_24BIT
else ifeq ($(DMA_AUDIO_32BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_32BIT
endif
