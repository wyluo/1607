cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)
ifeq ($(WIFI_STACK_VER), 1)
obj-y := $(filter-out bwifi_p2p_interface_v2.o, $(obj-y))
else
obj-y := $(filter-out bwifi_p2p_interface_v1.o, $(obj-y))
endif

ccflags-y += -Iplatform/hal -Iplatform/cmsis/inc
ccflags-y += -Inet/wifi_stack/v2/rtos_al
ccflags-y += -Inet/wifi
ccflags-y += -Inet/net_os
ccflags-y += -Inet/dhcpd
ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv -Inet/wifi_stack/v2/wpa_agent
