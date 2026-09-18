cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += ../../platform/drivers/cp_subsys1/cp_subsys1_msg_test.c

ifeq ($(PSAP_SW_APP),1)
export SPEECH_LIB := 1
export NO_MULTIMEDIA_CODEC ?= 1
ifeq ($(NOAPP),1)
obj-y += ../../multimedia/ ../../multimedia/algorithms/ ../../platform/drivers/codec_dsp/
endif
endif

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iplatform/drivers/cp_subsys1 \
	-Iplatform/drivers/dsp_m55 \
	-Iservices/mcx \
	-Iutils/hwtimer_list \
	-Iutils/list \
	-Iutils/heap \
	-Iapps/common \
	-Iapps/dsp_m55 \
	-I$(LEA_PLAYER_PATH)/inc \
	-Iapps/audioplayers/a2dp_decoder_off_bth \
	-Iinclude/open-amp/apps \
	-Itests/dsp_common \
	-Iapps/cross_core_common \
	-Iapps/app_rpc \
	-Iservices/dma_polling/dsp \
	-Iapps/dma_polling_algo/inc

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

ifeq ($(CP_SUBSYS1_TRC_TO_MCU),1)
TRC_FLAGS := -Iplatform/drivers/rmt_trace -DCP_SUBSYS1_TRC_TO_MCU
ifeq ($(CP_SUBSYS1_RMT_TRC_IN_MSG_CHAN),1)
TRC_FLAGS += -DCP_SUBSYS1_RMT_TRC_IN_MSG_CHAN
endif
ifneq ($(CP_SUBSYS1_RMT_TRC_TAG),)
TRC_FLAGS += -DCP_SUBSYS1_RMT_TRC_TAG=\"$(CP_SUBSYS1_RMT_TRC_TAG)\"
endif
CFLAGS_cp_subsys1_main.o += $(TRC_FLAGS)
CFLAGS_cp_subsys1_trc_to_mcu.o += $(TRC_FLAGS)
endif

ifeq ($(MCU2CP_MSG_TEST),1)
CP_SUBSYS1_HWTEST := 1
obj-y += ../../tests/hwtest/rmt_msg_test.c
ccflags-y += -DMCU2CP_MSG_TEST
endif

ifeq ($(MCU2CP_COMM_DEMO_TEST),1)
CP_SUBSYS1_HWTEST := 1
obj-y += ../../tests/hwtest/mcu2cp_comm_test.c
ccflags-y += -DMCU2CP_COMM_DEMO_TEST
endif

ifeq ($(CPU_MAX_POWER_TEST),1)
CP_SUBSYS1_HWTEST := 1
obj-y += ../../tests/cpu_max_power/
ccflags-y += -DCPU_MAX_POWER_TEST
endif

ifeq ($(COREMARK_TEST),1)
CP_SUBSYS1_HWTEST := 1
obj-y += ../../tests/coremark/
ccflags-y += -DCOREMARK_TEST
endif

ifeq ($(DHRYSTONE_TEST),1)
CP_SUBSYS1_HWTEST := 1
obj-y += ../../tests/dhrystone2/
ccflags-y += -DDHRYSTONE_TEST
endif

ifeq ($(SBC_TEST),1)
CP_SUBSYS1_HWTEST := 1
obj-y += ../../tests/hwtest/sbc_test.c
ccflags-y += $(SMF_DEFINES)
ccflags-y += -DSBC_TEST
ccflags-y += -DSBC_REDUCE_SIZE
ifeq ($(SBC_CURRENT_TEST),1)
ccflags-y += -DSBC_CURRENT_TEST
endif
endif

ifeq ($(SENSOR_TEST),1)
obj-y += ../../tests/sensor_test/
obj-y += ../../platform/drivers/ana/
ccflags-y += -DSENSOR_TEST
ccflags-y += -Itests/sensor_test
endif #SENSOR_TEST

ifeq ($(ETHOSU_TEST),1)
ccflags-y += -DETHOSU_TEST -Inn/test/ethosu
else ifeq ($(TFLITE_IF_TEST),1)
ccflags-y += -DTFLITE_IF_TEST -Inn/tflite-micro/interface/test
endif

ifeq ($(CP_SUBSYS1_HWTEST),1)
ccflags-y += -DHWTEST -Itests/hwtest
endif

ifeq ($(SLEEP_TEST),1)
CFLAGS_cp_subsys1_main.o += -DSLEEP_TEST
ifeq ($(NO_TIMER),1)
CFLAGS_cp_subsys1_main.o += -DNO_TIMER
endif
ifeq ($(RANDOM_WAKEUP_INTVL),1)
CFLAGS_cp_subsys1_main.o += -DRANDOM_WAKEUP_INTVL
endif
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP -Iservices/audioflinger -Iservices/dma_audio/dsp -Iservices/dma_audio/common
obj-y +=  ../../platform/drivers/stream_dma_rpc/ ../../services/dma_audio/
endif

ifeq ($(ANC_ASSIST_DSP),1)
ccflags-y += \
	-Iapps/anc_assist/dsp_src \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Iapps/voice_assist/inc \
	-Iapps/anc_assist/inc \
	-Iutils/simo_fifo
endif

ifneq ($(APP_MCPP_SRV),)
ccflags-y += \
	-Iservices/mcpp \
	-Iutils/kfifo
endif

ifneq ($(DEBUG_PORT),)
CFLAGS_cp_subsys1_main.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(NO_FLASH_INIT),1)
CFLAGS_cp_subsys1_main.o += -DNO_FLASH_INIT
endif

ifeq ($(APP_RPC_MCU_CP_EN), 1)
ccflags-y += -Iapps/app_rpc
ccflags-y += -Iapps/app_rpc/rpc_mcu_cp
endif

ifeq ($(FLASH_NV_FACTORY),1)
ccflags-y += -Iservices/nv_section/factory_section
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
