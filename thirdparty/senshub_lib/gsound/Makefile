cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c $(cur_dir)src/*.cpp $(cur_dir)src/*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

LIB_BIN_DIR := thirdparty/lib/gsound
obj-y += libcortexm4_google_hotword_dsp_multi_bank_api.a

ccflags-y += -Ithirdparty/senshub_lib/gsound/inc \
	-Iconfig/_default_cfg_src_/res/gs_hw \
	-Itests/sensor_hub/inc \
	-Itests/sensor_hub/sensor_hub_ai
