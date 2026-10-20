obj-y :=

LIB_NAME := libnet

ifeq ($(USE_TRACE_ID), 1)
LIB_NAME := $(LIB_NAME)_log_compressed
endif

ifeq ($(WIFI_CONN),1)
LIB_NAME_WIFI_STACK := libwifistack_conn
else
LIB_NAME_WIFI_STACK := libwifistack
endif

ifeq ($(USE_TRACE_ID), 1)
LIB_NAME_WIFI_STACK := $(LIB_NAME_WIFI_STACK)_log_compressed
endif

ifneq ($(SDK), 1)
export NET_COMMIT_ID := $(shell cd $(dir $(lastword $(MAKEFILE_LIST))) && git rev-parse --short HEAD)$(shell cd $(dir $(lastword $(MAKEFILE_LIST))) && git diff --quiet || echo "-dirty")
export NET_BUILD_DATE := $(shell date "+%Y%m%d_%H:%M:%S")

src_obj += utils/

ifeq ($(CHIP_HAS_WIFI), 1)
ifeq ($(WIFI_ENABLE), 1)
ifeq ($(WIFI_STACK_VER), 1)
src_obj += security/
endif
src_obj += net_os/
endif
endif

ifeq ($(NET_TELNET_SERVER_SUPPORT),1)
src_obj += telnet/
endif

ifeq ($(NET_KCP_SUPPORT),1)
src_obj += kcp/
endif

ifeq ($(NET_JANSSSON_SUPPORT),1)
src_obj += jansson/
endif

ifeq ($(NET_JSMN_SUPPORT),1)
src_obj += jsmn/
endif

ifeq ($(NET_NGHTTP2_SUPPORT),1)
src_obj += nghttp2/
endif

ifeq ($(NET_OPENSSL_SUPPORT),1)
export NET_OPENSSL_VER ?= openssl-1.1.1i
src_obj += $(NET_OPENSSL_VER)/
endif

ifeq ($(SNIFFER_MODE_SUPPORT),1)
src_obj += sniffer/
endif

ifneq ($(NUTTX_BUILD),1)
ifeq ($(AP_MODE_SUPPORT),1)
src_obj += dhcpd/
endif
endif

ifeq ($(NET_RNDIS_SUPPORT),1)
src_obj += rndis/
endif

ifeq ($(MIRACAST_SUPPORT),1)
src_obj += miracast/
endif

ifeq ($(VOWLAN_SUPPORT),1)
src_obj += vowlan/
endif

ifeq ($(IMS_SUPPORT),1)
src_obj += ims/
endif

ifeq ($(LTE_SUPPORT),1)
src_obj += lte/
endif

ifeq ($(IPSEC_SUPPORT),1)
src_obj += ipsec/
endif

ifeq ($(ADHOC_MODE_SUPPORT),1)
src_obj += wifi/wifi_adhoc/
endif

ifeq ($(HARQ_MODE_SUPPORT),1)
src_obj += wifi/wifi_harq/
endif

$(LIB_NAME)-y := $(src_obj)

ifeq ($(CHIP_HAS_WIFI), 1)
ifeq ($(WIFI_ENABLE), 1)
$(LIB_NAME_WIFI_STACK)-y += wifi_stack/v$(WIFI_STACK_VER)/
endif
endif

endif

obj-y += $(LIB_NAME).a
ifeq ($(CHIP_HAS_WIFI), 1)
ifeq ($(WIFI_ENABLE), 1)
obj-y += $(LIB_NAME_WIFI_STACK).a
endif
endif

ifeq ($(NET_LWIP_SUPPORT),1)
ifeq ($(NET_LWIP_EXTERN),0)
ifeq ($(LWIP_MEM_OVERLAY),1)
lwip_lib-y := $(LWIP_VER)/
obj-y += lwip_lib.o
else
obj-y += $(LWIP_VER)/
endif
endif
endif

ifeq ($(NET_IPERF3_SUPPORT),1)
obj-y += iperf3/
else
ifeq ($(WIFI_IPERF_SUPPORT),1)
obj-y += iperf/
endif
endif

ifeq ($(NET_PING_SUPPORT),1)
obj-y += ping/
endif

ifeq ($(WIFI_CONN),1)
obj-y += ../platform/drivers/conn/
else
ifneq ($(WIFI_RF_TEST_ONLY),1)
obj-y += wifi/
endif
endif

ifeq ($(NET_LIBCURL_SUPPORT),1)
obj-y += libcurl/
endif

ifeq ($(NET_MBEDTLS_SUPPORT),1)
obj-y += mbedtls/
endif

ifeq ($(NET_FTP_CLIENT_SUPPORT),1)
obj-y += ftp_client/
endif

ifeq ($(NET_FTPD_SUPPORT),1)
obj-y += ftpd/
endif

ifeq ($(NET_MBEDTLS_CLIENT_SUPPORT),1)
obj-y += mbedtls_client/
endif

ifeq ($(NET_CJSON_SUPPORT),1)
obj-y += cJSON/
endif

ifeq ($(NET_WEBSVR_SUPPORT),1)
obj-y += websvr/
endif

ifeq ($(MALINKER_SUPPORT), 1)
obj-y += malinker/
endif

ifeq ($(NET_ERPC_SUPPORT),1)
obj-y += erpc/
endif

ifeq ($(SDIO_WIFI_HOST),1)
obj-y += ../platform/drivers/conn/
subdir-ccflags-y += -Iplatform/drivers/conn -Iplatform/drivers/conn/rtos_host
endif

ifeq ($(FHOST_SDIO_DEVICE),1)
obj-y += ../platform/drivers/conn/
subdir-ccflags-y += -Iplatform/drivers/conn -Iplatform/drivers/conn/rtos_device
endif

ifeq ($(NET_MUSIC_SUPPORT), 1)
obj-y += net_music/
endif

ifeq ($(NET_LIBRWS_SUPPORT),1)
obj-y += librws/
KBUILD_CFLAGS += -DNET_LIBRWS_SUPPORT -DWEBSOCKET_SSL_ENABLE -DRWS_OS_CMSIS
ifeq ($(LIBRWS_USE_LIST),1)
ifneq ($(LIBRWS_MAX_SIZE),)
KBUILD_CFLAGS += -DLIBRWS_MAX_SIZE=$(LIBRWS_MAX_SIZE)
endif
KBUILD_CFLAGS += -DLIBRWS_USE_LIST
endif
endif

obj-y += net_main.o

subdir-ccflags-y +=\
    -Inet\
    -Inet/wifi\
    -Inet/wifi/wifi_rpmsg\
    -Inet/net_os\
    -Inet/utils\
    -Inet/include/os/\
    -Iservices/nvrecord/\
    -Iservices/cp_boot/ \
    -Iservices/aiot/factory/fhost_device/$(CHIP) \
    -Iservices/aiot/net_debug/ \
    -Iservices/nv_section/factory_section \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/wifi/$(CHIP) \
    -Iutils/heap/ \
    -Iservices/aiot/factory/

ifeq ($(NET_LWIP_SUPPORT),1)
subdir-ccflags-y +=\
    -I$(LWIP_ROOT)/src/include \
    -I$(LWIP_ROOT)/src/include/$(POSIX_PATH) \
    -I$(LWIP_ROOT)/src/include/lwip/arch \
    -I$(LWIP_ROOT)/src/include/ipv4/
endif

#WiFi common feature
#subdir-ccflags-y += -DCUSTOM_FEATURE

ifeq ($(WIFI_HIGH_PERFORMANCE_MODE), 1)
ifneq ($(filter best2001 best2003 best2005 best2007hs best2008p,$(CHIP)),)
subdir-ccflags-y += -DNET_HIGHEST_FREQ=HAL_CMU_FREQ_390M
else
subdir-ccflags-y += -DNET_HIGHEST_FREQ=HAL_CMU_FREQ_208M
endif
else
subdir-ccflags-y += -DNET_HIGHEST_FREQ=HAL_CMU_FREQ_104M
endif

ifeq ($(WIFI_STACK_VER), 1)
#subdir-ccflags-y += -DBES_SOFT_AGC_ANTI_NOISE
#subdir-ccflags-y += -DKEY_FRAME_SW_RETRY
#build lwip need.
subdir-ccflags-y += -Inet/wifi_stack/v1/lwip
endif

ifeq ($(SDIO_WIFI_HOST),1)
subdir-ccflags-y += -Inet/wifi_stack/v1/lwip
else
ifeq ($(WIFI_STACK_VER),2)
#adapt lwip.
subdir-ccflags-y += -Inet/wifi_stack/v2/net_al
ifeq ($(NUTTX_BUILD), 1)
subdir-ccflags-y += -Inet/wifi_stack/v2/net_al/nuttx
else
subdir-ccflags-y += -Inet/wifi_stack/v2/net_al/lwip
endif # NUTTX_BUILD
else
subdir-ccflags-y += -Inet/wifi_stack/v1/net_al
subdir-ccflags-y += -Inet/wifi_stack/v1/net_al/lwip
endif
endif

ifeq ($(P2P_SERVICE_SUPPORT),1)
subdir-ccflags-y += -Inet/wifi/p2p_services
endif

ifeq ($(SDIO_WIFI_HOST),1)
subdir-ccflags-y += -Inet/wifi/wifi_host_sdio
endif

ifeq ($(NTS_HEAP_OVERLAY_WFCALI),1)
subdir-ccflags-y += -DNTS_HEAP_OVERLAY_WFCALI
subdir-ccflags-y += -DNET_HEAP_START=$(RAM_SIZE)+$(BT_RAMRUN_SIZE) -DNET_HEAP_END=$(RAM_SIZE)+$(BT_RAMRUN_SIZE)+$(RAM_RSV_SIZE)
endif

ifeq ($(WIFI_BT_COEX_SERVICE),1)
subdir-ccflags-y += -Iservices/aiot/coex/
endif

ifeq ($(NET_HEAP_IN_PSRAM),1)
subdir-ccflags-y += -DNET_HEAP_IN_PSRAM
endif

ifeq ($(NET_BUF_IN_PSRAM),1)
subdir-ccflags-y += -DNET_BUF_IN_PSRAM
endif

ifeq ($(BEST2002_BOOT_FOR_DPD),1)
subdir-ccflags-y += -DBEST2002_BOOT_FOR_DPD
endif

ifeq ($(OWE_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_SHRINK_EVP
endif

ifeq ($(NETWORK_AGENT_SUPPORT),1)
subdir-ccflags-y += -Inet/wifi_stack/v2/net_agent/
endif

ifeq ($(WIFI_RM_EXTEND_SUPPORT),1)
subdir-ccflags-y += -D__WIFI_RM_EXTEND__
endif

ifeq ($(WIFI_SOFTAP_RECOVERY_SUPPORT),1)
subdir-ccflags-y += -D__WIFI_SOFTAP_RECOVERY__
endif

ifeq ($(WIFI_P2P_RECOVERY_SUPPORT),1)
subdir-ccflags-y += -D__WIFI_P2P_RECOVERY__
endif

ifeq ($(DEFAULT_BSS_IN_PSRAM),1)
subdir-ccflags-y += -DDEFAULT_BSS_IN_PSRAM
endif

ifeq ($(WIFI_PM_EXTEND),1)
subdir-ccflags-y += -D__WIFI_PM_EXTEND__
endif

ifeq ($(WIFI_RMT_IPC_MSG_SUPPORT),1)
subdir-ccflags-y += -DWIFI_RMT_IPC_MSG
subdir-ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv/fullmac/rmt_ipc_msg/
endif

ifeq ($(DHCPD_DNS_SERVER_DISABLE),1)
subdir-ccflags-y += -DDHCPD_DNS_SERVER_DISABLE
endif

ifeq ($(DHCPD_NTP_SERVER_ENABLE),1)
subdir-ccflags-y += -DDHCPD_NTP_SERVER_ENABLE
endif

# __SEC_NETIF_SUPPORT__ is defined when either P2P or STA AUX is enabled,
# indicating that a secondary network interface is present.
ifneq ($(filter 1,$(P2P_MODE_SUPPORT) $(WIFI_STA_AUX_SUPPORT)),)
KBUILD_CPPFLAGS += -D__SEC_NETIF_SUPPORT__
endif
