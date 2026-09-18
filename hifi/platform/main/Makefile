cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifeq ($(NUTTX_BUILD),1)
obj-y := $(filter-out main.o, $(obj-y))
else
obj-y := $(filter-out memctl_default.o, $(obj-y))
endif

ccflags-y += -Iplatform/cmsis/inc  \
             -Itest/ \
             -Iplatform/drivers/hifi4 \
             -Iplatform/drivers/rmt_trace \
             -Iservices/voice_assist/inc \
             -Iapps/voice_assist/inc \
             -Iservices/multimedia/speech/inc \
             -Iservices/dma_audio/dsp \
             -Iservices/mcpp \
             -Iservices/mcx \
             -Iutils/kfifo \
             -Iutils/simo_fifo \
             -Iutils/heap \
             -Iutils/list \
             -Iutils/hwtimer_list/ \
             -Iutils/cfifo \
             -Iservices/a2dp_decoder_off_bth \
             -Iservices/gaf_codec_off_bth \
             -Iservices/app_utils \
             -Iservices/corebridge/rpc_m55_dsp \
             -Iservices/corebridge/rpc_bth_dsp \
             -Iservices/dma_polling/dsp \
             -Iservices/mcx \
             -Iservices/dma_polling_algo/inc

ifeq ($(NOAPP),1)
ccflags-y += -DNOAPP
endif

ifeq ($(NO_CACHE),1)
AFLAGS_startup_main.o += -DNO_CACHE
endif

ifeq ($(DSP_USE_SYS_PERIPH),1)
CFLAGS_main.o += -DDSP_USE_SYS_PERIPH
endif

ifeq ($(A2DP_DECODER_CROSS_CORE),1)
CFLAGS_main.o += -DA2DP_DECODER_CROSS_CORE
endif

ifeq ($(TEST_CODEC),1)
CFLAGS_main.o += -DTEST_CODEC
endif

ifeq ($(TEST_BENCH_MARK),1)
CFLAGS_main.o += -DTEST_BENCH_MARK
endif

ifeq ($(APP_RPC_ENABLE),1)
CFLAGS_main.o += -DAPP_RPC_ENABLE
ccflags-y += -Iservices/corebridge
else ifeq ($(APP_IPC_ENABLE),1)
CFLAGS_main.o += -DAPP_IPC_ENABLE
ccflags-y += -Iservices/app_ipc/inc
endif

ifeq ($(TEST_SPEECH_RPC),1)
CFLAGS_main.o += -DTEST_SPEECH_RPC
ccflags-y += -Iservices/multimedia/speech/inc
endif

ifeq ($(TEST_SPEECH_SCO_3RD_RPC),1)
CFLAGS_main.o += -DTEST_SPEECH_SCO_3RD_RPC
ccflags-y += -Iservices/multimedia/speech/inc
endif

ifeq ($(TEST_SPEECH_ALGO),1)
CFLAGS_main.o += -DTEST_SPEECH_ALGO
endif

ifneq ($(SPEECH_ALGO_DSP_TEST),)
CFLAGS_main.o += -DSPEECH_ALGO_DSP_TEST
endif

ifeq ($(TEST_SMF),1)
CFLAGS_main.o += -DTEST_CODEC
CFLAGS_main.o += -DTEST_SMF
endif

ifeq ($(DMA_APPLIED_ON_HIFI),1)
CFLAGS_main.o += -DDMA_APPLIED_ON_HIFI
endif

ifeq ($(SMF),1)
CFLAGS_main.o += -DSMF
endif

ifeq ($(OSTICK_USE_FAST_TIMER),1)
CFLAGS_main.o += -DOSTICK_USE_FAST_TIMER
endif

ifeq ($(MBW_TEST),1)
CFLAGS_main.o += -DMBW_TEST
endif #MBW_TEST

ifeq ($(COREMARK_TEST),1)
CFLAGS_main.o += -DCOREMARK_TEST
endif

ifeq ($(DSP_DEEP_SLEEP),1)
CFLAGS_main.o += -DDSP_DEEP_SLEEP
endif

ifeq ($(PSRAM_ENABLE),1)
ccflags-y += -DPSRAM_ENABLE
endif

ifeq ($(APSRAM_ENABLE),1)
ccflags-y += -DPSRAM_ENABLE -DAPSRAM_ENABLE
endif

ifeq ($(CHIP_HAS_PSRAM),1)
ccflags-y += -DCHIP_HAS_PSRAM
endif

ifneq ($(DEBUG_PORT),)
ccflags-y += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(HIFI4_MSG_TEST),1)
ccflags-y += -DHIFI4_MSG_TEST
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP
ifeq ($(DMA_AUDIO_APP_DYN_ON),1)
ccflags-y += -DDMA_AUDIO_APP_DYN_ON
endif
endif

ifeq ($(DSP_UART_QUIET),1)
ccflags-y += -DDSP_UART_QUIET
endif

ifeq ($(APP_AIRPLAY_ALGORITHM_SUPPORT),1)
ccflags-y += -DAPP_AIRPLAY_ALGORITHM_SUPPORT
endif

ifeq ($(ETHOSU_DRIVER_TEST), 1)
ccflags-y += -DETHOSU_DRIVER_TEST -Inn/ethosu-driver/include
endif

ifeq ($(TEST_HIFI_NNLIB),1)
ccflags-y += -DTEST_HIFI_NNLIB
endif

ifeq ($(TEST_HIFI_DSPLIB),1)
ccflags-y += -DTEST_HIFI_DSPLIB
endif

ifeq ($(TFLITE_IF_TEST), 1)
ccflags-y += -DTFLITE_IF_TEST \
             -I$(HIFI_LIB_PATH)/tflite-micro/interface/test
endif
