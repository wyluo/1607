/***************************************************************************
 *
 * Copyright 2015-2019 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#ifndef __BT_DRV_2300P_INTERNAL_H__
#define __BT_DRV_2300P_INTERNAL_H__

/***************************************************************************
 *RF conig macro
 ****************************************************************************/
//#define __HW_AGC__
#define __HYBIRD_AGC__ //if define __HYBIRD_AGC__ , not define __HW_AGC__
#define __FANG_HW_AGC_CFG__
#define __FANG_LNA_CFG__
#define __PWR_FLATNESS__

#ifdef __HYBIRD_AGC__
#define __HW_AGC__
#endif

#ifdef __HW_AGC__
#define __HW_AGC_I2V_DISABLE_DC_CAL__
#endif

#define  __1302_8_AGC__

#define BT_RF_OLD_CORR_MODE
/***************************************************************************
 *BT clock gate disable
 ****************************************************************************/
#define __CLK_GATE_DISABLE__

/***************************************************************************
 *BT read controller rssi
 ****************************************************************************/
#define  BT_RSSI_MONITOR  1

/***************************************************************************
 *PCM config macro
 ****************************************************************************/
//#define APB_PCM
//#define SW_INSERT_MSBC_TX_OFFSET

/***************************************************************************
 *BT afh follow function
 ****************************************************************************/
#define  BT_AFH_FOLLOW  0

//#define IBRT_DUAL_ANT_CTRL

//set bt and ble addr
#define HCI_DBG_SET_BD_ADDR_CMD_OPCODE                0xFC32

//set clk drift and jitter
#define HCI_DBG_SET_LPCLK_DRIFT_JITTER_CMD_OPCODE     0xFC44

//set sleep enable and external wakeup enable
#define HCI_DBG_SET_SLEEP_EXWAKEUP_EN_CMD_OPCODE      0xFC47

//set edr threshold
#define HCI_DBG_SET_EDR_THRESHOLD_CMD_OPCODE          0xFC4C

//set edr alorithm
#define HCI_DBG_SET_EDR_ALGORITHM_CMD_OPCODE          0xFC4E

//set ble rl size
#define HCI_DBG_SET_RL_SIZE_CMD_OPCODE                0xFC5D

//set exernal wake up time oscillater wakeup time and radio wakeup time
#define HCI_DBG_SET_WAKEUP_TIME_CMD_OPCODE            0xFC71

//set pcm setting
#define HCI_DBG_SET_PCM_SETTING_CMD_OPCODE            0xFC74

//set tx pwr ctrl rssi thd
#define HCI_DBG_SET_RSSI_THRHLD_CMD_OPCODE            0xFC76

//set sleep setting
#define HCI_DBG_SET_SLEEP_SETTING_CMD_OPCODE          0xFC77

//set local feature
#define HCI_DBG_SET_LOCAL_FEATURE_CMD_OPCODE          0xFC81

//set local extend feature
#define HCI_DBG_SET_LOCAL_EX_FEATURE_CMD_OPCODE       0xFC82

//set bt rf timing
#define HCI_DBG_SET_BT_RF_TIMING_CMD_OPCODE           0xFC83

//set ble rf timing
#define HCI_DBG_SET_BLE_RF_TIMING_CMD_OPCODE          0xFC84

//bt setting interface
#define HCI_DBG_SET_BT_SETTING_CMD_OPCODE             0xFC86

//set customer param
#define HCI_DBG_SET_CUSTOM_PARAM_CMD_OPCODE           0xFC88

//switch sco path
#define HCI_DBG_SET_SCO_SWITCH_CMD_OPCODE             0xFC89

//set sco path
#define HCI_DBG_SET_SYNC_CONFIG_CMD_OPCODE            0xFC8F

//lmp message record
#define HCI_DBG_LMP_MESSAGE_RECORD_CMD_OPCODE         0xFC9C

//bt setting interface
#define HCI_DBG_SET_BT_SETTING_EXT1_CMD_OPCODE        0xFCAE

#define DEFAULT_XTAL_FCAP                       0x8080

#define BT_EM_ADDR_BASE (0xD02111A2)
#define BT_EM_SIZE (110)
#define BLE_EM_CS_SIZE      (90)
#define EM_BT_PWRCNTL_ADDR (BT_EM_ADDR_BASE + 0x16)
#define EM_BT_BT_EXT1_ADDR (BT_EM_ADDR_BASE + 0x66)
#define EM_BT_BT_EXT2_ADDR (BT_EM_ADDR_BASE + 0x68)
#define EM_BT_BITOFF_ADDR   (BT_EM_ADDR_BASE + 0x02)
#define EM_BT_CLKOFF0_ADDR   (BT_EM_ADDR_BASE + 0x04)
#define EM_BT_CLKOFF1_ADDR   (BT_EM_ADDR_BASE + 0x06)
#define EM_BT_WINCNTL_ADDR   (BT_EM_ADDR_BASE + 0x1A)
#define EM_BT_RXBIT_ADDR    (BT_EM_ADDR_BASE + 0x56)
#define EM_BT_BTADDR1_ADDR    (BT_EM_ADDR_BASE + 0xC)
#define EM_BT_LINKCNTL_ADDR    (BT_EM_ADDR_BASE + 0x8)
#define BLE_CRCINIT1_ADDR (0xd02100c2)
#define EM_BT_RXDESCCNT_ADDR    (BT_EM_ADDR_BASE + 0x5A)

#define BLE_MAXEVTIME_ADDR  (0xd02100d0)

#define EM_BT_AUDIOBUF_OFF    0xd02144fc
#define EM_BT_RXACLBUFPTR_ADDR  0xd02115f8
#define REG_EM_BT_RXDESC_SIZE 16

#define BT_CONTROLLER_CRASH_DUMP_ADDR_BASE  (0xc0000050)
#define BT_ERRORTYPESTAT_ADDR   (0xd0220060)
#define MAX_NB_ACTIVE_ACL                   (3)
#define HCI_HANDLE_MIN         (0x80)
#define HCI_HANDLE_MAX         (HCI_HANDLE_MIN+ MAX_NB_ACTIVE_ACL - 1)

#ifdef __cplusplus
extern "C" {
#endif

void btdrv_rf_rx_gain_adjust_req(uint32_t user, bool lowgain);
#ifdef LAURENT_ALGORITHM
void btdrv_ble_test_bridge_intsys_callback(const unsigned char *data);
void btdrv_bt_laurent_algorithm_enable(void);
void btdrv_ble_laurent_algorithm_enable(void);
#endif
void bt_drv_reg_op_for_test_mode_disable(void);
void bt_drv_reg_op_disable_swagc_nosync_count(void);

void btdrv_txpower_calib(void);
void bt_drv_reg_op_afh_env_reset(void);

#ifdef __cplusplus
}
#endif

#endif
