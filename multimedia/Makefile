
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

mmlib_obj :=

ifeq ($(AUDIO_SWITCH_ENABLED), 1)
mmlib_obj += tools/
endif
mmlib_obj += demo/

# ifneq ($(NO_MULTIMEDIA_CODEC),1)
# mmlib_obj += audio/make/
# endif
# ifneq ($(NO_MULTIMEDIA_CODEC),1)
# ifeq ($(SMF_RELEASE),1)
# mmlib_obj += multimedia-src/
# else
# mmlib_obj += libs/
# ifdef MM_PROJECT
# mmlib_obj += smf/
# endif
# endif
# endif

ifeq ($(SMF_ENABLE),1)
ifneq ($(wildcard $(cur_dir)/smf/Makefile),)
mmlib_obj += smf/
endif
endif

#mmlib_obj += rbcodec/src/

MULTIMEDIA_LIB_NAME := $(CHIP)_libmultimedia

ifeq ($(CPU),m55)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_m55
else ifeq ($(CPU),a7)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_a7
endif

ifeq ($(ROM_UTILS_ON),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_romaac
endif

ifeq ($(A2DP_CP_ACCEL),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_cp
endif

ifeq ($(USE_TRACE_ID), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_log_compressed
endif

ifeq ($(LC3_CODEC_ON), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_lc3
endif

ifeq ($(A2DP_DECODER_CROSS_CORE_USE_M55), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_a2dp_decoder
endif

ifeq ($(GAF_CODEC_CROSS_CORE), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_gaf
endif
ifeq ($(LC3PLUS_ENABLE),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_lc3plus
endif

ifeq ($(FREEMAN_ENABLED_STERO), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_stero
endif

ifeq ($(SMF), 1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_smf
endif

ifeq ($(CHIP_ROLE_CP),1)
MULTIMEDIA_LIB_NAME := $(MULTIMEDIA_LIB_NAME)_subsys
endif

$(MULTIMEDIA_LIB_NAME)-y := $(mmlib_obj)

# LIB_BIN_DIR := multimedia/lib

obj-y := $(MULTIMEDIA_LIB_NAME).a

subdir-ccflags-y += \
	-Iutils/heap \
	$(NN_INCLUDES) \
	-I$(APPS_DIR)/common \
	-Iapps/anc_assist/inc
