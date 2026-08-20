
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_c := $(filter-out audio_process_tuning.c, $(obj_c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
	$(CODEC_DSP_INCLUDES) \
	-Iplatform/drivers/bt \
	-Iservices/bt_app/a2dp_codecs/include \
	-Iutils/cqueue \
	-Iutils/crc \
	-Iapps/anc/inc \
	-Iservices/norflash_api \
	-Iapps/earbuds/conn \
	-Iapps/key \
	-Iutils/kfifo \
	-Iapps/anc/src \
	-Iapps/anc_assist/inc \
	-Ithirdparty/AWECore/Include \
	-Iapps/anc_assist/src \
	-Iapps/key \
	-Iapps/earbuds/conn \
	-Ithirdparty/AWECore \
	-Iutils/stream_mcps \
	-Iapps/audioplayers \
	-Iservices/bt_app \
	-Iapps/anc_assist/inc \
	-Iapps/voice_assist/inc \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/nv_section/aud_section \
	-Iservices/nv_section/include \
	-Iservices/hw_dsp/inc \
	-Iservices/audio_dump/include \
	-Iservices/audioflinger \
	-Iservices/mcpp \
	-Iservices/audio_manager/inc \
	-Iutils/kfifo \
	-Iutils/heap \
	$(CMSIS_DSP_INCLUDE) \
	-Iapps/audioplayers/a2dp_decoder \
	-Iapps/common \
	-Iservices/audio_bt \
	-Iapps/voice_assist/inc \
	$(AUDIO_ALGORITHMS_INCLUDES)

subdir-ccflags-y += \
    -Iservices/audio_manager

ifeq ($(HW_FIR_EQ_PROCESS),1)
ccflags-y += -D__HW_FIR_EQ_PROCESS__
endif

ifeq ($(HW_IIR_EQ_PROCESS),1)
ccflags-y += -D__HW_IIR_EQ_PROCESS__
endif

ifeq ($(SW_IIR_EQ_PROCESS),1)
ccflags-y += -D__SW_IIR_EQ_PROCESS__
endif

ifeq ($(AUDIO_VOL_CTRL_EQ),1)
ccflags-y  += -DAUDIO_VOL_CTRL_EQ
endif

ifeq ($(AUDIO_DRC),1)
ccflags-y += -D__AUDIO_DRC__
endif

ifeq ($(AUDIO_LIMITER),1)
ccflags-y += -D__AUDIO_LIMITER__
endif

ifeq ($(AUDIO_ADAPTIVE_VOLUME),1)
ccflags-y += -D__AUDIO_ADAPTIVE_VOLUME__
endif

ifeq ($(AUDIO_REVERB),1)
ccflags-y += -D__AUDIO_REVERB__
endif

ifeq ($(AUDIO_BASS_ENHANCER),1)
ccflags-y += -D__AUDIO_BASS_ENHANCER__
endif

ifeq ($(AUDIO_DYNAMIC_BOOST),1)
ccflags-y += -D__AUDIO_DYNAMIC_BOOST__
endif

ifeq ($(AUDIO_DYNAMIC_EQ),1)
ccflags-y += -D__AUDIO_DYNAMIC_EQ__
endif

ifeq ($(AUDIO_RESAMPLE),1)
ccflags-y += -D__AUDIO_RESAMPLE__
endif

ifeq ($(HW_DAC_DRC),1)
ccflags-y += -D__HW_DAC_DRC__
endif

ifeq ($(AUDIO_ADJ_EQ),1)
ccflags-y += -D__AUDIO_ADJ_EQ__
endif

ifeq ($(AUDIO_ADJ_EQ_REV),1)
ccflags-y += -D__AUDIO_ADJ_EQ_REV__
endif

ifeq ($(HW_DAC_IIR_EQ_PROCESS),1)
ccflags-y += -D__HW_DAC_IIR_EQ_PROCESS__
ifneq ($(filter best2300p best1400 best3001 best2300 best2000 best1000,$(CHIP)),)
ifneq ($(CHIP_SUBTYPE),best1402)
ifeq ($(ANC_APP),1)
$(error "error: ANC and Hardware codec iir can't be used in the same")
endif
endif
endif
endif

ifeq ($(HW_DAC_IIR_LIMITER),1)
  ifneq ($(HW_DAC_IIR_EQ_PROCESS),1)
    $(error HW_DAC_IIR_LIMITER=1 requires HW_DAC_IIR_EQ_PROCESS=1)
  endif
  ccflags-y += -D__HW_DAC_IIR_LIMITER__
endif

ifeq ($(FIR_HIGHSPEED),1)
ccflags-y += -DFIR_HIGHSPEED
endif

ifneq ($(PC_CMD_UART_ID),)
CFLAGS_audio_process.o += -DPC_CMD_UART_ID=$(PC_CMD_UART_ID)
CFLAGS_audio_process.o += -DAUDIO_EQ_TUNING
endif

ifeq ($(AUDIO_SECTION_ENABLE), 1)
CFLAGS_audio_cfg.o += -DAUDIO_CFG_SECTION_ENABLED
endif

ifeq ($(TOTA_EQ_TUNING), 1)
CFLAGS_audio_process.o += -DTOTA_EQ_TUNING
CFLAGS_audio_process.o += -DAUDIO_EQ_TUNING
endif

ifeq ($(USB_EQ_TUNING), 1)
ccflags-y += -DUSB_EQ_TUNING
ccflags-y += -DAUDIO_EQ_TUNING
endif

ifeq ($(USB_AUDIO_APP), 1)
ccflags-y += -DUSB_AUDIO_APP
endif

ifeq ($(AUDIO_ADAPTIVE_IIR_EQ),1)
ccflags-y += -DAUDIO_ADAPTIVE_IIR_EQ
ccflags-y += -DAUDIO_ADAPTIVE_EQ
endif

ifeq ($(AUDIO_ADAPTIVE_FIR_EQ),1)
ccflags-y += -DAUDIO_ADAPTIVE_FIR_EQ
ccflags-y += -DAUDIO_ADAPTIVE_EQ
endif

ifeq ($(AUDIO_EQ_MC),1)
ccflags-y += -DAUDIO_EQ_MC
endif

ifeq ($(SPEECH_LIB),1)
CFLAGS_audio_spectrum.o += -DSPEECH_LIB
endif

CFLAGS_audio_spectrum.o += -DUSE_MED_MALLOC

ifeq ($(AUDIO_OUTPUT_SW_GAIN),1)
CFLAGS_audio_process.o += -DAUDIO_OUTPUT_SW_GAIN
endif

ifeq ($(AUDIO_OUTPUT_SW_GAIN_BEFORE_DRC),1)
CFLAGS_audio_process.o += -DAUDIO_OUTPUT_SW_GAIN_BEFORE_DRC
endif

ifeq ($(AUDIO_CUSTOM_EQ),1)
ccflags-y += -DAUDIO_CUSTOM_EQ
endif

ifeq ($(APP_DEBUG_TOOL), TOTA)
CFLAGS_audio_process.o += -DAPP_DEBUG_TOOL_TOTA
endif
