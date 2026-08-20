cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := Source/

subdir-ccflags-y := $(CMSIS_DSP_INCLUDE)
subdir-ccflags-y += $(CMSIS_DSP_INCLUDE)/../PrivateInclude
subdir-ccflags-y += -DARM_MATH_LOOPUNROLL -Ofast -ffast-math

#there two much warnings in the new version dsp lib
subdir-ccflags-y += -flax-vector-conversions -Wno-float-conversion -Wno-double-promotion -Wno-shadow
ifeq ($(TOOLCHAIN), armclang)
subdir-ccflags-y += -Wno-uninitialized
else
subdir-ccflags-y += -Wno-maybe-uninitialized
endif

ifneq ($(WIN_PLAT),y)
GCC_VERSION := $(shell $(CC) -dumpversion)
GCC_VER_GT_14 := $(shell printf "$(GCC_VERSION)\n14\n" | sort -V | head -1)
ifeq ($(GCC_VER_GT_14),14)
KBUILD_CPPFLAGS := $(filter-out -U__INT32_TYPE__ -D__INT32_TYPE__=int -U__UINT32_TYPE__, $(KBUILD_CPPFLAGS))
endif
endif

CMSIS_DSP_LIB_NAME := cmsis_dsp_lib_$(CPU)

$(CMSIS_DSP_LIB_NAME)-y := $(obj-y)
ifeq ($(TOOLCHAIN), armclang)
obj-y := $(CMSIS_DSP_LIB_NAME).a
else
cmsis_dsp-y := $(CMSIS_DSP_LIB_NAME).a
obj-y := cmsis_dsp.o
endif
