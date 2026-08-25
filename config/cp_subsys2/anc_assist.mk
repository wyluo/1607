include config/$(CHIP)/anc_assist_common.mk

# DEMO CP_SUBSYS2
export VOICE_ASSIST_DEMO ?= 0

# ANC
export VOICE_ASSIST_ANC ?= 0

VOICE_ASSIST_USERS := VOICE_ASSIST_ANC VOICE_ASSIST_DEMO

ifeq ($(VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED),1)
VOICE_ASSIST_USERS += VOICE_ASSIST_VPU_WSD_STANDALONE
endif

$(foreach USER,$(VOICE_ASSIST_USERS), \
    $(if $(filter CP_SUBSYS2,$($(USER))), \
        $(eval export $(USER)_DSP_ENABLED := 1) \
        $(eval KBUILD_CPPFLAGS += -D$(USER)_DSP_ENABLED) \
        $(eval export ANC_ASSIST_DSP := 1) \
    ) \
)

ifeq ($(VOICE_ASSIST_VPU_WSD_STANDALONE_DSP_ENABLED),1)
export NN_VAD := 1
export NN_LIB ?= 1
export DSP_LIB ?= 1
export BECO ?= 1
export SPEECH_NS_BECO ?= 1
KBUILD_CPPFLAGS += -DBECO_GRU_OPT
endif
