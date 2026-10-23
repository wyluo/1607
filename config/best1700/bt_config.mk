# For BT CONFIG start #
export MCU_WAKEUP_BT_V2 ?= 1

export ANT_SUPPORT ?= 0

export BT_DAC_WORKAROUND ?= 1

export BT_LOG_POWEROFF ?= 0

export RF_APB_RESTORE ?= 0

export RF_INIT_XTAL_CAP_FROM_NV ?= 1

export BLE_EXT_ADV_TX_PWR_INDEPEND ?= 0

export AFH_ASSESS ?= 0

export HW_AGC ?= 1

export NEW_SWAGC_MODE ?= 0

export BLE_NEW_SWAGC_MODE ?= 0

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

export BT_VPA_CFG_TYPE ?= 1

export BT_RF_I2V_BYPASS ?= 0

export BT_XTAL_SYNC ?= 0

export BT_EXT_LNA_PA ?=0
export BT_EXT_LNA ?=0
export BT_EXT_PA ?=0

ifeq ($(SW_TRIG),1)
KBUILD_CPPFLAGS += -D__SW_TRIG__
endif

ifeq ($(FORCE_SIGNALINGMODE),1)
ifeq ($(BT_LOG_POWEROFF),1)
KBUILD_CPPFLAGS += -DBT_SIGNALTEST_SLEEP_EN
endif
endif

export BT_RAMRUN_NEW ?= 1
ifeq ($(BT_RAMRUN_NEW),1)
KBUILD_CPPFLAGS += -D__BT_RAMRUN_NEW__
ifeq ($(ANT_SUPPORT),1)
KBUILD_CPPFLAGS += -DANT_STACK_BASE=0x68440000
KBUILD_CPPFLAGS += -DANT_STACK_SIZE=0x00020000
KBUILD_CPPFLAGS += -DBTC_ROM_RAM_SIZE=0x00020000*5
KBUILD_CPPFLAGS += -DBTC_ROM_RAM_BASE=0x68440000
else
KBUILD_CPPFLAGS += -DBTC_ROM_RAM_SIZE=0x00020000*5
KBUILD_CPPFLAGS += -DBTC_ROM_RAM_BASE=0x68420000
endif
endif

# BT_COEX_SUPPORT configuration
# 0: Disable Bluetooth coexistence support
# 1: Enable SOC Bluetooth coexistence (TRANSQ Transport Layer)
# 2: Enable BES + BES WIFI coexistence (WCI Transport Layer)
# 3: Enable BES + BES WIFI coexistence (UART Transport Layer)
# 4: Enable BES + EXTERNAL WIFI coexistence (3-WIRE HW PTA)
# 5: Enable SOC Bluetooth coexistence + EXTERNAL WIFI coexistence (TRANSQ + 3-WIRE HW PTA)
# 6: Hybrid mode, Software pull high/low the priority pin(Hybrid 3-WIRE SW PTA)
export BT_COEX_SUPPORT ?= 0
ifeq ($(WIFI_BT_COEX_SUPPORT),1)
ifeq ($(BT_COEX_SUPPORT),0)
export BT_COEX_SUPPORT := 1
endif
endif

# Valid BT coexistence modes (only these values will enable BT coex feature)
export VALID_BT_COEX_VALUES := 1 2 3 4 5 6

# All allowed values: 0 means BT coex disabled
ALL_BT_COEX_VALUES := 0 $(VALID_BT_COEX_VALUES)

# Check whether BT_COEX_SUPPORT is within allowed range
ifneq ($(filter $(BT_COEX_SUPPORT),$(ALL_BT_COEX_VALUES)),)
    ifneq ($(filter $(BT_COEX_SUPPORT),$(VALID_BT_COEX_VALUES)),)
        KBUILD_CPPFLAGS += -DBT_COEX_SUPPORT=$(BT_COEX_SUPPORT)
    endif
else
    $(error BT_COEX_SUPPORT must be one of 0,1,2,3,4,5,6, but got $(BT_COEX_SUPPORT))
endif

# For BT CONFIG end #
