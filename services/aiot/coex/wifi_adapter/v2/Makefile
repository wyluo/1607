cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

obj-y += coex_service/
obj-y += wifi_status/

ifeq ($(WIFI_MODEM_COEX_ENABLE),1)
subdir-ccflags-y += -DWIFI_MODEM_COEX_ENABLE
obj-y += mdm_status/
endif
