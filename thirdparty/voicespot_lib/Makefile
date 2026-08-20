cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c $(cur_dir)src/*.cpp $(cur_dir)src/*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

obj-y += libRDSP_VS_MODEL_CM4.a libRDSP_VS_VOICESPOT_CM4.a


#KWS_LIB_NAME := lib_voicespot

#$(KWS_LIB_NAME)-y := $(obj-y)

#obj-y := $(KWS_LIB_NAME).a

ccflags-y += \
	-Ithirdparty/voicespot_lib/include \
	-Iutils/heap \
	-DARM_MATH_CM4 -D__FPU_PRESENT -DFLOATING_POINT -DWEBRTC_ARCH_ARM_V7 -DCONFIG_NEWLIB_LIBC=y \
	-mfpu=fpv4-sp-d16 -mfloat-abi=hard -fsingle-precision-constant




