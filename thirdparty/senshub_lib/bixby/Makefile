cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c $(cur_dir)src/*.cpp $(cur_dir)src/*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

obj-y += LIB_PDT_NN31K_CM4_V211.a

ccflags-y += -Ithirdparty/senshub_lib/bixby/inc -Itests/sensor_hub/inc -Itests/sensor_hub/sensor_hub_ai

AFLAGS_pcm.o += -Wa,-Ithirdparty/senshub_lib/bixby/models
