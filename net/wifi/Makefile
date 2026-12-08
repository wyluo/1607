cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
#obj-y := $(obj-y:.c=.o)
obj-y :=
ccflags-y :=

ifneq ($(FHOST_DEVICE),1)
obj-y += bwifi_interface_v$(WIFI_STACK_VER).o
ifeq ($(WIFI_STACK_VER), 2)
obj-y += bwifi_mgmt/
subdir-ccflags-y += -Inet/wifi/bwifi_mgmt
endif
ifeq ($(NET_LWIP_SUPPORT), 1)
obj-y += bwifi_lwip_v$(WIFI_STACK_VER).o
endif
ifeq ($(P2P_MODE_SUPPORT),1)
obj-y += wifi_p2p/
endif # P2P_MODE_SUPPORT
ifeq ($(WIFI_DMAC_SUPPORT),1)
obj-y += wifi_dmac/
KBUILD_CPPFLAGS += -DWIFI_SHORT_MACHDR
endif
ifeq ($(WIFI_NAN_SUPPORT),1)
obj-y += wifi_nan/nan_hw_test/
endif
ifeq ($(AWARE_MODE_SUPPORT),1)
obj-y += wifi_nan/
ifeq ($(AWARE_BUILD_IN_APP),1)
obj-y += wifi_nan/nan_app/
KBUILD_CPPFLAGS += -DAWARE_BUILD_IN_APP
endif
endif
ifeq ($(NET_WIFI_RXF_HELPER),1)
obj-y += bwifi_rxf.o
endif
ifeq ($(WIFI_STA_AUX_SUPPORT),1)
obj-y += wifi_sta_aux/
endif
endif # FHOST_DEVICE

ifeq ($(P2P_MODE_SUPPORT),1)
ccflags-y += -Inet/wifi/wifi_p2p
endif

ifeq ($(AWARE_MODE_SUPPORT),1)
ccflags-y += -Inet/wifi/wifi_nan
endif

# Fhost device
ifeq ($(FHOST_SDIO_DEVICE),1)
obj-y += wifi_device_sdio/
else
ifeq ($(FHOST_RPMSG_DEVICE),1)
obj-y += wifi_rpmsg/wifi_device_rpmsg.o wifi_rpmsg/rpmsg_device_adapter.o
endif
endif # FHOST_SDIO_DEVICE

# Fhost master
ifeq ($(SDIO_WIFI_HOST),1)
obj-y += hal/wifi_hal_sdio/
endif
ifeq ($(WIFI_HOST_RPMSG),1)
obj-y += hal/wifi_hal_rpmsg/
obj-y += wifi_rpmsg/wifi_host_rpmsg.o wifi_rpmsg/rpmsg_host_adapter.o
else
# Native wifi hal
ifeq ($(CHIP_HAS_WIFI),1)
obj-y += wifi_mac_ind.o
ifeq ($(WIFI_STACK_VER), 1)
obj-y += $(CHIP)/
else
obj-y += hal/wifi_hal_native/
endif
endif # CHIP_HAS_WIFI
endif # WIFI_HOST_RPMSG

ifeq ($(IEEE80211R_SUPPORT), 1)
subdir-ccflags-y += -DIEEE80211R_SUPPORT
endif

ifeq ($(IEEE80211W_SUPPORT), 1)
subdir-ccflags-y += -DIEEE80211W_SUPPORT
endif

ifeq ($(SAE_SUPPORT), 1)
subdir-ccflags-y += -DSAE_SUPPORT
endif

ifeq ($(WAPI_SUPPORT), 1)
subdir-ccflags-y += -DWAPI_SUPPORT
endif

ifeq ($(WIFI_ENABLE),1)
ifeq ($(UTILS_ESHELL_EN),1)
obj-y += eshell_wifi.o
ifeq ($(NET_PING_SUPPORT),1)
CFLAGS_eshell_wifi.o += -DNET_PING_SUPPORT
endif
ifeq ($(NET_APP_SUPPORT),1)
CFLAGS_eshell_wifi.o += -DNET_APP_SUPPORT
endif
endif
endif

ifeq ($(ADVANCED_CSA_SUPPORT),1)
subdir-ccflags-y += -DADVANCED_CSA_SUPPORT
endif

ifeq ($(ACS_SUPPORT),1)
subdir-ccflags-y += -DACS_SUPPORT
endif

ccflags-y += -Iplatform/hal -Iplatform/cmsis/inc -Iutils/hexdump -Iutils/kfifo/
ccflags-y += -Inet/dhcpd/
ccflags-y += -Inet/libcurl/library/ -Inet/ping/ -Inet/utils/ -Inet/sniffer/

ifeq ($(WIFI_STACK_VER),2)
ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv -Inet/wifi_stack/v2/wpa_agent
endif

ifeq ($(NET_UNIT_SOCKET_TEST),1)
ccflags-y += -Iservices/aiot/wifi_unit_test/test_socket/ -Iinclude/rtos/freertos/ -Iinclude/rtos/freertos/ARM_CM33/ -Irtos/liteos/liteos_a/kernel/common/ -Inet/lwip_2.1.2/src/include/lwip/
endif

ifeq ($(WIFI_NET_TOOL_SUPPORT),1)
ccflags-y += -Iservices/aiot/net_test_tool/
endif

ifeq ($(NET_LWIP_IPV6_SUPPORT),1)
ccflags-y += -Iservices/aiot/wifi_unit_test/ipv6/
endif

ifneq ($(LWIP_MEM_SIZE),)
ccflags-y += -DLWIP_MEM_SIZE=$(LWIP_MEM_SIZE)
endif

ifeq ($(WIFI_PM),1)
subdir-ccflags-y += -D__WIFI_PM__
endif

ifeq ($(WIFI_SPURIOUS_FRAME_RECV_SUPPORT),1)
subdir-ccflags-y += -DWIFI_SPURIOUS_FRAME_RECV_SUPPORT
endif

ifeq ($(IEEE8021X_SUPPORT),1)
obj-y += wifi_eap/
ccflags-y += -Inet/wifi/wifi_eap
endif

ifeq ($(WIFI_FAST_DHCP_RETRANSMIT), 1)
ccflags-y += -DWIFI_FAST_DHCP_RETRANSMIT
endif

ifeq ($(WIFI_ADD_EXT_VENDOR_IE),1)
obj-y += wifi_ext/
ccflags-y += -Inet/wifi/wifi_ext
ccflags-y += -DWIFI_ADD_EXT_VENDOR_IE
endif
