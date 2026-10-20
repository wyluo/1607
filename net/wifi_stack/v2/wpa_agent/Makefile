cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += -Inet/wifi_stack/v2/rtos_al
ccflags-y += -Inet/wifi_stack/v2/net_al
ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv/fullmac
