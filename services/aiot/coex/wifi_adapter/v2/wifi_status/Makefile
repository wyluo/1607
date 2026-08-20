cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

subdir-ccflags-y += \
			-Iutils/heap \

ifeq ($(BT_NATIVE_SUPPORT),1)
KBUILD_CPPFLAGS += -Iservices/aiot/coex/bt_adapter/
endif

ifeq ($(P2P_MODE_SUPPORT),1)
subdir-ccflags-y += -Inet/wifi/wifi_p2p
endif
