cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifneq ($(wildcard $(cur_dir)audio),)
obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.S=.o)

obj-y += audio/
obj-y += complexf/
obj-y += diag/
obj-y += fft/
obj-y += fir/
obj-y += fit/
obj-y += fitf/
obj-y += id/
obj-y += iir/
obj-y += iirf/
obj-y += img/
obj-y += math/
obj-y += mathf/
obj-y += matinv/
obj-y += matinvf/
obj-y += matop/
obj-y += matopf/
obj-y += tables/
obj-y += twiddles/
obj-y += vector/
obj-y += vectoref/
obj-y += vectorf/
else
LIB_BIN_DIR := $(HIFI_LIB_PATH)/hifi-dsp/library/libs
endif

ifeq ($(XTENSA_CORE), hifi4_bes_asic_call0_abi)
HIFI_DSP_LIB_NAME := lib_hifi_dsp_call0_abi_$(CPU)
else
HIFI_DSP_LIB_NAME := lib_hifi_dsp_$(CPU)
endif
$(HIFI_DSP_LIB_NAME)-y := $(obj-y)
obj-y := $(HIFI_DSP_LIB_NAME).a

obj-y += bes/
