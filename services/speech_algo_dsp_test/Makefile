cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

CFLAGS_speech_algo_dsp_test.o += -Iplatform/drivers/hifi4

ifeq ($(DSP_HIFI4_TRC_TO_MCU),1)
CFLAGS_speech_algo_dsp_test.o += -DDSP_HIFI4_TRC_TO_MCU
ifeq ($(RMT_TRC_IN_MSG_CHAN),1)
CFLAGS_speech_algo_dsp_test.o += -DRMT_TRC_IN_MSG_CHAN
endif
endif
