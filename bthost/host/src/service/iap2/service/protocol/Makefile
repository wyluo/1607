cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := adapter/
obj-y += protocol/

subdir-ccflags-y += \
    $(BLUETOOTH_ADAPTER_INCLUDES) \
    -Iutils/cqueue

