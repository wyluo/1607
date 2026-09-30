cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := app_mcpp_algo.c app_mcpp_algo_demo.c

ifneq ($(MCPP_SPEECH_ALGO),)
_mcpp_hifi_suffix := $(if $(filter bes,$(MCPP_SPEECH_ALGO)),$(if $(filter HIFI,$(APP_MCPP_CLI)),_hifi))
obj_c += app_mcpp_algo_call_$(MCPP_SPEECH_ALGO)$(_mcpp_hifi_suffix).c
endif

ifneq ($(MCPP_AUDIO_ALGO),)
obj_c += app_mcpp_algo_audio_$(MCPP_AUDIO_ALGO).c
endif

ifeq ($(MCPP_KWS_ALGO),1)
obj_c += app_mcpp_algo_kws.c
endif

ifeq ($(VOICE_ASSIST_FIR_LMS_ENABLED),1)
obj_c += app_mcpp_algo_voice_assist.c
endif

ifeq ($(VOICE_ASSIST_ASC_ENABLED),1)
obj_c += app_mcpp_algo_voice_assist_asc.c
endif

ifeq ($(USB_AUDIO_SPEECH),1)
obj_c += app_mcpp_algo_usb_audio.c
endif

obj-y := $(obj_c:.c=.o)

ifeq ($(DEMO_MODEL_TEST),1)
obj-y += demo_model_lib/
endif

ifeq ($(APP_MCPP_CLI),HIFI)
subdir-ccflags-y += -Iplatform/hal \
                    -Iapps/common \
                    -Iapps/anc/inc \
                    -Iservices/multimedia/speech/inc \
                    -Iservices/multimedia/speech/src/process/common/inc \
                    $(AUDIO_ALGORITHMS_INCLUDES) \
                    -Iplatform/hifi/include/ \
                    -Iutils/heap \
                    -Iutils/kfifo \
                    -Iutils/stream_mcps \
                    $(NN_INCLUDES) \
                    -Iservices/norflash_api \
                    -Iservices/mcpp \
                    -Iservices/app_utils \
                    -Iservices/audio_dump/include
else
subdir-ccflags-y += -Iplatform/hal \
                    -Iapps/common \
                    -Iapps/anc/inc \
                    -Iapps/audioplayers \
                    $(AUDIO_ALGORITHMS_INCLUDES) \
                    -Iplatform/hifi/include/ \
                    -Iutils/heap \
                    -Iutils/kfifo \
                    -Iutils/simo_fifo \
                    -Iutils/stream_mcps \
                    $(NN_INCLUDES) \
                    -Iservices/mcpp \
                    -Iservices/audio_dump/include \
                    -Iservices/nv_section/aud_section \
                    -Iservices/nv_section/include \
                    -Iservices/mcx \
                    -Iapps/anc_assist/inc\
                    -Iapps/voice_assist/inc \
                    -Iapps/anc_assist/src/assist \
                    $(CODEC_DSP_INCLUDES)
endif

