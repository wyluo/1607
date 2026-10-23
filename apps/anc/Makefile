
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

ifeq ($(ANC_APP),1)
CFLAGS_app_anc.o += -DANC_APP
endif

ifeq ($(ANC_FF_ENABLED),1)
CFLAGS_app_anc.o += -DANC_FF_ENABLED
CFLAGS_app_anc_fade.o += -DANC_FF_ENABLED
endif

ifeq ($(ANC_FF1_ENABLED),1)
CFLAGS_app_anc.o += -DANC_FF1_ENABLED
CFLAGS_app_anc_fade.o += -DANC_FF1_ENABLED
endif

ifeq ($(ANC_FF2_ENABLED),1)
CFLAGS_app_anc.o += -DANC_FF2_ENABLED
CFLAGS_app_anc_fade.o += -DANC_FF2_ENABLED
endif

ifeq ($(ANC_FF3_ENABLED),1)
CFLAGS_app_anc.o += -DANC_FF3_ENABLED
CFLAGS_app_anc_fade.o += -DANC_FF3_ENABLED
endif

ifeq ($(ANC_FB_ENABLED),1)
CFLAGS_app_anc.o += -DANC_FB_ENABLED
CFLAGS_app_anc_fade.o += -DANC_FB_ENABLED
endif

ifeq ($(ANC_FB1_ENABLED),1)
CFLAGS_app_anc.o += -DANC_FB1_ENABLED
CFLAGS_app_anc_fade.o += -DANC_FB1_ENABLED
endif

ifeq ($(CHIP_HAS_ANC_HW_GAIN_SMOOTHING),1)
CFLAGS_anc_assist_anc.o += -DANC_HW_GAIN_SMOOTHING
CFLAGS_app_anc_fade.o += -DANC_HW_GAIN_SMOOTHING
endif

ifeq ($(PSAP_APP),1)
CFLAGS_app_anc.o += -DPSAP_APP
endif

ifeq ($(PSAP_SW_APP),1)
subdir-ccflags-y += -Iapps/psap_sw
endif

ifeq ($(PROMPT_CTRL_ANC),1)
CFLAGS_app_prompt_ctrl_anc.o += -DPROMPT_CTRL_ANC
subdir-ccflags-y += -Iapps/psap_sw
else
obj_c := $(filter-out app_prompt_ctrl_anc.c,$(obj_c))
endif

ifeq ($(ANC_PROMPT_CTRL_MUSIC),1)
CFLAGS_app_prompt_ctrl_anc.o += -DANC_PROMPT_CTRL_MUSIC
subdir-ccflags-y += -Iservices/audio_process
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_app_anc.o += -D__AUDIO_RESAMPLE__
endif
ifeq ($(SW_PLAYBACK_RESAMPLE),1)
CFLAGS_app_anc.o += -DSW_PLAYBACK_RESAMPLE
endif
ifeq ($(SW_CAPTURE_RESAMPLE),1)
CFLAGS_app_anc.o += -DSW_CAPTURE_RESAMPLE
endif
ifeq ($(AUDIO_SECTION_SUPPT),1)
CFLAGS_app_anc.o += -D__AUDIO_SECTION_SUPPT__
endif

ifeq ($(ANC_CALIB_WITH_GAIN),1)
CFLAGS_app_anc.o += -DANC_CALIB_WITH_GAIN
endif

ifeq ($(AUDIO_EQ_MC),1)
CFLAGS_app_anc.o += -DAUDIO_EQ_MC
endif

ifneq ($(PC_CMD_UART_ID)$(filter 1,$(TOTA_EQ_TUNING) $(USB_EQ_TUNING)),)
CFLAGS_app_anc.o += -DAUDIO_EQ_TUNING
endif

ifneq ($(ANC_ASSIST_SAMPLE_RATE_MAX),)
CFLAGS_anc_assist_dsp.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
CFLAGS_anc_assist_dsp_heap.o += -DANC_ASSIST_SAMPLE_RATE_MAX=$(ANC_ASSIST_SAMPLE_RATE_MAX)
endif

ifneq ($(VOICE_ASSIST_ALGO_FRAME_CNT),)
CFLAGS_anc_assist_dsp.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
CFLAGS_anc_assist_heap.o += -DVOICE_ASSIST_ALGO_FRAME_CNT=$(VOICE_ASSIST_ALGO_FRAME_CNT)
endif

ifneq ($(VOICE_ASSIST_ALGO_FIFO_CNT),)
CFLAGS_anc_assist_dsp.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
CFLAGS_anc_assist_heap.o += -DVOICE_ASSIST_ALGO_FIFO_CNT=$(VOICE_ASSIST_ALGO_FIFO_CNT)
endif

ifneq ($(ANC_OPEN_DELAY_MS),)
CFLAGS_app_anc.o += -DANC_OPEN_DELAY_MS=$(ANC_OPEN_DELAY_MS)
endif

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
	-Iservices/overlay \
	-Iservices/resources \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    $(CODEC_DSP_INCLUDES) \
	-Iplatform/drivers/uarthci \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/bt \
	-Iutils/cqueue \
	-Iservices/audio_bt \
	-Iservices/audioflinger \
	-Iservices/mcx \
	-Iutils/lockcqueue \
	-Iutils/simo_fifo \
	-Iapps/anc/inc \
	-Iapps/anc_assist/inc \
    -Iapps/anc_assist/src/assist \
	-Iapps/key \
	-Iapps/main \
	-Iapps/common \
	-Iapps/audioplayers \
	-Iapps/factory \
	-Iapps/voice_detector \
	-Iservices/anc/inc \
    -Iservices/nv_section/aud_section \
    -Iservices/nv_section/include   \
    -Iutils/hwtimer_list \
	-Iservices/tota \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iapps/earbuds/conn \
	$(CMSIS_DSP_INCLUDE) \
	-Iservices/audio_dump/include/ \
	-Iservices/audio_manager/inc \
	-Iapps/earbuds/conn \
	-Iapps/dma_polling_algo/inc \
	-Iservices/norflash_api
