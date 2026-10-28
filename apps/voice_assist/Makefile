cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifneq ($(FIR_ADAPT_ANC_DSP),)
ifeq ($(FIR_ADAPT_ANC_DSP),$(APP_MCPP_CLI))
obj-y += ../../apps/anc/src/app_anc_table.o
endif
endif

ifdef ANC_ASSIST_STREAM_CORE
subdir-ccflags-y += -DANC_ASSIST_STREAM_CORE=$(ANC_ASSIST_STREAM_CORE)
endif

# $(info VOICE_ASSIST_USER_LIST = $(VOICE_ASSIST_USER_LIST))

$(foreach user, $(VOICE_ASSIST_USER_LIST), \
    $(eval prefix := $(subst VOICE_ASSIST_,,$(user))) \
    $(if $(filter BTH, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_BTH), \
    $(if $(filter M55, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_M55), \
    $(if $(filter HIFI, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_HIFI), \
    $(if $(filter SENS, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_SENS), \
    $(if $(filter CP_SUBSYS, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_CP_SUBSYS), \
    $(if $(filter CP_SUBSYS1, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_CP_SUBSYS1), \
    $(if $(filter CP_SUBSYS2, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_CP_SUBSYS2), \
    $(if $(filter CP, $($(user))), \
        $(eval subdir-ccflags-y += -D$(prefix)_SRV_CORE=APP_ANC_ASSIST_CORE_CP) \
)))))))))

$(info subdir-ccflags-y = $(subdir-ccflags-y))

subdir-ccflags-y += \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Imultimedia/algorithms/src/speech/src/process/anc_assist/ \
    -Iservices/audio_dump/include \
    $(CMSIS_DSP_INCLUDE) \
    $(CODEC_DSP_INCLUDES) \
    -Iservices/nv_section/aud_section \
    -Iservices/nv_section/include \
    -Iservices/app_ai/inc \
    -Iservices/mcpp \
    -Iapps/anc/inc \
    -Iapps/anc/src \
    -Iapps/anc_assist/src \
    -Iapps/anc_assist/src/assist \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/dsp_src \
    -Iapps/common \
    -Iplatform/hal_trace \
    -Iplatform/hal \
    -Itests/dsp_m55 \
    -Iutils/simo_fifo \
    -Iapps/anc_assist/src \
    -Iapps/anc/inc \
    -Iapps/anc/src \
    -Iapps/voice_assist/inc \
    -Iservices/mcx \
    -Iservices/audioflinger \
    -Itests/sensor_hub/core \
    -Iutils/kfifo \
    -Iutils/heap \
    ${AUDIO_ALGORITHMS_INCLUDES} \
    $(NN_INCLUDES)
