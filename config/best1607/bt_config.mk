# For BT CONFIG start #
export MCU_WAKEUP_BT_V2 ?= 1

export ANT_SUPPORT ?= 0

export HDT_SUPPORT ?= 0

export BT_LOG_POWEROFF ?= 1

export RF_APB_RESTORE ?= 0

export RF_INIT_XTAL_CAP_FROM_NV ?= 1

export BLE_EXT_ADV_TX_PWR_INDEPEND ?= 0

export AFH_ASSESS ?= 1

export BT_RF_VCO_WORKROUND_AHB ?= 0

export HW_AGC ?= 1

export BT_TWO_POINT_MODE ?= 1

export NEW_SWAGC_MODE ?= 0

export BLE_NEW_SWAGC_MODE ?= 0

export TX_IQ_CAL ?= 1

export DPD_ONCHIP_CAL ?= 1

export BT_VCO_LINEAR_CALIB ?= 1

export BT_VPA_CFG_TYPE ?= 3

export BT_INFO_CHECKER ?= 1

export BES_FA_MODE ?= 0

export ACL_DATA_CRC_TEST ?= 0

export BT_FAST_ACK ?= 1

#NO ECC module

export CONTROLLER_DUMP_ENABLE ?= 1

export BT_DEBUG_TPORTS ?= 0

export BT_SIGNALTEST_SLEEP_EN ?= 0

export PCM_FAST_MODE ?= 1

export PCM_PRIVATE_DATA_FLAG ?= 0

export BT_RF_PREFER ?= 2M

export SW_TRIG ?= 1

export BT_XTAL_SYNC ?= 0

export BT_EXT_LNA_PA ?= 0

export BT_EXT_LNA ?= 0

export BT_EXT_PA ?= 0

export BT_DRV_RF_INIT ?= 1

export BT_DRV_HCI_INIT ?= 1

export BT_DRV_RF_REINIT ?= 0

export PMU_NTC_MONITOR ?= 1

export ENABLE_ISO_TIME_CHECK ?= 0

export AOB_LOW_LATENCY_2_5_MODE ?= 0

ifeq ($(SW_TRIG),1)
KBUILD_CPPFLAGS += -D__SW_TRIG__
endif

ifeq ($(ENABLE_ISO_TIME_CHECK),1)
KBUILD_CPPFLAGS += -D__ENABLE_ISO_TIME_CHECK__
endif

ifeq ($(AOB_LOW_LATENCY_2_5_MODE),1)
KBUILD_CPPFLAGS += -D_AOB_LOW_LATENCY_2_5_MODE_
endif

ifeq ($(FORCE_SIGNALINGMODE),1)
ifeq ($(BT_LOG_POWEROFF),1)
KBUILD_CPPFLAGS += -DBT_SIGNALTEST_SLEEP_EN
endif
endif

export BT_RAMRUN_NEW ?= 0
ifeq ($(BT_RAMRUN_NEW),1)
KBUILD_CPPFLAGS += -D__BT_RAMRUN_NEW__
KBUILD_CPPFLAGS += -DBTC_ROM_RAM_BASE=0xC0400000 \
                   -DBTC_ROM_RAM_SIZE=0x00020000*5
else
export BTC_ROM_RAM_BASE ?= 0xC0440000
export BTC_ROM_RAM_SIZE ?= 0x00020000*1
KBUILD_CPPFLAGS += -DBTC_ROM_RAM_BASE=$(BTC_ROM_RAM_BASE) \
                   -DBTC_ROM_RAM_SIZE=$(BTC_ROM_RAM_SIZE)
endif

ifeq ($(HDT_SUPPORT),1)
export HDT_ACL_BUFFER_SIZE ?= 2*256
export HDT_CIS_BUFFER_SIZE ?= 4*256
export HDT_BIS_BUFFER_SIZE ?= 1*256
KBUILD_CPPFLAGS += \
    -DHDT_ACL_BUFFER_SIZE=$(HDT_ACL_BUFFER_SIZE) \
    -DHDT_CIS_BUFFER_SIZE=$(HDT_CIS_BUFFER_SIZE) \
    -DHDT_BIS_BUFFER_SIZE=$(HDT_BIS_BUFFER_SIZE)
endif

# BT_COEX_SUPPORT configuration
# 0: Disable Bluetooth coexistence support
# 1: Enable SOC Bluetooth coexistence (TRANSQ Transport Layer)
# 2: Enable BES + BES WIFI coexistence (WCI Transport Layer)
# 3: Enable BES + BES WIFI coexistence (UART Transport Layer)
# 4: Enable BES + EXTERNAL WIFI coexistence (3-WIRE HW PTA)
# 5: Enable SOC Bluetooth coexistence + EXTERNAL WIFI coexistence (TRANSQ + 3-WIRE HW PTA)
export BT_COEX_SUPPORT ?= 0
ifeq ($(WIFI_BT_COEX_SUPPORT),1)
ifeq ($(BT_COEX_SUPPORT),0)
export BT_COEX_SUPPORT := 1
endif
endif

# Valid BT coexistence modes (only these values will enable BT coex feature)
export VALID_BT_COEX_VALUES := 1 2 3 4 5

# All allowed values: 0 means BT coex disabled
ALL_BT_COEX_VALUES := 0 $(VALID_BT_COEX_VALUES)

# Check whether BT_COEX_SUPPORT is within allowed range
ifneq ($(filter $(BT_COEX_SUPPORT),$(ALL_BT_COEX_VALUES)),)
    ifneq ($(filter $(BT_COEX_SUPPORT),$(VALID_BT_COEX_VALUES)),)
        KBUILD_CPPFLAGS += -DBT_COEX_SUPPORT=$(BT_COEX_SUPPORT)
    endif
else
    $(error BT_COEX_SUPPORT must be one of 0,1,2,3,4,5, but got $(BT_COEX_SUPPORT))
endif

export EXT_FEM_CTRL ?= OFF

# OFF=0, No external FEM
# AUTO=1, Auto switch between FEM and bypass
# FORCE_BYPASS=2, Force bypass
# FORCE_FEM=3, Force FEM
VALID_EXT_FEM_CTRL_VALUES := OFF AUTO FORCE_BYPASS FORCE_FEM
ifneq ($(filter $(EXT_FEM_CTRL),$(VALID_EXT_FEM_CTRL_VALUES)),)
ifeq ($(EXT_FEM_CTRL),OFF)
KBUILD_CPPFLAGS += -DEXT_FEM_CTRL=FEM_CTRL_MODE_OFF
else ifeq ($(EXT_FEM_CTRL),AUTO)
KBUILD_CPPFLAGS += -DEXT_FEM_CTRL=FEM_CTRL_MODE_AUTO
else ifeq ($(EXT_FEM_CTRL),FORCE_BYPASS)
KBUILD_CPPFLAGS += -DEXT_FEM_CTRL=FEM_CTRL_MODE_BYPASS
else ifeq ($(EXT_FEM_CTRL),FORCE_FEM)
KBUILD_CPPFLAGS += -DEXT_FEM_CTRL=FEM_CTRL_MODE_FEM
endif
else
$(error EXT_FEM_CTRL must be one of OFF AUTO FORCE_BYPASS FORCE_FEM, but got $(EXT_FEM_CTRL))
endif
# For BT CONFIG end #
