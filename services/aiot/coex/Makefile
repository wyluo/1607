cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
obj-y += coex_service_main.o

ifeq ($(WIFI_BT_COEX_HCI),1)
obj-y += hci_adapter/
else
obj-y += bt_adapter/
endif
obj-y += wifi_adapter/v$(WIFI_STACK_VER)/

obj-y += bt_cmd_eshell/