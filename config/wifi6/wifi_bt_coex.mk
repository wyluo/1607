# WiFi & BT coex config
ifeq ($(WIFI_BT_COEX_SUPPORT),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_SUPPORT

# WIFI_BT_COEX_VER, value range from 1 ~ 3
# ver 1: BT notify its work mode through hci & coex adpter, in mcu.
# ver 2: BT notify its work mode through transq & AON memory, in FW.
# ver 3: BT notify its work mode through transq & AON memory, in FW.
#        WiFi internal coex schedule logic changed.
# By default, Wi-Fi Bluetooth coexistence version 1 is used for 2005/2007p.
ifneq ($(filter best2005 best2007p, $(CHIP)),)
export WIFI_BT_COEX_VER := 1
endif
ifneq ($(filter best2007hs-1 best1700-1 best1607-1, $(CHIP)-$(WFROM_VER)),)
export WIFI_BT_COEX_VER := 2
endif
ifeq ($(WIFI_FW_USE_MAINLINE),1)
export WIFI_BT_COEX_VER := 3
endif
export WIFI_BT_COEX_VER ?= 3
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_VER=$(WIFI_BT_COEX_VER)

export WIFI_BT_COEX_TWS ?= 0
ifeq ($(WIFI_BT_COEX_TWS),1)
export SERVICE_AIOT_ENABLE := 1
export AIOT_WIFI_TWS_ENABLE := 1
KBUILD_CPPFLAGS += -D__AIOT_WIFI_TWS__
KBUILD_CFLAGS += -DWIFI_BT_P2P_TWS
# In the TWS scenario, connection and 4-way handshake need to be protected,
# force override even if user has set otherwise.
export WIFI_BT_COEX_EAP_PROTECT := 1
export WIFI_BT_COEX_CONNECT_PROTECT := 1
export WIFI_BT_COEX_SM_WIFI_DUR := 12000
export WIFI_BT_COEX_SM_BT_DUR := 12000
export WIFI_BT_COEX_SM_CTS_TIMEOUT := 2000
export WIFI_BT_TWS_ALIGN_BY_TSF ?= 1
ifneq ($(STA_HAS_P2P_CAPA),1)
$(error "error: COEX TWS feature requires STA_HAS_P2P_CAPA to be enabled in wifi.mk!")
endif
endif # WIFI_BT_COEX_TWS

core-y += platform/drivers/coex/

export WIFI_BT_COEX_SERVICE ?= 1
ifeq ($(FHOST_SDIO_DEVICE),1)
export WIFI_BT_COEX_SERVICE := 0
endif
ifeq ($(FHOST_RPMSG_DEVICE),1)
export WIFI_BT_COEX_SERVICE := 0
endif

ifeq ($(WIFI_BT_COEX_SERVICE),1)
core-y += services/aiot/coex/
export WIFI_MODEM_COEX_ENABLE ?= 0
KBUILD_CFLAGS += -Iservices/aiot/coex/wifi_adapter/v$(WIFI_STACK_VER)/coex_service/
KBUILD_CFLAGS += -Iservices/aiot/coex/wifi_adapter/v$(WIFI_STACK_VER)/wifi_status/
ifeq ($(WIFI_MODEM_COEX_ENABLE),1)
KBUILD_CFLAGS += -Iservices/aiot/coex/wifi_adapter/v$(WIFI_STACK_VER)/mdm_status/
endif
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_SERVICE
export WIFI_BT_COEX_HCI ?= 0
ifeq ($(WIFI_BT_COEX_HCI),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_HCI
endif #WIFI_BT_COEX_HCI
endif #WIFI_BT_COEX_SERVICE

export WIFI_BT_COEX_ESHELL_SUPPORT ?= 0
ifeq ($(WIFI_BT_COEX_ESHELL_SUPPORT),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_ESHELL_SUPPORT
endif #WIFI_BT_COEX_ESHELL_SUPPORT

export WIFI_BT_COEX_EAP_PROTECT ?= 0
ifeq ($(WIFI_BT_COEX_EAP_PROTECT),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_EAP_PROTECT
endif

export WIFI_BT_COEX_CONNECT_PROTECT ?= 0
ifeq ($(WIFI_BT_COEX_CONNECT_PROTECT),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_CONNECT_PROTECT
endif

export WIFI_BT_COEX_MC_RECV_ALL_BCN ?= 0
ifeq ($(WIFI_BT_COEX_MC_RECV_ALL_BCN),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_MC_RECV_ALL_BCN
endif

# ==========================================
# Reserved Margins for Antenna Switch to BT
# ==========================================
# NOTE: These parameters define the MINIMUM RESERVED TIME required for Wi-Fi
# to yield the antenna back to BT before the BT time slice begins.
#
# The default reserved times (230us & 150us) cannot guarantee successful
# antenna switching to BT. Under heavy Wi-Fi traffic (e.g., throughput testing)
# or multiple BT links, the maximum processing delay often exceeds these defaults.
# Therefore, these reserved margins MUST be tuned according to specific project requirements.
#
# (Reference: The OPPO X3 project used 330us and 250us respectively).
# ------------------------------------------
export WIFI_BT_COEX_UNBLK_MARGIN_US ?= 230
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_UNBLK_MARGIN_US=$(WIFI_BT_COEX_UNBLK_MARGIN_US)
export WIFI_BT_COEX_UNBLK_MIN_MARGIN_US ?= 150
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_UNBLK_MIN_MARGIN_US=$(WIFI_BT_COEX_UNBLK_MIN_MARGIN_US)

# ==========================================
# Wi-Fi/BT Coex: Wi-Fi Connection Protection Parameters
# ==========================================
# NOTE: Increasing these values triggers connection protection more frequently
# and allocates longer continuous time slices to Wi-Fi. This significantly
# improves the Wi-Fi connection success rate.
#
# WARNING: Do NOT increase these values infinitely. Allocating excessive time
# to Wi-Fi will starve Bluetooth, leading to issues like BT music stuttering.
#
# Therefore, these values MUST be tuned according to specific project requirements.
# (Reference: The OPPO project used THRES=65ms and MIN_DUR=80ms as enhanced values).
# ------------------------------------------
export WIFI_BT_COEX_CONN_PROT_THRES_MS ?= 30
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_CONN_PROT_THRES_MS=$(WIFI_BT_COEX_CONN_PROT_THRES_MS)
export WIFI_BT_COEX_MIN_CONN_DUR_MS ?= 50
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_MIN_CONN_DUR_MS=$(WIFI_BT_COEX_MIN_CONN_DUR_MS)

export WIFI_BT_COEX_GC_NOA_SCHEDULE_ENABLE ?= 1
ifeq ($(WIFI_BT_COEX_GC_NOA_SCHEDULE_ENABLE),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_GC_NOA_SCHEDULE_ENABLE
endif # WIFI_BT_COEX_GC_NOA_SCHEDULE_ENABLE

ifeq ($(CHIP),best1700)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_USE_LOADSW
endif

#SoftAP mode CTS protect frame duration, in us. The value should be in the range [10000, 32000].
export WIFI_BT_COEX_AP_MODE_CTS_DUR ?= 10000
#SoftAP mode, the count of consecutive CTS transmissions in a BT slot.
export WIFI_BT_COEX_AP_MODE_CONS_CTS_CNT ?= 2
#WIFI TDD dur in SM connecting progress for coex protection
export WIFI_BT_COEX_SM_WIFI_DUR ?= 0
#BT TDD dur in SM connecting progress for coex protection
export WIFI_BT_COEX_SM_BT_DUR ?= 0
#Timeout for sending CTS in SM connecting progress for coex protection
export WIFI_BT_COEX_SM_CTS_TIMEOUT ?= 0

KBUILD_CPPFLAGS += -DWIFI_BT_COEX_AP_MODE_CTS_DUR=$(WIFI_BT_COEX_AP_MODE_CTS_DUR)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_AP_MODE_CONS_CTS_CNT=$(WIFI_BT_COEX_AP_MODE_CONS_CTS_CNT)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_SM_WIFI_DUR=$(WIFI_BT_COEX_SM_WIFI_DUR)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_SM_BT_DUR=$(WIFI_BT_COEX_SM_BT_DUR)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_SM_CTS_TIMEOUT=$(WIFI_BT_COEX_SM_CTS_TIMEOUT)

# ==========================================
# Wi-Fi/BT Coex: SoftAP Mode Incoming Connection Protection
# ==========================================
# NOTE: This feature is specifically for SoftAP or P2P-GO mode.
# It protects the connection process when OTHER devices (STAs) are
# attempting to connect to our hotspot.
#
# How it works:
# It monitors incoming traffic for critical connection frames (such as
# Auth, Assoc, or EAP/WPA password handshakes) from external STAs.
# Once detected, it temporarily prioritizes Wi-Fi by pausing Bluetooth
# to ensure the incoming connection doesn't time out or fail.
#
# PROS: Improves the success rate of other devices joining our hotspot.
# CONS: May cause brief BT audio stutter during the 4-way handshake.
#
# STATUS: Disabled by default (0) due to known bugs in current implementation.
# ------------------------------------------
export COEX_FEAT_SOFTAP_CONN_PROT_ENABLE ?= 0
ifeq ($(COEX_FEAT_SOFTAP_CONN_PROT_ENABLE),1)
KBUILD_CPPFLAGS += -DCOEX_FEAT_SOFTAP_CONN_PROT_ENABLE
endif # COEX_FEAT_SOFTAP_CONN_PROT_ENABLE

ifeq ($(WIFI_BT_COEX_WCI),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_WCI
endif

ifeq ($(WIFI_BT_COEX_UART),1)
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_UART
endif

export WIFI_BT_COEX_HYBRID ?= 0
ifeq ($(WIFI_BT_COEX_HYBRID),1)
KBUILD_CPPFLAGS += -D__COEX_MODE_HYBRID__
export WIFI_BT_COEX_HYBRID_RSSI_THRES ?= -50
KBUILD_CPPFLAGS += -DWIFI_BT_COEX_HYBRID_RSSI_THRES=$(WIFI_BT_COEX_HYBRID_RSSI_THRES)
endif

else
# For not enough patch entry in 2005, to disable coex patch when no need coex
ifeq ($(CHIP),best2005)
KBUILD_CFLAGS += -DFW_COEX_PATCH_DISABLE
endif
endif #WIFI_BT_COEX_SUPPORT
