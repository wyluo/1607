cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := bwifi_mgmt.o bwifi_mgmt_core.o

ifeq ($(P2P_MODE_SUPPORT),1)
obj-y += bwifi_mgmt_p2p.o
endif

ifeq ($(NET_LWIP_SUPPORT),1)
obj-y += bwifi_mgmt_lwip.o
endif

ccflags-y := -Iplatform/hal -Iplatform/cmsis -Iplatform/cmsis/inc -Iutils/hexdump -Iutils/kfifo
ccflags-y += -Inet/include -Inet/include/byteorder -Inet/include/os -Inet/include/unaligned -Inet/security -Inet/dhcpd
ccflags-y += -Inet/libcurl/library -Inet/ping -Inet/utils -Inet/sniffer -Inet/wifi/wifi_p2p
