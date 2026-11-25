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

ifeq ($(BT_TWO_POINT_MODE_FORCE_EN),1)
ccflags-y += -DBT_TWO_POINT_MODE_FORCE_EN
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

ifeq ($(RF_VCO_CLK_EDGE_WORKROUND),1)
ccflags-y += -DRF_VCO_CLK_EDGE_WORKROUND
endif

ifeq ($(mHDT_SUPPORT),1)
subdir-ccflags-y += -DBT_ACL_DATA_RX_BUF_SIZE=2828
subdir-ccflags-y += -DBT_ACL_DATA_TX_BUF_SIZE=2824
subdir-ccflags-y += -DBT_ACL_DATA_RX_BUF_NB=5
subdir-ccflags-y += -DBT_ACL_DATA_TX_BUF_NB=6
subdir-ccflags-y += -DBLE_ACL_DATA_RX_BUF_SIZE=264
subdir-ccflags-y += -DBLE_ACL_DATA_TX_BUF_SIZE=512
subdir-ccflags-y += -DBLE_ACL_DATA_RX_BUF_NB=10
subdir-ccflags-y += -DBLE_ACL_DATA_TX_BUF_NB=4
endif

ifeq ($(MIXING_HWAGC_ENABLE),1)
ccflags-y += -DMIXING_HWAGC_ENABLE
endif

ifeq ($(BT_POWER_SAVE),1)
ccflags-y += -D__BT_POWER_SAVE__
endif

ifeq ($(REDUCE_EDGE_CHL_TXPWR),1)
ccflags-y += -DREDUCE_EDGE_CHL_TXPWR
endif
