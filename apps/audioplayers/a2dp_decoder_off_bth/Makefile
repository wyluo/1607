cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := a2dp_decoder_cc_common.o
obj-y += a2dp_decoder_cc_off_bth.o

obj-y += a2dp_decoder_cc_sbc.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_cc_sbc.o += -O3
endif

ifeq ($(AUDIO_SWITCH_ENABLED), 1)
ccflags-y += -DAUDIO_SWITCH_ENABLED
ccflags-y += -A2DP_DECODER_CC_PCM_MTU_LIMITER=20
endif

ifeq ($(A2DP_AAC_ON),1)
obj-y += a2dp_decoder_cc_aac.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_cc_aac.o += -O3
endif
endif

ifeq ($(A2DP_AUDIO_STEREO_MIX_CTRL),1)
CFLAGS_a2dp_decoder_cc_aac.o += -DA2DP_AUDIO_STEREO_MIX_CTRL
endif

ifeq ($(A2DP_SCALABLE_ON),1)
obj-y += a2dp_decoder_cc_scalable.o
ifeq ($(OPT_LEVEL),)
CFLAGS_a2dp_decoder_cc_scalable.o += -O3
endif
SCALABLE_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/scalable
else
SCALABLE_INCLUDES =
endif

ifeq ($(A2DP_LDAC_ON),1)
obj-y += a2dp_decoder_cc_ldac.o
CFLAGS_a2dp_decoder_cc_ldac.o += -O3
LDAC_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/ldac/inc
else
LDAC_INCLUDES =
endif

ifeq ($(A2DP_LHDC_ON),1)
obj-y += a2dp_decoder_cc_lhdc.o
CFLAGS_a2dp_decoder_cc_lhdc.o += -O3
LHDC_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/liblhdc-dec/inc
else
LHDC_INCLUDES =
endif

ifeq ($(A2DP_LHDCV5_ON),1)
obj-y += a2dp_decoder_cc_lhdcv5.o
CFLAGS_a2dp_decoder_cc_lhdcv5.o += -O3
LHDC_INCLUDES =  \
    -Ithirdparty/audio_codec_lib/liblhdcv5-dec/inc
else
LHDC_INCLUDES =
endif

ifeq ($(A2DP_MIHC_ON),1)
obj-y += a2dp_decoder_cc_mihc.o
MIHC_INCLUDES =  \
	-Ithirdparty/audio_codec_lib/libmihc-dec/inc
else
MIHC_INCLUDES =
endif

ifeq ($(AUDIO_ALGO_DSP),1)
subdir-ccflags-y += \
    -Iservices/audio_algo_dsp
endif

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/bt_app \
    -Iservices/fs/fat \
    -Iservices/fs/sd \
    -Iservices/fs/fat/ChaN \
    -Iservices/overlay \
    -Iservices/resources \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iservices/nv_section/factory_section \
    -Iservices/nv_section/fpga_section \
    -Iplatform/drivers/uarthci \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/bt \
    -Iutils/cqueue \
    -Iutils/heap \
    -Iservices/audioflinger \
    -Iservices/audio_dump/include \
    -Iutils/lockcqueue \
    -Iapps/key \
    -Iapps/main \
    -Iapps/common \
    -Iapps/audioplayers \
    -Iapps/audioplayers/a2dp_decoder \
    -Iapps/anc/inc \
    -Iapps/factory \
    -Iservices/interconnection/green \
    -Iutils/hwtimer_list \
    -Ithirdparty/audio_codec_lib/liblhdc-dec/inc \
    -Iservices/nv_section/log_section \
    -Iservices/ai_voice/manager \
    -Iservices/app_ai/inc \
    -Iapps/battery/ \
    -Iutils/crc \
    -Iutils/rom_utils \
    -Iservices/bt_app/a2dp_codecs/include \
    -Iservices/ota \
    -Iservices/audioflinger \
    -Iutils/list \
    -Iapps/bt_sync \
    -Iservices/audio_manager \
    -Iapps/app_rpc	\
    -Iapps/app_rpc/rpc_m55_dsp \
    -Iapps/app_rpc/rpc_bth_dsp \
    -Iapps/cross_core_common \
    $(SCALABLE_INCLUDES) \
    $(LDAC_INCLUDES) \
    $(LHDC_INCLUDES) \
    $(MIHC_INCLUDES) \
    $(SMF_DEFINES)

ccflags-y += -Iapps/dsp_m55

ccflags-y += $(SCALABLE_INCLUDES)
