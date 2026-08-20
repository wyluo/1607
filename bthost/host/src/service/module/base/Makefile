cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y := $(src_obj)

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -I./services/audio_manager/inc \
    -I./platform/drivers/bt \
    -I./utils/eshell/include \
    -I./utils/cqueue \
    -I./apps/earbuds/conn \
    -I./apps/common \
    -I./apps/key \
    -I./utils/heap \
    -I./utils/hsm \
    -I./utils/heap
