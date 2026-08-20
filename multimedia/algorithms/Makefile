
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

mmlib_obj :=

mmlib_obj += src/algorithm/fft/src/

mmlib_obj += src/audio/process/adp/src/
mmlib_obj += src/audio/process/fir2iir/src/
mmlib_obj += src/audio/process/iir/src/
mmlib_obj += src/audio/process/common/src/
mmlib_obj += src/audio/process/drc/src/
mmlib_obj += src/audio/process/limiter/src/
mmlib_obj += src/audio/process/resample/src/
mmlib_obj += src/audio/process/integer_resampling/src/
mmlib_obj += src/audio/process/bes_fir_filter/src/
mmlib_obj += src/audio/process/floatlimiter/src/
mmlib_obj += src/audio/process/adj_mc/src/
mmlib_obj += src/audio/process/reverb/src/
mmlib_obj += src/audio/process/sbcplc/src/
mmlib_obj += src/audio/process/bass_enhancer/src/
mmlib_obj += src/audio/process/reverberator/src/
mmlib_obj += src/audio/process/musicplc/
mmlib_obj += src/audio/process/audio_ramp/
mmlib_obj += src/audio/process/adaptive_volume/src/
mmlib_obj += src/audio/process/virtual_surround_process/src/
mmlib_obj += src/audio/process/dynamic_eq/src/

ifeq ($(AUDIO_DOWN_MIXER),1)
mmlib_obj += src/audio/process/audio_down_mixer/
endif

ifeq ($(FM_ENABLE),1)
mmlib_obj += src/fm/
endif

ifeq ($(SPEECH_LIB),1)
ifneq ($(SPEECH_ARMCC_LIB),1)
ifneq ($(wildcard $(cur_dir)/src/speech/src/Makefile),)
mmlib_obj += src/speech/src/
endif
endif
endif

MULTIMEDIA_LIB_NAME := $(CHIP)_libalgorithms

ifeq ($(CPU),m55)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_m55
else ifeq ($(CPU),a7)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_a7
endif

ifeq ($(ROM_UTILS_ON),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_romaac
endif

ifeq ($(USE_TRACE_ID), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_log_compressed
endif

ifeq ($(FREEMAN_ENABLED_STERO), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_stero
endif

ifeq ($(SPEECH_TX_1MIC_NS), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_1micns
endif

ifeq ($(SPEECH_TX_2MIC_NS8), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_2micns8
endif

ifeq ($(SPEECH_TX_3MIC_NS), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_3micns
endif

ifeq ($(CHIP_ROLE_CP),1)

ifeq ($(CHIP_SUBSYS_M55C1),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_subsys
else ifeq ($(CHIP_SUBSYS_M55C2),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_subsys1
else ifeq ($(CHIP_SUBSYS_M55C3),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_subsys2
else
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_subsys3
endif
endif

ifeq ($(VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_cp_vpu_wsd
endif

$(MULTIMEDIA_LIB_NAME)-y := $(mmlib_obj)

rel_src_obj :=
rel_src_obj += inc/audio/process/resample/coef/
rel_src_obj += inc/speech/

# LIB_BIN_DIR := multimedia/lib

obj-y := $(MULTIMEDIA_LIB_NAME).a $(rel_src_obj)

ifeq ($(SPEECH_ARMCC_LIB),1)
obj-y += lib_speech_${CPU}.a
endif

subdir-ccflags-y += \
	-Iutils/heap \
	$(NN_INCLUDES) \
	-I$(APPS_DIR)/common \
	-Iapps/anc_assist/inc
