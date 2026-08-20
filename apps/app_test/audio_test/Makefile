
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

ifneq ($(APP_DEBUG_TOOL), TOTA)
obj_c := $(filter-out audio_test_mc_tuning_stream.c, $(obj_c))
else
CFLAGS_audio_test_cmd.o += -DCHIP=$(CHIP)
endif

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    -Iservices/audio_bt \
    -Iservices/bone_sensor \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iservices/resources \
    -Iservices/overlay \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iservices/nv_section/include \
    -Iservices/nv_section/aud_section \
    -Iservices/mcx \
    -Iservices/audio_process \
    -Ithirdparty/AWECore \
    -Iutils/kfifo \
    -Iapps/dsp_m55 \
    -Iapps/cross_core_common \
    -Iutils/simo_fifo \
    -Iutils/cqueue \
    -Iutils/stream_mcps/ \
    -Iutils/signal_generator \
    -Iutils/local_pcm \
    -Iapps/anc/inc \
    -Iapps/anc_assist/inc \
    -Iservices/audio_manager \
    -Iservices/dma_polling/app \
    -Iservices/dma_polling/common \
    -Iapps/dma_polling_algo/inc \
    -Iinclude/cmsis_dsp \
    -Iapps/anc/src \
    $(CMSIS_DSP_INCLUDE) \
    $(NN_INCLUDES) \
    $(BECO_INCLUDES)

ifeq ($(SPEECH_ALGO_DSP_TEST),1)
CFLAGS_audio_test_speech_algo_dsp_test.o += -DSPEECH_ALGO_DSP_TEST
ccflags-y += -Iservices/speech_algo_dsp_test
endif

ifneq ($(APP_MCPP_CLI),)
ccflags-y += -Iservices/mcpp \
    -Iutils/kfifo
endif

ifeq ($(ANC_ASSIST_ENABLED),1)
ccflags-y += -Iapps/anc_assist/inc
endif

ifeq ($(PROMPT_CTRL_ANC),1)
CFLAGS_audio_test_cmd.o += -DPROMPT_CTRL_ANC
endif

ifeq ($(A2DP_AUDIO_STEREO_MIX_CTRL),1)
CFLAGS_audio_test_cmd.o += -DA2DP_AUDIO_STEREO_MIX_CTRL
endif

ifeq ($(TDM_RELAY),1)
CFLAGS_audio_test_cmd.o += -DTDM_RELAY
endif

ifeq ($(TDM_RELAY_SYNC_TUNING_ALGO),1)
CFLAGS_audio_test_cmd.o += -DTDM_RELAY_SYNC_TUNING_ALGO
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -Iservices/dma_audio/app
CFLAGS_audio_test_cmd.o += -DDMA_AUDIO_APP
endif

ifeq ($(PSAP_SW_APP),1)
ccflags-y += $(AUDIO_ALGORITHMS_INCLUDES) \
             -Iapps/psap_sw
endif

ifeq ($(PSAP_SW_ALGO),thirdparty)
ccflags-y += -DPSAP_SW_THIRDPARTY
endif

ifeq ($(U55_FRAMEWORK_TEST),1)
CFLAGS_audio_test_cmd.o += -DU55_FRAMEWORK_TEST
ccflags-y += -Inn/ethosu-driver/include
ccflags-y += -Inn/ethosu-platform/applications/inc
endif

ifeq ($(TFLITE_IF_TEST),1)
CFLAGS_audio_test_cmd.o += -DTFLITE_IF_TEST
ccflags-y += -Inn/tflite-micro/interface/test
endif

ifeq ($(EXECUTORCH_IF_TEST),1)
CFLAGS_audio_test_cmd.o += -DEXECUTORCH_IF_TEST
ccflags-y += -Inn/executorch/interface/test
endif

ifeq ($(APP_DEBUG_TOOL),TOTA)
obj_c += audio_test_debug_tool.c
CFLAGS_audio_test_cmd.o += -DAPP_DEBUG_TOOL_TOTA
endif

ifeq ($(HW_FIR_EQ_PROCESS),1)
CFLAGS_audio_test_cmd.o += -D__HW_FIR_EQ_PROCESS__
CFLAGS_audio_test_debug_tool.o += -D__HW_FIR_EQ_PROCESS__
endif

ifeq ($(HW_IIR_EQ_PROCESS),1)
CFLAGS_audio_test_cmd.o += -D__HW_IIR_EQ_PROCESS__
CFLAGS_audio_test_debug_tool.o += -D__HW_IIR_EQ_PROCESS__
endif

ifeq ($(SW_IIR_EQ_PROCESS),1)
CFLAGS_audio_test_cmd.o += -D__SW_IIR_EQ_PROCESS__
CFLAGS_audio_test_debug_tool.o += -D__SW_IIR_EQ_PROCESS__
endif

ifeq ($(HW_DAC_IIR_EQ_PROCESS),1)
CFLAGS_audio_test_cmd.o += -D__HW_DAC_IIR_EQ_PROCESS__
CFLAGS_audio_test_debug_tool.o += -D__HW_DAC_IIR_EQ_PROCESS__
endif

ifeq ($(IIR_EQ_PROCESS_LR_2CH),1)
CFLAGS_audio_test_cmd.o += -D__IIR_EQ_PROCESS_LR_2CH__
CFLAGS_audio_test_debug_tool.o += -D__IIR_EQ_PROCESS_LR_2CH__
endif

ifeq ($(HW_DAC_IIR_LIMITER),1)
CFLAGS_audio_test_cmd.o += -D__HW_DAC_IIR_LIMITER__
CFLAGS_audio_test_debug_tool.o += -D__HW_DAC_IIR_LIMITER__
endif

ifeq ($(AUDIO_DYNAMIC_EQ),1)
CFLAGS_audio_test_cmd.o += -D__AUDIO_DYNAMIC_EQ__
CFLAGS_audio_test_debug_tool.o += -D__AUDIO_DYNAMIC_EQ__
endif

ifeq ($(HW_DAC_DRC),1)
CFLAGS_audio_test_cmd.o += -D__HW_DAC_DRC__
CFLAGS_audio_test_debug_tool.o += -D__HW_DAC_DRC__
endif

ifeq ($(AUDIO_DRC),1)
CFLAGS_audio_test_cmd.o += -D__AUDIO_DRC__
CFLAGS_audio_test_debug_tool.o += -D__AUDIO_DRC__
endif

ifeq ($(AUDIO_LIMITER),1)
CFLAGS_audio_test_cmd.o += -D__AUDIO_LIMITER__
CFLAGS_audio_test_debug_tool.o += -D__AUDIO_LIMITER__
endif

ifeq ($(AUDIO_DYNAMIC_EQ),1)
CFLAGS_audio_test_cmd.o += -D__AUDIO_DYNAMIC_EQ__
CFLAGS_audio_test_debug_tool.o += -D__AUDIO_DYNAMIC_EQ__
endif

ifeq ($(AUDIO_BASS_ENHANCER),1)
ccflags-y += -D__AUDIO_BASS_ENHANCER__
endif

ifeq ($(SPEECH_TUNING),1)
CFLAGS_audio_test_cmd.o += -DSPEECH_TUNING
endif

ifeq ($(AUDIO_TEST_MC_TUNING),1)
ccflags-y += -DAUDIO_TEST_MC_TUNING
endif
