cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := library/

subdir-ccflags-y += -Wimplicit-function-declaration -Werror -fno-unwind-tables \
                    -fno-asynchronous-unwind-tables -ffunction-sections \
                    -fdata-sections -fmessage-length=0 -Wno-implicit-fallthrough \
                    -DXTENSA -DFLOAT_OPT_FLAG=1 \
                    -mcoproc -DHIFI4 -Dhifi4 -mlongcalls -Wno-double-promotion \
                    -DNNLIB_V2 -DMODEL_INT16=1 -DHIFI_SIMD_WIDTH=8 -Wno-shadow -O3

ifeq ($(HIFI_DSP_INCLUDE),)
export HIFI_DSP_INCLUDE := -Inn/hifi-dsp/library/include \
                           -Inn/hifi-dsp/library/include_private
endif
subdir-ccflags-y += $(HIFI_DSP_INCLUDE)

subdir-ldflags-y += -LNO:simd
