cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

CFLAGS_bt_drv_uart_bridge_intsys.o += $(BT_DRV_UART_BRIDGE_FLAGS)

CFLAGS_bt_drv.o += $(BT_DRV_FLAGS)

CFLAGS_bt_drv_patch.o += $(BT_DRV_PATCH_FLAGS)

CFLAGS_bt_drv_config.o += $(BT_DRV_CONFIG_FLAGS)

subdir-ccflags-y += -Iservices/nv_section/userdata_section
ccflags-y += $(BLUETOOTH_ADAPTER_INCLUDES)

ifeq ($(TX_IQ_CAL),1)
subdir-ccflags-y += -DTX_IQ_CAL
endif

ifeq ($(RX_IQ_CAL),1)
subdir-ccflags-y += -DRX_IQ_CAL
endif

ifeq ($(DPD_ONCHIP_CAL),1)
subdir-ccflags-y += -DDPD_ONCHIP_CAL
endif
ifeq ($(TX_PULLING_CAL),1)
subdir-ccflags-y += -DTX_PULLING_CAL
endif

ifeq ($(BLE_EXT_ADV_TX_PWR_INDEPEND),1)
ccflags-y += -DBLE_EXT_ADV_TX_PWR_INDEPEND
endif

ifeq ($(BT_WATCH_PATCH),1)
ccflags-y += -DBT_WATCH_PATCH
endif

ifeq ($(BT_ACTIVE_OUTPUT),1)
ccflags-y += -DBT_ACTIVE_OUTPUT
endif

ifeq ($(BESTRX_SUPPORT),1)
ccflags-y += -D__BESTRX_SUPPORT__
endif

ifeq ($(BESTRX_RELAY),1)
ccflags-y += -D__BESRELAY_SUPPORT__
endif

ifeq ($(ANT_SUPPORT),1)
ccflags-y += -D__ANT_DRIVER_SUPPORT__
endif

ifeq ($(SLE_SUPPORT),1)
ccflags-y += -D__SLE_DRIVER_SUPPORT__
endif

ifeq ($(HDT_SUPPORT),1)
ccflags-y += -D__HDT_DRIVER_SUPPORT__
endif

ifeq ($(RF_APB_RESTORE),1)
ccflags-y += -D__RF_APB_RESTORE_SUPPORT__
endif

ifeq ($(BT_TWO_POINT_MODE),1)
ccflags-y += -DBT_TWO_POINT_MODE
endif

ifeq ($(PA_BIAS_USE_BUCK3),1)
ccflags-y += -DPA_BIAS_USE_BUCK3
endif

ifeq ($(PMU_NTC_MONITOR),1)
ccflags-y += -DPMU_NTC_MONITOR
endif

ifeq ($(BT_RF_VCO_WORKROUND_AHB),1)
ccflags-y += -DBT_RF_VCO_WORKROUND_AHB
endif

ifeq ($(PMU_CLK_USE_EXT_CRYSTAL),1)
ccflags-y += -DPMU_CLK_USE_EXT_CRYSTAL
endif

ifneq ($(BT_VPA_CFG_TYPE),)
ccflags-y += -DBT_VPA_CFG_TYPE=$(BT_VPA_CFG_TYPE)
endif

ifeq ($(MIXING_HWAGC_ENABLE),1)
ccflags-y += -DMIXING_HWAGC_ENABLE
endif

ifeq ($(TX_IQ_CAL_5G),1)
ccflags-y += -DTX_IQ_CAL_5G
endif

ifeq ($(RECONN_CONFIG_FOR_TDD_NOISE),1)
ccflags-y += -D__RECONN_CONFIG_FOR_TDD_NOISE__
endif

ifeq ($(BT_VCO_LINEAR_CALIB),1)
ccflags-y += -DBT_VCO_LINEAR_CALIB
endif
