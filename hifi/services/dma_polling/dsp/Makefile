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
	-Iutils/heap \
	-Iservices/dma_polling/app \
	-Iapps/cross_core_common \
	-Iservices/dma_polling/common \
	-Iapps/psap_sw/dsp/bes \
	-Iservices/dma_audio/common \
	-Iplatform/drivers/codec_dsp \
	-Iservices/nv_section/aud_section \
	-Iservices/audio_dump/include \
	-Iservices/mcx \
	-Iservices/nv_section/include
