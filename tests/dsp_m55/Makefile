cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/drivers/dsp_m55 \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iservices/communication \
    -Iservices/mcx \
    -I$(LEA_PLAYER_PATH)/inc \
    -Iutils/hwtimer_list \
    -Iapps/dsp_m55 \
    -Iapps/common \
    -Iapps/anc/inc \
    -Iapps/anc_assist/inc \
    -Iapps/anc_assist/src \
    -Iapps/anc_assist/dsp_src \
    -Iapps/anc_assist/src/assist \
    -Iapps/anc/src/assist \
    -Iapps/voice_assist/src \
    -Iapps/voice_assist/inc \
    -Iapps/audioplayers/a2dp_decoder_off_bth \
    -Iutils/simo_fifo \
    -Iutils/list \
    -Iutils/heap \
    -Itests/dsp_common \
    -Iapps/app_rpc \
    -Iapps/cross_core_common

ifeq ($(NOAPP),1)
ccflags-y += -DNOAPP
COMPILE_APP_SRCS := 0
else
COMPILE_APP_SRCS ?= 1
endif

ifeq ($(COMPILE_APP_SRCS),1)
obj-y += \
    ../../tests/dsp_common/ \
    ../../apps/common/ \
    ../../apps/dsp_m55/
endif

ifeq ($(DSP_M55_TRC_TO_MCU),1)
obj-y += ../../platform/drivers/rmt_trace/
TRC_FLAGS := -Iplatform/drivers/rmt_trace -DDSP_M55_TRC_TO_MCU
ifeq ($(RMT_TRC_IN_MSG_CHAN),1)
TRC_FLAGS += -DRMT_TRC_IN_MSG_CHAN
endif
CFLAGS_dsp_m55_main.o += $(TRC_FLAGS)
CFLAGS_dsp_m55_trc_to_mcu.o += $(TRC_FLAGS)
endif

ifeq ($(TEST_SINGLE_WIRE_COM),1)
obj-y	+= ../../services/communication/
ccflags-y += -Iservices/communication
ccflags-y += -DTEST_SINGLE_WIRE_COM
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP -Iservices/audioflinger -Iservices/dma_audio/dsp -Iservices/dma_audio/common
obj-y +=  ../../platform/drivers/stream_dma_rpc/ ../../services/dma_audio/
endif

ifeq ($(CORE_BRIDGE_MULTI_HDLR),1)
ccflags-y += -DCORE_BRIDGE_MULTI_HDLR -Iplatform/drivers/stream_dma_rpc
endif

ifeq ($(MCU2DSP_M55_MSG_TEST),1)
DSP_M55_HWTEST := 1
obj-y += ../../tests/hwtest/rmt_msg_test.c
ccflags-y += -DMCU2DSP_M55_MSG_TEST
endif

ifeq ($(COREMARK_TEST),1)
DSP_M55_HWTEST := 1
obj-y += ../../tests/coremark/
ccflags-y += -DCOREMARK_TEST
endif

ifeq ($(DHRYSTONE_TEST),1)
DSP_M55_HWTEST := 1
obj-y += ../../tests/dhrystone2/
ccflags-y += -DDHRYSTONE_TEST
endif

ifeq ($(SBC_TEST),1)
DSP_M55_HWTEST := 1
obj-y += ../../tests/hwtest/sbc_test.c
ccflags-y += $(SMF_DEFINES)
ccflags-y += -DSBC_TEST
SBC_REDUCE_SIZE := 1
ifeq ($(SBC_REDUCE_SIZE),1)
ccflags-y += -DSBC_REDUCE_SIZE
endif
ifeq ($(SBC_CURRENT_TEST),1)
ccflags-y += -DSBC_CURRENT_TEST
endif
endif

ifeq ($(AF_TEST),1)
DSP_M55_HWTEST := 1
obj-y += ../../services/audioflinger/  ../../tests/hwtest/af_test.c
ccflags-y += -Iservices/audioflinger -DAF_TEST

ifeq ($(AF_TEST_TSF_TRIGGER),1)
CFLAGS_af_test.o  += -DAF_TEST_TSF_TRIGGER
endif

ifneq ($(filter 1,$(AF_INT_CODEC_TEST) $(AF_EXT_CODEC_TEST)),)
obj-y += ../../platform/drivers/codec/
ifeq ($(AF_INT_CODEC_TEST),1)
CFLAGS_af_test.o += -DAF_INT_CODEC_TEST
export AF_DEVICE_INT_CODEC ?= 1
export AF_DEVICE_EXT_CODEC ?= 0
else
CFLAGS_af_test.o += -DAF_EXT_CODEC_TEST
export AF_DEVICE_INT_CODEC ?= 0
export AF_DEVICE_EXT_CODEC ?= 1
endif
export AF_DEVICE_SPDIF ?= 0
export AF_DEVICE_I2S ?= 0
else ifeq ($(AF_SPDIF_TEST),1)
CFLAGS_af_test.o += -DAF_SPDIF_TEST
export AF_DEVICE_INT_CODEC ?= 0
export AF_DEVICE_EXT_CODEC ?= 0
export AF_DEVICE_SPDIF ?= 1
export AF_DEVICE_I2S ?= 0
else
CFLAGS_af_test.o += -DAF_I2S_TEST
export AF_DEVICE_INT_CODEC ?= 0
export AF_DEVICE_EXT_CODEC ?= 0
export AF_DEVICE_SPDIF ?= 0
export AF_DEVICE_I2S ?= 1
endif

ifneq ($(CHAN_NUM_CAPTURE),)
CFLAGS_af_test.o += -DCHAN_NUM_CAPTURE=$(CHAN_NUM_CAPTURE)
endif
ifeq ($(AF_CAP_SEP_BUF),1)
CFLAGS_af_test.o += -DAF_CAP_SEP_BUF
endif
ifeq ($(FIXED_BUF_CAPTURE),1)
CFLAGS_af_test.o += -DFIXED_BUF_CAPTURE
endif
endif # AF_TEST

ifeq ($(SDEMMC_TEST),1)
DSP_M55_HWTEST := 1
obj-y += ../../tests/hwtest/sdemmc_test.c
ccflags-y += -DSDEMMC_TEST
endif

ifeq ($(ETHOSU_TEST),1)
ccflags-y += -DETHOSU_TEST -Inn/test/ethosu
else ifeq ($(TFLITE_IF_TEST),1)
ccflags-y += -DTFLITE_IF_TEST -Inn/tflite-micro/interface/test
endif

ifeq ($(DSP_M55_HWTEST),1)
ccflags-y += -DHWTEST -Itests/hwtest
endif

ifeq ($(SLEEP_TEST),1)
CFLAGS_dsp_m55_main.o += -DSLEEP_TEST
ifeq ($(NO_TIMER),1)
CFLAGS_dsp_m55_main.o += -DNO_TIMER
endif
endif

ifneq ($(DEBUG_PORT),)
CFLAGS_dsp_m55_main.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
CFLAGS_dsp_m55_main.o += -DSUBSYS_FLASH_BOOT
endif

ifeq ($(NO_FLASH_INIT),1)
CFLAGS_dsp_m55_main.o += -DNO_FLASH_INIT
endif

ifeq ($(SMF_RPC_M55),1)
CFLAGS_dsp_m55_main.o += -DSMF_RPC_M55
endif

ifneq ($(APP_MCPP_SRV),)
CFLAGS_dsp_m55_main.o += -DAPP_MCPP_SRV
endif

ifeq ($(DMA_APPLIED_ON_M55),1)
CFLAGS_dsp_m55_main.o += -DDMA_APPLIED_ON_M55
endif

ifeq ($(CORE_BRIDGE_NO_PING_MSG),1)
CFLAGS_dsp_m55_core_app.o += -DCORE_BRIDGE_NO_PING_MSG
endif

ifeq ($(CORE_BRIDGE_DEMO_MSG),1)
CFLAGS_dsp_m55_core_app.o += -DCORE_BRIDGE_DEMO_MSG
endif

ifeq ($(AUDIO_DEBUG),1)
obj-y += ../../services/audio_dump/
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
