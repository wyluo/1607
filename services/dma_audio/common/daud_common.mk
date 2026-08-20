ifneq ($(DAUD_DSP_MHZ),)
ccflags-y += -DDAUD_DSP_MHZ=$(DAUD_DSP_MHZ)
endif

ifneq ($(DAUD_APP_MHZ),)
ccflags-y += -DDAUD_APP_MHZ=$(DAUD_APP_MHZ)
endif

ifneq ($(DAUD_STREAM_FADE_MS),)
ccflags-y += -DDAUD_STREAM_FADE_MS=$(DAUD_STREAM_FADE_MS)
endif

ifneq ($(DAUD_ADDA_INTV_US),)
ccflags-y += -DDAUD_ADDA_INTV_US=$(DAUD_ADDA_INTV_US)
endif

ifeq ($(AUDIO_RESAMPLE),1)
ccflags-y += -D__AUDIO_RESAMPLE__
endif

ifeq ($(ANC_APP),1)
ccflags-y += -DANC_APP
endif

ifeq ($(CODEC_SW_SYNC),1)
ccflags-y += -DCODEC_SW_SYNC
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP
endif

ifeq ($(DMA_RPC_CLI),1)
ccflags-y += -DDMA_RPC_CLI
endif

ifeq ($(DMA_RPC_SVR),1)
ccflags-y += -DDMA_RPC_SVR
endif

ifeq ($(DMA_AUDIO_USE_DIGMIC),1)
ccflags-y += -DDMA_AUDIO_USE_DIGMIC
endif

ifeq ($(DMA_AUDIO_LOW_LATENCY),1)
ccflags-y += -DDMA_AUDIO_LOW_LATENCY
endif

ifeq ($(DMA_AUDIO_TDM_PLAYBACK),1)
ccflags-y +=-DDMA_AUDIO_TDM_PLAYBACK
endif

ifeq ($(DMA_AUDIO_TDM_CAPTURE),1)
ccflags-y +=-DDMA_AUDIO_TDM_CAPTURE
endif

ifneq ($(filter-out M55 M55C1 HIFI4 CP SENS BTH CP2 CP1,$(DMA_RPC_SVR_CORE)),)
$(error Invalid DMA_RPC_SVR_CORE=$(DMA_RPC_SVR_CORE))
endif
ifeq ($(DMA_RPC_SVR_CORE),HIFI4)
ccflags-y += -DDMA_RPC_SVR_CORE_HIFI4
else ifeq ($(DMA_RPC_SVR_CORE),CP)
ccflags-y += -DDMA_RPC_SVR_CORE_CP
else ifeq ($(DMA_RPC_SVR_CORE),CP1)
ccflags-y += -DDMA_RPC_SVR_CORE_CP1
else ifeq ($(DMA_RPC_SVR_CORE),CP2)
ccflags-y += -DDMA_RPC_SVR_CORE_CP2
else ifeq ($(DMA_RPC_SVR_CORE),SENS)
ccflags-y += -DDMA_RPC_SVR_CORE_SENS
else ifeq ($(DMA_RPC_SVR_CORE),M55)
ccflags-y += -DDMA_RPC_SVR_CORE_M55
else ifeq ($(DMA_RPC_SVR_CORE),M55C1)
ccflags-y += -DDMA_RPC_SVR_CORE_M55C1
else ifeq ($(DMA_RPC_SVR_CORE),BTH)
ccflags-y += -DDMA_RPC_SVR_CORE_BTH
else
$(error unsupport DMA_RPC_SVR_CORE=$(DMA_RPC_SVR_CORE))
endif

ifneq ($(filter-out MASTER SLAVE, $(DMA_AUDIO_PLAY_ROLE)),)
$(error Invalid DMA_AUDIO_PLAY_ROLE=$(DMA_AUDIO_PLAY_ROLE))
endif
P_SUFFIX :=$(DMA_AUDIO_PLAY_ROLE)
ifneq ($(filter-out DAC1 DAC2 DAC3 I2S0 I2S1 TDM0 TDM1,$(DMA_AUDIO_PLAY_DEVICE)),)
$(error Invalid DMA_AUDIO_PLAY_DEVICE=$(DMA_AUDIO_PLAY_DEVICE))
endif
ifeq ($(DMA_AUDIO_PLAY_DEVICE), DAC1)
ccflags-y += -DDMA_AUDIO_PLAY_USE_DAC1
else ifeq ($(DMA_AUDIO_PLAY_DEVICE), DAC2)
ccflags-y += -DDMA_AUDIO_PLAY_USE_DAC2
else ifeq ($(DMA_AUDIO_PLAY_DEVICE), DAC3)
ccflags-y += -DDMA_AUDIO_PLAY_USE_DAC3
else ifeq ($(DMA_AUDIO_PLAY_DEVICE), I2S0)
ccflags-y += -DDMA_AUDIO_PLAY_USE_I2S0_$(P_SUFFIX)
else ifeq ($(DMA_AUDIO_PLAY_DEVICE), I2S1)
ccflags-y += -DDMA_AUDIO_PLAY_USE_I2S1_$(P_SUFFIX)
else ifeq ($(DMA_AUDIO_PLAY_DEVICE), TDM0)
ccflags-y += -DDMA_AUDIO_PLAY_USE_TDM0_$(P_SUFFIX)
else ifeq ($(DMA_AUDIO_PLAY_DEVICE), TDM1)
ccflags-y += -DDMA_AUDIO_PLAY_USE_TDM1_$(P_SUFFIX)
else
$(error Not support DMA_AUDIO_PLAY_DEVICE=$(DMA_AUDIO_PLAY_DEVICE) !!)
endif

ifneq ($(filter-out MASTER SLAVE, $(DMA_AUDIO_CAP_ROLE)),)
$(error Invalid DMA_AUDIO_CAP_ROLE=$(DMA_AUDIO_CAP_ROLE))
endif
C_SUFFIX :=$(DMA_AUDIO_CAP_ROLE)
ifneq ($(filter-out ADC1 ADC2 ADC3 I2S0 I2S1 TDM0 TDM1,$(DMA_AUDIO_CAP_DEVICE)),)
$(error Invalid DMA_AUDIO_CAP_DEVICE=$(DMA_AUDIO_CAP_DEVICE))
endif
ifeq ($(DMA_AUDIO_CAP_DEVICE), ADC1)
ccflags-y += -DDMA_AUDIO_CAP_USE_ADC1
else ifeq ($(DMA_AUDIO_CAP_DEVICE), ADC2)
ccflags-y += -DDMA_AUDIO_CAP_USE_ADC2
else ifeq ($(DMA_AUDIO_CAP_DEVICE), ADC3)
ccflags-y += -DDMA_AUDIO_CAP_USE_ADC3
else ifeq ($(DMA_AUDIO_CAP_DEVICE), I2S0)
ccflags-y += -DDMA_AUDIO_CAP_USE_I2S0_$(C_SUFFIX)
else ifeq ($(DMA_AUDIO_CAP_DEVICE), I2S1)
ccflags-y += -DDMA_AUDIO_CAP_USE_I2S1_$(C_SUFFIX)
else ifeq ($(DMA_AUDIO_CAP_DEVICE), TDM0)
ccflags-y += -DDMA_AUDIO_CAP_USE_TDM0_$(C_SUFFIX)
else ifeq ($(DMA_AUDIO_CAP_DEVICE), TDM1)
ccflags-y += -DDMA_AUDIO_CAP_USE_TDM1_$(C_SUFFIX)
else
$(error Not support DMA_AUDIO_CAP_DEVICE=$(DMA_AUDIO_CAP_DEVICE) !!)
endif

ifeq ($(DMA_AUDIO_8K),1)
ccflags-y += -DDMA_AUDIO_8K
else ifeq ($(DMA_AUDIO_8P463K),1)
ccflags-y += -DDMA_AUDIO_8P463K
else ifeq ($(DMA_AUDIO_16K),1)
ccflags-y += -DDMA_AUDIO_16K
else ifeq ($(DMA_AUDIO_16P927K),1)
ccflags-y += -DDMA_AUDIO_16P927K
else ifeq ($(DMA_AUDIO_32K),1)
ccflags-y += -DDMA_AUDIO_32K
else ifeq ($(DMA_AUDIO_48K),1)
ccflags-y += -DDMA_AUDIO_48K
else ifeq ($(DMA_AUDIO_50P781K),1)
ccflags-y += -DDMA_AUDIO_50P781K
else ifeq ($(DMA_AUDIO_96K),1)
ccflags-y += -DDMA_AUDIO_96K
else ifeq ($(DMA_AUDIO_101P562K),1)
ccflags-y += -DDMA_AUDIO_101P562K
else ifeq ($(DMA_AUDIO_192K),1)
ccflags-y += -DDMA_AUDIO_192K
else ifeq ($(DMA_AUDIO_384K),1)
ccflags-y += -DDMA_AUDIO_384K
endif

ifeq ($(DMA_AUDIO_8BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_8BIT
else ifeq ($(DMA_AUDIO_16BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_16BIT
else ifeq ($(DMA_AUDIO_24BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_24BIT
else ifeq ($(DMA_AUDIO_32BIT),1)
subdir-ccflags-y += -DDMA_AUDIO_32BIT
endif

ifeq ($(DMA_AUDIO_PLAY_32BIT),1)
ccflags-y += -DDMA_AUDIO_PLAY_32BIT
else ifeq ($(DMA_AUDIO_PLAY_24BIT),1)
ccflags-y += -DDMA_AUDIO_PLAY_24BIT
else ifeq ($(DMA_AUDIO_PLAY_16BIT),1)
ccflags-y += -DDMA_AUDIO_PLAY_16BIT
endif

ifeq ($(DMA_AUDIO_1CH),1)
ccflags-y += -DDMA_AUDIO_1CH
else ifeq ($(DMA_AUDIO_2CH),1)
ccflags-y += -DDMA_AUDIO_2CH
else ifeq ($(DMA_AUDIO_3CH),1)
ccflags-y += -DDMA_AUDIO_3CH
else ifeq ($(DMA_AUDIO_4CH),1)
ccflags-y += -DDMA_AUDIO_4CH
else ifeq ($(DMA_AUDIO_8CH),1)
ccflags-y += -DDMA_AUDIO_8CH
endif

ifneq ($(DMA_AUDIO_PLAY_CHAN_NUM),)
ccflags-y += -DDMA_AUDIO_PLAY_CHAN_NUM=$(DMA_AUDIO_PLAY_CHAN_NUM)
endif

ifeq ($(DMA_AUDIO_COMPLEX_PSAP_SCO),1)
DMA_AUDIO_SCO_MODE ?= 1
ccflags-y += -DDMA_AUDIO_COMPLEX_PSAP_SCO
endif

ifeq ($(DMA_AUDIO_COMPLEX_PSAP_A2DP),1)
ccflags-y += -DDMA_AUDIO_COMPLEX_PSAP_A2DP
endif

ifeq ($(DMA_AUDIO_COMPLEX_PSAP_ANC),1)
ccflags-y += -DDMA_AUDIO_COMPLEX_PSAP_ANC
endif

ifeq ($(DMA_AUDIO_SCO_MODE),1)
ccflags-y += -DDMA_AUDIO_SCO_MODE
endif

ifeq ($(DMA_AUDIO_DYN_FREQ),1)
ccflags-y += -DDMA_AUDIO_DYN_FREQ
endif

ifeq ($(AUDIO_DSP_ACCEL_CP_SUBSYS),1)
ccflags-y += -DAUDIO_DSP_ACCEL_CP_SUBSYS
endif

ifeq ($(DMA_BUF_UNCACHE),1)
ccflags-y += -DDMA_BUF_UNCACHE
endif
