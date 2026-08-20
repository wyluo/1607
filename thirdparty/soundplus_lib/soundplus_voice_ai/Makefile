cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)
obj-y := $(obj-y:.cpp=.o)

LIB_BIN_DIR := thirdparty/lib/soundplus/
obj-y += kwslib.a

subdir-ccflags-y +=  \
	-Iutils/heap \
	$(CMSIS_DSP_INCLUDE) \
	-Iinclude/cmsis_dsp/ \
	-Iapps/soundplus/soundplus_voice_ai
