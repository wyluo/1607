
include config/programmer/target.mk

core-y		+= tests/programmer_ext/anc/

export ANC_APP		?= 1
export PMU_INIT		?= 1
export ANC_L_R_MISALIGN_WORKAROUND	?= 0
ifeq ($(CHIP),best1000)
export ANC_FF_ENABLED ?= 1
else
export ANC_FF_ENABLED ?= 1
export ANC_FB_ENABLED ?= 1
export AUDIO_OUTPUT_DIFF ?= 1
export VCODEC_VOLT ?= 1.8V
export POWER_MODE ?= DIG_DCDC
endif

export AUDIO_RESAMPLE ?= 1

export AUDIO_OUTPUT_DC_AUTO_CALIB ?= 0
ifeq ($(AUDIO_OUTPUT_DC_AUTO_CALIB), 1)
export AUDIO_OUTPUT_DC_CALIB := 1
export AUDIO_OUTPUT_DC_CALIB_ANA := 0
ifeq ($(filter best1600 best1502x,$(CHIP)),)
export AUDIO_OUTPUT_SET_LARGE_ANA_DC ?= 1
else
export AUDIO_OUTPUT_DC_CALIB_DUAL_CHAN ?= 1
export AUDIO_OUTPUT_SET_LARGE_ANA_DC ?= 0
export AUDIO_OUTPUT_DIG_DC_DEEP_CALIB ?= 1
ifneq ($(filter best1600,$(CHIP)),)
export AUDIO_OUTPUT_USE_FIXED_DC ?= 1
endif
endif
export DAC_DRE_ENABLE ?= 1
export CODEC_DAC_DC_NV_DATA ?= 0
export CODEC_DAC_DC_DYN_BUF ?= 0
endif

ifeq ($(AUDIO_OUTPUT_DC_AUTO_CALIB),1)
KBUILD_CPPFLAGS += -DAUDIO_OUTPUT_DC_AUTO_CALIB
endif

ifneq ($(filter best2300 best2300p,$(CHIP)),)
export ANA_26M_X4_ENABLE ?= 1
endif

export ANA_DC_CALIB_L ?= 0
export ANA_DC_CALIB_R ?= 0

export TUNE_ANC_BY_I2S ?= 0
ifeq ($(TUNE_ANC_BY_I2S),1)
export AF_DEVICE_TDM ?=1
export AF_DEVICE_INT_CODEC ?=1
export CODEC_SW_SYNC ?= 1
export PROGRAMMER_EXTRA_TASK ?=1
endif
ifeq ($(TUNE_ANC_BY_I2S),1)
KBUILD_CPPFLAGS += -DTUNE_ANC_BY_I2S
endif

export AUDIO_ANC_FB_MC ?= 0
ifeq ($(AUDIO_ANC_FB_MC),1)
KBUILD_CPPFLAGS += -DAUDIO_ANC_FB_MC
endif

MAX_TOOL_MSG_DATA_LEN ?= 40
ifneq ($(MAX_TOOL_MSG_DATA_LEN),)
KBUILD_CPPFLAGS += -DMAX_TOOL_MSG_DATA_LEN=$(MAX_TOOL_MSG_DATA_LEN)
endif

KBUILD_CPPFLAGS += -DANC_PROD_TEST

