# Enable A-MSDU support (need FW support)
## Select this if FW is compiled with AMSDU support
CONFIG_RWNX_SPLIT_TX_BUF ?= y
## Select this TO send AMSDU
ifeq ($(WIFI_AMSDUS_TX), 1)
CONFIG_RWNX_AMSDUS_TX := y
else
CONFIG_RWNX_AMSDUS_TX := n
endif

## Select this if FW is compiled with AMSDU Deaggregation
CONFIG_RWNX_AMSDU_DEAGG ?= y
## If FW AMSDU DEAGG is enabled and driver receives the deaggregated MSDUs
ifeq ($(WIFI_LMAC_AMSDU_DEAGG), 1)
CONFIG_RWNX_AMSDUS_RX := y
else
CONFIG_RWNX_AMSDUS_RX := n
endif

# Enable COEX support (need FW support)
CONFIG_RWNX_COEX ?= y
ifeq ($(WIFI_BT_COEX_SUPPORT),1)
ifneq ($(CONFIG_RWNX_COEX),y)
$(error FW DONOT compile COEX module)
endif
endif

# Enable BFMER support (need FW support)
CONFIG_RWNX_BFMER ?= n

# Support of MU-MIMO transmission (need FW support)
ifeq ($(CONFIG_RWNX_BFMER), y)
CONFIG_RWNX_MUMIMO_TX ?= n
else
CONFIG_RWNX_MUMIMO_TX = n
endif

# Enable handling of radar event
CONFIG_RWNX_RADAR ?= n
ifeq ($(WIFI_LMAC_RADAR), 1)
CONFIG_RWNX_RADAR := y
endif

# Enable HW queue for Broadcast/Multicast traffic (need FW support)
CONFIG_RWNX_BCMC ?= y

# Enable Monitor+Data interface support (need FW support)
CONFIG_RWNX_MON_DATA ?= n

# extra DEBUG config
CONFIG_RWNX_SW_PROFILING ?= n
CONFIG_RWNX_DBG ?= y
ifeq ($(WIFI_STACK_EXCESSIVE_LOG), 1)
CONFIG_RWNX_EXCESSIVE_DBG := y
else
CONFIG_RWNX_EXCESSIVE_DBG := n
endif

# Enable IPC low power control
ifeq ($(WIFI_SLEEP_ENABLE), 1)
CONFIG_RWNX_IPC_LP := y
else
CONFIG_RWNX_IPC_LP := n
endif

# Sched scan
ifeq ($(WIFI_SCHED_SCAN), 1)
CONFIG_WIFI_SCHED_SCAN := y
else
CONFIG_WIFI_SCHED_SCAN := n
endif

# Wi-Fi nonsignaling test
CONFIG_RWNX_NONSIG ?= y

# Send eapol/dhcp with the lowest rate
CONFIG_RWNX_TX_RATE_LIMIT ?= y

ifeq ($(WIFI_LOW_LATENCY),1)
CONFIG_RWNX_LOW_LATENCY_MSG := y
else
CONFIG_RWNX_LOW_LATENCY_MSG := n
endif

ifeq ($(WIFI_RMT_IPC_MSG_SUPPORT),1)
CONFIG_WIFI_RMT_IPC_MSG := y
else
CONFIG_WIFI_RMT_IPC_MSG := n
endif

ifeq ($(WIFI_MULTIHOST_SUPPORT),1)
CONFIG_WIFI_MULTIHOST := y
ifeq ($(WIFI_MULTIHOST_ENABLE),1)
CONFIG_WIFI_MULTIHOST_ENABLE := y
ifeq ($(WIFI_MULTIHOST_SECONDARY_HOST),1)
CONFIG_WIFI_MULTIHOST_SECONDARY_HOST := y
else
CONFIG_WIFI_MULTIHOST_SECONDARY_HOST := n
endif #WIFI_MULTIHOST_SECONDARY_HOST
else
CONFIG_WIFI_MULTIHOST_ENABLE := n
endif # WIFI_MULTIHOST_ENABLE
else
CONFIG_WIFI_MULTIHOST := n
CONFIG_WIFI_MULTIHOST_SECONDARY_HOST := n
endif # WIFI_MULTIHOST_SUPPORT

# Enable wifi key frame debug function
ifeq ($(WIFI_TXRX_KEY_FRAME_DEBUG), 1)
CONFIG_TXRX_KEY_FRAME_DBG := y

ifeq ($(WIFI_TXRX_PROBE_DEBUG), 1)
CONFIG_TXRX_PROBE_DBG := y
else
CONFIG_TXRX_PROBE_DBG := n
endif

ifeq ($(WIFI_TXRX_ACTION_DEBUG), 1)
CONFIG_TXRX_ACTION_DBG := y
else
CONFIG_TXRX_ACTION_DBG := n
endif

ifeq ($(WIFI_TXRX_DATA_DEBUG), 1)
CONFIG_TXRX_DATA_DBG := y
else
CONFIG_TXRX_DATA_DBG := n
endif

else
CONFIG_TXRX_KEY_FRAME_DBG := n
CONFIG_TXRX_PROBE_DBG := n
CONFIG_TXRX_ACTION_DBG := n
CONFIG_TXRX_DATA_DBG := n
endif

ifeq ($(WIFI_BIGDATA_COLLECT), 1)
CONFIG_RWNX_BIGDATA := y
endif

# Enable wifi diag debug function
ifeq ($(WIFI_DIAG), 1)
CONFIG_WIFI_DIAG := y
else
CONFIG_WIFI_DIAG := n
endif

# Wakeup source diagnostics (report wakeup source info to the upper layer)
ifeq ($(WIFI_WAKEUP_SRC_DIAG), 1)
CONFIG_WIFI_WAKEUP_DIAG := y
else
CONFIG_WIFI_WAKEUP_DIAG := n
endif

cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := rwnx_fdrv.o \
         rwnx_fdrv_perf.o

rwnx_fdrv_perf-y += rwnx_rx.o         \
                    rwnx_tx.o         \
                    rwnx_txq.o        \
                    rwnx_irqs.o       \
                    rwnx_utils.o      \
                    ipc_host.o

ifneq ($(WIFI_RF_TEST_ONLY),1)
rwnx_fdrv-y += driver_rwnx.o          \
               rwnx_control.o         \
               cfgrwnx.o              \
               rwnx_notify.o
endif

rwnx_fdrv-y += rwnx_msg_tx.o          \
               rwnx_msg_rx.o          \
               rwnx_cfgfile.o         \
               rwnx_regdomain.o       \
               rwnx_main.o            \
               rwnx_mod_params.o      \
               rwnx_platform.o        \
               rwnx_bes.o             \
               hal_desc.o             \
               rwnx_debug.o           \
               rwnx_dbac_cali.o       \
               rwnx_filter.o          \
               rwnx_vifinfo.o         \
               rwnx_ps.o              \
               rwnx_statistic.o       \
               rwnx_vendor.o          \
               rwnx_rxf_mgr.o         \
        #      rwnx_mesh.o            \
        #      rwnx_tdls.o

ifeq ($(WIFI_RM_EXTEND_SUPPORT), 1)
rwnx_fdrv-y += rwnx_rm.o
KBUILD_CPPFLAGS += -DCONFIG_WIFI_RM_EXTEND
ifeq ($(WIFI_RM_EXTEND_AFH_SUPPORT), 1)
KBUILD_CPPFLAGS += -DCONFIG_WIFI_RM_EXTEND_AFH_SUPPORT
endif
endif

rwnx_fdrv-$(CONFIG_RWNX_RADAR)           += rwnx_radar.o
rwnx_fdrv-$(CONFIG_DEBUG_FS)             += rwnx_debugfs.o
rwnx_fdrv-$(CONFIG_DEBUG_FS)             += rwnx_fw_dump.o
rwnx_fdrv-$(CONFIG_DEBUG_FS)             += rwnx_fw_trace.o
rwnx_fdrv-$(CONFIG_NL80211_TESTMODE)     += rwnx_testmode.o
rwnx_fdrv-$(CONFIG_RWNX_BFMER)           += rwnx_bfmer.o
rwnx_fdrv-$(CONFIG_RWNX_MUMIMO_TX)       += rwnx_mu_group.o
rwnx_fdrv-$(CONFIG_RWNX_IPC_LP)          += ipc_lp_v2.o
rwnx_fdrv-$(CONFIG_RWNX_NONSIG)          += rwnx_nonsig.o
rwnx_fdrv-$(CONFIG_RWNX_LOW_LATENCY_MSG) += rwnx_ll_msg.o
rwnx_fdrv-$(CONFIG_TXRX_KEY_FRAME_DBG)   += rwnx_txrx_debug.o
rwnx_fdrv-$(CONFIG_RWNX_BIGDATA)         += rwnx_bigdata.o
rwnx_fdrv-$(CONFIG_WIFI_DIAG)            += rwnx_hang.o
rwnx_fdrv-$(CONFIG_WIFI_WAKEUP_DIAG)     += rwnx_wakeup_diag.o
rwnx_fdrv-$(CONFIG_WIFI_SCHED_SCAN)      += rwnx_sched_scan.o

# common files
rwnx_fdrv-y += $(patsubst $(cur_dir)%.c,%.o,$(wildcard $(cur_dir)../common/*.c))

# coex module
rwnx_fdrv-y += $(patsubst $(cur_dir)%.c,%.o,$(wildcard $(cur_dir)coex/*.c))

rwnx_fdrv-$(CONFIG_WIFI_RMT_IPC_MSG) += $(patsubst $(cur_dir)%.c,%.o,$(wildcard $(cur_dir)rmt_ipc_msg/*.c))

rwnx_fdrv-$(CONFIG_WIFI_MULTIHOST_ENABLE) += $(patsubst $(cur_dir)%.c,%.o,$(wildcard $(cur_dir)multihost/*.c))

ccflags-y := -DCONFIG_RWNX_FULLMAC
ccflags-y += -I$(src)
ccflags-y += -I$(src)/..
ccflags-y += -I$(src)/../common
ccflags-y += -Iutils/kfifo
ccflags-y += -Iplatform/hal/
ccflags-y += -Iplatform/drivers/wifi/
ccflags-y += -Iplatform/drivers/wifi/$(CHIP)/rf_drv
ccflags-$(CONFIG_RWNX_RADAR) += -DCONFIG_RWNX_RADAR
ccflags-$(CONFIG_RWNX_MON_DATA) += -DCONFIG_RWNX_MON_DATA
ccflags-$(CONFIG_RWNX_BFMER) += -DCONFIG_RWNX_BFMER
ccflags-$(CONFIG_RWNX_SPLIT_TX_BUF) += -DCONFIG_RWNX_SPLIT_TX_BUF
ifeq ($(CONFIG_RWNX_SPLIT_TX_BUF), y)
ccflags-$(CONFIG_RWNX_AMSDUS_TX) += -DCONFIG_RWNX_AMSDUS_TX
endif
ccflags-$(CONFIG_RWNX_AMSDU_DEAGG) += -DCONFIG_RWNX_AMSDU_DEAGG
ifeq ($(CONFIG_RWNX_AMSDU_DEAGG), y)
ccflags-$(CONFIG_RWNX_AMSDUS_RX) += -DCONFIG_RWNX_AMSDUS_RX
endif
ccflags-$(CONFIG_RWNX_DBG) += -DCONFIG_RWNX_DBG
ccflags-$(CONFIG_RWNX_EXCESSIVE_DBG) += -DCONFIG_RWNX_EXCESSIVE_DBG
ccflags-$(CONFIG_RWNX_SW_PROFILING) += -DCONFIG_RWNX_SW_PROFILING
ccflags-$(CONFIG_RWNX_MUMIMO_TX) += -DCONFIG_RWNX_MUMIMO_TX
ccflags-$(CONFIG_RWNX_IPC_LP) += -DCONFIG_RWNX_IPC_LP
ccflags-$(CONFIG_RWNX_TX_RATE_LIMIT) += -DCONFIG_RWNX_TX_RATE_LIMIT
ccflags-$(CONFIG_RWNX_LOW_LATENCY_MSG) += -DCONFIG_RWNX_LOW_LATENCY_MSG
ccflags-$(CONFIG_RWNX_COEX) += -DCONFIG_RWNX_COEX
ccflags-$(CONFIG_TXRX_KEY_FRAME_DBG) += -DCONFIG_TXRX_KEY_FRAME_DBG
ccflags-$(CONFIG_TXRX_PROBE_DBG) += -DCONFIG_TXRX_PROBE_DBG
ccflags-$(CONFIG_TXRX_ACTION_DBG) += -DCONFIG_TXRX_ACTION_DBG
ccflags-$(CONFIG_TXRX_DATA_DBG) += -DCONFIG_TXRX_DATA_DBG
ccflags-$(CONFIG_RWNX_BIGDATA) += -DCONFIG_RWNX_BIGDATA
ccflags-$(CONFIG_WIFI_DIAG) += -DCONFIG_WIFI_DIAG
ccflags-$(CONFIG_WIFI_WAKEUP_DIAG) += -DCONFIG_WIFI_WAKEUP_DIAG
ccflags-$(CONFIG_WIFI_SCHED_SCAN) += -DCONFIG_WIFI_SCHED_SCAN

ifeq ($(CONFIG_RWNX_MUMIMO_TX), y)
ccflags-y += -DCONFIG_USER_MAX=2
else
ccflags-y += -DCONFIG_USER_MAX=1
endif

ifeq ($(CONFIG_RWNX_BCMC), y)
ccflags-y += -DNX_TXQ_CNT=5
else
ccflags-y += -DNX_TXQ_CNT=4
endif

ifeq ($(WIFI_NAN_TXQ),1)
ccflags-y += -DNAN_TXQ_CNT=2
else
ccflags-y += -DNAN_TXQ_CNT=0
endif

ifneq ($(WIFI_SW_TX_RETRIES), 0)
ccflags-y += -DCONFIG_RWNX_SW_TX_RETRY_CNT=$(WIFI_SW_TX_RETRIES)
ccflags-y += -DCONFIG_RWNX_SW_TX_RETRY
endif

ifeq ($(WIFI_PM_EXTEND),1)
KBUILD_CPPFLAGS += -DCONFIG_WIFI_PM_EXTEND
endif

ifeq ($(WIFI_PM),1)
KBUILD_CPPFLAGS += -DCONFIG_WIFI_PM
endif
ifeq ($(CHIP),best2007p)
ccflags-y += -DWIFI_ADVANCED_RSSI_INFO
endif

ifeq ($(ACS_SUPPORT),1)
ccflags-y += -DCONFIG_ACS
endif

ifneq ($(HT_RX_MAX_MCS),)
ccflags-y += -DHT_RX_MAX_MCS=$(HT_RX_MAX_MCS)
endif

ifneq ($(VHT_TX_MCS_MAP),)
ccflags-y += -DVHT_TX_MCS_MAP=$(VHT_TX_MCS_MAP)
endif

ifneq ($(VHT_RX_MCS_MAP),)
ccflags-y += -DVHT_RX_MCS_MAP=$(VHT_RX_MCS_MAP)
endif

ifneq ($(HE_TX_MCS_MAP),)
ccflags-y += -DHE_TX_MCS_MAP=$(HE_TX_MCS_MAP)
endif

ifneq ($(HE_RX_MCS_MAP),)
ccflags-y += -DHE_RX_MCS_MAP=$(HE_RX_MCS_MAP)
endif

ifneq ($(BW_CAP),)
ccflags-y += -DBW_CAP=$(BW_CAP)
endif

ifneq ($(VHT_CAP),)
ccflags-y += -DVHT_CAP=$(VHT_CAP)
endif

ifneq ($(HE_CAP),)
ccflags-y += -DHE_CAP=$(HE_CAP)
endif

ifneq ($(HE_6GHZ_CAP),)
ccflags-y += -DHE_6GHZ_CAP=$(HE_6GHZ_CAP)
endif

ifneq ($(STBC_CAP),)
ccflags-y += -DSTBC_CAP=$(STBC_CAP)
endif

ifneq ($(SHORT_GI),)
ccflags-y += -DSHORT_GI=$(SHORT_GI)
endif

ccflags-$(CONFIG_WIFI_RMT_IPC_MSG) += -DCONFIG_WIFI_RMT_IPC_MSG

ccflags-$(CONFIG_WIFI_MULTIHOST) += -DCONFIG_WIFI_MULTIHOST
ccflags-$(CONFIG_WIFI_MULTIHOST_ENABLE) += -DCONFIG_WIFI_MULTIHOST_ENABLE
ccflags-$(CONFIG_WIFI_MULTIHOST_SECONDARY_HOST) += -DCONFIG_WIFI_MULTIHOST_SECONDARY_HOST

# For old kernel (<=3.19)
#ifeq ($(shell test $(VERSION) -lt 4 -a "$(CONFIG_VENDOR_RWNX)" = y ; echo $$?),0)
#ccflags-y += -DCONFIG_VENDOR_RWNX_VHT_NO80
#endif

#driver_rwnx.c adapt to wpa_supplicant version
#ifneq ($(WPA_SUPPLICANT_VER),)
WPA_VERSION := $(subst wpa_supplicant-,,$(WPA_SUPPLICANT_VER))
MAJOR := $(shell echo "$(WPA_VERSION)" | cut -d. -f1)
MINOR := $(shell echo "$(WPA_VERSION)" | cut -d. -f2)
WPA_VERSION := $(shell echo $$(( $(MAJOR) * 100 + $(MINOR) )))
ccflags-y += -DWPA_SUPPLICANT_VERSION=$(WPA_VERSION)
#endif

ccflags-y += -Inet/utils -Inet/net_os
ccflags-y += -Inet/wifi_stack/v2/net_al -Inet/wifi_stack/v2/rtos_al
ccflags-y += -Inet/wifi_stack/v2/drv/rwnx_drv/fullmac/coex
ccflags-y += -Inet/wifi_stack/v2/$(WPA_SUPPLICANT_VER)\
             -Inet/wifi_stack/v2/$(WPA_SUPPLICANT_VER)/src\
             -Inet/wifi_stack/v2/$(WPA_SUPPLICANT_VER)/src/drivers\
             -Inet/wifi_stack/v2/$(WPA_SUPPLICANT_VER)/src/utils\
             -Inet/wifi_stack/v2/$(WPA_SUPPLICANT_VER)/wpa_supplicant/

#quiet_cmd_genvers = GENVERSION $@
#      cmd_genvers = ($(if $(KBUILD_EXTMOD),,$(srctree)/)$(src)/../mkvers.sh $@)

#$(obj)/rwnx_main.o: $(obj)/rwnx_version_gen.h

# To avoid always regenerating rwnx_version_gen.h (i.e. depend on FORCE), add
# dependency on all object (which already include dependency on headers files).
# Still Cannot add dependency on rwnx_main.o otherwise this will create circular
# dependency, so instead add dependency only on rwnx_main.c. This will fail to
# regenerate rwnx_version_gen.h if dependency of only rwnx_main.c is changed.
# This is OK as, currently, the only such dependency is rwnx_version.h
#$(obj)/rwnx_version_gen.h: $(addprefix $(obj)/,$(filter-out rwnx_main.o, $(rwnx_fdrv-y))) $(src)/rwnx_main.c
#	$(call cmd,genvers)

#clean-files := rwnx_version_gen.h
