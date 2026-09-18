cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
subdir-ccflags-y := -DBES_MODIFICATION

obj-y += hifi-nn/algo/
obj-y += hifi-dsp/library/
obj-y += tflite-micro/

ifeq ($(HIFI_LIB_PATH),)
export HIFI_LIB_PATH := nn
endif
