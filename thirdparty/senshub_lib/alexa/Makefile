cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))


obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

LIB_BIN_DIR := thirdparty/lib/kws/alexa_lite

obj-y += models/
obj-y += libpryon_lite-PRL1000.a



subdir-ccflags-y += -Ithirdparty/senshub_lib/alexa/inc -Itests/sensor_hub/inc -Itests/sensor_hub/sensor_hub_ai



