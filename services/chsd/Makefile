
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += -DMODULE=SERVICE

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES)/inc \
     $(AUDIO_ALGORITHMS_INCLUDES) \
    -Imultimedia/inc/speech/inc \
    -Iutils/heap \
    $(CMSIS_DSP_INCLUDE)

CHSD_LIB_NAME := libchsd
$(CHSD_LIB_NAME)-y := $(src_obj)
obj-y := $(CHSD_LIB_NAME).a