cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

I2S_AUDIO_COMP_USB_SYNC ?= 1
ifeq ($(I2S_AUDIO_COMP_USB_SYNC),1)
obj-y += ../../../platform/drivers/usb/usb_dev/src/usb_audio_sync.c
obj-y += ../../anc_usb/safe_queue.c
endif

ccflags-y += -Itests/codec_vad/i2s_audio \
	-Itests/anc_usb \
	-Iplatform/drivers/usb/usb_dev/inc \
	-Iservices/audioflinger \
	-Iplatform/hal \
	-Iutils/hwtimer_list \
	-Iplatform/drivers/ana

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(AUDIO_ANC_FB_MC), 1)
ccflags-y += -DAUDIO_ANC_FB_MC
ccflags-y += $(CODEC_DSP_INCLUDES) \
	-Iservices/nv_section/aud_section \
	-Iservices/nv_section/include \

endif

ifeq ($(I2S_AUDIO_OPEN_AF),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_OPEN_AF
endif

ifeq ($(I2S_AUDIO_KEY_ON),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_KEY_ON
endif

ifeq ($(I2S_AUDIO_DN_STREAM_TST),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_DN_STERAM_TST
endif

ifeq ($(I2S_AUDIO_UP_STREAM_TST),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_UP_STERAM_TST
endif

ifeq ($(I2S_AUDIO_ADDA_LOOP_TST),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_ADDA_LOOP_TST
ifeq ($(I2S_AUDIO_ADDA_LOOP_SPK_MUTE),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_ADDA_LOOP_SPK_MUTE
endif
ifeq ($(I2S_AUDIO_ADDA_LOOP_SPK_1K),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_ADDA_LOOP_SPK_1K
endif
endif

ifeq ($(I2S_AUDIO_RXTX_LOOP_TST),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_RXTX_LOOP_TST
endif

ifeq ($(I2S_AUDIO_CALL_INIT_ON),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_CALL_INIT_ON
endif

ifeq ($(I2S_AUDIO_PLAY_INIT_ON),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_PLAY_INIT_ON
endif

ifeq ($(I2S_AUDIO_RECORD_INIT_ON),1)
CFLAGS_i2s_audio.o += -DI2S_AUDIO_RECORD_INIT_ON
endif

ifeq ($(I2S_AUDIO_APP),1)
ccflags-y += -DI2S_AUDIO_APP
endif

CODEC_I2S_SYNC ?= 1
ifeq ($(CODEC_I2S_SYNC),1)
ccflags-y +=-DCODEC_I2S_SYNC
endif
ifeq ($(CODEC_SW_SYNC),1)
ccflags-y +=-DCODEC_SW_SYNC
endif
ifeq ($(I2S_AUDIO_NO_RS_CHECK),1)
ccflags-y +=-DI2S_AUDIO_NO_RS_CHECK
endif
ifeq ($(AUD_WAVE_EN),1)
ccflags-y += -DAUD_WAVE_EN
endif

ifeq ($(TUNE_ANC_BY_I2S),1)
I2S_AUDIO_TDM_SLAVE	?= 1
I2S_AUDIO_48K		?= 1
I2S_AUDIO_DAC_32BIT ?= 1
I2S_AUDIO_ADC_32BIT ?= 1
I2S_AUDIO_ADC_4CH	?= 1
I2S_AUDIO_DAC_2CH	?= 1
I2S_AUDIO_DYN_CFG	?= 0
ccflags-y += -DTUNE_ANC_BY_I2S -DANC_PROD_TEST
endif

ifeq ($(I2S_AUDIO_I2S_MASTER),1)
ccflags-y += -DI2S_AUDIO_I2S_MASTER
else ifeq ($(I2S_AUDIO_I2S_SLAVE),1)
ccflags-y += -DI2S_AUDIO_I2S_SLAVE
else ifeq ($(I2S_AUDIO_TDM_SLAVE),1)
ccflags-y += -DI2S_AUDIO_TDM_SLAVE
else ifeq ($(I2S_AUDIO_TDM_MASTER),1)
ccflags-y += -DI2S_AUDIO_TDM_MASTER
endif

ifeq ($(I2S_AUDIO_192K),1)
ccflags-y += -DI2S_AUDIO_192K
else ifeq ($(I2S_AUDIO_96K),1)
ccflags-y += -DI2S_AUDIO_96K
else ifeq ($(I2S_AUDIO_48K),1)
ccflags-y += -DI2S_AUDIO_48K
else ifeq ($(I2S_AUDIO_32K),1)
ccflags-y += -DI2S_AUDIO_32K
else ifeq ($(I2S_AUDIO_24K),1)
ccflags-y += -DI2S_AUDIO_24K
else ifeq ($(I2S_AUDIO_16K),1)
ccflags-y += -DI2S_AUDIO_16K
else ifeq ($(I2S_AUDIO_8K),1)
ccflags-y += -DI2S_AUDIO_8K
endif

ifeq ($(I2S_AUDIO_DAC_32BIT),1)
ccflags-y += -DI2S_AUDIO_DAC_32BIT
else ifeq ($(I2S_AUDIO_DAC_24BIT),1)
ccflags-y += -DI2S_AUDIO_DAC_24BIT
else ifeq ($(I2S_AUDIO_DAC_16BIT),1)
ccflags-y += -DI2S_AUDIO_DAC_16BIT
else ifeq ($(I2S_AUDIO_DAC_8BIT),1)
ccflags-y += -DI2S_AUDIO_DAC_8BIT
endif

ifeq ($(I2S_AUDIO_ADC_32BIT),1)
ccflags-y += -DI2S_AUDIO_ADC_32BIT
else ifeq ($(I2S_AUDIO_ADC_24BIT),1)
ccflags-y += -DI2S_AUDIO_ADC_24BIT
else ifeq ($(I2S_AUDIO_ADC_16BIT),1)
ccflags-y += -DI2S_AUDIO_ADC_16BIT
else ifeq ($(I2S_AUDIO_ADC_8BIT),1)
ccflags-y += -DI2S_AUDIO_ADC_8BIT
endif

ifeq ($(I2S_AUDIO_8CH),1)
ccflags-y += -DI2S_AUDIO_8CH
else ifeq ($(I2S_AUDIO_4CH),1)
ccflags-y += -DI2S_AUDIO_4CH
else ifeq ($(I2S_AUDIO_2CH),1)
ccflags-y += -DI2S_AUDIO_2CH
endif

ifeq ($(I2S_AUDIO_ADC_4CH),1)
ccflags-y += -DI2S_AUDIO_ADC_4CH
else ifeq ($(I2S_AUDIO_ADC_3CH),1)
ccflags-y += -DI2S_AUDIO_ADC_3CH
else ifeq ($(I2S_AUDIO_ADC_2CH),1)
ccflags-y += -DI2S_AUDIO_ADC_2CH
else ifeq ($(I2S_AUDIO_ADC_2CH_ECMIC),1)
ccflags-y += -DI2S_AUDIO_ADC_2CH_ECMIC
else ifeq ($(I2S_AUDIO_ADC_1CH),1)
ccflags-y += -DI2S_AUDIO_ADC_1CH
endif

ifeq ($(I2S_AUDIO_DAC_1CH),1)
ccflags-y += -DI2S_AUDIO_DAC_1CH
else
ccflags-y += -DI2S_AUDIO_DAC_2CH
endif

ifeq ($(I2S_AUDIO_PROD_TEST),1)
ccflags-y += -DI2S_AUDIO_PROD_TEST
I2S_AUDIO_SEND_CONST := 1
I2S_AUDIO_DYN_CFG    := 0
endif

ifeq ($(I2S_AUDIO_DYN_CFG),1)
ccflags-y += -DI2S_AUDIO_DYN_CFG
endif

ifeq ($(I2S_AUDIO_SEND_CONST),1)
ccflags-y += -DI2S_AUDIO_SEND_CONST
ifneq ($(I2S_AUDIO_CONST_DATA_L),)
ccflags-y += -DI2S_AUDIO_CONST_DATA_L=$(I2S_AUDIO_CONST_DATA_L)
endif
ifneq ($(I2S_AUDIO_CONST_DATA_R),)
ccflags-y += -DI2S_AUDIO_CONST_DATA_R=$(I2S_AUDIO_CONST_DATA_R)
endif
endif

