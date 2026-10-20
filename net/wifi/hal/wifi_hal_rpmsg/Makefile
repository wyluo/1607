cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc
ccflags-y += -Iplatform/drivers/wifi/
ccflags-y += -Inet/include -Inet/include/byteorder -Inet/include/os -Inet/include/unaligned
ccflags-y += -Inet/wifi_stack/v2/wpa_agent
ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv/fullmac
ccflags-y += -Inet/wifi_stack/v2/rtos_al
ccflags-y += -Inet/wifi/$(CHIP)
ccflags-y += -Iservices/aiot/factory/fhost_device/$(CHIP)
