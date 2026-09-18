cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(PSAP_SW_APP),1)
export SPEECH_LIB := 1
export NO_MULTIMEDIA_CODEC ?= 1
# obj-y += ../../multimedia/
endif

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += ../../platform/drivers/cp_subsys/cp_subsys_msg_test.c


ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iapps/common \
	-Iapps/sensorhub \
	-Iplatform/drivers/ana \
	-Iplatform/drivers/cp_subsys \
	-Iplatform/drivers/dsp_m55 \
	-Iservices/audioflinger \
	-Iservices/mcx \
	-Iutils/hwtimer_list \
	-Iutils/list \
	-Iutils/heap \
	-Itests/sensor_hub/inc \
	-Itests/sensor_hub/core \
	-Iapps/dsp_m55 \
	-I$(LEA_PLAYER_PATH)/inc \
	-Iapps/audioplayers/a2dp_decoder_off_bth \
	-Itests/dsp_common \
	-Iapps/app_rpc \
	-Iapps/cross_core_common \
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

ifeq ($(CP_SUBSYS_TRC_TO_MCU),1)
obj-y += ../../platform/drivers/rmt_trace/
TRC_FLAGS := -Iplatform/drivers/rmt_trace -DCP_SUBSYS_TRC_TO_MCU
CFLAGS_cp_subsys_main.o += $(TRC_FLAGS)
CFLAGS_cp_subsys_trc_to_mcu.o += $(TRC_FLAGS)
endif

ifeq ($(MCU2CP_MSG_TEST),1)
CP_SUBSYS_HWTEST := 1
obj-y += ../../tests/hwtest/rmt_msg_test.c
ccflags-y += -DMCU2CP_MSG_TEST
endif

ifeq ($(MCU2CP_COMM_DEMO_TEST),1)
CP_SUBSYS_HWTEST := 1
obj-y += ../../tests/hwtest/mcu2cp_comm_test.c
ccflags-y += -DMCU2CP_COMM_DEMO_TEST
endif

ifeq ($(CPU_MAX_POWER_TEST),1)
CP_SUBSYS_HWTEST := 1
obj-y += ../../tests/cpu_max_power/
ccflags-y += -DCPU_MAX_POWER_TEST
endif

ifeq ($(COREMARK_TEST),1)
CP_SUBSYS_HWTEST := 1
obj-y += ../../tests/coremark/
ccflags-y += -DCOREMARK_TEST
endif

ifeq ($(DHRYSTONE_TEST),1)
CP_SUBSYS_HWTEST := 1
obj-y += ../../tests/dhrystone2/
ccflags-y += -DDHRYSTONE_TEST
endif

ifeq ($(SBC_TEST),1)
CP_SUBSYS_HWTEST := 1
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

ifeq ($(CP_SUBSYS_HWTEST),1)
ccflags-y += -DHWTEST -Itests/hwtest
endif

ifeq ($(SLEEP_TEST),1)
CFLAGS_cp_subsys_main.o += -DSLEEP_TEST
ifeq ($(NO_TIMER),1)
CFLAGS_cp_subsys_main.o += -DNO_TIMER
endif
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP -Iservices/audioflinger -Iservices/dma_audio/dsp -Iservices/dma_audio/common
obj-y +=  ../../platform/drivers/stream_dma_rpc/ ../../services/dma_audio/
endif

ifneq ($(APP_MCPP_SRV),)
ccflags-y += \
	-Iservices/mcpp \
	-Iutils/kfifo
endif

ifeq ($(ANC_ASSIST_DSP),1)
ccflags-y += \
	-Iapps/anc_assist/dsp_src \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Iapps/voice_assist/inc \
	-Iapps/anc_assist/inc \
	-Iutils/simo_fifo
endif

ifneq ($(DEBUG_PORT),)
CFLAGS_cp_subsys_main.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
CFLAGS_cp_subsys_main.o += -DSUBSYS_FLASH_BOOT
endif

ifeq ($(NO_FLASH_INIT),1)
CFLAGS_cp_subsys_main.o += -DNO_FLASH_INIT
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
