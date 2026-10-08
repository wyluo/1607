
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := a2dp_decoder.o

ifneq ($(A2DP_SMF),1)
obj-y += a2dp_decoder_sbc.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_sbc.o += -O3
endif

ifeq ($(A2DP_AAC_ON),1)
obj-y += a2dp_decoder_aac_lc.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_aac_lc.o += -O3
endif
AAC_INCLUDES =  \
	$(SMF_DEFINES)
else
AAC_INCLUDES =
endif

ifeq ($(A2DP_SCALABLE_ON),1)
obj-y += a2dp_decoder_scalable.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_scalable.o += -O3
endif
SCALABLE_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/scalable
else
SCALABLE_INCLUDES =
endif

ifeq ($(A2DP_LHDC_ON),1)
obj-y += a2dp_decoder_lhdc.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_lhdc.o += -O3
endif
LHDC_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/liblhdc-dec/inc
else
LHDC_INCLUDES =
endif

ifeq ($(A2DP_LHDCV5_ON),1)
obj-y += a2dp_decoder_lhdcv5.o
CFLAGS_a2dp_decoder_lhdcv5.o += -O3
LHDC_INCLUDES +=  \
	-Ithirdparty/audio_codec_lib/liblhdcv5-dec/inc
endif

ifeq ($(A2DP_LDAC_ON),1)
obj-y += a2dp_decoder_ldac.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_ldac.o += -O3
endif
LDAC_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/ldac/inc
else
LDAC_INCLUDES =
endif

ifeq ($(A2DP_LC3_ON),1)
obj-y += a2dp_decoder_lc3.o
ifeq ($(OPT_LEVEL),)
#CFLAGS_a2dp_decoder_lc3.o += -O3
endif
LC3_INCLUDES = 
else
LC3_INCLUDES =
endif

ifeq ($(A2DP_MIHC_ON),1)
obj-y += a2dp_decoder_mihc.o
MIHC_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/libmihc-dec/inc
else
MIHC_INCLUDES =
endif

else
obj-y += a2dp_decoder_smf.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_smf.o += -O3
endif
SMF_INCLUDES :=
SMF_INCLUDES += $(SMF_DEFINES)
SMF_INCLUDES += -DA2DP_SMF=1
endif

ccflags-y := \
	$(AAC_INCLUDES) \
	$(SCALABLE_INCLUDES) \
	$(LHDC_INCLUDES) \
	$(LDAC_INCLUDES) \
	$(LC3_INCLUDES) \
	$(SMF_INCLUDES) \
	$(MIHC_INCLUDES) \
	-Iservices/audio_bt \
	-Iservices/audio_process \
	-Iservices/app_ai/inc \
	-Iservices/resources \
	-Iservices/bt_app \
	-Iservices/bt_app/a2dp_codecs/include \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iservices/bes_bth/bt/bt_app/ \
	-Iplatform/drivers/uarthci \
	-Iutils/cqueue \
	-Iservices/audio_dump/include \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	$(CODEC_DSP_INCLUDES) \
	-Iservices/nv_section/aud_section \
	-Iservices/nv_section/include \
	-Iservices/overlay \
	-Iservices/norflash_api \
	-Iservices/nv_section/log_section \
	-Iapps/main \
	-Iapps/audioplayers/rbplay/ \
	-Iapps/audioplayers/a2dp_decoder \
	-Iutils/list \
	-Iutils/heap \
	-Iutils/hsm \
	-Iplatform/drivers/ana \
	-Iapps/app_test/apptester \
	-Iapps/earbuds/conn \
	-Iapps/key  \
	-Iplatform/drivers/bt \
	-Iutils/crc \
	-Iservices/ai_voice/audio \
	-Iservices/ai_voice/protocol/bixbyvoice \
	-Iservices/ai_voice/protocol/bixbyvoice/bixbyvoice_manager \
	-Iapps/dsp_m55 \
	-Iapps/cross_core_common \
	-Iservices/audio_manager \
	-Iapps/dsp_m55 \
	-Iapps/app_rpc/rpc_m55_dsp \
	-Iapps/dsp_hifi4 \
	-Iapps/app_rpc \
	-Iapps/app_rpc/rpc_bth_dsp \
	-Ithirdparty/lib/audio_codec/inc \
	-Iservices/audio_manager/inc \
	$(SMF_DEFINES)

ifeq ($(AUDIO_SWITCH_ENABLED), 1)
ccflags-y += -DAUDIO_SWITCH_ENABLED
ccflags-y += -Imultimedia/tools/
endif

export A2DP_USE_DLIST ?= 1
ifeq ($(A2DP_USE_DLIST), 1)
ccflags-y += -DA2DP_USE_DLIST
endif

ifeq ($(A2DP_DECODER_CROSS_CORE),1)
obj-y += a2dp_decoder_cc_bth.o
ccflags-y += \
    -Iapps/audioplayers/a2dp_decoder_off_bth

CFLAGS_a2dp_decoder.o += -DA2DP_DECODER_CROSS_CORE
endif

ifeq ($(A2DP_LHDC_ON),1)
ccflags-y += -I$(BLUETOOTH_STACK_DIR_PATH)/bt_if/lhdc_license
endif

ifeq ($(A2DP_LHDCV5_ON),1)
ccflags-y += -I$(BLUETOOTH_STACK_DIR_PATH)/bt_if/lhdc_license
endif

ifeq ($(A2DP_CP_ACCEL),1)
obj-y += a2dp_decoder_cp.o
ccflags-y += -Iplatform/drivers/cp_accel
endif

ifeq ($(A2DP_TRACE_CP_ACCEL),1)
ccflags-y += -DA2DP_TRACE_CP_ACCEL
endif

ifeq ($(A2DP_TRACE_DEC_TIME),1)
ccflags-y += -DA2DP_TRACE_DEC_TIME
endif

ifeq ($(A2DP_TRACE_CP_DEC_TIME),1)
ccflags-y += -DA2DP_TRACE_CP_DEC_TIME
endif

ifeq ($(A2DP_HEAP_DEBUG),1)
CFLAGS_a2dp_decoder.o += -DA2DP_HEAP_DEBUG
endif
ifeq ($(A2DP_CP_HEAP_DEBUG),1)
CFLAGS_a2dp_decoder_cp.o += -DA2DP_CP_HEAP_DEBUG
endif

ifeq ($(BT_DONT_PLAY_MUTE_WHEN_A2DP_STUCK_PATCH),1)
ccflags-y += -DBT_DONT_PLAY_MUTE_WHEN_A2DP_STUCK_PATCH
endif

ifeq ($(PLAYBACK_FORCE_48K),1)
CFLAGS_a2dp_decoder.o += -DPLAYBACK_FORCE_48K
endif

ifeq ($(AUDIO_BASS_ENHANCER),1)
ccflags-y += -D__AUDIO_BASS_ENHANCER__
endif

ifeq ($(A2DP_SBC_PLC_ENABLED),1)
CFLAGS_a2dp_decoder_sbc.o += -DA2DP_SBC_PLC_ENABLED
endif

ifeq ($(A2DP_LDAC_PLC_ENABLED),1)
CFLAGS_a2dp_decoder_ldac.o += -DA2DP_LDAC_PLC_ENABLED
endif

ifeq ($(A2DP_LHDC_PLC_ENABLED),1)
CFLAGS_a2dp_decoder_lhdc.o += -DA2DP_LHDC_PLC_ENABLED
CFLAGS_a2dp_decoder_lhdcv5.o += -DA2DP_LHDC_PLC_ENABLED
endif

ifeq ($(A2DP_AAC_PLC_ENABLED),1)
CFLAGS_a2dp_decoder_aac_lc.o += -DA2DP_AAC_PLC_ENABLED
endif

ifeq ($(A2DP_LDAC_STORE_FRAMES_NO_CHECK),1)
CFLAGS_a2dp_decoder_ldac.o += -DA2DP_LDAC_STORE_FRAMES_NO_CHECK
endif

ifeq ($(AUDIO_REVERB),1)
ccflags-y += -D__AUDIO_REVERB__
endif

ifeq ($(A2DP_AUDIO_STEREO_MIX_CTRL),1)
CFLAGS_a2dp_decoder.o += -DA2DP_AUDIO_STEREO_MIX_CTRL
ccflags-y += $(CMSIS_DSP_INCLUDE)
endif

ifneq ($(CROSS_CORE_HEAP_SIZE),)
CFLAGS_a2dp_decoder_cc_bth.o += -DCROSS_CORE_HEAP_SIZE=$(CROSS_CORE_HEAP_SIZE)
endif

ifeq ($(XPLAY_DUMP_DATA_SUPPORT), 1)
ccflags-y += -DXPLAY_DUMP_DATA_SUPPORT
ccflags-y += -Inet/net_music/xplay/v1/src/dump
ccflags-y += -Inet/net_music/xplay/framework/xplay/src/dump
endif
