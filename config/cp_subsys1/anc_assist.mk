include config/$(CHIP)/anc_assist_common.mk

# DEMO
export VOICE_ASSIST_DEMO ?= 0

# ANC
export VOICE_ASSIST_ANC ?= 0

ifeq ($(ANC_ASSIST_VPU),1)
KBUILD_CPPFLAGS += -DANC_ASSIST_VPU
endif

VOICE_ASSIST_USERS := VOICE_ASSIST_ANC VOICE_ASSIST_DEMO

$(foreach USER,$(VOICE_ASSIST_USERS), \
    $(if $(filter CP_SUBSYS1,$($(USER))), \
        $(eval export $(USER)_DSP_ENABLED := 1) \
        $(eval KBUILD_CPPFLAGS += -D$(USER)_DSP_ENABLED) \
        $(eval export ANC_ASSIST_DSP := 1) \
    ) \
)
