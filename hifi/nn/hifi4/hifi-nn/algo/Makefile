cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifneq ($(wildcard $(cur_dir)kernels),)
obj-y :=
obj-y += common/
obj-y += kernels/
obj-y += layers/
obj-y += ndsp/
else
LIB_BIN_DIR := $(HIFI_LIB_PATH)/hifi-nn/algo/libs
endif

ifeq ($(XTENSA_CORE), hifi4_bes_asic_call0_abi)
HIFI_NN_LIB_NAME := lib_hifi_nn_call0_abi_$(CPU)
else
HIFI_NN_LIB_NAME := lib_hifi_nn_$(CPU)
endif
$(HIFI_NN_LIB_NAME)-y := $(obj-y)
obj-y := $(HIFI_NN_LIB_NAME).a
