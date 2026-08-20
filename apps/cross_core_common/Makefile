cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
    -Iapps/common \
    -Iapps/dsp_m55 \
    -Iplatform/drivers/dsp_m55 \
    -Iplatform/drivers/dsp_m55c1 \
    -Itests/dsp_common \
    -Iplatform/drivers/cp_subsys/ \
    -Iplatform/drivers/cp_subsys1/ \
    -Iplatform/drivers/cp_subsys2/ \
    -Itests/cp_subsys/ \
    -Itests/cp_subsys1/ \
    -Itests/cp_subsys2/ \
    -Iplatform/drivers/hifi4 \
    -Iapps/dsp_hifi4

ifeq ($(T), dsp_m55)
ccflags-y += -DCROSS_CORE_DSP_M55
endif

ifeq ($(T), dsp_m55c1)
ccflags-y += -DCROSS_CORE_DSP_M55C1
endif

ifeq ($(T), cp_subsys)
ccflags-y += -DCROSS_CORE_CP_SUBSYS
endif

ifeq ($(T), cp_subsys1)
ccflags-y += -DCROSS_CORE_CP_SUBSYS1
endif

ifeq ($(T), cp_subsys2)
ccflags-y += -DCROSS_CORE_CP_SUBSYS2
endif

ifeq ($(DSP_M55), 1)
ccflags-y += -DCROSS_CORE_DSP_M55
endif

ifeq ($(DSP_M55C1), 1)
ccflags-y += -DCROSS_CORE_DSP_M55C1
endif

ifeq ($(DSP_HIFI4), 1)
ccflags-y += -DCROSS_CORE_DSP_HIFI4
endif

ifeq ($(CROSS_CORE_CP_SUBSYS),1)
ccflags-y += -DCROSS_CORE_CP_SUBSYS
endif

ifeq ($(CROSS_CORE_CP_SUBSYS1),1)
ccflags-y += -DCROSS_CORE_CP_SUBSYS1
endif

ifeq ($(CROSS_CORE_CP_SUBSYS2),1)
ccflags-y += -DCROSS_CORE_CP_SUBSYS2
endif

