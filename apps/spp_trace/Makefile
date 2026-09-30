cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iutils/kfifo \
    -Iutils/cqueue \
    -Iplatform/drivers/bt \
    -Iapps/key \
    -Iapps/common \
    -Iservices/audio_manager

ifeq ($(AUDIO_DEBUG_CMD),1)
CFLAGS_spp_trace.o += -DAUDIO_DEBUG_CMD
endif
