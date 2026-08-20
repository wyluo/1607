cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ifneq ($(BLE_ONLY_ENABLED),1)
ifeq ($(BT_SVC_MODULE_IBRT_ENABLED),1)
obj-y += tws/
else
obj-y += normal/
endif
obj-y += porting/
endif #BLE_ONLY_ENABLED

ifeq ($(BLE),1)
ifeq ($(BLE_AUDIO_ENABLED),1)
obj-y += lea/
endif #BLE_AUDIO_ENABLED
endif #BLE

obj-y += bt_focus/

subdir-ccflags-y += -DMODULE=SERVICE

ccflags-y += \
	$(BLUETOOTH_ADAPTER_INCLUDES)
