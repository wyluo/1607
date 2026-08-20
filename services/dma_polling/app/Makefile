cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

subdir-ccflags-y += \
	-Iplatform/drivers/dsp_m55 \
	-Iservices/audioflinger \
	-Iutils/hwtimer_list \
	-Iapps/dsp_m55 \
	-Iapps/common \
	-Iapps/app_rpc \
	-Iapps/sound_record_play \
	-Iutils/heap \
	-Iservices/dma_polling/app \
	-Iapps/cross_core_common \
	-Iservices/dma_polling/common \
	-Iutils/signal_generator \
	-Iapps/app_rpc/rpc_m55_dsp \
	-Iservices/mcx \
	-Iservices/dma_polling/dsp
