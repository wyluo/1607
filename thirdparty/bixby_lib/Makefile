cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

BIXBY_LIB_NAME := bixby_v211_M33_GCC_001_201216

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj-y := $(obj-y:.S=.o)

LIB_BIN_DIR := thirdparty/lib/bixby
obj-y += $(BIXBY_LIB_NAME).a

AFLAGS_pcm.o += -Wa,-Ithirdparty/bixby_lib
