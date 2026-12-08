# WiFi memory statistics
# STA mode:
#	- The peak memory usage of scan process is 80K
#	- Each network configuration requires an average of 3.5K of memory size (OPEN: 1K, WPA2: 3.5K, WPA3: 4.5K),
#	  max memory usage of network configs is 3.5K * WIFI_MAX_SSID_CFG_COUNT = 35K
#	- Therefore, when only STA is used, the memory should be 80 + 35 = 115K
# Softap mode:
#	- When softap start, requires 32K of memory size (OPEN: 27K, WPA2: 31K, WPA3: 32K)
#	- Each STA connection requires memory size according to the security mode (OPEN: 0.5K, WPA2: 1.5K, WPA3: 6.5K)
#	  max memory usage of sta connection is 6.5K * WIFI_PEER_STA_MAX = 65K
#	- Therefore, when AP_MODE_SUPPORT=1, the memory should increase by 32 + 65 = 97K,
# P2P mode:
#	- P2P listen stage requires 20K of memory size
#	- P2P GO:
#	  - First GC is connected, 20K memory more is consumed
#	  - Each GC connection requires 3K of memory size
#	- P2P GC:
#	  - Once connected, 5.2K memory is consumed
#	- Therefore, when P2P_MODE_SUPPORT=1, the memory should increase by 43K
# Consider the coexistence scenario of STA + P2P GO (2 clients), and STA + SoftAP (2 client)
# only reserve 32 + 6.5 * 2 = 45K for SOFTAP, when start STA + SOFTAP coex.
# the free memory after initialization should be 80 + 35 + 45 = 160K

# WiFi config
export WIFI_ENABLE ?= 1
export WIFI_DRV ?= 1
export WFROM_VER ?= 1
export WFRF_VER ?= 1
export WIFI_FW_RAMRUN ?= 0
export WIFI_FW_PATCH ?= 1
export WIFI_NATIVE_SUPPORT ?= 1
export FHOST_MASTER ?= 0
export FHOST_DEVICE ?= 0

ifneq ($(filter 1,$(SDIO_WIFI_HOST) $(WIFI_HOST_RPMSG)),)
export FHOST_MASTER := 1
endif

ifeq ($(FHOST_MASTER),1)
export CHIP_HAS_WIFI := 0
export WIFI_RF_TEST_MODULE := 0
KBUILD_CPPFLAGS += -DFHOST_MASTER
endif

ifeq ($(FHOST_SDIO_DEVICE),1)
AIOT_NET_DEBUG := 0
export FHOST_DEVICE := 1
endif

ifeq ($(FHOST_RPMSG_DEVICE),1)
AIOT_NET_DEBUG := 0
export FHOST_DEVICE := 1
KBUILD_CPPFLAGS += -DFHOST_RPMSG_DEVICE
endif

ifeq ($(FHOST_DEVICE),1)
export WIFI_RF_TEST_MODULE ?= 1
KBUILD_CPPFLAGS += -DFHOST_DEVICE
endif

ifeq ($(BTH_AS_RF_OWNER),1)
KBUILD_CPPFLAGS += -DBTH_AS_RF_OWNER
endif

ifeq ($(WIFI_PLAT_INIT_ONLY),1)
KBUILD_CPPFLAGS += -DWIFI_PLAT_INIT_ONLY
endif

# 1: patch use fw sram with a complete patch
# 2: patch1 use fw sram, patch2 use sram6
# 3: patch1 use fw sram, patch2 use mac sharemem
# 4: patch1 only for nosig rx debug
ifeq ($(CHIP), best2005)
export WFROM_VER := 2
export WFRF_VER := 2
export WIFI_FW_PATCH_MODE ?= 2
else ifeq ($(filter $(CHIP), best1700 best1607 best2007hs), $(CHIP))
export WIFI_FW_PATCH_MODE ?= 2
else ifeq ($(filter $(CHIP), best2007p), $(CHIP))
export WIFI_FW_PATCH_MODE ?= 3
else
export WIFI_FW_PATCH_MODE ?= 1
endif

KBUILD_CPPFLAGS += -DWFROM_VER=$(WFROM_VER)

export WIFI_NO_IPC ?= 1
export WIFI_STACK_VER ?= 2
export WIFI_SIGNALING_MODE ?= 0
export WIFI_NONSIGNALING_MODE ?= 0
export WIFI_CONN_NOSIGNALING_MODE ?= 0
export WIFI_RF_TEST_ONLY ?= 0
export WIFI_RF_TEST_MODULE ?= 0
export BWIFI_RF_TEST_API ?= 0
export RF_TRACE_BY_SPRINTF ?= 0
export WIFI_RAND_MAC ?= 0
export REUSE_WIFI_CALI_RESULT ?= 0
export WIFI_SLEEP_ENABLE ?= 0
export WIFI_SW_TX_RETRIES ?= 0
export WIFI_RC_LIMIT_RATE_ENABLE ?= 1
export WIFI_BA_SETUP_WITH_DELBA_EN ?= 0
export WIFI_MSG_IND_DROP_EN ?= 0
export WIFI_AUTH_ASSOC_REQ_RETRY_EN ?= 0
export WIFI_PM_EXTEND ?= 0
export WIFI_PM ?= 0

export AP_MODE_SUPPORT ?= 0
export P2P_MODE_SUPPORT ?= 0
export WIFI_FAST_DHCP_RETRANSMIT ?= 0
export ADHOC_MODE_SUPPORT ?= 0
export SNIFFER_MODE_SUPPORT ?= 0
export WNM_SUPPORT ?= 0
export CSA_SUPPORT ?= 1
export ADVANCED_CSA_SUPPORT ?= 0
export IEEE80211R_SUPPORT ?= 0
export WIFI_SPURIOUS_FRAME_RECV_SUPPORT ?= 0

export WIFI_MAX_BSS_COUNT ?= 64
export WIFI_AP_MAX_INACTIVITY ?= 30          #30s, the actual disassoc time falls within [33, 52] seconds.
export WIFI_TX_PKTLOSS_LIMIT ?= 100
export WIFI_WPA_SCAN_INTERVAL ?= 1

export WIFI_RM_EXTEND_SUPPORT ?=0
export WIFI_SOFTAP_RECOVERY_SUPPORT ?=1
export WIFI_P2P_RECOVERY_SUPPORT ?=1

export WIFI_STACK_EXCESSIVE_LOG ?= 1

export WIFI_RATE_STATS_ENABLE ?= 0

#default 10s
export WIFI_LINKINFO_PRINT_INTV ?= 10
export RX_FIFO_CHECK_BEFORE_RESET ?= 0

export WIFI_LOW_LATENCY ?= 0
ifeq ($(WIFI_LOW_LATENCY), 1)
KBUILD_CPPFLAGS += -DWIFI_LOW_LATENCY
endif

export HW_CHECKSUM_EN ?= 0
ifeq ($(HW_CHECKSUM_EN), 1)
KBUILD_CPPFLAGS += -DHW_CHECKSUM_EN
endif

export WPA_CRYPTO_ZMODP_ACCEL ?= 0

export WIFI_STACK_IN_RAM ?= 1
ifeq ($(WIFI_STACK_IN_RAM), 1)
KBUILD_CPPFLAGS += -DWIFI_STACK_IN_RAM
endif

export NET_TASKLET_IN_RAM ?= 0
ifeq ($(NET_TASKLET_IN_RAM), 1)
KBUILD_CPPFLAGS += -DNET_TASKLET_IN_RAM
endif

ifneq ($(filter best1607,$(CHIP)),)
export IEEE80211AC_SUPPORT := 0
export IEEE80211AX_SUPPORT := 0
endif

export IEEE80211AC_SUPPORT ?= 1
export IEEE80211AX_SUPPORT ?= 1
ifneq ($(IEEE80211AC_SUPPORT),1)
export VHT_CAP := 0
endif
ifneq ($(IEEE80211AX_SUPPORT),1)
export HE_CAP := 0
endif

#support 802.1X
export IEEE8021X_SUPPORT ?= 0
ifeq ($(IEEE8021X_SUPPORT), 1)
export NET_OPENSSL_SUPPORT ?= 1
KBUILD_CPPFLAGS += -DIEEE8021X_SUPPORT
KBUILD_CPPFLAGS += -DWPA_AGENT_INIT_STACK_SIZE=9216
endif

#support 80211w
export IEEE80211W_SUPPORT ?= 1

#support WPA3
export WPA3_SUPPORT ?= 1
ifeq ($(WPA3_SUPPORT),1)
export SAE_SUPPORT ?= 1
export NET_OPENSSL_SUPPORT ?= 1
export OPENSSL_BN_ASM_IN_RAM ?= 1
ifeq ($(OPENSSL_BN_ASM_IN_RAM), 1)
KBUILD_CPPFLAGS += -DOPENSSL_BN_ASM_IN_RAM
endif
endif

#support WAPI
export WAPI_SUPPORT ?= 0
ifeq ($(WAPI_SUPPORT),1)
export NET_OPENSSL_SUPPORT ?= 1
endif

#support OWE
export OWE_SUPPORT ?= 0
ifeq ($(OWE_SUPPORT),1)
KBUILD_CPPFLAGS += -DOWE_SUPPORT
export NET_OPENSSL_SUPPORT ?= 1
endif

export WEP_SUPPORT ?= 1
ifeq ($(WEP_SUPPORT),1)
KBUILD_CFLAGS += -DWEP_SUPPORT
endif

#The Wi-Fi module supports non-standard channel 32
export WIFI_5G_INCLUDE_CH32 ?= 0

# Indicate wifi stack capabilities
export HE_6GHZ_CAP ?= 0
ifeq ($(HE_6GHZ_CAP),1)
export WIFI_6G ?= 1
endif

# Indicate RF capabilities.
export WIFI_6G ?= 0
ifeq ($(WIFI_6G),1)
export WIFI_BAND := 3
KBUILD_CPPFLAGS += -DWIFI_6G=$(WIFI_6G)
endif

#DUAL_BAND =
#0:2g band, 1:5g band, 2:2g&5g band, 3:2g&5g&6g band
export WIFI_BAND ?= 2
ifneq ($(WIFI_BAND),)
KBUILD_CPPFLAGS += -D__WIFI_BAND__=$(WIFI_BAND)
endif

export WIFI_NB ?= 0
ifeq ($(WIFI_NB),1)
KBUILD_CFLAGS += -DWIFI_NARROW_BW_SUPPORT
export WIFI_NB_2G5M_FHSS ?= 0
ifeq ($(WIFI_NB_2G5M_FHSS),1)
KBUILD_CFLAGS += -DWIFI_NARROW_BW_2G5M_FHSS
endif
endif

#support PBKDF2_SHA1 with HSU accelerating
export PBKDF2_HSU_ACCEL ?= 1

#support mod exp with HSU accelerating
export MOD_EXP_HSU_ACCEL ?= 0

KBUILD_CPPFLAGS += -Inet/wifi -Iplatform/drivers/wifi
KBUILD_CPPFLAGS += -DWIFI_STACK_VER=$(WIFI_STACK_VER)
KBUILD_CPPFLAGS += -DWIFI_CONNECT_WITHOUT_SCAN
KBUILD_CPPFLAGS += -DWIFI_FLUSH_SCAN_RES_ON_CONNECTED
KBUILD_CPPFLAGS += -DWIFI_MAX_BSS_COUNT=$(WIFI_MAX_BSS_COUNT)
KBUILD_CPPFLAGS += -DWIFI_AP_MAX_INACTIVITY=$(WIFI_AP_MAX_INACTIVITY)
KBUILD_CPPFLAGS += -DWIFI_TX_PKTLOSS_LIMIT=$(WIFI_TX_PKTLOSS_LIMIT)
KBUILD_CPPFLAGS += -DWIFI_WPA_SCAN_INTERVAL=$(WIFI_WPA_SCAN_INTERVAL)
ifneq ($(WIFI_MAX_SSID_CFG_COUNT),)
KBUILD_CPPFLAGS += -DWIFI_MAX_SSID_CFG_COUNT=$(WIFI_MAX_SSID_CFG_COUNT)
endif
ifneq ($(WIFI_RSN_PMK_LIFE_TIME),)
KBUILD_CPPFLAGS += -DWIFI_RSN_PMK_LIFE_TIME=$(WIFI_RSN_PMK_LIFE_TIME)
endif
KBUILD_CPPFLAGS += -DWIFI_CONNECT_RETRIES=3
KBUILD_CPPFLAGS += -DWIFI_RECONNECT_RETRIES=100
ifneq ($(WIFI_QUICK_CONN_SCAN_RETRIES),)
KBUILD_CPPFLAGS += -DWIFI_QUICK_CONN_SCAN_RETRIES=$(WIFI_QUICK_CONN_SCAN_RETRIES)
endif
KBUILD_CPPFLAGS += -DWIFI_FW_PATCH_MODE=$(WIFI_FW_PATCH_MODE)

# Mcu shared wifi ram config
export WIFI_ROM_RAM_SIZE ?= 0
ifeq ($(WIFI_FW_RAMRUN), 1)
export WIFI_ROM_RAM_SIZE := 0x60000
ifeq ($(CHIP),best2005)
export WIFI_ROM_RAM_BASE := 0x70100000
else ifeq ($(CHIP),best2007)
export WIFI_ROM_RAM_BASE := 0x70120000
else ifeq ($(CHIP),best2007p)
export WIFI_ROM_RAM_BASE := 0x70120000
else ifeq ($(CHIP),best2009)
export WIFI_ROM_RAM_BASE := 0x71120000
else ifeq ($(CHIP),best1700)
export WIFI_ROM_RAM_BASE := 0x71140000
export WIFI_ROM_RAM_SIZE := 0x80000
else ifeq ($(CHIP),best1607)
export WIFI_ROM_RAM_BASE := 0x71100000
export WIFI_ROM_RAM_SIZE := 0x80000
endif
endif #WIFI_FW_RAMRUN

ifeq ($(WIFI_FW_PATCH_MODE), 2)
ifeq ($(CHIP),best1700)
ifeq ($(WFROM_VER), 1)
# 1700 wifi rom ram use wf ram0 by default
ifeq ($(WIFI_ROM_RAM_SIZE), 0)
export WIFI_ROM_RAM_SIZE := 0x20000
export WIFI_ROM_RAM_BASE := 0x71100000
endif
# wf ram start from sram7
KBUILD_CPPFLAGS += -DWIFI_SHR_RAM_UPPER_ADDR
else
ifeq ($(WIFI_ROM_RAM_SIZE), 0)
export WIFI_ROM_RAM_SIZE := 0x20000
export WIFI_ROM_RAM_BASE := 0x71140000
endif
endif #WFROM_VER
endif #best1700
ifeq ($(CHIP),best1607)
# 1607 wifi rom ram use shared sram0_3 by default
ifeq ($(WIFI_ROM_RAM_SIZE), 0)
export WIFI_ROM_RAM_SIZE := 0x20000
export WIFI_ROM_RAM_BASE := 0x71100000
endif
export WIFI_HOOK_MEM_SIZE ?= 0x4000
endif#best1607
ifeq ($(CHIP),best2007hs)
ifeq ($(WIFI_ROM_RAM_SIZE), 0)
# 2007hs wifi rom ram use shared sram5_2 & sram5_3 by default
export WIFI_ROM_RAM_SIZE := 0x10000
export WIFI_ROM_RAM_BASE := 0x70170000
endif
export WIFI_HOOK_MEM_SIZE ?= 0x3000
endif #best2007hs
endif #WIFI_FW_PATCH_MODE

ifneq ($(WIFI_ROM_RAM_SIZE), 0)
KBUILD_CPPFLAGS += -DWIFI_ROM_RAM_SIZE=$(WIFI_ROM_RAM_SIZE) -DWIFI_ROM_RAM_BASE=$(WIFI_ROM_RAM_BASE)
endif

# RAM config
ifeq ($(CHIP),best2005)
RAM_SIZE := 0x100000
ifeq ($(WFROM_VER),1)
export WFRAM_SIZE ?= 0x40000
else
export WFRAM_SIZE ?= 0x30000
endif
FLASH_SIZE ?= 0x200000
else ifeq ($(CHIP),best2007hs)
RAM_SIZE := 0xC0000
export WFRAM_SIZE ?= 0
else ifeq ($(CHIP),best2007)
ifeq ($(CHIP_SUBTYPE),best2007h)
RAM_SIZE := 0x140000
WIFI_SHARE_RAM_SIZE := 0x8000
else
RAM_SIZE := 0xC0000
ifeq ($(WFROM_VER),3)
WIFI_SHARE_RAM_SIZE := 0x8000
endif
endif
ifeq ($(WIFI_RF_TEST_ONLY),1)
export WFRAM_SIZE ?= 0x20000
else
export WFRAM_SIZE ?= 0
endif
KBUILD_CPPFLAGS += -DWFRF_VER=$(WFRF_VER)
else ifeq ($(CHIP),best2007p)
ifeq ($(FPGA), 1)
RAM_SIZE := 0xC0000
else
RAM_SIZE := 0x100000
endif
WIFI_SHARE_RAM_SIZE := 0x8000
export WFRAM_SIZE ?= 0
else ifeq ($(CHIP),best2009)
WIFI_SHARE_RAM_SIZE := 0x8000
else ifeq ($(CHIP),best1701)
WIFI_SHARE_RAM_SIZE := 0x0
else ifeq ($(CHIP),best1607)
WIFI_SHARE_RAM_SIZE := 0x8000
else ifeq ($(CHIP),best1700)
ifeq ($(WFROM_VER),1)
export WIFI_SHARE_RAM_SIZE := 0x0
else
export WIFI_SHARE_RAM_SIZE := 0x8000
endif
endif

ifeq ($(FPGA),1)
WIFI_SHARE_RAM_SIZE := 0
endif
ifneq ($(WIFI_SHARE_RAM_SIZE),)
KBUILD_CPPFLAGS += -DWIFI_SHARE_RAM_SIZE=$(WIFI_SHARE_RAM_SIZE)
endif

# Dedicated net heap config
ifeq ($(USE_NTS_HEAP),1)
export NET_HEAP_SIZE ?= 0x30000
KBUILD_CPPFLAGS += -DUSE_NTS_HEAP -DNET_HEAP_SIZE=$(NET_HEAP_SIZE)
ifeq ($(NET_HEAP_IN_PSRAM),1)
KBUILD_CPPFLAGS += -DNET_HEAP_IN_PSRAM
endif
endif

export WIFI_CALI_ENABLE ?= 1
ifeq ($(WIFI_CALI_ENABLE), 1)
export PMU_NTC_MONITOR := 1
endif
KBUILD_CPPFLAGS += -DWIFI_CALI=$(WIFI_CALI_ENABLE)

ifeq ($(CHIP),best1700)
ifneq ($(BTH_AS_MAIN_MCU),1)
# host driver on sys using wifi hook memory
export WIFI_HOOK_MEM_SIZE ?= 0x2000

ifneq ($(FHOST_RPMSG_DEVICE),1)
# host driver on sys but using bth memory
export WIFI_ON_BTH ?= 0
ifeq ($(WIFI_ON_BTH),1)
KBUILD_CPPFLAGS += -DWIFI_ON_BTH -DWIFI_BTH_RAM_BASE=0x23000000 -DWIFI_BTH_RAM_END=0x23040000
endif
endif #FHOST_RPMSG_DEVICE
endif #BTH_AS_MAIN_MCU
endif #best1700

ifeq ($(filter $(CHIP), best1700 best1607 best2007hs), $(CHIP))
ifneq ($(WIFI_HOOK_MEM_SIZE), 0)
KBUILD_CPPFLAGS += -DWIFI_HOOK_MEM_SIZE=$(WIFI_HOOK_MEM_SIZE)
endif #WIFI_HOOK_MEM_SIZE
endif
# calibration use floating number by defaut
export WIFI_CALI_FIXED ?= 0

# GPIO 20, 21 are occupied by rf switch, need config uart1 to other GPIOs
export WIFI_RF_SW_IO_SELECT ?= 4

# software startup caliberation wifi tx dpd,dc,iq
ifneq ($(WIFI_POWER_ON_CALI_DPD),)
KBUILD_CPPFLAGS += -DWIFI_POWER_ON_CALI_DPD=$(WIFI_POWER_ON_CALI_DPD)
endif

# wifi tx gain and dpd,dc,iq calib compsation by temperature enable
# must be opened before WIFI_CALI_TX_GAIN_BY_TMPRTR and WIFI_CALI_STEP3_BY_TEMPRTR
ifneq ($(WIFI_TEMPRTR_COMP_ENABLE),)
KBUILD_CPPFLAGS += -DWIFI_TEMPRTR_COMP_ENABLE=$(WIFI_TEMPRTR_COMP_ENABLE)
endif

# wifi tx gain compsation by temperatutre dynamiclly
ifneq ($(WIFI_CALI_TX_GAIN_BY_TMPRTR),)
KBUILD_CPPFLAGS += -DWIFI_CALI_TX_GAIN_BY_TMPRTR=$(WIFI_CALI_TX_GAIN_BY_TMPRTR)
endif

# wifi tx dpd,dc,iq calib is triggered by temperatutre dynamiclly
ifneq ($(WIFI_CALI_STEP3_BY_TEMPRTR),)
KBUILD_CPPFLAGS += -DWIFI_CALI_STEP3_BY_TEMPRTR=$(WIFI_CALI_STEP3_BY_TEMPRTR)
endif

# Use apb write rf interface register
ifneq ($(WIFI_APB_WRITE_RF_IF_EN),)
KBUILD_CPPFLAGS += -DWIFI_APB_WRITE_RF_IF_EN=$(WIFI_APB_WRITE_RF_IF_EN)
endif

# Enable reuse of rx info RX vector (adc_dcest_i/reserv11) to expose SN/TID
# Only enabled when environment variable WIFI_RXINFO_REUSE_RXV2 is set
ifneq ($(WIFI_RXINFO_REUSE_RXV2),)
KBUILD_CPPFLAGS += -DWIFI_RXINFO_REUSE_RXV2
endif

ifeq ($(filter $(CHIP), best2005 best2009 best2007hs best1607 best1700 best1701), $(CHIP))
KBUILD_CPPFLAGS += -Iplatform/drivers/wifi/$(CHIP)/rf_drv/
endif

KBUILD_CPPFLAGS += -Iplatform/drivers/wifi/$(CHIP)/rf_cali_v$(WFRF_VER)/
ifeq ($(WIFI_CALI_FIXED), 1)
KBUILD_CPPFLAGS += -Iplatform/drivers/wifi/$(CHIP)/rf_cali_v$(WFRF_VER)/fixed/
else
KBUILD_CPPFLAGS += -Iplatform/drivers/wifi/$(CHIP)/rf_cali_v$(WFRF_VER)/float/
endif #WIFI_CALI_FIXED

KBUILD_CPPFLAGS += -DWFRF_VER=$(WFRF_VER)

# Version of WPA Supplicant
export WPA_SUPPLICANT_VER ?= wpa_supplicant-2.9

# Version of OpenSSL
ifeq ($(NET_OPENSSL_SUPPORT),1)
ifeq ($(WPA_SUPPLICANT_VER), wpa_supplicant-2.11)
export NET_OPENSSL_VER ?= openssl-1.1.1w
else
ifeq ($(IEEE8021X_SUPPORT), 1)
export NET_OPENSSL_VER ?= openssl-1.1.1w
else
export NET_OPENSSL_VER ?= openssl-1.1.1i
endif
endif
endif

ifeq ($(NUTTX_BUILD),1)
ifeq ($(CONFIG_BES_WIFI_RPMSG_ZERO_COPY),)
export WIFI_RPMSG_DEVICE_TX_PREALLOC ?= 1
ifneq ($(WIFI_RPMSG_DEVICE_TX_PREALLOC),1)
export WIFI_RPMSG_ASYNC_RX_ALLOC ?= 1
endif
endif
export WIFI_RPMSG_WAKEUP_V2 ?= 1
else
export WIFI_RPMSG_ASYNC_RX_ALLOC ?= 1
endif

ifeq ($(words $(filter 1,$(NET_LWIP_SUPPORT) $(NUTTX_BUILD))),1)
export WIFI_NETBUF_PREALLOC ?= 1
ifeq ($(WIFI_NETBUF_PREALLOC), 1)
export WIFI_RX_NETBUF_PREALLOC_SIZE ?= 1800
ifeq ($(NUTTX_BUILD),1)
export NETBUF_RX_MAX_CNT ?= $(CONFIG_BES_RX_QUOTA)
else
# Gurantee 3 concurrent TCP RX streams with full queued OOSEQ data
export NETBUF_RX_MAX_CNT ?= 46
export TCP_OOSEQ_MAX_PBUFS ?= 12
endif
else
export WIFI_RXALLOC_ASYNC := 1
endif
endif

# RPMSG_DATA_QUOTA: The maximum count of data transmission and reception that rpmsg can process concurrently
# RPMSG_HOST_RING_FIFO_CNT: The count of the rpmsg host fifo
# RPMSG_DEVICE_IF_DATA_CNT: The count of rpmsg data transmission buffer
ifeq ($(CONFIG_BES_WIFI_RPMSG_ZERO_COPY),y)
export RPMSG_DATA_QUOTA ?= $(CONFIG_BES_TX_QUOTA)+$(CONFIG_BES_RX_QUOTA)
export RPMSG_DEVICE_IF_DATA_CNT ?= $(RPMSG_DATA_QUOTA)
else ifeq ($(WIFI_RPMSG_DEVICE_TX_PREALLOC),1)
export RPMSG_DATA_QUOTA ?= $(CONFIG_BES_TX_QUOTA)+$(CONFIG_BES_RX_QUOTA)
else
export RPMSG_DATA_QUOTA ?= 1
endif
export RPMSG_HOST_RING_FIFO_CNT ?= $(RPMSG_DATA_QUOTA)+1

ifeq ($(WIFI_NETBUF_PREALLOC), 1)
KBUILD_CPPFLAGS += -DWIFI_NETBUF_PREALLOC \
                   -DWIFI_RX_NETBUF_PREALLOC_SIZE=$(WIFI_RX_NETBUF_PREALLOC_SIZE)
endif

ifeq ($(WIFI_RPMSG_DEVICE_TX_PREALLOC),1)
KBUILD_CPPFLAGS += -DWIFI_RPMSG_DEVICE_TX_PREALLOC
else ifeq ($(WIFI_RPMSG_ASYNC_RX_ALLOC),1)
KBUILD_CPPFLAGS += -DWIFI_RPMSG_ASYNC_RX_ALLOC
endif

ifeq ($(CONFIG_BES_WIFI_RPMSG_ZERO_COPY),y)
KBUILD_CPPFLAGS += -DRPMSG_DEVICE_MGMT_QUOTA=$(RPMSG_DEVICE_MGMT_QUOTA) \
                   -DRPMSG_HOST_RING_FIFO_CNT=$(RPMSG_HOST_RING_FIFO_CNT) \
                   -DRPMSG_NET_LL_GUARDSIZE=$(CONFIG_NET_LL_GUARDSIZE) \
                   -DRPMSG_IOB_BUFSIZE=$(CONFIG_IOB_BUFSIZE) \
                   -DRPMSG_DEVICE_IF_DATA_CNT=$(RPMSG_DEVICE_IF_DATA_CNT)
else ifeq ($(WIFI_RPMSG_DEVICE_TX_PREALLOC),1)
KBUILD_CPPFLAGS += -DRPMSG_DEVICE_MGMT_QUOTA=$(RPMSG_DEVICE_MGMT_QUOTA) \
                   -DRPMSG_HOST_RING_FIFO_CNT=$(RPMSG_HOST_RING_FIFO_CNT) \
                   -DRPMSG_NET_LL_GUARDSIZE=$(CONFIG_NET_LL_GUARDSIZE) \
                   -DRPMSG_IOB_BUFSIZE=$(CONFIG_IOB_BUFSIZE)
else
KBUILD_CPPFLAGS += -DRPMSG_DEVICE_MGMT_QUOTA=$(RPMSG_DEVICE_MGMT_QUOTA) \
                   -DRPMSG_HOST_RING_FIFO_CNT=$(RPMSG_HOST_RING_FIFO_CNT)
endif

ifeq ($(WIFI_RPMSG_WAKEUP_V2),1)
KBUILD_CPPFLAGS += -DWIFI_RPMSG_WAKEUP_V2
endif

ifeq ($(WIFI_NETBUF_PREALLOC), 1)
# Gurantee 2 concurrent TCP TX streams each occupies PBUF_POOL_BUFSIZE * (TCP_SND_BUF/TCP_MSS) memory at most,
# and reserve 10K for other socket communication.
export LWIP_MEM_SIZE ?= 0x23800
else
export LWIP_MEM_SIZE ?= 0x30000
endif

# RX threshold should always larger than TX threshold to avoid rx buffer allocation stucks under large tx throughput
ifeq ($(NET_HEAP_LIMIT),1)
export NET_TX_HEAP_LIMIT ?= 0xc000
export NET_RX_HEAP_LIMIT ?= 0xa000
KBUILD_CPPFLAGS += -DNET_RX_HEAP_LIMIT=$(NET_RX_HEAP_LIMIT)
KBUILD_CPPFLAGS += -DNET_TX_HEAP_LIMIT=$(NET_TX_HEAP_LIMIT)
else
ifeq ($(WIFI_NETBUF_PREALLOC), 1)
export NETBUF_TX_THRESHOLD ?= $(LWIP_MEM_SIZE)-0x2800
else
export NETBUF_RX_THRESHOLD ?= $(LWIP_MEM_SIZE)-0x8000
KBUILD_CPPFLAGS += -DNETBUF_RX_THRESHOLD=$(NETBUF_RX_THRESHOLD)
export NETBUF_TX_THRESHOLD ?= $(LWIP_MEM_SIZE)-0xA000
endif
KBUILD_CPPFLAGS += -DNETBUF_TX_THRESHOLD=$(NETBUF_TX_THRESHOLD)
endif

export NETBUF_RX_ALLOC_RETRY ?= 10
KBUILD_CPPFLAGS += -DNETBUF_RX_ALLOC_RETRY=$(NETBUF_RX_ALLOC_RETRY)
export NETBUF_TX_ALLOC_RETRY ?= 50
KBUILD_CPPFLAGS += -DNETBUF_TX_ALLOC_RETRY=$(NETBUF_TX_ALLOC_RETRY)
export NETBUF_RX_ALLOC_WAIT_MS ?= 5
KBUILD_CPPFLAGS += -DNETBUF_RX_ALLOC_WAIT_MS=$(NETBUF_RX_ALLOC_WAIT_MS)
export NETBUF_TX_ALLOC_WAIT_MS ?= 10
KBUILD_CPPFLAGS += -DNETBUF_TX_ALLOC_WAIT_MS=$(NETBUF_TX_ALLOC_WAIT_MS)

ifeq ($(P2P_MODE_SUPPORT), 1)
export AP_MODE_SUPPORT := 1
# P2P bignum math need HIGH throughput
export WIFI_HIGH_PERFORMANCE_MODE := 1
KBUILD_CPPFLAGS += -D__P2P_MODE_SUPPORT__
#KBUILD_CPPFLAGS += -D__P2P_MODE_DEBUG__
KBUILD_CPPFLAGS += -DWPA_AGENT_INIT_STACK_SIZE=9216
export P2P_WFD_MODE_SUPPORT ?= 0
export P2P_SERVICE_SUPPORT ?= 1
ifeq ($(P2P_WFD_MODE_SUPPORT), 1)
KBUILD_CPPFLAGS += -D__P2P_WFD_MODE_SUPPORT__
endif
ifeq ($(P2P_SERVICE_SUPPORT), 1)
KBUILD_CPPFLAGS += -D__P2P_SERVICE_SUPPORT__
export P2P_DEVICE_EVENT_NOTIFY ?= 0
endif
ifeq ($(P2P_CUSTOM_SUPPORT), 1)
KBUILD_CPPFLAGS += -D__P2P_CUSTOM_SUPPORT__
endif
export WIFI_FAST_DHCP_RETRANSMIT := 1
endif

ifeq ($(ADHOC_MODE_SUPPORT), 1)
export AP_MODE_SUPPORT := 1
KBUILD_CPPFLAGS += -DADHOC_MODE_SUPPORT
# Adhoc networks, broadcast from multiple devices, PN is not continuous across senders.
# Disable PN check.
KBUILD_CPPFLAGS += -DWIFI_BYPASS_GA_FRAME_PN_CHECK

ifeq ($(WIFI_TX_DATA_FRAME_RATE_CTRL),1)
KBUILD_CPPFLAGS += -DWIFI_TX_DATA_FRAME_RATE_CTRL
endif

ifeq ($(ADHOC_SHORT_HEADER), 1)
KBUILD_CPPFLAGS += -DADHOC_SHORT_HEADER
endif

# Adhoc custom TX low latency mode (defined only when ADHOC_CUSTOM_TX_MODE=1
# is passed as make/env variable, e.g. via tools/build_1607_tp_adhoc.sh)
ifeq ($(ADHOC_CUSTOM_TX_MODE),1)
KBUILD_CPPFLAGS += -DADHOC_CUSTOM_TX_MODE
endif

# High throughput ADHOC build (defined only when WIFI_TP_ADHOC=1 is passed as
# make/env variable, e.g. via tools/build_1607_tp_adhoc.sh)
ifeq ($(WIFI_TP_ADHOC),1)
KBUILD_CPPFLAGS += -DWIFI_TP_ADHOC
endif
endif

ifeq ($(AP_MODE_SUPPORT),1)
KBUILD_CPPFLAGS += -D__AP_MODE__
export SOFTAP_USE_STA_MAC ?= 0
# Automatic Channel Selection
export ACS_SUPPORT ?= 0
ifeq ($(ACS_SUPPORT),1)
# ACS scan count, 0 to use default(scan 5 times)
export ACS_SCAN_CNT ?= 0
# 0: scan all channels, 1: only scan non-overlapping 2.4 GHz channels (1, 6, 11)
export ACS_SCAN_CHAN_NON_OVERLAP ?= 0
endif
endif

ifeq ($(AWARE_MODE_SUPPORT), 1)
export WIFI_NAN_SUPPORT := 1
export SAE_SUPPORT ?= 1
export PASN_SUPPORT ?= 1
export AWARE_BUILD_IN_APP ?= 1
export NAN_INFO_IN_FLASH ?= 1
KBUILD_CPPFLAGS += -D__AWARE_MODE_SUPPORT__
KBUILD_CPPFLAGS += -DWPA_AGENT_INIT_STACK_SIZE=9216
endif

ifeq ($(SOFTAP_USE_STA_MAC),1)
KBUILD_CPPFLAGS += -DSOFTAP_USE_STA_MAC
endif

export STA_HAS_P2P_CAPA ?= 0
ifeq ($(STA_HAS_P2P_CAPA),1)
export WIFI_ADD_EXT_VENDOR_IE := 1
export WIFI_FAST_DHCP_RETRANSMIT := 1
KBUILD_CPPFLAGS += -DSTA_HAS_P2P_CAPA
endif

# This macro is used to support for STA auxiliary interface. When enabled,
# the P2P interface is reused as the auxiliary station, so it cannot be
# used simultaneously with P2P.
export WIFI_STA_AUX_SUPPORT ?= 0
ifeq ($(WIFI_STA_AUX_SUPPORT),1)
ifeq ($(P2P_MODE_SUPPORT),1)
$(error ERROR: WIFI_STA_AUX_SUPPORT and P2P_MODE_SUPPORT cannot be enabled simultaneously)
else
KBUILD_CPPFLAGS += -D__STA_AUX_SUPPORT__
export WIFI_OVERRIDE_MAC_ADDR_HI_MASK_VALUE :=3
export NET_IP4_ROUTE_SRC :=1
export LWIP_DHCP_DOES_ARP_CHECK ?=1
endif
endif

# Capability to override the MAC address mask for multi-interface.
# This macro is the mask on high bytes of mac_addr (4 and 5) in LSB.
#
# Two scenarios require this:
#
# 1. For dual STA connection on the same AP (2.4G and 5G are both on, two
#    links share DHCP server), the original mask uses (NX_VIRT_DEV_MAX -1)
#    on mac_addr[5], which makes the MAC addresses of the two interfaces
#    too close and encounters a DHCP compatibility issue with some routers
#    - the router does not reply to DHCP Discover packets.
#    To avoid this problem, set the macro to (NX_VIRT_DEV_MAX - 1) to
#    mask on mac_addr[4].
# 2. Two devices with adjacent MAC addresses (e.g., TWS earbuds) connect
#    to same AP or GO. Device A supports 4 interfaces receiving with
#    mask (NX_VIRT_DEV_MAX - 1) on mac_addr[5] even if it only registers
#    one, which may conflict with the address of Device B. Since H/W does
#    not search key entry for the matched address, Device A receives the
#    packet destinated to Device B and replies with wrong BA, this would
#    mess up the BA sequence order.
#    To avoid this problem, set the macro to 0 to disable multi-interface
#    support on a single device.
#
ifneq ($(WIFI_OVERRIDE_MAC_ADDR_HI_MASK_VALUE),)
KBUILD_CPPFLAGS += -DWIFI_OVERRIDE_MAC_ADDR_HI_MASK_VALUE=$(WIFI_OVERRIDE_MAC_ADDR_HI_MASK_VALUE)
endif

ifeq ($(SNIFFER_MODE_SUPPORT),1)
KBUILD_CFLAGS += -D__SNIFFER_MODE__
endif

ifeq ($(HARQ_MODE_SUPPORT),1)
KBUILD_CPPFLAGS += -DHARQ_MODE_SUPPORT
HARQ_SWITCH_AGC_BIN_EN ?= 0
endif

export WIFI_AGC_DYN_UPDATE ?= 0
ifeq ($(WIFI_AGC_DYN_UPDATE),1)
KBUILD_CPPFLAGS += -DWIFI_AGC_DYN_UPDATE
endif

ifeq ($(WIFI_NAN_SUPPORT),1)
KBUILD_CPPFLAGS += -DWIFI_NAN_SUPPORT
export WIFI_NAN_TXQ ?= 0
endif

export WIFI_ACKINFO ?= 0
ifeq ($(WIFI_ACKINFO),1)
KBUILD_CPPFLAGS += -DWIFI_ACKINFO
endif

ifeq ($(WIFI_DMAC_SUPPORT),1)
KBUILD_CPPFLAGS += -DWIFI_DMAC_SUPPORT
endif

#WIFI_LOWER_POWER_MODE =
#0:normal power consumption, 1:low power consumption, 2:ultra-low power consumption
export WIFI_LOWER_POWER_MODE ?= 0
ifneq ($(WIFI_LOWER_POWER_MODE),)
KBUILD_CFLAGS += -DWIFI_LOWER_POWER_MODE=$(WIFI_LOWER_POWER_MODE)
endif

ifeq ($(CHIP),best1700)
export WIFI_ANA_YB_CFG ?= 0
ifneq ($(WIFI_ANA_YB_CFG),)
KBUILD_CFLAGS += -DWIFI_ANA_YB_CFG=$(WIFI_ANA_YB_CFG)
endif

export WIFI_ANA_BP_CFG ?= 0
ifneq ($(WIFI_ANA_BP_CFG),)
KBUILD_CFLAGS += -DWIFI_ANA_BP_CFG=$(WIFI_ANA_BP_CFG)
endif
endif

export WIFI_SRRC_EN ?= 0
ifneq ($(WIFI_SRRC_EN),)
KBUILD_CFLAGS += -DWIFI_SRRC_EN=$(WIFI_SRRC_EN)
endif

export FLASH_FREQ_OFFSET_UESD ?= 1
ifeq ($(FLASH_FREQ_OFFSET_UESD),1)
KBUILD_CFLAGS += -D__FLASH_FREQ_OFFSET_UESD__
endif

export RF_DIG_GAIN_USED ?= 1
ifeq ($(RF_DIG_GAIN_USED),1)
KBUILD_CFLAGS += -D__RF_DIG_GAIN_USED__
endif

ifeq ($(WIFI_FW_RAMRUN),1)
export WIFI_FW_USE_MAINLINE := 1
KBUILD_CPPFLAGS += -D__WIFI_FW_RAMRUN__
endif

ifeq ($(SIMU),1)
export WIFI_FW_USE_MAINLINE := 1
endif

ifeq ($(WIFI_FW_USE_MAINLINE),1)
KBUILD_CPPFLAGS += -D__WIFI_FW_USE_MAINLINE__
endif

ifeq ($(WIFI_NONSIGNALING_MODE),1)
KBUILD_CPPFLAGS += -D__WIFI_NONSIGNALING_MODE__
endif

ifeq ($(WIFI_RAND_MAC),1)
KBUILD_CPPFLAGS += -DUSE_RANDOM_MAC=1
endif

ifeq ($(WIFI_COUNTRY_CODE),US)
KBUILD_CPPFLAGS += -DCOUNTRY_US
else ifeq ($(WIFI_COUNTRY_CODE),EU)
KBUILD_CPPFLAGS += -DCOUNTRY_EU
#The channel is not configured, currently used to set the DFS region.
else ifeq ($(WIFI_COUNTRY_CODE),JP)
KBUILD_CPPFLAGS += -DCOUNTRY_JP
#The channel is not configured, currently used to set the DFS region.
else ifeq ($(WIFI_COUNTRY_CODE),DE)
KBUILD_CPPFLAGS += -DCOUNTRY_DE
else ifeq ($(WIFI_COUNTRY_CODE),CN)
KBUILD_CPPFLAGS += -DCOUNTRY_CN
endif

ifeq ($(WIFI_SLEEP_ENABLE),1)
export FW_LOG_DISABLE := 0
export WIFI_PM := 1
KBUILD_CPPFLAGS += -D__WIFI_SLEEP_ENABLE__
export WIFI_WOWLAN_SUPPORT ?= 1
ifeq ($(WIFI_WOWLAN_SUPPORT),1)
KBUILD_CPPFLAGS += -D__WIFI_WOWLAN_SUPPORT__
endif
ifeq ($(WIFI_PD_SLEEP),1)
KBUILD_CPPFLAGS += -DWIFI_PD_SLEEP
endif
endif

ifeq ($(WIFI_PM_EXTEND),1)
export WIFI_PM := 1
export WIFI_IPC_IDLE_DELAY := 1
endif

ifeq ($(WIFI_CONN),1)
export WIFI_IPC_IDLE_DELAY := 1
endif

ifneq ($(WIFI_IPC_IDLE_DELAY),)
KBUILD_CPPFLAGS += -DIPC_IDLE_TIMER_PERIOD_MS=$(WIFI_IPC_IDLE_DELAY)
endif

export TWT_TSF_SYNC ?= 0
ifeq ($(TWT_TSF_SYNC),1)
KBUILD_CPPFLAGS += -DTWT_TSF_SYNC_EN
endif

ifeq ($(WIFI_RC_LIMIT_RATE_ENABLE),1)
KBUILD_CPPFLAGS += -DWIFI_RC_LIMIT_RATE_ENABLE
endif

ifeq ($(WIFI_BA_SETUP_WITH_DELBA_EN),1)
KBUILD_CPPFLAGS += -DWIFI_BA_SETUP_WITH_DELBA_EN
endif

# Indicate whether to enable short preamble
export WIFI_11B_LONG_PREAMBLE_ENABLE ?= 0
ifeq ($(WIFI_11B_LONG_PREAMBLE_ENABLE), 1)
KBUILD_CPPFLAGS += -DWIFI_11B_LONG_PREAMBLE_ENABLE
endif

# Support rssi accurate
export WIFI_SCAN_RSSI_WAY_ENABLE ?= 1
ifeq ($(WIFI_SCAN_RSSI_WAY_ENABLE), 1)
KBUILD_CPPFLAGS += -DWIFI_SCAN_RSSI_WAY_ENABLE
endif

ifeq ($(WIFI_AUTH_ASSOC_REQ_RETRY_EN),1)
KBUILD_CPPFLAGS += -DWIFI_AUTH_ASSOC_REQ_RETRY_EN
endif

ifeq ($(WIFI_MSG_IND_DROP_EN),1)
KBUILD_CPPFLAGS += -DWIFI_MSG_IND_DROP_EN
endif

ifeq ($(FW_LOG_DISABLE),1)
KBUILD_CPPFLAGS += -DFW_LOG_DISABLE=1
else ifeq ($(WIFI_SLEEP_ENABLE),1)
# KBUILD_CPPFLAGS += -DFW_LOG_IMMEDIATE_DIRIECT=1
endif

export DUMP_DEV_LOG_TO_DRIVER ?= 1
ifeq ($(DUMP_DEV_LOG_TO_DRIVER),1)
KBUILD_CPPFLAGS += -DDUMP_DEV_LOG_TO_DRIVER
endif

# Support latency statistics for host upload
export WIFI_HOST_UPLOAD_LATENCY_STATISTICS ?= 1
ifeq ($(WIFI_HOST_UPLOAD_LATENCY_STATISTICS), 1)
KBUILD_CPPFLAGS += -DWIFI_HOST_UPLOAD_LATENCY_STATISTICS
endif

# Indicate whether to enable tx delay
export WIFI_TX_DELAY_STATS_ENABLE ?= 0
ifeq ($(WIFI_TX_DELAY_STATS_ENABLE), 1)
KBUILD_CPPFLAGS += -DTX_DELAY_STATS_ENABLE
endif

# Indicate whether to enable the logic debug
export WIFI_LOGIC_DBG ?= 0
ifeq ($(WIFI_LOGIC_DBG), 1)
KBUILD_CFLAGS += -DWIFI_LOGIC_DBG
endif

# Version of FW error dump
export WIFI_FW_ERR_DUMP_VER ?= 1
# Indicate whether to dump FW memory leak information
export FW_MEM_LEAK_DUMP ?= 0
ifeq ($(WIFI_FW_USE_MAINLINE),1)
export WIFI_FW_ERR_DUMP_VER := 3
else ifeq ($(CHIP),best1607)
export WIFI_FW_ERR_DUMP_VER := 3
else ifeq ($(CHIP),best2007hs)
export WIFI_FW_ERR_DUMP_VER := 3
else ifeq ($(CHIP),best1700)
ifeq ($(WFROM_VER), 1)
export WIFI_FW_ERR_DUMP_VER := 2
else
export WIFI_FW_ERR_DUMP_VER := 3
endif
else ifeq ($(CHIP),best1701)
export WIFI_FW_ERR_DUMP_VER := 3
endif
KBUILD_CPPFLAGS += -DWIFI_FW_ERR_DUMP_VER=$(WIFI_FW_ERR_DUMP_VER)

ifeq ($(FW_MEM_LEAK_DUMP), 1)
KBUILD_CPPFLAGS += -DFW_MEM_LEAK_DUMP
endif

export WIFI_IOMUX_UART0 ?= 0

export WIFI_TXRX_KEY_FRAME_DEBUG ?= 1
ifeq ($(WIFI_TXRX_KEY_FRAME_DEBUG), 1)
export WIFI_TXRX_PROBE_DEBUG ?= 0
export WIFI_TXRX_ACTION_DEBUG ?= 0
export WIFI_TXRX_DATA_DEBUG ?= 1
endif

ifeq ($(WIFI_RF_TEST_ONLY),1)
WIFI_RF_TEST_MODULE := 0
KBUILD_CPPFLAGS += -D__WIFI_RF_TEST_ONLY__
endif

ifeq ($(WIFI_RF_TEST_MODULE),1)
KBUILD_CPPFLAGS += -D_WIFI_RF_TEST_MODULE_
export AIOT_FACTORY_EN := 1
export SERVICE_AIOT_ENABLE := 1
export AIOT_FACTORY_ENABLE := 1
endif

ifeq ($(BWIFI_RF_TEST_API),1)
KBUILD_CPPFLAGS += -DBWIFI_RF_TEST_API=1
endif

ifeq ($(RF_TRACE_BY_SPRINTF),1)
KBUILD_CFLAGS   += -D__RF_TRACE_BY_SPRINTF__
endif

ifeq ($(WIFI_CONN_NOSIGNALING_MODE),1)
KBUILD_CFLAGS   += -D__WIFI_CONN_NOSIGNALING_MODE__
endif

ifeq ($(filter $(CHIP), best2005 best1700),$(CHIP))
export WIFI_BSS_LST_AND_AGE_OUT_CONFIG := 1
endif
ifeq ($(WIFI_BSS_LST_AND_AGE_OUT_CONFIG),1)
KBUILD_CPPFLAGS += -D__WIFI_BSS_LST_AND_AGE_OUT_CONFIG__
endif

ifeq ($(filter $(CHIP), best2005 best2007p best1700 best2009), $(CHIP))
export WIFI_PEER_STA_MAX ?= 10
ifeq ($(CHIP)-$(WFROM_VER), best1700-2)
export WIFI_PEER_STA_MAX := 12
endif
else ifeq ($(filter $(CHIP), best2007hs best1607), $(CHIP))
export WIFI_PEER_STA_MAX ?= 12
else ifeq ($(filter $(CHIP), best1701), $(CHIP))
export WIFI_PEER_STA_MAX ?= 16
else
export WIFI_PEER_STA_MAX ?= 12
endif
ifeq ($(WIFI_FW_USE_MAINLINE),1)
export WIFI_PEER_STA_MAX := 12
endif

export WIFI_FACTORY_EN ?= 0

export WIFI_HIGH_PERFORMANCE_MODE ?= 1
ifeq ($(WIFI_HIGH_PERFORMANCE_MODE),1)
export MCU_HIGH_PERFORMANCE_MODE ?= 320
endif

export WIFI_DBAC_CALI_DEBUG ?= 0
ifeq ($(WIFI_DBAC_CALI_DEBUG),1)
KBUILD_CPPFLAGS += -DDBAC_CALI_DEBUG
endif

export WIFI_RC_OPT ?= 0
ifeq ($(WIFI_RC_OPT),1)
KBUILD_CPPFLAGS += -D__WIFI_RC_OPT__
endif

ifneq ($(filter best1700 best1607,$(CHIP)),)
export PMU_WIFI_BUILD := 1
export VHT_TX_MCS_MAP ?= 0
export VHT_RX_MCS_MAP ?= 0
export HE_TX_MCS_MAP  ?= 0
export HE_RX_MCS_MAP  ?= 0
export BW_CAP ?= 0
endif

ifneq ($(filter best1607,$(CHIP)),)

export WIFI_RF_CAP_SET ?= 0

ifneq ($(WIFI_RF_CAP_SET),)
KBUILD_CPPFLAGS += -DWIFI_RF_CAP_SET=$(WIFI_RF_CAP_SET)
# G TX: MCS, VPA_h=3.3V, band=2/5G, logen=0, DPD=1
KBUILD_CPPFLAGS += -DRF_CAP_SET_0=0
# F TX: MCS7, VPA_l=0.9V, band=2G/5G, logen=0, DPD=0
KBUILD_CPPFLAGS += -DRF_CAP_SET_1=1
# A TX: MCS7, VPA_h=3.3V, band=2/5G, logen=1, DPD=1
KBUILD_CPPFLAGS += -DRF_CAP_SET_2=2
# B TX: MCS7, VPA_h=3.3V, band=2/5G, logen=1, DPD=0
KBUILD_CPPFLAGS += -DRF_CAP_SET_3=3
# C TX: MCS7, VPA_h=1.7V, band=2G, logen=0, DPD=0
# D TX: MCS7, VPA_h=1.7V, band=5G, logen=1, DPD=0
KBUILD_CPPFLAGS += -DRF_CAP_SET_4=4
# E TX: MCS7, VPA_l=1.7V, band=2/5G, logen=0, DPD=0
KBUILD_CPPFLAGS += -DRF_CAP_SET_5=5
endif

export STBC_CAP ?= 0

ifeq ($(WIFI_RF_CAP_SET),0)
export HT_TX_MAX_MCS ?= 3
export HT_RX_MAX_MCS ?= 4
export LEGACY_OFDM_TX_MAX_IDX ?= 4
export LEGACY_OFDM_RX_MAX_IDX ?= 4
export SHORT_GI ?= 0
else
export HT_TX_MAX_MCS ?= 7
export HT_RX_MAX_MCS ?= 7
export LEGACY_OFDM_TX_MAX_IDX ?= 7
export LEGACY_OFDM_RX_MAX_IDX ?= 7
endif
export RX_REORD_MAX_WAIT ?= 50000 #us
endif

ifneq ($(filter best2007p,$(CHIP)),)
ifeq ($(WIFI_LOWER_POWER_MODE),2)
export VHT_TX_MCS_MAP ?= 0 #VHT MCS0~7
export VHT_RX_MCS_MAP ?= 0 #VHT MCS0~7
export HE_TX_MCS_MAP  ?= 0 #HE MCS0~7
export HE_RX_MCS_MAP  ?= 0 #HE MCS0~7
export BW_CAP ?= 1 #40MHz bandwidth
else
export HE_TX_MCS_MAP ?= 1
export HE_RX_MCS_MAP ?= 1
endif
endif

ifneq ($(filter best2007hs,$(CHIP)),)
export HE_TX_MCS_MAP ?= 1
export HE_RX_MCS_MAP ?= 1
export BW_CAP ?= 1
endif

# legacy ofdm rx max idx
# 0:6M 1:9M 2:12M 3:18M 4:24M 5:36M 6:48M 7:54M
ifneq ($(LEGACY_OFDM_RX_MAX_IDX),)
KBUILD_CPPFLAGS += -DLEGACY_OFDM_RX_MAX_IDX=$(LEGACY_OFDM_RX_MAX_IDX)
endif

ifneq ($(LEGACY_OFDM_TX_MAX_IDX),)
KBUILD_CPPFLAGS += -DLEGACY_OFDM_TX_MAX_IDX=$(LEGACY_OFDM_TX_MAX_IDX)
endif

ifneq ($(HT_TX_MAX_MCS),)
KBUILD_CPPFLAGS += -DHT_TX_MAX_MCS=$(HT_TX_MAX_MCS)
endif

ifneq ($(RX_REORD_MAX_WAIT),)
KBUILD_CPPFLAGS += -DRX_REORD_MAX_WAIT=$(RX_REORD_MAX_WAIT)
endif

ifeq ($(RX_FIFO_CHECK_BEFORE_RESET),1)
export RX_FIFO_CHECK_MAX_TIMEOUT ?= 100 #us
KBUILD_CPPFLAGS += -DRX_FIFO_CHECK_BEFORE_RESET
KBUILD_CPPFLAGS += -DRX_FIFO_CHECK_MAX_TIMEOUT=$(RX_FIFO_CHECK_MAX_TIMEOUT)
endif

ifneq ($(WIFI_RF_TEST_ONLY),1)
ifeq ($(UTILS_ESHELL_EN),1)
export AIOT_NET_DEBUG ?= 1
ifeq ($(AIOT_NET_DEBUG),1)
core-y += services/aiot/net_debug/
KBUILD_CPPFLAGS += -D__AIOT_NET_DEBUG__
endif
endif
endif

core-y += utils/rb_tree/
KBUILD_CPPFLAGS += -Iutils/rb_tree


# Delay(microsecond) before switching on a Scan or a ROC channel.
# Indicate minimal duration between two successive scan/roc operations.
export WIFI_CHAN_CONN_LESS_DELAY ?= -1
ifneq ($(WIFI_CHAN_CONN_LESS_DELAY), -1)
KBUILD_CPPFLAGS += -DWIFI_CHAN_CONN_LESS_DELAY=$(WIFI_CHAN_CONN_LESS_DELAY)
endif

ifeq ($(WIFI_IPERF_SUPPORT), 1)
# IPERF_PRIORITY: Normal, AboveNormal, High
export IPERF_PRIORITY ?= Normal
endif

ifneq ($(TX_BA_BUFSIZE_LIMIT),)
KBUILD_CPPFLAGS += -DTX_BA_BUFSIZE_LIMIT=$(TX_BA_BUFSIZE_LIMIT)
endif

ifeq ($(TX_BA_AMSDU_SUPPORT),1)
KBUILD_CPPFLAGS += -DTX_BA_AMSDU_SUPPORT
endif

# suggest rx_ba_size 4, 8, 16, 32, 64
ifneq ($(RX_BA_BUFSIZE_LIMIT),)
KBUILD_CPPFLAGS += -DRX_BA_BUFSIZE_LIMIT=$(RX_BA_BUFSIZE_LIMIT)
endif

ifeq ($(RX_BA_AMSDU_SUPPORT),1)
KBUILD_CPPFLAGS += -DRX_BA_AMSDU_SUPPORT
endif

export WIFI_LMAC_AMSDU_DEAGG ?= 1
ifeq ($(WIFI_LMAC_AMSDU_DEAGG), 1)
ifeq ($(WIFI_NETBUF_PREALLOC), 1)
export WIFI_MSDU_RX_NETBUF_SIZE ?= WIFI_RX_NETBUF_PREALLOC_SIZE
else
export WIFI_MSDU_RX_NETBUF_SIZE ?= 2048
endif
endif

ifeq ($(WIFI_LMAC_AMSDU_DEAGG), 1)
KBUILD_CPPFLAGS += -DWIFI_LMAC_AMSDU_DEAGG -DWIFI_MSDU_RX_NETBUF_SIZE=$(WIFI_MSDU_RX_NETBUF_SIZE)
endif

export WIFI_AMSDUS_TX ?= 0
ifeq ($(WIFI_AMSDUS_TX), 1)
KBUILD_CPPFLAGS += -DWIFI_AMSDUS_TX
endif

ifeq ($(POWER_CAIL_REG_OFDM_PRESENT),1)
KBUILD_CPPFLAGS += -DPOWER_CAIL_REG_OFDM_PRESENT
endif

export WIFI_POWER_OFFSET_CFG ?= 0
ifeq ($(WIFI_POWER_OFFSET_CFG),1)
KBUILD_CPPFLAGS += -DWIFI_POWER_OFFSET_CFG
endif

ifneq ($(WIFI_FLOW_RX_MALLOC_LOOP_PERIOD),)
KBUILD_CPPFLAGS += -DWIFI_FLOW_RX_MALLOC_LOOP_PERIOD=$(WIFI_FLOW_RX_MALLOC_LOOP_PERIOD)
endif

ifneq ($(WIFI_FLOW_TX_DROP_TRACE_PEROID),)
KBUILD_CPPFLAGS += -DWIFI_FLOW_TX_DROP_TRACE_PEROID=$(WIFI_FLOW_TX_DROP_TRACE_PEROID)
endif

# CSI_REPORT
export CSI_REPORT ?= 0
ifeq ($(CSI_REPORT),1)
KBUILD_CPPFLAGS += -DCSI_REPORT
endif

export WIFI_LMAC_RADAR ?= 0

# Wifi RX filter related configuration
# NET_WIFI_RXF_HELPER provides the user layer with the ability to manually set more detailed filter
# information. This is mutually exclusive with the legacy broadcast/multicast filter and arp offload
# setting which can be set independently and has default behavior internally.
ifeq ($(NUTTX_BUILD),1)
export NET_WIFI_RXF_HELPER ?= 1
else
export NET_WIFI_RXF_HELPER ?= 0
endif
ifeq ($(NET_WIFI_RXF_HELPER),1)
export NET_WIFI_SET_BROADCAST_FILTER := 0
export NET_WIFI_SET_MULTICAST_FILTER := 0
export NET_WIFI_SET_ARP_OFFLOAD := 0
else
export NET_WIFI_SET_BROADCAST_FILTER ?= 0
export NET_WIFI_SET_MULTICAST_FILTER ?= 0
export NET_WIFI_SET_ARP_OFFLOAD ?= 0
endif

ifeq ($(NET_WIFI_RXF_HELPER),1)
KBUILD_CPPFLAGS += -D__RXF_HELPER__
endif

ifeq ($(NET_WIFI_SET_MULTICAST_FILTER),1)
KBUILD_CPPFLAGS += -D__SET_MULTICAST_FILTER__
KBUILD_CPPFLAGS += -D__LWIP_SET_MUL_FILTER__
endif

ifeq ($(NET_WIFI_SET_BROADCAST_FILTER),1)
KBUILD_CPPFLAGS += -D__SET_BROADCAST_FILTER__
endif

ifeq ($(NET_WIFI_SET_ARP_OFFLOAD),1)
KBUILD_CPPFLAGS += -D__SET_ARP_OFFLOAD__
endif

export NET_WIFI_SET_ARP_KEEP_ALIVE ?= 1
ifeq ($(NET_WIFI_SET_ARP_KEEP_ALIVE),1)
KBUILD_CPPFLAGS += -D__SET_ARP_KEEP_ALIVE__
KBUILD_CPPFLAGS += -DKEEPALIVE_PERIOD=15
endif

export NET_WIFI_SET_BEACON_FILTER ?= 0
ifeq ($(NET_WIFI_SET_BEACON_FILTER),1)
KBUILD_CPPFLAGS += -D__SET_BEACON_FILTER__
endif

export WIFI_FW_MEM_DUMP_ENABLE ?= 0
ifeq ($(WIFI_FW_MEM_DUMP_ENABLE),1)
KBUILD_CPPFLAGS += -DWIFI_FW_MEM_DUMP_ENABLE
endif

# LMAC TRACE module, for 2007p and following chips and 1700_eco_b
TRCON1 := $(filter-out best2005 best2009 best1700,$(CHIP))
TRCON2 := $(filter best1700-2,$(CHIP)-$(WFROM_VER))
TRCON3 := $(filter 1,$(WIFI_FW_USE_MAINLINE))
ifneq (, $(TRCON1)$(TRCON2)$(TRCON3))
export WIFI_COMPRESS_TRACE_TO_DBG ?= 1
ifeq ($(WIFI_COMPRESS_TRACE_TO_DBG),1)
KBUILD_CPPFLAGS += -DWIFI_COMPRESS_TRACE_TO_DBG
endif
ifeq ($(WIFI_FW_MEM_DUMP_ENABLE),1)
export WIFI_COMPRESS_TRACE_IND_EN := 1
endif
export WIFI_COMPRESS_TRACE_IND_EN ?= 0
ifeq ($(WIFI_COMPRESS_TRACE_IND_EN),1)
KBUILD_CPPFLAGS += -DWIFI_COMPRESS_TRACE_IND_EN
endif
KBUILD_CPPFLAGS += -DWIFI_COMPRESS_TRACE_SUPPORT
endif

export WIFI_BIGDATA_COLLECT ?= 0
ifeq ($(WIFI_BIGDATA_COLLECT), 1)
KBUILD_CPPFLAGS += -DWIFI_BIGDATA_COLLECT
endif

export WIFI_DIAG ?= 0
ifeq ($(WIFI_DIAG),1)
KBUILD_CPPFLAGS += -DWIFI_DIAG
endif

# Wakeup source diagnostics (report wakeup source info to the upper layer)
export WIFI_WAKEUP_SRC_DIAG ?= 0
ifeq ($(WIFI_WAKEUP_SRC_DIAG),1)
KBUILD_CPPFLAGS += -DWIFI_WAKEUP_SRC_DIAG
endif

export NETWORK_AGENT_SUPPORT ?= 0
ifeq ($(NETWORK_AGENT_SUPPORT),1)
KBUILD_CFLAGS += -DNETWORK_AGENT
endif

export WIFI_PS_TWT_SUPPORT ?= 1
ifeq ($(WIFI_PS_TWT_SUPPORT),1)
KBUILD_CPPFLAGS += -DWIFI_PS_TWT_SUPPORT
endif

export WIFI_SYS_STATE_STATISTICS ?= 1
ifeq ($(WIFI_SYS_STATE_STATISTICS),1)
KBUILD_CPPFLAGS += -DWIFI_SYS_STATE_STATISTICS
endif

export WIFI_SCHED_SCAN ?= 0
ifeq ($(WIFI_SCHED_SCAN),1)
KBUILD_CPPFLAGS += -DWIFI_SCHED_SCAN
endif

export WIFI_USER_DATA_FLUSH ?= 1
ifeq ($(WIFI_USER_DATA_FLUSH),1)
KBUILD_CPPFLAGS += -DWIFI_USER_DATA_FLUSH
endif

export WIFI_HT_GF ?= 0
ifeq ($(WIFI_HT_GF),1)
KBUILD_CPPFLAGS += -DWIFI_HT_GF
endif

export WIFI_BEACON_LOST_DBG ?= 0
ifeq ($(WIFI_BEACON_LOST_DBG),1)
KBUILD_CPPFLAGS += -DWIFI_BEACON_LOST_DBG
endif

export WIFI_CONN_FAIL_DBG ?= 0
ifeq ($(WIFI_CONN_FAIL_DBG),1)
KBUILD_CPPFLAGS += -DWIFI_CONN_FAIL_DBG
endif

export WIFI_BCN_LOST_DISC_DBG ?= 0
ifeq ($(WIFI_BCN_LOST_DISC_DBG),1)
KBUILD_CPPFLAGS += -DWIFI_BCN_LOST_DISC_DBG
endif

export WIFI_BCN_ANORMALY_DETECT ?= 0
ifeq ($(WIFI_BCN_ANORMALY_DETECT),1)
KBUILD_CPPFLAGS += -DWIFI_BCN_ANORMALY_DETECT
endif

export WIFI_RADAR_CHAN_ACTIVE_SCAN ?= 0
ifeq ($(WIFI_RADAR_CHAN_ACTIVE_SCAN),1)
KBUILD_CPPFLAGS += -DWIFI_RADAR_CHAN_ACTIVE_SCAN
endif

export WIFI_HW_ADAPTIVE_CCA ?= 0
ifeq ($(WIFI_HW_ADAPTIVE_CCA),1)
KBUILD_CPPFLAGS += -DWIFI_HW_ADAPTIVE_CCA
endif

ifeq ($(CHIP),best1700)
export WIFI_RF_USE_BTC_APB_EN ?= 0
ifeq ($(WIFI_RF_USE_BTC_APB_EN),1)
export BT_LOG_POWEROFF := 0
endif
export WIFI_CPU_FREQ := 120000000
endif #best1700

ifeq ($(CHIP),best1700)
export WIFI_5G_RF_USE_EXTLNA ?= 0
ifeq ($(WIFI_5G_RF_USE_EXTLNA),1)
KBUILD_CFLAGS += -DWIFI_5G_RF_USE_EXTLNA=$(WIFI_5G_RF_USE_EXTLNA)
endif
endif #best1700

ifeq ($(CHIP),best1607)
export WIFI_CPU_FREQ := 80000000
endif #best1607

export WIFI_MULTICAST_ACK ?= 0
ifeq ($(WIFI_MULTICAST_ACK),1)
KBUILD_CPPFLAGS += -DWIFI_MULTICAST_ACK
endif

ifeq ($(SYS_USE_MDLL), 1)
export WIFI_DYNAMIC_REFCLK_EN ?= 1
export WIFI_CPU_FREQ ?= 120000000
export WIFI_MACCORE_CLK ?= 80000000
else
export WIFI_DYNAMIC_REFCLK_EN ?= 0
export WIFI_CPU_FREQ ?= 160000000
export WIFI_MACCORE_CLK ?= 120000000
endif

export WIFI_40M_ONLY_EN ?= 0
ifeq ($(WIFI_40M_ONLY_EN),1)
export WIFI_DYNAMIC_CPU_FREQ_EN := 1
export WIFI_DYNAMIC_MACCORE_CLK_EN := 1
export WIFI_CPU_FREQ := 40000000
export WIFI_MACCORE_CLK := 40000000
endif

export WIFI_DYNAMIC_CPU_FREQ_EN ?= 1
ifeq ($(WIFI_DYNAMIC_CPU_FREQ_EN),1)
KBUILD_CPPFLAGS += -DWIFI_DYNAMIC_CPU_FREQ_EN
else
export WIFI_DYNAMIC_REFCLK_EN := 0
endif

ifeq ($(WIFI_DYNAMIC_REFCLK_EN),1)
KBUILD_CPPFLAGS += -DWIFI_DYNAMIC_REFCLK_EN
endif

export WIFI_DYNAMIC_MACCORE_CLK_EN ?= 1
ifeq ($(WIFI_DYNAMIC_MACCORE_CLK_EN),1)
KBUILD_CPPFLAGS += -DWIFI_DYNAMIC_MACCORE_CLK_EN
endif

ifneq ($(WIFI_CPU_FREQ),)
ifneq ($(filter-out 40000000 60000000 80000000 120000000 160000000 240000000 480000000,$(WIFI_CPU_FREQ)),)
$(error Invalid WIFI_CPU_FREQ=$(WIFI_CPU_FREQ))
endif
KBUILD_CPPFLAGS += -DWIFI_CPU_FREQ=$(WIFI_CPU_FREQ)
endif

ifneq ($(WIFI_MACCORE_CLK),)
ifneq ($(filter-out 40000000 60000000 80000000 120000000 240000000,$(WIFI_MACCORE_CLK)),)
$(error Invalid WIFI_MACCORE_CLK=$(WIFI_MACCORE_CLK))
endif
KBUILD_CPPFLAGS += -DWIFI_MACCORE_CLK=$(WIFI_MACCORE_CLK)
endif

export WIFI_UART_RX_EN ?= 0
ifeq ($(WIFI_UART_RX_EN), 1)
KBUILD_CFLAGS += -DWIFI_UART_RX_EN
endif

# Deprecated, use WIFI_CONFIG_ACK_RATE instead
export WIFI_ACK_6MBPS_ENABLE ?= 0
ifeq ($(WIFI_ACK_6MBPS_ENABLE), 1)
KBUILD_CFLAGS += -DWIFI_ACK_6MBPS_ENABLE
endif
# Bits 0–11 are combinable, corresponding to 1-54 Mbps; e.g., 0x10 represents 6 Mbps.
export WIFI_CONFIG_ACK_RATE ?= 0
ifneq ($(WIFI_CONFIG_ACK_RATE), 0)
KBUILD_CFLAGS += -DWIFI_CONFIG_ACK_RATE=$(WIFI_CONFIG_ACK_RATE)
endif

export WIFI_TX_IN_BCN_Q_ENABLE ?= 0
ifeq ($(WIFI_TX_IN_BCN_Q_ENABLE), 1)
KBUILD_CFLAGS += -DWIFI_TX_IN_BCN_Q_ENABLE
endif

ifneq ($(filter best1701 best2008p,$(CHIP)),)
export WIFI_NAN_TXQ := 1
endif

# expand credits
export WIFI_EXPAND_CREDITS ?= 0

# multihost
export WIFI_MULTIHOST_SUPPORT ?= 0
export WIFI_MULTIHOST_ENABLE  ?= 0

ifneq ($(filter best2008p,$(CHIP)),)
# expand credits
export WIFI_EXPAND_CREDITS := 1
export EXPAND_TXDESC0_CREDITS ?= 8
export EXPAND_TXDESC1_CREDITS ?= 32
export EXPAND_TXDESC2_CREDITS ?= 16
export EXPAND_TXDESC3_CREDITS ?= 8
export EXPAND_SECONDARY_TXDESC0_CREDITS ?= 0
export EXPAND_SECONDARY_TXDESC1_CREDITS ?= 96
export EXPAND_SECONDARY_TXDESC2_CREDITS ?= 0
export EXPAND_SECONDARY_TXDESC3_CREDITS ?= 0
# multihost
export WIFI_MULTIHOST_SUPPORT := 1
endif

ifneq ($(filter best1701, $(CHIP)),)
export WIFI_EXPAND_CREDITS := 1
endif

ifeq ($(WIFI_EXPAND_CREDITS),1)
KBUILD_CFLAGS += -DWIFI_EXPAND_CREDITS=1

export EXPAND_TXDESC0_CREDITS ?= 0
export EXPAND_TXDESC1_CREDITS ?= 0
export EXPAND_TXDESC2_CREDITS ?= 0
export EXPAND_TXDESC3_CREDITS ?= 0
export EXPAND_SECONDARY_TXDESC0_CREDITS ?= 0
export EXPAND_SECONDARY_TXDESC1_CREDITS ?= 0
export EXPAND_SECONDARY_TXDESC2_CREDITS ?= 0
export EXPAND_SECONDARY_TXDESC3_CREDITS ?= 0

ifneq ($(EXPAND_TXDESC0_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_TXDESC0_CREDITS=$(EXPAND_TXDESC0_CREDITS)
endif
ifneq ($(EXPAND_TXDESC1_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_TXDESC1_CREDITS=$(EXPAND_TXDESC1_CREDITS)
endif
ifneq ($(EXPAND_TXDESC2_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_TXDESC2_CREDITS=$(EXPAND_TXDESC2_CREDITS)
endif
ifneq ($(EXPAND_TXDESC3_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_TXDESC3_CREDITS=$(EXPAND_TXDESC3_CREDITS)
endif
ifneq ($(EXPAND_SECONDARY_TXDESC0_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_SECONDARY_TXDESC0_CREDITS=$(EXPAND_SECONDARY_TXDESC0_CREDITS)
endif
ifneq ($(EXPAND_SECONDARY_TXDESC1_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_SECONDARY_TXDESC1_CREDITS=$(EXPAND_SECONDARY_TXDESC1_CREDITS)
endif
ifneq ($(EXPAND_SECONDARY_TXDESC2_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_SECONDARY_TXDESC2_CREDITS=$(EXPAND_SECONDARY_TXDESC2_CREDITS)
endif
ifneq ($(EXPAND_SECONDARY_TXDESC3_CREDITS),0)
KBUILD_CFLAGS += -DEXPAND_SECONDARY_TXDESC3_CREDITS=$(EXPAND_SECONDARY_TXDESC3_CREDITS)
endif
else
KBUILD_CFLAGS += -DWIFI_EXPAND_CREDITS=0
endif

ifeq ($(WIFI_MULTIHOST_SUPPORT),1)
export WIFI_MULTIHOST_ENABLE ?= 0
ifeq ($(WIFI_MULTIHOST_ENABLE),1)
KBUILD_CFLAGS += -DWIFI_MULTIHOST_ENABLE
endif
endif

export WIFI_TX_BREAK_CCA_DETECT ?= 0
ifeq ($(WIFI_TX_BREAK_CCA_DETECT), 1)
KBUILD_CFLAGS += -DWIFI_TX_BREAK_CCA_DETECT
endif

export WIFI_FAST_CALI_AFTER_CSA ?= 0
ifeq ($(WIFI_FAST_CALI_AFTER_CSA), 1)
KBUILD_CPPFLAGS += -DWIFI_FAST_CALI_AFTER_CSA
endif

export WIFI_TX_PKTLOSS_IND ?= 0
ifeq ($(WIFI_TX_PKTLOSS_IND), 1)
KBUILD_CPPFLAGS += -DWIFI_TX_PKTLOSS_IND
endif

############################################
# LWIP configuration
############################################
export LWIP_LOOPBACK_SOCK_FLOW_CTRL ?= 1

export LWIP_MEM_USER_TRACK ?= 0
ifeq ($(LWIP_MEM_USER_TRACK),1)
KBUILD_CPPFLAGS += -DLWIP_MEM_USER_TRACK
endif

export LWIP_MEM_OVERLAY ?= 0
ifeq ($(LWIP_MEM_OVERLAY),1)
KBUILD_CPPFLAGS += -DLWIP_MEM_OVERLAY
export NET_DEINIT_ENABLE := 1
else
export NET_DEINIT_ENABLE := 0
endif

export NET_DEINIT_ENABLE ?= 0
ifeq ($(NET_DEINIT_ENABLE), 1)
KBUILD_CPPFLAGS += -DNET_DEINIT_ENABLE
endif

# To support two network interfaces on the same subnet, we need the
# capability to select the NIC via local IP binding.
export NET_IP4_ROUTE_SRC ?= 0
