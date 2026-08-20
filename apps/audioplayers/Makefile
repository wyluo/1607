
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifneq ($(APP_BT_STREAM_USE_BUF_SIZE),)
KBUILD_CPPFLAGS += -DAPP_BT_STREAM_USE_BUF_SIZE=$(APP_BT_STREAM_USE_BUF_SIZE)
endif

ifeq ($(A2DP_DECODER_VER),2)
obj_cpp := $(filter-out a2dpplay.cpp,$(obj_cpp))
obj_cpp += a2dp_decoder/
endif

ifeq ($(AUDIO_TRIGGER_VER),1)
obj_cpp += audio_trigger/version1/
else ifeq ($(AUDIO_TRIGGER_VER),2)
obj_cpp += audio_trigger/version2/
endif

ifeq ($(A2DP_DECODER_CROSS_CORE),1)
obj_cpp += a2dp_decoder_off_bth/a2dp_decoder_cc_common.o
endif

ifeq ($(A2DP_ENCODER_CROSS_CORE),1)
obj_cpp += a2dp_encoder_cc/
obj_cpp += a2dp_encoder_off_bth/a2dp_encoder_cc_common.o
endif

bt_sco_chain_obj = bt_sco_chain.c bt_sco_chain_cp.c bt_sco_chain_cp_fifo.c bt_sco_chain_thirdparty.c bt_sco_chain_cp_thirdparty.c bt_sco_chain_reframe.c bt_sco_chain_lea_reframe.c
bt_sco_chain_obj += bt_sco_chain_thirdparty_alango.c
bt_sco_chain_obj += bt_sco_chain_thirdparty_soundplus.c bt_sco_chain_cp_soundplus.c
obj_c := $(filter-out $(bt_sco_chain_obj),$(obj_c))

ifeq ($(SPEECH_TX_THIRDPARTY_ALANGO),1)
obj_c += bt_sco_chain_thirdparty_alango.c
else ifeq ($(SPEECH_TX_THIRDPARTY_SNDP),1)
obj_c += bt_sco_chain_thirdparty_soundplus.c
obj_c += bt_sco_chain_cp_soundplus.c
else ifeq ($(SPEECH_TX_THIRDPARTY),1)
obj_c += bt_sco_chain_thirdparty.c
obj_c += bt_sco_chain_cp.c
# obj_c += bt_sco_chain_cp_thirdparty.c
# obj_c += bt_sco_chain_reframe.c
else
obj_c += bt_sco_chain.c
obj_c += bt_sco_chain_cp.c
endif

ifeq ($(GAF_CONVERSATIONAL_STREAM_PROCESS_ENABLE),1)
obj_c += bt_sco_chain_lea_reframe.c
endif

ifeq ($(SCO_CP_ACCEL_FIFO),1)
ifeq ($(findstring bt_sco_chain_cp.c,$(obj_c)),bt_sco_chain_cp.c)
obj_c := $(filter-out bt_sco_chain_cp.c,$(obj_c))
obj_c += bt_sco_chain_cp_fifo.c
endif
endif

ifeq ($(SCO_ADD_CUSTOMER_CODEC),0)
obj_c := $(filter-out bt_sco_codec_xxxx.c,$(obj_c))
endif

ifeq ($(SCO_DMA_SNAPSHOT),1)
obj_cpp := $(filter-out voicebtpcmplay.cpp,$(obj_cpp))
else
obj_cpp := $(filter-out bt_sco_process.cpp,$(obj_cpp))
endif

ifeq ($(RB_CODEC),1)
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)rbplay/*.cpp))
endif

ifeq ($(VOICE_SERVER),1)
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)voice_decoder/*.cpp))
endif

ifeq ($(ONLY_BUILD_SCO_CODEC),1)
obj_codec := bt_sco_chain.c plc_utils.c  bt_sco_codec_msbc.c  bt_sco_codec_cvsd.c
obj_codec_cpp := bt_sco_process.cpp
obj-y := $(obj_codec:.c=.o) $(obj_codec_cpp:.cpp=.o)
else
obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
endif

ifeq ($(OPT_LEVEL),)
CFLAGS_a2dpplay.o += -O3
endif

AAC_INCLUDES =

ccflags-y := \
	$(AAC_INCLUDES) \
	-Iservices/audio_bt \
	-Iservices/audio_manager \
	-Iservices/audio_process \
	-Iservices/bone_sensor \
	-Iservices/resources \
	-Iservices/mcx \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/drivers/uarthci \
	-Iutils/cqueue \
	-Iutils/kfifo \
	-Iutils/mfifo \
	-Iutils/audio_monitor \
	-Iutils/simo_fifo \
	-Iapps/dsp_m55 \
	-Iapps/common \
	-Ithirdparty/userapi \
	-Iservices/nv_section/userdata_section \
	-Iservices/hw_dsp/inc \
	-Iapps/audioplayers \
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
	-Iapps/audioplayers/voice_decoder \
	-Iutils/list \
	-Iutils/heap \
	-Iutils/stream_mcps \
	-Iplatform/drivers/ana \
	-Ithirdparty/audio_codec_lib/scalable/ \
	-Ithirdparty/audio_codec_lib/liblhdc-dec/inc \
	-Iapps/app_test/apptester \
	-Iapps/key  \
	-Iplatform/drivers/bt \
	-Iapps/anc/inc \
	-Iapps/anc/src \
	-Iservices/bt_app/a2dp_codecs/include \
	-Iservices/hw_dsp/inc \
	-Iservices/app_ai/inc\
	$(CMSIS_DSP_INCLUDE) \
	-Iapps/app_rpc/ \
	-Ithirdparty/tflite \
	-Ithirdparty/tflite/tensorflow/lite/micro/src/dtln_denoise/ \
	-Iservices/mcpp \
	-Iapps/app_rpc/rpc_m55_dsp \
	-Iapps/app_rpc/rpc_bth_dsp \
	-Iapps/cross_core_common \
	-Iutils/lockcqueue \
	-Iapps/factory \
	-Iutils/hwtimer_list \
	$(SMF_DEFINES) \
	-Iservices/audio_manager/inc

ifeq ($(AUDIO_TRIGGER_VER),1)
ccflags-y +=   \
		-Iapps/audioplayers/audio_trigger/version1
endif

ifeq ($(ANC_NOISE_TRACKER),1)
ccflags-y += \
	-Ithirdparty/noise_tracker_lib \
	-Ithirdparty/userapi/noise_tracker_app
endif

ifeq ($(ANC_ASSIST_ENABLED),1)
subdir-ccflags-y += \
	-Iapps/anc_assist/inc
endif

ifeq ($(CODEC_DAC_MULTI_VOLUME_TABLE),1)
CFLAGS_bt_sco_stream.o += -DCODEC_DAC_MULTI_VOLUME_TABLE
endif

ifneq ($(VOICE_ASSIST_USE_ADCX),)
CFLAGS_bt_sco_stream.o += -DVOICE_ASSIST_USE_ADCX=$(VOICE_ASSIST_USE_ADCX)
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_bt_sco_stream.o += -D__AUDIO_RESAMPLE__
endif

ifeq ($(SW_PLAYBACK_RESAMPLE),1)
CFLAGS_bt_sco_stream.o += -DSW_PLAYBACK_RESAMPLE
endif

ifeq ($(SW_SCO_RESAMPLE),1)
CFLAGS_bt_sco_stream.o += -DSW_SCO_RESAMPLE
endif

ifeq ($(NO_SCO_RESAMPLE),1)
CFLAGS_bt_sco_stream.o += -DNO_SCO_RESAMPLE
endif

ifeq ($(BT_XTAL_SYNC),1)
CFLAGS_bt_sco_stream.o += -DBT_XTAL_SYNC
endif

ifeq ($(ANC_APP),1)
CFLAGS_bt_sco_stream.o += -DANC_APP
endif

ifeq ($(SPEECH_TX_AEC_CODEC_REF),1)
CFLAGS_bt_sco_stream.o += -DSPEECH_TX_AEC_CODEC_REF
endif

ifeq ($(SPEECH_RX_24BIT),1)
CFLAGS_bt_sco_stream.o += -DSPEECH_RX_24BIT
endif

ifeq ($(ANC_NOISE_TRACKER),1)
CFLAGS_bt_sco_stream.o += -DANC_NOISE_TRACKER
endif

ifneq ($(filter 8000 16000 32000,$(SPEECH_VQE_FIXED_SAMPLE_RATE)),)
CFLAGS_bt_sco_stream.o += -DSPEECH_VQE_FIXED_SAMPLE_RATE=$(SPEECH_VQE_FIXED_SAMPLE_RATE)
endif

ifeq ($(ENABLE_CALCU_CPU_FREQ_LOG),1)
CFLAGS_bt_sco_stream.o += -DENABLE_CALCU_CPU_FREQ_LOG
endif

ifeq ($(ANC_ASSIST_USE_INT_CODEC),1)
CFLAGS_bt_sco_stream.o += -DANC_ASSIST_USE_INT_CODEC
endif

ifeq ($(CALL_BYPASS_SLAVE_TX_PROCESS),1)
CFLAGS_bt_sco_stream.o += -DCALL_BYPASS_SLAVE_TX_PROCESS
endif

ifeq ($(VPU_CFG_ON_SENSOR_HUB),1)
CFLAGS_bt_sco_stream.o += -DVPU_CFG_ON_SENSOR_HUB
endif

ifeq ($(SPEECH_ALGO_DSP_TEST),1)
CFLAGS_bt_sco_stream.o += -DSPEECH_ALGO_DSP_TEST
ccflags-y += -Iservices/speech_algo_dsp_test
endif

ifeq ($(CAPTURE_USE_I2S),1)
CFLAGS_bt_sco_stream.o += -DCAPTURE_USE_I2S
endif

ifeq ($(A2DP_LDAC_ON),1)
ccflags-y += -Ithirdparty/audio_codec_lib/ldac/inc
endif

ifeq ($(A2DP_LHDCV5_ON),1)
ccflags-y += -Ithirdparty/audio_codec_lib/liblhdcv5-dec/inc
endif

ifeq ($(BLE_AUDIO_ENABLED),1)
ccflags-y += \
    -Iservices/audio_manager
endif

ifeq ($(A2DP_CP_ACCEL),1)
ccflags-y += -Iplatform/drivers/cp_accel
else ifeq ($(SCO_CP_ACCEL),1)
ccflags-y += -Iplatform/drivers/cp_accel
endif

ifeq ($(APP_TEST_AUDIO),1)
CFLAGS_app_audio.o += -DAPP_TEST_AUDIO
endif

ifeq ($(AUDIO_RESAMPLE),1)
CFLAGS_a2dpplay.o += -D__AUDIO_RESAMPLE__
CFLAGS_voicebtpcmplay.o += -D__AUDIO_RESAMPLE__
CFLAGS_bt_sco_process.o += -D__AUDIO_RESAMPLE__
CFLAGS_bt_sco_chain.o += -D__AUDIO_RESAMPLE__
endif

ifeq ($(SW_PLAYBACK_RESAMPLE),1)
CFLAGS_a2dpplay.o += -DSW_PLAYBACK_RESAMPLE
endif

ifeq ($(RESAMPLE_ANY_SAMPLE_RATE),1)
CFLAGS_a2dpplay.o += -DRESAMPLE_ANY_SAMPLE_RATE
endif

ifeq ($(SW_SCO_RESAMPLE),1)
CFLAGS_voicebtpcmplay.o += -DSW_SCO_RESAMPLE
CFLAGS_bt_sco_process.o += -DSW_SCO_RESAMPLE
endif

ifeq ($(SPEECH_TX_THIRDPARTY_ALANGO),1)
CFLAGS_bt_sco_chain_thirdparty_alango.o += -Ithirdparty/alango_lib/include
endif

ifeq ($(SPEECH_TX_THIRDPARTY_SNDP),1)
CFLAGS_bt_sco_chain_thirdparty_soundplus.o += -Ithirdparty/$(THIRDPARTY_LIB)_lib/sp_ec_mv03
CFLAGS_bt_sco_chain_cp_soundplus.o += -Ithirdparty/$(THIRDPARTY_LIB)_lib/sp_ec_mv03
endif

ifeq ($(VOICE_PROMPT),1)
CFLAGS_app_audio.o += -DMEDIA_PLAYER_SUPPORT
endif

ifeq ($(AUDIO_QUEUE_SUPPORT),1)
CFLAGS_app_audio.o += -D__AUDIO_QUEUE_SUPPORT__
endif

ifeq ($(ANC_APP),1)
CFLAGS_app_audio.o += -DANC_APP
endif

ifeq ($(SCO_CODEC_CP),1)
KBUILD_CPPFLAGS += -DSCO_CODEC_CP
endif

ifeq ($(A2DP_EQ_24BIT),1)
CFLAGS_app_audio.o += -DA2DP_EQ_24BIT
CFLAGS_a2dpplay.o += -DA2DP_EQ_24BIT
endif

ifeq ($(A2DP_TRACE_CP_ACCEL),1)
CFLAGS_a2dpplay.o += -DA2DP_TRACE_CP_ACCEL
endif

ifeq ($(A2DP_TRACE_DEC_TIME),1)
CFLAGS_a2dpplay.o += -DA2DP_TRACE_DEC_TIME
endif

ifeq ($(A2DP_TRACE_CP_DEC_TIME),1)
CFLAGS_a2dpplay.o += -DA2DP_TRACE_CP_DEC_TIME
endif

ifeq ($(SPEECH_TX_AEC_CODEC_REF),1)
CFLAGS_voicebtpcmplay.o += -DSPEECH_TX_AEC_CODEC_REF
CFLAGS_bt_sco_process.o += -DSPEECH_TX_AEC_CODEC_REF
CFLAGS_bt_sco_chain_cfg_default.o += -DSPEECH_TX_AEC_CODEC_REF
endif

ifeq ($(SPEECH_RX_24BIT),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_RX_24BIT
CFLAGS_bt_sco_chain_thirdparty.o += -DSPEECH_RX_24BIT
CFLAGS_voicebtpcmplay.o += -DSPEECH_RX_24BIT
CFLAGS_bt_sco_process.o += -DSPEECH_RX_24BIT
endif

ifeq ($(SPEECH_RX_COMPEXP),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_RX_COMPEXP
CFLAGS_bt_sco_chain_thirdparty.o += -DSPEECH_RX_COMPEXP
CFLAGS_bt_sco_chain_cfg_default.o += -DSPEECH_RX_COMPEXP
CFLAGS_bt_sco_chain_tuning.o += -DSPEECH_RX_COMPEXP
endif

ifeq ($(SPEECH_RX_HW_EQ),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_RX_HW_EQ
CFLAGS_bt_sco_chain_thirdparty.o += -DSPEECH_RX_HW_EQ
CFLAGS_bt_sco_chain_cfg_default.o += -DSPEECH_RX_HW_EQ
CFLAGS_bt_sco_chain_tuning.o += -DSPEECH_RX_HW_EQ
endif

ifeq ($(SPEECH_RX_DAC_EQ),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_RX_DAC_EQ
CFLAGS_bt_sco_chain_thirdparty.o += -DSPEECH_RX_DAC_EQ
CFLAGS_bt_sco_chain_cfg_default.o += -DSPEECH_RX_DAC_EQ
CFLAGS_bt_sco_chain_tuning.o += -DSPEECH_RX_DAC_EQ
endif

ifeq ($(SPEECH_RX_HW_DAC_DRC),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_RX_HW_DAC_DRC
CFLAGS_bt_sco_chain_thirdparty.o += -DSPEECH_RX_HW_DAC_DRC
CFLAGS_voicebtpcmplay.o += -DSPEECH_RX_HW_DAC_DRC
CFLAGS_voicebtpcmplay_sco_dma_snapshot.o += -DSPEECH_RX_HW_DAC_DRC
endif

ifeq ($(SPEECH_TX_2MIC_SWAP_CHANNELS),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_TX_2MIC_SWAP_CHANNELS
endif

ifeq ($(AI_VOICE),1)
ccflags-y += -Iservices/ai_voice/audio
endif

ifeq ($(CALL_BYPASS_SLAVE_TX_PROCESS),1)
CFLAGS_bt_sco_process.o += -DCALL_BYPASS_SLAVE_TX_PROCESS
endif

ifeq ($(SPEECH_ALGO_DSP_TEST),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_ALGO_DSP_TEST
CFLAGS_bt_sco_chain_thirdparty.o += -DSPEECH_ALGO_DSP_TEST
ccflags-y += -Iservices/speech_algo_dsp_test
endif

ifeq ($(DSP_HIFI4_TRC_TO_MCU),1)
TRC_FLAGS := -DDSP_HIFI4_TRC_TO_MCU
ifeq ($(RMT_TRC_IN_MSG_CHAN),1)
TRC_FLAGS += -DRMT_TRC_IN_MSG_CHAN
endif
CFLAGS_speech_algo_dsp_test.o += $(TRC_FLAGS) -Iplatform/drivers/hifi4
endif

ifeq ($(BT_SCO_CHAIN_AUDIO_DUMP),1)
CFLAGS_bt_sco_chain.o += -DBT_SCO_CHAIN_AUDIO_DUMP
endif

ifeq ($(A2DP_DECODER_CROSS_CORE_USE_M55),1)
ccflags-y += \
    -Iapps/dsp_m55
else ifeq ($(A2DP_DECODER_CROSS_CORE_USE_HIFI),1)
ccflags-y += \
    -Iapps/dsp_hifi4
endif

ifeq ($(SPEECH_TUNING),1)
CFLAGS_bt_sco_chain.o += -DSPEECH_TUNING
endif
