cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*/*.c))

obj-y := $(obj_c:.c=.o)

subdir-ccflags-y += -DMODULE=SERVICE

ccflags-y += \
	$(CMSIS_DSP_INCLUDE) \
	-Iinclude/cmsis_dsp \
	-Iutils/heap \
	-Iutils/eshell/include \
	-Ibthost/host/src/pts \
	-Ibthost/host/src/pts/bt_pts_cmd \
	-Ibthost/host/src/pts/ble_pts_cmd \
	-Ibthost/host/src/middleware \
	-Ibthost/host/src/adapter/inc/nv \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	$(BTH_STACK_INCLUDES)
