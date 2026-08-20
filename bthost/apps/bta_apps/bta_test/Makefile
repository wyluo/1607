cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*/*.c))

obj-y := $(obj_c:.c=.o)

subdir-ccflags-y += -DMODULE=SERVICE

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	$(CMSIS_DSP_INCLUDE) \
	-Iinclude/cmsis_dsp \
	-Iutils/heap \
	-Iutils/eshell/include \
	-Iapps/common
