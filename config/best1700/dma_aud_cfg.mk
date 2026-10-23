ifeq ($(DMA_AUDIO_APP),1)

#-----------------------------------------
# DMA AUDIO COMMON CONFIG
#-----------------------------------------
export BTH_AS_MAIN_MCU               ?= 1
export DMA_RPC_DEBUG                 ?= 0
export DMA_AUDIO_LOW_LATENCY         ?= 1
export DMA_AUDIO_USE_DIGMIC          ?= 0
export DMA_RPC_STREAM_API            ?= 1
export DMA_AUDIO_APP_DYN_ON          ?= 1

# DSP core clock frequency
export DAUD_DSP_MHZ                  ?= 104

# APP core clock freqeuncy
export DAUD_APP_MHZ                  ?= 26

# dma rpc server core type: M55, HIFI, CP, SENS

export DMA_RPC_SVR_CORE              ?= M55

# playback device type: DAC1, DAC2, DAC3, TDM0, TDM1, I2S0, I2S1
export DMA_AUDIO_PLAY_DEVICE         ?= DAC3

# tdm/i2s playback device role: MASTER, SLAVE
export DMA_AUDIO_PLAY_ROLE           ?= MASTER

# capture device type: ADC1, ADC2, ADC3, TDM0, TDM1, I2S0, I2S1
export DMA_AUDIO_CAP_DEVICE          ?= ADC3

# tdm/i2s capture device role: master or slave
export DMA_AUDIO_CAP_ROLE            ?= SLAVE

ifeq ($(DMA_RPC_SVR_CORE),M55)
export BTH_AS_MAIN_MCU               ?= 1
#export BTH_USE_SYS_PERIPH            ?= 1
#export CHIP_DMA_CFG_IDX              ?= 1

export DSP_M55_TRC_TO_MCU            ?= 1
ifeq ($(DSP_M55_TRC_TO_MCU),1)
export DSP_M55_RMT_TRC_IN_MSG_CHAN   ?= 1
endif
export CORE_BRIDGE_MULTI_HDLR        ?= 1
endif # M55

ifeq ($(DMA_RPC_SVR_CORE),M55C1)
export BTH_AS_MAIN_MCU               ?= 1
#export BTH_USE_SYS_PERIPH            ?= 1
export CHIP_DMA_CFG_IDX              ?= 3

export DSP_M55C1_TRC_TO_MCU          ?= 1
ifeq ($(DSP_M55C1_TRC_TO_MCU),1)
export DSP_M55C1_RMT_TRC_IN_MSG_CHAN ?= 0
endif
export CORE_BRIDGE_MULTI_HDLR        ?= 1
endif # M55C1

ifeq ($(DMA_RPC_SVR_CORE),BTH)
export BTH_TRC_TO_SYS                ?= 1
ifeq ($(BTH_TRC_TO_SYS),1)
export BTH_RMT_TRC_IN_MSG_CHAN       ?= 1
endif
endif # BTH

ifeq ($(DMA_RPC_SVR_CORE),HIFI)
export DMA_APPLIED_ON_HIFI           ?= 1
export DSP_USE_SYS_PERIPH            ?= 0
export DSP_HIFI_TRC_TO_MCU           ?= 1
export DSP_UART_QUIET                ?= 0
export DMA_AUDIO_SYNC_CLOCK          ?= 0
endif

export DMA_RPC_DEBUG                 ?= 0
export DMA_AUDIO_LOW_LATENCY         ?= 1
export DMA_RPC_STREAM_API            ?= 1
export DMA_AUDIO_APP_DYN_ON          ?= 1

ifneq ($(filter TDM0 TDM1 I2S0 I2S1,$(DMA_AUDIO_PLAY_DEVICE)),)
export DMA_AUDIO_TDM_PLAYBACK        := 1
else
export DMA_AUDIO_TDM_PLAYBACK        := 0
endif

ifneq ($(filter TDM0 TDM1 I2S0 I2S1,$(DMA_AUDIO_CAP_DEVICE)),)
export DMA_AUDIO_TDM_CAPTURE         := 1
else
export DMA_AUDIO_TDM_CAPTURE         := 0
endif

ifneq ($(DMA_AUDIO_TDM_PLAYBACK)-$(DMA_AUDIO_TDM_CAPTURE),0-0)
export DMA_AUDIO_SYNC_CLOCK          ?= 1
export AUDIO_RESAMPLE                ?= 1
ifeq ($(DMA_AUDIO_TDM_CFG),1)
export DMA_AUDIO_48K                 ?= 1
export DMA_AUDIO_16BIT               ?= 1
export DMA_AUDIO_8CH                 ?= 1
$(info TDM CFG1 48K, 16bit, 8ch for Rx, 48K, 16bit, 8ch for Tx)
else ifeq ($(DMA_AUDIO_TDM_CFG),2)
export DMA_AUDIO_48K                 ?= 1
export DMA_AUDIO_32BIT               ?= 1
export DMA_AUDIO_8CH                 ?= 1
$(info TDM CFG2 48K, 32bit, 8ch for Rx, 48K, 32bit, 8ch for Tx)
else ifeq ($(DMA_AUDIO_TDM_CFG),3)
export DMA_AUDIO_48K                 ?= 1
export DMA_AUDIO_16BIT               ?= 1
export DMA_AUDIO_8CH                 ?= 1
export DMA_AUDIO_PLAY_CHAN_NUM       ?= 4
export DMA_AUDIO_PLAY_32BIT          ?= 1
$(info TDM CFG3 48K, 16bit, 8ch for Rx, 48K, 32bit, 4ch for Tx)
else ifeq ($(DMA_AUDIO_TDM_CFG),4)
export DMA_AUDIO_48K                 ?= 1
export DMA_AUDIO_32BIT               ?= 1
export DMA_AUDIO_4CH                 ?= 1
$(info TDM CFG4 48K, 32bit, 4ch for Rx, 48K, 32bit, 4ch for Tx)
else ifeq ($(DMA_AUDIO_TDM_CFG),5)
export DMA_AUDIO_96K                 ?= 1
export DMA_AUDIO_24BIT               ?= 1
export DMA_AUDIO_4CH                 ?= 1
$(info TDM CFG5 96K, 24bit, 4ch for Rx, 96K, 24bit, 4ch for Tx)
else
export DMA_AUDIO_48K                 ?= 1
export DMA_AUDIO_16BIT               ?= 1
export DMA_AUDIO_2CH                 ?= 1
$(info TDM CFGx 48K, 16bit, 2ch for Rx, 48K, 16bit, 2ch for Tx)
endif

else # !TDM
# DMA AUDIO SAMPLE RATE OPTION #
#export DMA_AUDIO_8K                  ?= 1
#export DMA_AUDIO_16K                 ?= 1
#export DMA_AUDIO_32K                 ?= 1
#export DMA_AUDIO_96K                 ?= 1
#export DMA_AUDIO_8P463K              ?= 1
#export DMA_AUDIO_16P927K             ?= 1
#export DMA_AUDIO_50P781K             ?= 1
export DMA_AUDIO_101P562K            ?= 1
#export DMA_AUDIO_48K                 ?= 1

# DMA AUDIO SAMPLE BIT OPTION #
#export DMA_AUDIO_16BIT               ?= 1
export DMA_AUDIO_32BIT               ?= 1
# export DMA_AUDIO_24BIT               ?= 1

# DMA AUDIO ADC SAMPLE CHANNEL OPTION #
export DMA_AUDIO_1CH                 ?= 1
#export DMA_AUDIO_3CH                 ?= 1
#export DMA_AUDIO_4CH                 ?= 1
# export DMA_AUDIO_2CH                 ?= 1
endif

ifeq ($(DMA_RPC_SVR),1)
#-----------------------------------------
# DMA AUDIO RPC SERVER CONFIG
#-----------------------------------------
export DMA_RPC_SVR                   ?= 1
export DAUD_DEBUG                    ?= 0
export DAUD_WARNING                  ?= 0
ifeq ($(AUDIO_RESAMPLE),1)
ifeq ($(DMA_AUDIO_101P562K),1)
export DMA_AUDIO_SYNC_CLOCK          ?= 0
else
export DMA_AUDIO_SYNC_CLOCK          ?= 1
endif
endif

# DMA AUDIO DEBUG OPTION #
export DMA_AUDIO_MIPS_STAT           ?= 0
export DMA_AUDIO_MIPS_STAT_IMM       ?= 0
export DMA_AUDIO_SYNC_DEBUG_VERBOSE  ?= 1
else
#-----------------------------------------
# DMA AUDIO RPC CLIENT CONFIG
#-----------------------------------------
ifeq ($(DMA_RPC_SVR_CORE),M55)
ifeq ($(NOAPP),1)
export HWTEST                   ?= 1
export DSP_M55_TEST             ?= 1
export DMA_AUDIO_TEST           ?= 1
endif # NOAPP
export CHIP_SUBSYS              ?= bth
export DSP_M55                  ?= 1
export BTH_CODEC_I2C_SLAVE      ?= 1
endif # M55

ifeq ($(DMA_RPC_SVR_CORE),M55C1)
ifeq ($(NOAPP),1)
export HWTEST                   ?= 1
export DSP_M55C1_TEST           ?= 1
export DMA_AUDIO_TEST           ?= 1
endif # NOAPP
export CHIP_SUBSYS              ?= bth
export DSP_M55C1                ?= 1
export BTH_CODEC_I2C_SLAVE      ?= 1
endif # M55C1

ifeq ($(DMA_RPC_SVR_CORE),BTH)
ifeq ($(NOAPP),1)
export HWTEST                   ?= 1
export BT_HOST_TEST             ?= 1
export DMA_AUDIO_TEST           ?= 1
endif # NOAPP
endif # BTH

#export MCU_I2C_SLAVE            ?= 1
export AUDIO_OUTPUT_DAC2        ?= 1
export AUDIO_OUTPUT_DAC3        ?= 1
export CODEC_SW_SYNC            ?= 1
export CODEC_ADC1_DSF           ?= 1
export CODEC_ADC2_DSF           ?= 1
export CODEC_ADC3_DSF           ?= 1
export CODEC_DYN_SEL_DMA_ACK    ?= 1
export DMA_RPC_CLI              ?= 1
ifneq ($(DMA_AUDIO_USE_TDM0_SLAVE)-$(DMA_AUDIO_USE_TDM1_SLAVE),0-0)
ifeq ($(DMA_AUDIO_USE_TDM0_SLAVE),1)
export I2S0_IOMUX_INDEX         ?= 45
endif
export AF_DEVICE_TDM            ?= 1
export CODEC_TIMER              := 1
export CODEC_WITH_ADC2          ?= 1
export CODEC_WITH_ADC3          ?= 1
export CODEC_WITH_DAC3          ?= 1
endif # TDM
endif
endif # DMA_AUDIO_APP

