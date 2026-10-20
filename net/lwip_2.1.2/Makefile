obj-y := src/

subdir-ccflags-y += -DLWIP_DEBUG
subdir-ccflags-y += \
    -I$(LWIP_ROOT)/src/include/\
    -I$(LWIP_ROOT)/src/include/lwip/\
    -I$(LWIP_ROOT)/src/include/lwip/arch\
    -Inet/include/os/\
    -Iplatform/hal/\
    -Iplatform/cmsis/inc\
    -Inet/include/\
    -Irtos/rtx/TARGET_CORTEX_M/\
    -Inet/\
    -Inet/include/\
    -Inet/include/byteorder/\
    -Inet/include/os/\
    -Inet/include/unaligned/\
    -Inet/net80211/\
    -Inet/core/\
    -Inet/net_os/

ifeq ($(SDIO_WIFI_HOST), 1)
subdir-ccflags-y += -Inet/wifi/lwip/
else
ifeq ($(WIFI_STACK_VER), 2)
subdir-ccflags-y += -Inet/wifi/net_al/
else
subdir-ccflags-y += -Inet/wifi/lwip/
endif
endif #SDIO_WIFI_HOST

ifeq ($(LWIP_DHCP_DOES_ARP_CHECK),1)
LWIP_OPTION += -DDHCP_DOES_ARP_CHECK=1
endif # LWIP_DHCP_DOES_ARP_CHECK
ifeq ($(LWIP_NETBUF_RECVINFO),1)
LWIP_OPTION += -DLWIP_NETBUF_RECVINFO=1
endif # LWIP_NETBUF_RECVINFO
ifeq ($(LWIP_MEM_LIBC_MALLOC),1)
LWIP_OPTION += -DMEM_LIBC_MALLOC=1
endif # LWIP_MEM_LIBC_MALLOC
# LWIP_MEM_SIZE:Configure lwip inner memory. Not applicable to MEM_LIBC_MALLOC.
ifneq ($(LWIP_MEM_SIZE),)
LWIP_OPTION += -DMEM_SIZE=$(LWIP_MEM_SIZE)
endif # LWIP_MEM_SIZE
ifneq ($(TCP_SND_BUF),)
LWIP_OPTION += -DTCP_SND_BUF=$(TCP_SND_BUF)
endif
ifneq ($(TCP_WND),)
LWIP_OPTION += -DTCP_WND=$(TCP_WND)
endif

ifeq ($(LWIP_LOOPBACK_SOCK_FLOW_CTRL),1)
LWIP_OPTION += -DLWIP_LOOPBACK_SOCK_FLOW_CTRL
endif

ifneq ($(TCP_OOSEQ_MAX_PBUFS),)
LWIP_OPTION += -DTCP_OOSEQ_MAX_PBUFS=$(TCP_OOSEQ_MAX_PBUFS)
endif

ifeq ($(NET_IP4_ROUTE_SRC),1)
LWIP_OPTION += -DNET_IP4_ROUTE_SRC
endif

subdir-ccflags-y += $(LWIP_OPTION)
subdir-ccflags-y += -Wno-error=shadow
