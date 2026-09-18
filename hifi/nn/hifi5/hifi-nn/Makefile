cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := algo/

subdir-ccflags-y += -Wimplicit-function-declaration -Werror -fno-unwind-tables \
                    -fno-asynchronous-unwind-tables -ffunction-sections \
                    -fdata-sections -fmessage-length=0 -Wno-implicit-fallthrough \
                    -DXTENSA -DFLOAT_OPT_FLAG=1 \
                    -mcoproc -DHIFI5 -Dhifi5 -mlongcalls -Wno-double-promotion \
                    -DNNLIB_HIFI5 -DMODEL_INT16=1 -DHIFI_SIMD_WIDTH=16 -Wno-shadow -O3

ifeq ($(HIFI_NN_INCLUDE),)
export HIFI_NN_INCLUDE := -Inn/hifi-nn/include \
                          -Inn/hifi-nn/include/nnlib \
                          -Inn/hifi-nn/algo/common/include \
                          -Inn/hifi-nn/algo/ndsp/hifi4/include \
                          -Inn/hifi-nn/algo/ndsp/hifi5/include
endif
subdir-ccflags-y += $(HIFI_NN_INCLUDE)

subdir-ldflags-y += -LNO:simd
