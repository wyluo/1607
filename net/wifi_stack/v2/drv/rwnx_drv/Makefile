RWNX_VERS_NUM=6.10.0.0

#
# WAITING FOR KCONFIG {
#
ifeq ($(WIFI_CONN),1)
CONFIG_RWNX_CONN ?= y
else
CONFIG_RWNX_FULLMAC ?= y
endif

ifeq ($(WIFI_DMAC_SUPPORT),1)
CONFIG_BES_DMAC ?= y
subdir-ccflags-y += -DWIFI_SHORT_MACHDR
endif

#
# DEBUG OPTIONS
CONFIG_RWNX_UM_HELPER_DFLT ?= "/usr/bin/rwnx_umh.sh"

#
# FW ARCH:
CONFIG_RWNX_SDM ?= n
CONFIG_RWNX_TL4 ?= n

# IPC version
CONFIG_RWNX_OLD_IPC ?= n

# Support of P2P DebugFS for enabling/disabling NoA and OppPS
CONFIG_RWNX_P2P_DEBUGFS ?= n

#
# } // WAITING FOR KCONFIG
#

subdir-ccflags-$(CONFIG_DEBUG_FS) += -DCONFIG_RWNX_DEBUGFS
subdir-ccflags-$(CONFIG_DEBUG_FS) += -DCONFIG_RWNX_UM_HELPER_DFLT=\"$(CONFIG_RWNX_UM_HELPER_DFLT)\"
subdir-ccflags-$(CONFIG_RWNX_P2P_DEBUGFS) += -DCONFIG_RWNX_P2P_DEBUGFS

# FW VARS
ifneq ($(WIFI_IFACE_MAX),)
NX_VIRT_DEV_MAX := $(WIFI_IFACE_MAX)
else
NX_VIRT_DEV_MAX := 4
endif
ifneq ($(WIFI_PEER_STA_MAX),)
NX_REMOTE_STA_MAX := $(WIFI_PEER_STA_MAX)
else
NX_REMOTE_STA_MAX := 10
endif
subdir-ccflags-y += -DNX_VIRT_DEV_MAX=$(NX_VIRT_DEV_MAX)
subdir-ccflags-y += -DNX_REMOTE_STA_MAX=$(NX_REMOTE_STA_MAX)
subdir-ccflags-y += -DNX_MU_GROUP_MAX=62
subdir-ccflags-y += -DNX_TX_MAX_RATES=4
ifneq ($(filter best2005, $(CHIP)),)
subdir-ccflags-y += -DNX_CHAN_CTXT_CNT=3
else
subdir-ccflags-y += -DNX_CHAN_CTXT_CNT=4
endif
ifeq ($(WIFI_FW_USE_MAINLINE),1)
subdir-ccflags-y += -DNX_A2E_MSG_BUF_SIZE=254
else ifneq ($(filter best2005 best2009 best2007hs best1700 best1701, $(CHIP)),)
subdir-ccflags-y += -DNX_A2E_MSG_BUF_SIZE=127
else ifneq ($(filter best2007p-1 best2007p-2 best1607-1, $(CHIP)-$(WFROM_VER)),)
subdir-ccflags-y += -DNX_A2E_MSG_BUF_SIZE=127
else
subdir-ccflags-y += -DNX_A2E_MSG_BUF_SIZE=254
endif

# FW ARCH:
subdir-ccflags-$(CONFIG_RWNX_SDM) += -DCONFIG_RWNX_SDM
subdir-ccflags-$(CONFIG_RWNX_TL4) += -DCONFIG_RWNX_TL4
subdir-ccflags-$(CONFIG_RWNX_OLD_IPC) += -DCONFIG_RWNX_OLD_IPC

obj-$(CONFIG_RWNX_CONN)    += conn/
obj-$(CONFIG_RWNX_FULLMAC) += fullmac/
obj-$(CONFIG_BES_DMAC) += dmac/

# WNM
ifeq ($(WNM_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_RWNX_WNM
endif

# CSA
ifeq ($(CSA_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_RWNX_CSA
ifeq ($(ADVANCED_CSA_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_BES_ADVANCED_CSA
endif
ifeq ($(WIFI_FAST_CALI_AFTER_CSA),1)
subdir-ccflags-y += -DCONFIG_RWNX_FAST_CALI_AFTER_CSA
endif
endif
# IEEE80211R
ifeq ($(IEEE80211R_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_RWNX_IEEE80211R
endif
# P2P_CUSTOM_SUPPORT
ifeq ($(P2P_CUSTOM_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_RWNX_P2P_FORCE_IR
endif

# MC_SCAN
ifeq ($(MC_SCAN),1)
subdir-ccflags-y += -DMC_SCAN
endif

ifeq ($(WIFI_RXALLOC_ASYNC),1)
subdir-ccflags-y += -DRXALLOC_ASYNC=1
endif

ifeq ($(WIFI_BCN_IND),1)
subdir-ccflags-y += -DCONFIG_RWNX_BCN_RECV
endif

ifeq ($(WIFI_PROBE_REQ_IND),1)
subdir-ccflags-y += -DCONFIG_RWNX_PREQ_RECV
endif

ifeq ($(WIFI_SPURIOUS_FRAME_RECV_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_RWNX_SPURIOUS_FRAME_RECV
endif

# ADHOC
ifeq ($(ADHOC_MODE_SUPPORT),1)
subdir-ccflags-y += -DCONFIG_RWNX_ADHOC
endif

ifeq ($(WIFI_NAN_TXQ),1)
subdir-ccflags-y += -DWIFI_NAN_TXQ
endif

ifeq ($(WIFI_TX_DATA_FRAME_RATE_CTRL),1)
subdir-ccflags-y += -DCONFIG_RWNX_TX_DATA_FRAME_RATE_CTRL
endif

ifeq ($(WIFI_TX_PKTLOSS_IND),1)
subdir-ccflags-y += -DCONFIG_RWNX_TX_PKTLOSS_IND
endif

ifeq ($(WIFI_5G_INCLUDE_CH32),1)
subdir-ccflags-y += -DCONFIG_RWNX_5G_CH32
endif

all: modules

modules clean:
	@$(PWD)/mklink.sh
	$(MAKE) -C $(KERNELDIR) O=$(KBUILDDIR) M=$(PWD) $@
	@$(PWD)/mklink.sh clean
