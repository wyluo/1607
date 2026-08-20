cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)chsd/*.c))
src_obj += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bt_coex/*.c))
src_obj += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj_c := $(filter %.c, $(src_obj))
obj_cpp := $(filter %.cpp, $(src_obj))


obj-y := $(obj_c:.c=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += -DMODULE=SERVICE

ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES)/inc \
    $(AUDIO_ALGORITHMS_INCLUDES) \
    -Iplatform/drivers/bt \
    -Imultimedia/inc/speech/inc \
    -Iutils/heap \
    $(CMSIS_DSP_INCLUDE) \
    -Iinclude/cmsis_dsp \
    -Iplatform/drivers/bt \
    -Iplatform/drivers/coex
