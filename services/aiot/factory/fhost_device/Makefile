cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(CHIP)/

ifeq ($(RF_TRACE_BY_SPRINTF),1)
ccflags-y += -D__RF_TRACE_BY_SPRINTF__
endif
