
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(CPU),hifi4)
export __hifi4__ ?= 1
endif
ifeq ($(__hifi4__),1)
subdir-ccflags-y += -D__hifi4__=1
endif

ifeq ($(CPU),hifi5s)
export __hifi5s__ ?= 1
endif
ifeq ($(__hifi5s__),1)
subdir-ccflags-y += -D__hifi5s__=1
endif

ifeq ($(MM_PLATFORM),zsp)
export __zsp__ ?= 1
endif
ifeq ($(__zsp__),1)
subdir-ccflags-y += -D__zsp__=1
endif

mmlib_obj :=

ifneq ($(__hifi4__),1)
ifneq ($(__hifi5s__),1)
ifneq ($(__zsp__),1)
ifneq ($(wildcard $(cur_dir)/src/algorithm/fft/src/Makefile),)
mmlib_obj += src/algorithm/fft/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/iir/src/Makefile),)
mmlib_obj += src/audio/process/iir/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/adp/src/Makefile),)
mmlib_obj += src/audio/process/adp/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/fir2iir/src/Makefile),)
mmlib_obj += src/audio/process/fir2iir/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/common/src/Makefile),)
mmlib_obj += src/audio/process/common/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/drc/src/Makefile),)
mmlib_obj += src/audio/process/drc/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/limiter/src/Makefile),)
mmlib_obj += src/audio/process/limiter/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/resample/src/Makefile),)
mmlib_obj += src/audio/process/resample/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/integer_resampling/src/Makefile),)
mmlib_obj += src/audio/process/integer_resampling/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/bes_fir_filter/src/Makefile),)
mmlib_obj += src/audio/process/bes_fir_filter/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/adj_mc/src/Makefile),)
mmlib_obj += src/audio/process/adj_mc/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/reverb/src/Makefile),)
mmlib_obj += src/audio/process/reverb/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/sbcplc/src/Makefile),)
mmlib_obj += src/audio/process/sbcplc/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/dynamic_boost/src/Makefile),)
mmlib_obj += src/audio/process/dynamic_boost/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/dynamic_eq/src/Makefile),)
mmlib_obj += src/audio/process/dynamic_eq/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/bass_enhancer/src/Makefile),)
mmlib_obj += src/audio/process/bass_enhancer/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/virtual_surround_process/src/Makefile),)
mmlib_obj += src/audio/process/virtual_surround_process/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/adaptive_volume/src/Makefile),)
mmlib_obj += src/audio/process/adaptive_volume/src/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/musicplc/Makefile),)
mmlib_obj += src/audio/process/musicplc/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/head_track/Makefile),)
mmlib_obj += src/audio/process/head_track/
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/audio_ramp/Makefile),)
mmlib_obj += src/audio/process/audio_ramp/
endif

endif
endif
endif

ifneq ($(wildcard $(cur_dir)/src/audio/process/floatlimiter/src/Makefile),)
mmlib_obj += src/audio/process/floatlimiter/src/
endif

export MULTIMEDIA_DEBUG ?=1
ifeq ($(MULTIMEDIA_DEBUG),1)
KBUILD_CPPFLAGS += -DMULTIMEDIA_DEBUG
else
KBUILD_CPPFLAGS += -DNDEBUG
endif

ifeq ($(FM_ENABLE),1)
ifneq ($(wildcard $(cur_dir)src//fm/src/Makefile),)
mmlib_obj += src/fm/
endif
endif

ifeq ($(SPEECH_LIB),1)
ifneq ($(SPEECH_ARMCC_LIB),1)
ifneq ($(wildcard $(cur_dir)/src/speech/src/Makefile),)
mmlib_obj += src/speech/src/
endif
endif
endif

ifneq ($(filter 1,$(__hifi4__) $(__hifi5s__)),)
mmlib_obj += src/hifi_dsp_lib/
endif

GEN_LIB_NAME := $(CHIP)_libmultimedia

ifeq ($(CHIP_SUBSYS),sensor_hub)
GEN_LIB_NAME := $(GEN_LIB_NAME)_$(CHIP_SUBSYS)
endif

ifeq ($(CHIP_ROLE_CP),1)
ifeq ($(CHIP_SUBSYS_M55C1),1)
GEN_LIB_NAME := $(GEN_LIB_NAME)_subsys
else ifeq ($(CHIP_SUBSYS_M55C2),1)
GEN_LIB_NAME := $(GEN_LIB_NAME)_subsys1
else ifeq ($(CHIP_SUBSYS_M55C3),1)
GEN_LIB_NAME := $(GEN_LIB_NAME)_subsys2
else
GEN_LIB_NAME := $(GEN_LIB_NAME)_subsys3
endif
endif

root_dir := $(abspath $(dir $(realpath $(firstword $(MAKEFILE_LIST))))/..)
sinclude $(root_dir)/config/lib.mk
$(GEN_LIB_NAME)-y := $(mmlib_obj)

rel_src_obj :=
rel_src_obj += inc/audio/process/resample/coef/
rel_src_obj += inc/speech/

obj-y := $(GEN_LIB_NAME).a $(rel_src_obj)

ifeq ($(SPEECH_ARMCC_LIB),1)
ifeq ($(FREEMAN_ENABLED_STERO),1)
obj-y += lib_speech_${CPU}_stero.a
else
obj-y += lib_speech_${CPU}.a
endif
endif

subdir-ccflags-y += \
	-Iutils/heap \
	-Iinclude/cmsis_dsp \
	$(NN_INCLUDE) \
	$(NN_INCLUDES) \
	$(CODEC_DSP_INCLUDES) \
	-I$(APPS_DIR)/common \
	-Imultimedia/inc/

ifneq ($(LTO_CFLAGS),)
KBUILD_CFLAGS := $(filter-out $(LTO_CFLAGS),$(KBUILD_CFLAGS))
KBUILD_CPPFLAGS := $(filter-out $(LTO_CPPFLAGS),$(KBUILD_CPPFLAGS))
endif

ifneq ($(filter 1,$(__hifi4__) $(__hifi5s__)),)
subdir-ccflags-y += \
    -Imultimedia/algorithms/inc/hifi_dsp_lib \
    -Imultimedia/algorithms/inc/hifi_dsp_lib/dsp

ifeq ($(HIFI_DSP_INCLUDE),)
export HIFI_DSP_INCLUDE := -Inn/hifi-dsp/library/include \
                           -Inn/hifi-dsp/library/include_private
endif
ifeq ($(HIFI_NN_INCLUDE),)
export HIFI_NN_INCLUDE := -Inn/hifi-nn/include \
                          -Inn/hifi-nn/include/nnlib \
                          -Inn/hifi-nn/algo/common/include \
                          -Inn/hifi-nn/algo/ndsp/hifi4/include \
                          -Inn/hifi-nn/algo/ndsp/hifi5/include
endif
subdir-ccflags-y += $(HIFI_DSP_INCLUDE) $(HIFI_NN_INCLUDE) -Wno-implicit-function-declaration
endif

# C++ targets of this library only: -fno-rtti/-fno-threadsafe-statics are C++-only
# options, so they must go to C++_ONLY_FLAGS and not to subdir-ccflags-y (the latter
# is also passed to the C/asm compilers, which reject them under -Werror).
# Effect is still limited to the C++ objects of this subtree: C++_ONLY_FLAGS is
# appended here and inherited by all sub directories of multimedia/algorithms.
# -fno-threadsafe-statics: libc++ <__threading_support> emits weak copies of
#   __external_threading_tls_get (non-trivial local static) into any C++ TU that pulls
#   <mutex> in; its __cxa_guard_acquire reference drags the whole libstdc++ EH runtime
#   (guard.o/eh_*/unwind-dw2*/vterminate/cp-demangle, ~48KB) into the DSP image.
# -fno-rtti: also drop typeinfo (tinfo.o) for the polymorphic layer classes.
C++_ONLY_FLAGS += -fno-threadsafe-statics -fno-rtti
