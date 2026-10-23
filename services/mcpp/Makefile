cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := app_mcpp.c mcpp_fifo.c mcpp_core.c

mcpp_server_obj = mcpp_server.c mcpp_srv_heap.c
mcpp_server_coprocessor_obj = mcpp_server_cp.c
mcpp_srv_pcm_obj = mcpp_srv_pcm.c
mcpp_cli_obj = mcpp_client.c
mcpp_cmd_obj = mcpp_cmd.c

ifeq ($(or $(filter 1,$(MCPP_CLI_SIMPLE_COMPILATION)),$(filter 1,$(MCPP_SRV_CORE_SIMPLE_COMPILATION))),)
obj_c += $(mcpp_cli_obj)
endif

ifneq ($(MCPP_CMD_SIMPLE_COMPILATION),1)
obj_c += $(mcpp_cmd_obj)
endif

ifeq ($(MCPP_COPROCESSOR_FLAG),1)
obj_c += $(mcpp_server_coprocessor_obj)
obj_c += $(mcpp_srv_pcm_obj)
endif

ifneq ($(APP_MCPP_SRV),)
obj_c += $(mcpp_server_obj)
obj_c += $(mcpp_srv_pcm_obj)

ifeq ($(APP_MCPP_CLI),HIFI)
CFLAGS_mcpp_srv_heap.o += -DPCM_PROCESS_HEAP_USE_STATIC_BUFF
endif
endif

obj-y := $(sort $(obj_c:.c=.o))

ifeq ($(APP_MCPP_CLI),HIFI)
subdir-ccflags-y += -Iplatform/hal \
                    -Iservices/multimedia/speech/inc \
                    -Iservices/multimedia/speech/src/process/common/inc \
                    -Iplatform/hifi/include/ \
                    -Iplatform/drivers/hifi4 \
                    -Iplatform/drivers/rmt_trace \
                    -Iutils/heap \
                    -Iutils/kfifo \
                    -Iutils/stream_mcps \
                    -Iservices/mcx \
                    -Iservices/app_utils
else
subdir-ccflags-y += -Iplatform/hal \
                    -Iapps/common \
                    -Iapps/audioplayers \
                    -Iapps/dsp_m55 \
                    -Iapps/cross_core_common \
                    -Iapps/dsp_hifi4 \
                    -Iapps/sensorhub \
                    -Iapps/anc/inc \
                    -Iapps/anc_assist/inc\
                    -Iapps/voice_assist/inc \
                    -Iapps/anc_assist/src/assist \
                    $(AUDIO_ALGORITHMS_INCLUDES) \
                    $(CODEC_DSP_INCLUDES) \
                    -Iplatform/hifi/include/ \
                    -Iutils/heap \
                    -Iutils/kfifo \
                    -Iutils/simo_fifo \
                    -Iutils/stream_mcps \
                    $(NN_INCLUDES) \
                    -Iservices/mcx \
                    -Iservices/norflash_api \
                    -Iservices/nv_section/aud_section \
                    -Iservices/nv_section/include \
                    -Iservices/audio_dump/include \
                    -Iplatform/drivers/hifi4 \
                    -Iplatform/drivers/cp_subsys \
                    -Iplatform/drivers/cp_subsys1 \
                    -Iplatform/drivers/cp_subsys2 \
                    -Iplatform/drivers/cp_accel
endif

export MCPP_TRIGGER_DSP_PROCESS ?= 1
ifeq ($(MCPP_TRIGGER_DSP_PROCESS),1)
subdir-ccflags-y += -DMCPP_TRIGGER_DSP_PROCESS
endif
