cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iplatform/hal
ccflags-y += -Iplatform/drivers/bt_host -Itests/bt_host -Itests/sensor_hub/core
ccflags-y += -Iplatform/drivers/bt_controller
ccflags-y += -Iplatform/drivers/sensor_hub
ccflags-y += -Iplatform/drivers/hifi4
ccflags-y += -Itests/mem_test -Itests/hwtest

PT_CLI_KEY ?= 0
PT_WORK_QUEUE ?= 1
RPC_PIPE ?= 0
BTH_TC ?= 1
MEM_TC ?= 1

ifeq ($(DMA_TEST),1)
ccflags-y += -DDMA_TEST
endif

ifeq ($(PT_APP),1)
RPC_PIPE := 1
ccflags-y += -DPT_APP
ifeq ($(PT_SVR),1)
ccflags-y += -DPT_SVR
ifeq ($(PT_SVR_BTH),1)
PT_APP_COMP_BTH_DRV	?= 1
ccflags-y += -DPT_SVR_BTH
ifneq ($(MTEST_BTH_CORE_FREQ),)
ccflags-y += -DMTEST_BTH_CORE_FREQ=$(MTEST_BTH_CORE_FREQ)
endif
endif
ifeq ($(PT_SVR_BTC),1)
PT_APP_COMP_BTC_DRV	?= 1
ccflags-y += -DPT_SVR_BTC
endif
ifeq ($(PT_SVR_SENS),1)
PT_APP_COMP_SENS_DRV	?= 1
ccflags-y += -DPT_SVR_SENS
ifneq ($(MTEST_SENS_CORE_FREQ),)
ccflags-y += -DMTEST_SENS_CORE_FREQ=$(MTEST_SENS_CORE_FREQ)
endif
endif
ifeq ($(PT_SVR_SYS),1)
PT_APP_COMP_SYS_DRV	?= 1
ccflags-y += -DPT_SVR_SYS
endif
ifeq ($(PT_SVR_DSP),1)
PT_APP_COMP_HIFH_DRV	?= 1
ccflags-y += -DPT_SVR_DSP
endif

ifeq ($(PT_SVR_HIGH_LOAD),1)
ccflags-y += -DPT_SVR_HIGH_LOAD
ifeq ($(CPU_MP_TEST),1)
ccflags-y += -DCPU_MP_TEST
obj-y += ../cpu_m33_maxpwr_test.o
endif
endif
endif # PT_SVR

ifeq ($(PT_CLI),1)
ccflags-y += -DPT_CLI
ifeq ($(PT_CLI_SYS),1)
PT_APP_COMP_SYS_DRV	?= 1
ccflags-y += -DPT_CLI_SYS
endif
ifeq ($(PT_CLI_BTH),1)
PT_APP_COMP_BTH_DRV	?= 1
ccflags-y += -DPT_CLI_BTH
ccflags-y += -Iplatform/drivers/dsp_m55
endif
ifeq ($(PT_CLI_SENS),1)
PT_APP_COMP_SENS_DRV	?= 1
ccflags-y += -DPT_CLI_SENS
endif
ifeq ($(PT_CLI_DSP),1)
PT_APP_COMP_DSP_DRV	?= 1
ccflags-y += -DPT_CLI_DSP
endif
ifeq ($(PT_CLI_KEY),1)
ccflags-y += -DPT_CLI_KEY
endif
ifeq ($(PT_CLI_AT),1)
ccflags-y += -DPT_CLI_AT
endif
endif # PT_CLI

ifeq ($(PT_WORK_QUEUE),1)
ccflags-y += -DPT_WORK_QUEUE
endif

endif # PT_APP

ifeq ($(RPC_PIPE),1)
ccflags-y += -DRPC_PIPE
endif

ifeq ($(MEM_TC),1)
ccflags-y += -DMEM_TC
endif

ifeq ($(BTH_TC),1)
ccflags-y += -DBTH_TC
endif

PT_APP_COMP_BTH_DRV		?= 0
PT_APP_COMP_BTC_DRV		?= 0
PT_APP_COMP_SENS_DRV	?= 0
PT_APP_COMP_DSP_DRV		?= 0
PT_APP_COMP_SYS_DRV		?= 0

ifeq ($(PT_APP_COMP_BTH_DRV),1)
ifeq ($(filter-out best1600 best1603,$(CHIP)),)
obj-y += ../../../../platform/drivers/bt_host/
endif
endif
ifeq ($(PT_APP_COMP_BTC_DRV),1)
obj-y += ../../../../platform/drivers/bt_controller/
endif
ifeq ($(PT_APP_COMP_SENS_DRV),1)
obj-y += ../../../../platform/drivers/sensor_hub/
endif
ifeq ($(PT_APP_COMP_SYS_DRV),1)
obj-y += ../../../../platform/drivers/dsp_m55/
endif
ifeq ($(PT_APP_COMP_DSP_DRV),1)
obj-y += ../../../../platform/drivers/hifi4/
endif

