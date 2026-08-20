#### ANC CONFIG ######
export ANC_FF_ENABLED	    ?= 1
export ANC_FF1_ENABLED	    ?= 0
export ANC_FF2_ENABLED	    ?= 0
export ANC_FF3_ENABLED	    ?= 0
export ANC_FB_ENABLED	    ?= 1
export ANC_FB1_ENABLED	    ?= 0
export AUDIO_ANC_FB_MC      ?= 0
export AUDIO_ANC_FB_MC_HW   ?= 1
export AUDIO_ANC_FB_MC1_HW  ?= 1
export AUDIO_ANC_TT_HW      ?= 0
export AUDIO_ANC_FB_ADJ_MC  ?= 0
export AUDIO_SECTION_SUPPT  ?= 1
export AUDIO_ANC_SPKCALIB_HW ?= 0

export ANC_FB_CHECK         ?= 0
export ANC_FF_CHECK         ?= 0
export ANC_TT_CHECK         ?= 0

export ANC_2CH_CHECK ?= 0
ifeq ($(ANC_2CH_CHECK),1)
KBUILD_CPPFLAGS += -DANC_2CH_CHECK
endif
##### ANC DEFINE END ######

export PSAP_APP  ?= 0
ifeq ($(PSAP_APP),1)
export PSAP_IIR_LINEAR_SMOOTH_MODE ?= 0
endif

export PROMPT_CTRL_ANC ?= 0
export ANC_PROMPT_CTRL_MUSIC ?= 0

APP_ANC_TEST ?= 1
ifeq ($(APP_ANC_TEST),1)
export TOTA_v2 := 1
endif

ifeq ($(ANC_APP),1)
KBUILD_CPPFLAGS += \
    -DANC_APP \
    -D__BT_ANC_KEY__
endif
