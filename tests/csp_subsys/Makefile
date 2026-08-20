cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y += ../../platform/drivers/csp_subsys/csp_subsys_msg_test.c

ifeq ($(PSAP_SW_APP),1)
export SPEECH_LIB := 1
export NO_MULTIMEDIA_CODEC ?= 1
obj-y += ../../multimedia/ ../../multimedia/algorithms/ platform/drivers/codec_dsp/
endif

ccflags-y += \
	-Iplatform/drivers/csp_subsys \
	-Iutils/hwtimer_list \
	-Itests/hwtest

ifeq ($(NOAPP),1)
ccflags-y += -DNOAPP
endif

ifeq ($(CSP_SUBSYS_TRC_TO_MCU),1)
obj-y += ../../platform/drivers/rmt_trace/
TRC_FLAGS := -Iplatform/drivers/rmt_trace -DCSP_SUBSYS_TRC_TO_MCU
CFLAGS_csp_subsys_main.o += $(TRC_FLAGS)
CFLAGS_csp_subsys_trc_to_mcu.o += $(TRC_FLAGS)
endif

ifeq ($(MCU2CSP_MSG_TEST),1)
obj-y += ../../tests/hwtest/rmt_msg_test.c
ccflags-y += -DMCU2CSP_MSG_TEST
endif

ifeq ($(MCU2CSP_COMM_DEMO_TEST),1)
obj-y += ../../tests/hwtest/mcu2csp_comm_test.c
ccflags-y += -DMCU2CSP_COMM_DEMO_TEST
endif

ifeq ($(CPU_MAX_POWER_TEST),1)
obj-y += ../../tests/cpu_max_power/
ccflags-y += -DCPU_MAX_POWER_TEST
endif

ifeq ($(HWTIMER_LIST_TEST),1)
ccflags-y += -DHWTIMER_LIST_TEST
endif

ifeq ($(WDT_TEST),1)
obj-y += ../../tests/hwtest/wdt_test.c
ccflags-y += -DWDT_TEST
endif

ifeq ($(SLEEP_TEST),1)
CFLAGS_csp_subsys_main.o += -DSLEEP_TEST
ifeq ($(NO_TIMER),1)
CFLAGS_csp_subsys_main.o += -DNO_TIMER
endif
endif

ifeq ($(DMA_AUDIO_APP),1)
obj-y += \
	../../platform/drivers/stream_dma_rpc/ \
	../../services/dma_audio/dsp/

ccflags-y += -DDMA_AUDIO_APP -Iservices/audioflinger -Iservices/dma_audio/dsp -Iservices/dma_audio/common
ifeq ($(DMA_AUDIO_APP_DYN_ON),1)
ccflags-y += -DDMA_AUDIO_APP_DYN_ON
endif
endif

ifneq ($(APP_MCPP_SRV),)
ccflags-y += \
	-Iservices/mcpp \
	-Iutils/kfifo
endif

ifneq ($(DEBUG_PORT),)
CFLAGS_csp_subsys_main.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(SUBSYS_FLASH_BOOT),1)
CFLAGS_csp_subsys_main.o += -DSUBSYS_FLASH_BOOT
endif

ifeq ($(NO_FLASH_INIT),1)
CFLAGS_csp_subsys_main.o += -DNO_FLASH_INIT
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)
