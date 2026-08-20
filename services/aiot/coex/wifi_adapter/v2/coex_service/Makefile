cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
obj-y := app_wifi_bt_coex_service_process.o app_wifi_bt_coex_service_thread.o
obj-y += app_wifi_bt_coex_cmd_to_wifi.o

subdir-ccflags-y += -Iutils/heap
subdir-ccflags-y += -Iservices/aiot/coex/

ifeq ($(BT_NATIVE_SUPPORT),1)
subdir-ccflags-y += -Iservices/aiot/coex/bt_adapter/
endif

ifeq ($(P2P_MODE_SUPPORT),1)
subdir-ccflags-y += -Inet/wifi/wifi_p2p
endif
