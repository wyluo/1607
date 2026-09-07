cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

ifeq ($(TEST_APP_RPC),1)
obj-y += test/
endif

ifeq ($(BTH_AS_MAIN_MCU), 1)
obj-y += rpc_bth_dsp/
else
obj-y += rpc_m55_dsp/
endif

ifeq ($(HEARING_AID_DSP_ACCEL),1)
obj-y += app_rpc_ha/
CFLAGS_app_rpc_loop.o += -DHEARING_AID_DSP_ACCEL
endif

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue \
					-Iplatform/drivers/rmt_trace \
					-Iservices/corebridge/rpc_m55_dsp \
					-Iservices/corebridge/rpc_bth_dsp

ccflags-y += -Iplatform/drivers/hifi4

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP \
	-Iplatform/drivers/stream_dma_rpc \
	-Iservices/dma_audio/dsp \
	-Iservices/dma_audio/common
endif

ifeq ($(A2DP_DECODER_CROSS_CORE),1)
ccflags-y += -Iservices/a2dp_decoder_off_bth
endif