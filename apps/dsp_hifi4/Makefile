cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ifeq ($(filter 1,$(DSP_M55) $(CP_SUBSYS_TEST) $(APP_DSP_M55)), )
obj-y += ../cross_core_common/
endif

ccflags-y += \
	-Iplatform/hal \
	-Iplatform/drivers/hifi4 \
	-Iservices/mcx \
	-Iapps/common \
	-Iapps/app_rpc \
	-Iapps/app_rpc/rpc_bth_dsp \
	-Iapps/app_rpc/rpc_m55_dsp \
	-Iapps/cross_core_common

ifeq ($(APP_RPC_BTH_DSP_EN),1)
ccflags-y += -DAPP_RPC_BTH_DSP_EN
endif

ifeq ($(APP_RPC_M55_DSP_EN),1)
ccflags-y += -DAPP_RPC_M55_DSP_EN
endif