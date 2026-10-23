/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#ifndef __BT_DRV_1702_INTERNAL_H__
#define __BT_DRV_1702_INTERNAL_H__

#define BT_PATCH_WR(addr, value)         (*(volatile uint32_t *)(addr)) = (value)

/// Macro to read a BT register
#define REG_BT_RD(addr)              (*(volatile uint32_t *)(addr))

/// Macro to write a BT register
#define REG_BT_WR(addr, value)       (*(volatile uint32_t *)(addr)) = (value)

/// Macro to read a platform register
#define REG_PL_RD(addr)              (*(volatile uint32_t *)(addr))

/// Macro to write a platform register
#define REG_PL_WR(addr, value)       (*(volatile uint32_t *)(addr)) = (value)


//EM size extend
#define EM_SHIFT_EXT  1

/**************************************
HCI cmd define
****************************/
#define  HCI_RD_LOCAL_VER_INFO_CMD_OPCODE                   0x1001

//set bt and ble addr
#define HCI_DBG_SET_BD_ADDR_CMD_OPCODE                      0xFC32

//set clk drift and jitter
#define HCI_DBG_SET_LPCLK_DRIFT_JITTER_CMD_OPCODE           0xFC44

//set sleep enable and external wakeup enable
#define HCI_DBG_SET_SLEEP_EXWAKEUP_EN_CMD_OPCODE            0xFC47

//set edr threshold
#define HCI_DBG_SET_EDR_THRESHOLD_CMD_OPCODE                0xFC4C

//set edr alorithm
#define HCI_DBG_SET_EDR_ALGORITHM_CMD_OPCODE                0xFC4E

//set ble rl size
#define HCI_DBG_SET_RL_SIZE_CMD_OPCODE                      0xFC5D

//set exernal wake up time oscillater wakeup time and radio wakeup time
#define HCI_DBG_SET_WAKEUP_TIME_CMD_OPCODE                  0xFC71

//set pcm setting
#define HCI_DBG_SET_PCM_SETTING_CMD_OPCODE                  0xFC74

//set tx pwr ctrl rssi thd
#define HCI_DBG_SET_RSSI_THRHLD_CMD_OPCODE                  0xFC76

//set sleep setting
#define HCI_DBG_SET_SLEEP_SETTING_CMD_OPCODE                0xFC77

//set local feature
#define HCI_DBG_SET_LOCAL_FEATURE_CMD_OPCODE                0xFC81

//set local extend feature
#define HCI_DBG_SET_LOCAL_EX_FEATURE_CMD_OPCODE             0xFC82

//set bt rf timing
#define HCI_DBG_SET_BT_RF_TIMING_CMD_OPCODE                 0xFC83

//set ble rf timing
#define HCI_DBG_SET_BLE_RF_TIMING_CMD_OPCODE                0xFC84

//bt setting interface
#define HCI_DBG_SET_BT_SETTING_CMD_OPCODE                   0xFC86

//set customer param
#define HCI_DBG_SET_CUSTOM_PARAM_CMD_OPCODE                 0xFC88

//switch sco path
#define HCI_DBG_SET_SCO_SWITCH_CMD_OPCODE                   0xFC89

//set sco path
#define HCI_DBG_SET_SYNC_CONFIG_CMD_OPCODE                  0xFC8F

//lmp message record
#define HCI_DBG_LMP_MESSAGE_RECORD_CMD_OPCODE               0xFC9C

#define HCI_DBG_PAGE_PAGESCAN_FIXED_CHANNEL_CMD_OPCODE      0xfc9d

//normal sync pos set
#define HCI_DBG_SET_NORMAL_SYNC_POS_CMD_OPCODE              0xFCA5

//bt setting interface
#define HCI_DBG_SET_BT_SETTING_EXT1_CMD_OPCODE              0xFCAE

//set tx pwr ctrl rssi thd
#define HCI_DBG_SET_RSSI_TX_POWER_DFT_THR_CMD_OPCODE        0xFCB3

//flush patch
#define HCI_DBG_SET_FUNC_PATCH_CMD_OPCODE                   0xFCB8

#ifdef IBRT_RELAY_ENABLED
#define HCI_DBG_SET_TWS_RELAY_SETTING_CMD_OPCODE            0XFCBA
#endif

//set tx pwr mode
#define HCI_DBG_SET_TXPWR_MODE_CMD_OPCODE                   0xFCC0

#define HCI_DBG_SET_SW_RSSI_CMD_OPCODE                      0xFCC2


//bt setting interface
#define HCI_DBG_SET_BT_SCHE_SETTING_CMD_OPCODE              0xFCC3

//bt setting interface
#define HCI_DBG_SET_BT_IBRT_SETTING_CMD_OPCODE              0xFCC4

//bt setting interface
#define HCI_DBG_SET_BT_HW_FEAT_SETTING_CMD_OPCODE           0xFCC5

#define HCI_DBG_SET_COEX_PARAM_CMD_OPCODE                  0xFCC9

//bt setting interface
#define HCI_DBG_BT_COMMON_SETTING_T1_CMD_OPCODE             0xFCCA

#define HCI_DBG_BT_COMMON_SETTING_T2_CMD_OPCODE             0xFCCF

//BT/BLE RX gain and TX gain setting
#define HCI_DBG_SET_BT_BLE_TXRX_GAIN_CMD_OPCODE             0xFCCD

#define HCI_DBG_AFH_ASSESS_CMD_OPCODE                       0xFCD4

#define HCI_DBG_RF_IMPEDANCE_CMD_OPCODE                     0xFCD5

#define HCI_DBG_RF_IMPEDANCE_CMD_OPCODE                     0xFCD5

#define HCI_DBG_BLE_AUDIO_SETTING_CMD_OPCODE                0xFCD6

#define HCI_DBG_CUSTOM_CMD_OPCODE                           0xFCD7

#define HCI_DBG_BT_INQ_RXGAIN_CHANGED_CMD_OPCODE            0xFCD9

#define HCI_DBG_SET_BT_SCHE_SETTING_COEX_CIS_CMD_OPCODE     0xFCDA

#define HCI_DBG_ISO_QUALITY_REPORT_CMD_OPCODE               0xFCDC

#define HCI_DBG_SET_BT_BLE_ACTIVE_LINK_CMD_OPCODE           0xFCDD

#define HCI_DBG_LE_TX_POWER_REQUEST_CMD_OPCODE              0xFCDE

#define HCI_DBG_TCL_MHDT_MODE_CMD_OPCODE                    0xFCDF

#define HCI_DBG_TCL_READ_REMOTE_MHDT_FEATURES_CMD_OPCODE    0xFCE0

#define HCI_DBG_LE_MTK_RD_LOCAL_SUPP_FEATS_CMD_OPCODE       0xFCE1

#define HCI_DBG_SET_IBRT_RELAY_MODE_CMD_OPCODE              0xFCE2

#define HCI_DBG_SET_BLE_PRL_TX_PWR_CONV_TBL_CMD_OPCODE      0xFCE5

#ifdef __BESTRX_SUPPORT__
#define HCI_DBG_SET_BESTRX_EN_CMD_OPCODE                    0xFCF0

#define HCI_DBG_SET_BESTRX_RF_SETTING_CMD_OPCODE            0xFCF1

#define HCI_DBG_SET_BESTRX_EVT_SETTING_CMD_OPCODE           0xFCF2

#define HCI_DBG_SET_BESTRX_HOP_INC_CMD_OPCODE               0xFCF3
#endif

#define HCI_DBG_SET_BESTRX_SCO_ECHANGE_EN_CMD_OPCODE        0xFCF4

#define HCI_DBG_PTACH_TEST_CMD_OPCODE                       0xFCF5

#define HCI_DBG_SET_RFTRX_EN_CMD_OPCODE                     0xFCF7

#define HCI_DBG_BES_TWS_FASTPAIR_CONFIG_CMD_OPCODE          0xFCF8

#define HCI_DBG_BES_GPIO_SETTING_CMD_OPCODE                 0xFCF9

#define HCI_DBG_SET_TX_IQ_MANUAL_CAL_CMD_OPCODE             0xFCFA

#define HCI_DBG_SET_TX_IQ_RF_REG_CMD_OPCODE                 0xFCFB

#define HCI_DBG_RESTORE_TX_IQ_RF_REG_CMD_OPCODE             0xFCFC

#define HCI_DBG_SET_BES_UART1_BAUDRATE_CMD_OPCODE           0xFCFD
#ifdef __RF_APB_RESTORE_SUPPORT__
#define HCI_DBG_SET_POWEROFF_BACKUP_RF_REG_CMD_OPCODE       0xFCFE
#endif
#define HCI_DBG_SET_POWERON_REG_CMD_OPCODE                  0xFCFF

#define HCI_DBG_SET_MTK_LOCAL_FEATURE_CMD_OPCODE            0xFD60
#ifdef mHDT_SUPPORT
#define HCI_DBG_SET_BUF_ENV_CMD_OPCODE                      0xFDFB
#endif

#ifdef MIXING_HWAGC_ENABLE
#define HCI_DBG_MIXING_AGC_FOR_HWAGC_CMD_OPCODE             0xFDFA
#endif

#define HCI_DBG_SET_INTERSYS_MSG_ID_CMD_OPCODE              0xFDFF

#define HCI_DBG_LE_SET_DEFAULT_PHY                          0x2031

#ifdef MIXING_HWAGC_ENABLE

enum RF_MIXING_AGC_ENABLE_TAG{
    RF_MIXING_AGC_DISABLE = 0,
    RF_MIXING_AGC_ENABLE = 1,
};

#define RF_ALL_MIXING_AGC_GAIN_CNTL_BIT         (0x01)
#define RF_ALL_MIXING_AGC_GAIN_CNTL_POS         (0)
#define RF_BLE_MIXING_AGC_GAIN_CNTL_BIT         (0x02)
#define RF_BLE_MIXING_AGC_GAIN_CNTL_POS         (1)
#define RF_BT_MIXING_AGC_GAIN_CNTL_BIT          (0x04)
#define RF_BT_MIXING_AGC_GAIN_CNTL_POS          (2)
#define RF_ANT_MIXING_AGC_GAIN_CNTL_BIT         (0x08)
#define RF_ANT_MIXING_AGC_GAIN_CNTL_POS         (3)
#define RF_SLE_MIXING_AGC_GAIN_CNTL_BIT         (0x10)
#define RF_SLE_MIXING_AGC_GAIN_CNTL_POS         (4)
#define RF_LOOP_CAL_MIXING_AGC_GAIN_CNTL_BIT    (0x20)
#define RF_LOOP_CAL_MIXING_AGC_GAIN_CNTL_POS    (5)
#define RF_FA_MIXING_AGC_GAIN_CNTL_BIT          (0x40)
#define RF_FA_MIXING_AGC_GAIN_CNTL_POS          (6)

#define MIXING_AGC_BT_LINK_TYPE_NORMAL_ACL_CNTL_BIT     (0x01)
#define MIXING_AGC_BT_LINK_TYPE_NORMAL_ACL_CNTL_POS     (0)
#define MIXING_AGC_BT_LINK_TYPE_MUSIC_CNTL_BIT          (0x02)
#define MIXING_AGC_BT_LINK_TYPE_MUSIC_CNTL_POS          (1)
#define MIXING_AGC_BT_LINK_TYPE_SCO_CNTL_BIT            (0x04)
#define MIXING_AGC_BT_LINK_TYPE_SCO_CNTL_POS            (2)
#define MIXING_AGC_BT_LINK_TYPE_IBRT_ACL_CNTL_BIT       (0x08)
#define MIXING_AGC_BT_LINK_TYPE_IBRT_ACL_CNTL_POS       (3)
#define MIXING_AGC_BT_LINK_TYPE_CSB_TX_CNTL_BIT         (0x10)
#define MIXING_AGC_BT_LINK_TYPE_CSB_TX_CNTL_POS         (4)
#define MIXING_AGC_BT_LINK_TYPE_CSB_RX_CNTL_BIT         (0x20)
#define MIXING_AGC_BT_LINK_TYPE_CSB_RX_CNTL_POS         (5)
#define MIXING_AGC_BT_LINK_TYPE_INQ_CNTL_BIT            (0x40)
#define MIXING_AGC_BT_LINK_TYPE_INQ_CNTL_POS            (6)
#define MIXING_AGC_BT_LINK_TYPE_ISCAN_CNTL_BIT          (0x80)
#define MIXING_AGC_BT_LINK_TYPE_ISCAN_CNTL_POS          (7)
#define MIXING_AGC_BT_LINK_TYPE_PAGE_CNTL_BIT           (0x100)
#define MIXING_AGC_BT_LINK_TYPE_PAGE_CNTL_POS           (8)
#define MIXING_AGC_BT_LINK_TYPE_PSCAN_CNTL_BIT          (0x200)
#define MIXING_AGC_BT_LINK_TYPE_PSCAN_CNTL_POS          (9)
#define MIXING_AGC_BT_LINK_TYPE_SSCAN_CNTL_BIT          (0x400)
#define MIXING_AGC_BT_LINK_TYPE_SSCAN_CNTL_POS          (10)

///refered to the paramter mixing_agc_ble_cntl
#define MIXING_AGC_BLE_LINK_TYPE_ADV_CNTL_BIT           (0x01)
#define MIXING_AGC_BLE_LINK_TYPE_ADV_CNTL_POS           (0)
#define MIXING_AGC_BLE_LINK_TYPE_BIS_SCAN_CNTL_BIT      (0x02)
#define MIXING_AGC_BLE_LINK_TYPE_BIS_SCAN_CNTL_POS      (1)
#define MIXING_AGC_BLE_LINK_TYPE_CON_CNTL_BIT           (0x04)
#define MIXING_AGC_BLE_LINK_TYPE_CON_CNTL_POS           (2)
#define MIXING_AGC_BLE_LINK_TYPE_BIS_CNTL_BIT           (0x08)
#define MIXING_AGC_BLE_LINK_TYPE_BIS_CNTL_POS           (3)
#define MIXING_AGC_BLE_LINK_TYPE_CIS_CNTL_BIT           (0x10)
#define MIXING_AGC_BLE_LINK_TYPE_CIS_CNTL_POS           (4)
#define MIXING_AGC_BLE_LINK_TYPE_SYNC_CNTL_BIT          (0x20)
#define MIXING_AGC_BLE_LINK_TYPE_SYNC_CNTL_POS          (5)
#define MIXING_AGC_BLE_LINK_TYPE_TESTMODE_CNTL_BIT      (0x40)
#define MIXING_AGC_BLE_LINK_TYPE_TESTMODE_CNTL_POS      (6)
#define MIXING_AGC_BLE_LINK_TYPE_SCAN_CNTL_BIT          (0x80)
#define MIXING_AGC_BLE_LINK_TYPE_SCAN_CNTL_POS          (7)
#define MIXING_AGC_BLE_LINK_TYPE_CH_SCAN_CNTL_BIT       (0x100)
#define MIXING_AGC_BLE_LINK_TYPE_CH_SCAN_CNTL_POS       (8)
#define MIXING_AGC_BLE_LINK_TYPE_CON_INIT_CNTL_BIT      (0x200)
#define MIXING_AGC_BLE_LINK_TYPE_CON_INIT_CNTL_POS      (9)
#define MIXING_AGC_BLE_LINK_TYPE_PER_ADV_CNTL_BIT       (0x0400)
#define MIXING_AGC_BLE_LINK_TYPE_PER_ADV_CNTL_POS       (10)

#define MIXING_AGC_ANT_LINK_TYPE_ADV_CNTL_BIT           (0x01)
#define MIXING_AGC_ANT_LINK_TYPE_ADV_CNTL_POS           (0)
#define MIXING_AGC_ANT_LINK_TYPE_SCAN_CNTL_BIT          (0x02)
#define MIXING_AGC_ANT_LINK_TYPE_SCAN_CNTL_POS          (1)
#define MIXING_AGC_ANT_LINK_TYPE_SEARCH_CNTL_BIT        (0x04)
#define MIXING_AGC_ANT_LINK_TYPE_SEARCH_CNTL_POS        (2)

/// Macro to set a bit into a bit field
/// @param[in] __r bit field value
/// @param[in] __b bit field name
/// @param[in] __v value to put in field
#define SETB(__r, __b, __v)                                                      \
    do {                                                                         \
        ASSERT_ERR( ( ( ( ((__v) ? 1 : 0) << (__b##_POS) ) & ( ~(__b##_BIT) ) ) ) == 0 ); \
        (__r) = (((__r) & ~(__b##_BIT)) | ((__v) ? 1 : 0) << (__b##_POS));                  \
    } while (false)
#endif ///MIXING_HWAGC_ENABLE

#ifdef __cplusplus
extern "C" {
#endif

#define FAST_LOCK_ENABLE 1
#define FAST_LOCK_DISABLE 0

#define NEW_SYNC_SWAGC_MODE   1
#define OLD_SWAGC_MODE   2

#define BT_LOW_TXPWR_MODE    0
#define BLE_LOW_TXPWR_MODE   1
#define BLE_ADV_LOW_TXPWR_MODE   2

#define FACTOR_ATTENUATION_0DBM  0
#define FACTOR_ATTENUATION_6DBM  1
#define FACTOR_ATTENUATION_12DBM  2
#define FACTOR_ATTENUATION_18DBM  3


#if (__FASTACK_ECC_CONFIG_BLOCK__ == 1)    // 1 BLOCK
    #define ECC_MODU_MODE ECC_DPSK
    #define ECC_BLK_MODE ECC_1BLOCK
#elif (__FASTACK_ECC_CONFIG_BLOCK__ == 2)    // 2BLOCK
    #define ECC_MODU_MODE ECC_8PSK
    #define ECC_BLK_MODE ECC_2BLOCK
#elif (__FASTACK_ECC_CONFIG_BLOCK__ == 3)    // 3BLOCK
    #define ECC_MODU_MODE ECC_8PSK
    #define ECC_BLK_MODE ECC_3BLOCK
#endif


#define  INVALID_SYNC_WORD  (0)

#define BTDIGITAL_REG(a)                        (*(volatile uint32_t *)(a))

#define BTDIGITAL_REG_SET_FIELD(reg, mask, shift, v)\
                                                do{ \
                                                    volatile unsigned int tmp = *(volatile unsigned int *)(reg); \
                                                    tmp &= ~(mask<<shift); \
                                                    tmp |= (v<<shift); \
                                                    *(volatile unsigned int *)(reg) = tmp; \
                                                }while(0)

#define RWIP_MAX_CLOCK_TIME              ((1L<<28) - 1)
#define CLK_SUB(clock_a, clock_b)     ((uint32_t)(((clock_a) - (clock_b)) & RWIP_MAX_CLOCK_TIME))
#define CLK_ADD_2(clock_a, clock_b)     ((uint32_t)(((clock_a) + (clock_b)) & RWIP_MAX_CLOCK_TIME))
#define CLK_LOWER_EQ(clock_a, clock_b)      (CLK_SUB(clock_b, clock_a) < (RWIP_MAX_CLOCK_TIME >> 1))
#define CLK_DIFF(clock_a, clock_b)     ( (CLK_SUB((clock_b), (clock_a)) > ((RWIP_MAX_CLOCK_TIME+1) >> 1)) ? \
                          ((int32_t)((-CLK_SUB((clock_a), (clock_b))))) : ((int32_t)((CLK_SUB((clock_b), (clock_a))))) )
    /// Combined duration of Preamble and Access Address depending on the PHY used (in us)
#define BLE_PREAMBLE_ACCESS_ADDR_DUR_1MBPS      (5*8)
#define BLE_PREAMBLE_ACCESS_ADDR_DUR_2MBPS      (6*4)
#define BLE_PREAMBLE_ACCESS_ADDR_DUR_125KBPS    (80+256)
#define BLE_PREAMBLE_ACCESS_ADDR_DUR_500KBPS    (80+256)

#define CHAS_NOSYNC_ENABLE_PATTERN              (0x55)

typedef struct
{
    uint8_t is_act;
    uint16_t opcode;
    uint8_t parlen;
    const uint8_t *param;

} BTDRV_CFG_TBL_STRUCT;

#define BTDRV_CONFIG_ACTIVE   1
#define BTDRV_CONFIG_INACTIVE 0

enum{
    ECC_8PSK = 0,
    ECC_DPSK = 1,
    ECC_GFSK = 2,
    ECC_MODU_MAX,
};

enum{
    ECC_1BLOCK = 0,
    ECC_2BLOCK = 1,
    ECC_3BLOCK = 2,
    ECC_BLOCK_MAX,
};

enum{
    FA_SYNCWORD_32BIT = 0,
    FA_SYNCWORD_64BIT = 1,
    FA_SYNCWORD_MAX,
};

enum{
    ECC_8_BYTE_MODE = 0,
    ECC_16_BYTE_MODE = 1,
    ECC_12_BYTE_MODE = 2,
    ECC_MAX_BYTE_MODE,
};

enum
{
    METRIC_TYPE_TX_DM1_COUNTS = 0,
    METRIC_TYPE_TX_DH1_COUNTS,//1
    METRIC_TYPE_TX_DM3_COUNTS,//2
    METRIC_TYPE_TX_DH3_COUNTS,//3
    METRIC_TYPE_TX_DM5_COUNTS,//4
    METRIC_TYPE_TX_DH5_COUNTS,//5
    METRIC_TYPE_TX_2_DH1_COUNTS,//6
    METRIC_TYPE_TX_3_DH1_COUNTS,//7
    METRIC_TYPE_TX_2_DH3_COUNTS,//8
    METRIC_TYPE_TX_3_DH3_COUNTS,//9
    METRIC_TYPE_TX_2_DH5_COUNTS,//10
    METRIC_TYPE_TX_3_DH5_COUNTS,//11
    METRIC_TYPE_RX_DM1_COUNTS,//12
    METRIC_TYPE_RX_DH1_COUNTS,//13
    METRIC_TYPE_RX_DM3_COUNTS,//14
    METRIC_TYPE_RX_DH3_COUNTS,//15
    METRIC_TYPE_RX_DM5_COUNTS,//16
    METRIC_TYPE_RX_DH5_COUNTS,//17
    METRIC_TYPE_RX_2_DH1_COUNTS,//18
    METRIC_TYPE_RX_3_DH1_COUNTS,//19
    METRIC_TYPE_RX_2_DH3_COUNTS,//20
    METRIC_TYPE_RX_3_DH3_COUNTS,//21
    METRIC_TYPE_RX_2_DH5_COUNTS,//22
    METRIC_TYPE_RX_3_DH5_COUNTS,//23
    METRIC_TYPE_RX_HEC_ERROR_COUNTS,//24
    METRIC_TYPE_RX_CRC_ERROR_COUNTS,//25
    METRIC_TYPE_RX_FEC_ERROR_COUNTS,//26
    METRIC_TYPE_RX_GUARD_ERROR_COUNTS,//27
    METRIC_TYPE_ECC_OK_COUNTS,//28
    METRIC_TYPE_RADIO_COUNTS,//29
    METRIC_TYPE_SCO_ERROR_RX_TYPE_COUNTS,//30
    METRIC_TYPE_RADIO_TX_SUCCESS_COUNTS,//31
    METRIC_TYPE_RADIO_TX_COUNTS,//32
    METRIC_TYPE_SCO_PLD_ERR_COUNTS,//33
    METRIC_TYPE_BUFF_ERROR_COUNTS,//34
    METRIC_TYPE_RXSEQERR_COUNTS,//35
    METRIC_TYPE_FA_NO_SYNC_COUNTS,//36
    METRIC_TYPE_RX_2_EV3_COUNTS,//37
    METRIC_TYPE_RX_NOSYNC_2_EV3_COUNTS,//38
    METRIC_TYPE_MAX,
};

enum
{
    TX_PWR_IDX_0 = 0,
    TX_PWR_IDX_1 = 1,
    TX_PWR_IDX_2 = 2,
    TX_PWR_IDX_3 = 3,
    TX_PWR_IDX_4 = 4,
    TX_PWR_IDX_5 = 5,
    TX_PWR_IDX_MAX = 5,
    TX_PWR_IDX_PAGE = 6,
    TX_PWR_IDX_6 = 6,
    TX_PWR_IDX_7 = 7,
};

enum
{
    RX_GAIN_IDX_0 = 0,
    RX_GAIN_IDX_1 = 1,
    RX_GAIN_IDX_2 = 2,
    RX_GAIN_IDX_3 = 3,
    RX_GAIN_IDX_4 = 4,
    RX_GAIN_IDX_5 = 5,
    RX_GAIN_IDX_6 = 6,
    RX_GAIN_IDX_7 = 7,
};

enum
{
    PTA_NO_ABORT = 0,
    PTA_ABORT_TX = 1,
    PTA_ABORT_RX = 2,
    PTA_ABORT_ALL = 3,
};

typedef struct
{
    bool fa_tx_gain_en;
    uint8_t fa_tx_gain_idx;
    bool fa_rx_gain_en;
    uint8_t fa_rx_gain_idx;
    bool fa_2m_mode;
    uint8_t fa_rx_winsz;
    uint8_t syncword_len;
    bool fa_multi_mode0_en;
    bool fa_multi_mode1_en;
    uint8_t fa_multi_tx_count;
}btdrv_fa_basic_config_t;

typedef struct
{
    bool ecc_mode_enable;
    uint8_t ecc_modu_mode_acl;
    uint8_t ecc_modu_mode_sco;
    uint8_t ecc_blk_mode;
    uint8_t ecc_len_mode_sel;
}btdrv_ecc_basic_config_t;

typedef struct
{
    uint32_t dat_arr[4];
}ecc_trx_dat_arr_t;


typedef struct
{
    ecc_trx_dat_arr_t trx_dat;
}ecc_trx_dat_t;

struct hci_dbg_set_sleep_para_cmd
{
    uint16_t  twrm;
    uint16_t twosc;
    uint16_t twext;
    uint8_t rwip_prog_delay;
    uint8_t clk_corr;
    uint16_t wait_26m_cnt_us;
    uint8_t slp_cfg; //bit0:cmu_intmask  bit1:ext_lpo
    uint8_t reserved;
    uint32_t poweroff_flag;

};

struct hci_acl_data_pkt
{
    uint16_t handle  :10;
    uint16_t ecc_flg : 1;
    uint16_t softbit_flg : 1;

    //0b00 First non-automatically-flushable packet of a higher layer message
    //(start of a non-automatically-flushable L2CAP PDU) from Host to Controller.
    //0b01 Continuing fragment of a higher layer message
    //0b10 First automatically flushable packet of a higher layer message (start of an automatically-flushable L2CAP PDU)
    //0b11 A complete L2CAP PDU. Automatically flushable.

    uint16_t pb_flag :2;
    uint16_t bc_flag :2;
    uint16_t data_load_len;
    uint8_t sdu_data[0];
}__attribute__((packed));

struct hci_dbg_le_set_default_phy
{
    uint8_t all_phys; // bit-0 host has no tx phy prefer, bit-1 host has no rx phy prefer
    uint8_t tx_phys; // bit-0 LE 1M, bit-1 LE 2M, bit-2 LE Coded
    uint8_t rx_phys; // bit-0 LE 1M, bit-1 LE 2M, bit-2 LE Coded
} __attribute__((packed));

#ifdef BT_LOG_POWEROFF
enum set_poweron_reg_mode{
    CONFIGURE_MODE,
    BACKUP_MODE
};

#define CFG_MAX_REG_NUM_PER_BLK 30
#define BKP_MAX_REG_NUM_PER_BLK 61

struct hci_dbg_set_poweron_reg_cmd
{
    uint8_t poweroff_flag;
    uint8_t mode;
    uint8_t flush_tbl_flag;
    uint8_t reg_num_per_page;
    uint8_t reg_page_cur_index;
    uint8_t reg_total_num;
    const uint32_t *reg_and_val;
};
#endif

struct dbg_set_ble_rpl_tx_pwr_conv_tbl_cmd
{
   int8_t rf_rpl_tx_pw_conv_tbl[8];
   int8_t rf_ble_tx_pw_conv_tbl[8];
};

#define MULTI_IBRT_SUPPORT_NUM     3
struct sch_adjust_timeslice_per_link
{
    uint8_t link_id;
    uint32_t timeslice;
};

struct sch_multi_ibrt_adjust_timeslice_env_t
{
    uint8_t update;
    struct sch_adjust_timeslice_per_link ibrt_link[MULTI_IBRT_SUPPORT_NUM];
};

struct sch_multi_ibrt_par_per_link
{
    /// Used flag
    bool used;
    /// Link id
    uint8_t link_id;
    /******************* acl mode param *******************/
    /// active flag, indicate this link has alive activity
    uint8_t active_flag;
    /// Activity time slice (in half-slot), 0 if not used
    uint32_t time_slice;
    /// Activity min duration (in half-us), 0 if not used
    uint32_t min_duration;
    /// Anchor point
    uint32_t anchor_point;
    /******************* sco mode param *******************/
    /// Activity time slice (in sco event count), 0 if not used
    uint32_t sco_count;
    /// Activity time anchor in sco event count offset.
    uint32_t sco_count_offset;
    /// Activity min duration in sco mode (in half-us), 0 if not used
    uint32_t min_duration_in_sco;
};

struct sch_multi_ibrt_per_mode
{
    uint32_t ibrt_interval_total;

    uint32_t sco_count_total;

    struct sch_multi_ibrt_par_per_link ibrt_link[MULTI_IBRT_SUPPORT_NUM];
};

///BD Address structure
struct bd_addr
{
    ///6-byte array address value
    uint8_t  addr[6];
};

#ifdef __BT_RAMRUN_NEW__
struct hci_dbg_set_afh_assess_params
{
    /* @brief enable
     * bit[0] 0b00:disable channel assess function
     *        0b01:enable channel assess function
     * bit[1] 0b00:disable nosync function
     *        0b01:enable nosync function
    */
    uint8_t enable;
    uint8_t policy;                                         // @chas_policy_t
    uint8_t nb_channel_le;
    uint8_t sch_prio_dft;
    uint8_t nosync_timeout;                                 // unit: slots
    int8_t rssi_smooth_max;
    int8_t rssi_diff_thd;
    int8_t rssi_max_para;
    int8_t gain_sw_thd;
    uint8_t nb_channel_bt;
    uint8_t blk_comparison_thd;
    uint8_t blk_comparison_cnt;
    uint16_t monitor_interval;                              // unit: slots
} __attribute__((packed));
#else
struct hci_dbg_set_afh_assess_params
{
    uint8_t enable;
    uint8_t interval_factor;
    uint8_t nosync_enable;
    // @chas_policy_t
    uint8_t policy;

    uint16_t afh_sch_expect_assess_num;
} __attribute__((packed));
#endif /* __BT_RAMRUN_NEW__ */

struct hci_dbg_set_txpwr_mode_cmd
{
    uint8_t     enable;
    //1: -6dbm, 2:-12dbm
    uint8_t     factor;
    //0:bt  1:ble 2:ble adv
    uint8_t     bt_or_ble;

    uint8_t     link_id;
}__attribute__((packed));


struct per_monitor_params_tag
{
    uint8_t sch_prio_dft;
    uint8_t auto_resch_att;

    /// Interval (in slots)
    uint16_t monitor_interval;
    uint16_t prog_spacing_hus;
};

struct dbg_set_txpwr_mode_cmd
{
    uint8_t     enable;
    //1: -6dbm, 2:-12dbm
    uint8_t     factor;
    uint8_t     bt_or_ble;//bt_or_ble  0: bt 1:ble
    uint8_t     link_id;
};

#define RX_RECORD_NUMBER 15
#define EM_BT_RXSYNCERR_BIT     ((uint16_t)0x00000001)

struct ld_rx_status_record
{
    uint32_t clock;
    uint16_t rxstat;
    uint8_t link_id;
    uint8_t type;
    uint8_t rxchannel;
    uint8_t rx_gain;
    uint8_t snr;
    uint8_t fa_ok;
}__attribute__ ((__packed__));

#ifdef __BESTRX_SUPPORT__
struct hci_dbg_set_bestrx_en_cmd
{
    // Enable/Disable bestrx (0: disable / 1: enable)
    uint8_t  enable;
    uint8_t  mode;
};

struct hci_dbg_set_bestrx_rf_setting_cmd
{
    uint16_t conhdl;
    uint8_t  offset;
    uint8_t  txsetuptime;
    uint8_t  rxsetuptime;
    uint16_t  rxwin;
    uint8_t  ifs;
}__attribute__((packed));
#endif

#ifdef MIXING_HWAGC_ENABLE
typedef struct rf_mixing_agc_gain_idx_setting_for_hwagc_tag{
    uint8_t rf_bw_jp3_target_gain_idx;
    uint8_t rf_bw_jp2_target_gain_idx;
    uint8_t rf_bw_jp1_target_gain_idx;
    uint8_t rf_bw_jp0_target_gain_idx;
}RF_MIXING_AGC_JP_TARGET_GAIN_IDX_TAG;

typedef struct rf_mixing_agc_jp_offset_for_hwagc_tag{
    int8_t rf_bw4M_jp_offset;
    int8_t rf_bw2M_jp_offset;
    int8_t rf_bw1M_jp_offset;
}RF_MIXING_AGC_JP_OFFSET_TAG;

typedef struct rf_mixing_agc_jp_base_for_hwagc_tag{
    int8_t rf_bw_jp2_base;
    int8_t rf_bw_jp1_base;
    int8_t rf_bw_jp0_base;
}RF_MIXING_AGC_JP_BASE_TAG;

typedef struct rf_mixing_agc_jp_for_hwagc_tag{
    int8_t rf_bw_jp2;
    int8_t rf_bw_jp1;
    int8_t rf_bw_jp0;
}RF_MIXING_AGC_JP_TAG;

struct dbg_ant_or_fa_rx_gain_setting_cmd
{
    uint8_t ant_scan_rxgain;
    uint8_t ant_search_rxgain;
    uint8_t ant_adv_rxgain;
    uint8_t fa_bw1m_rxgain;
    uint8_t fa_bw2m_rxgain;
    uint8_t fa_bw4m_rxgain;
};

struct hci_dbg_mixing_agc_for_hwagc_cmd
{
    uint8_t all_cntl;
    uint16_t bt_cntl;
    uint16_t ble_cntl;
    uint8_t ant_cntl;
    uint8_t ant_scan_rxgain;
    uint8_t ant_search_rxgain;
    uint8_t ant_adv_rxgain;
    uint8_t fa_bw1m_rxgain;
    uint8_t fa_bw2m_rxgain;
    uint8_t fa_bw4m_rxgain;
    // struct dbg_ant_or_fa_rx_gain_setting_cmd ant_or_fa_rx_gain_setting;
    uint8_t length;
    // int8_t *params;
};
#endif

#ifdef IBRT_RELAY_ENABLED
/// Relay master max retry, 5 times to cover peer sending adv
#define TWS_RELAY_MAX_RETRY              (5u)
#define HDT_MIC_LEN_64_BITS     0x08
#define EM_BLE_RELAY_TXBUF_SIZE      (1024)
enum le_supp_rates_mask
{
    RATES_HDT2MBPS_BIT      = (1 << 0),
    RATES_HDT2MBPS_POS      = (0),

    RATES_CODED_S8_BIT      = (1 << 0),
    RATES_CODED_S8_POS      = (0),

    RATES_HDT3MBPS_BIT      = (1 << 1),
    RATES_HDT3MBPS_POS      = (1),

    RATES_CODED_S2_BIT      = (1 << 1),
    RATES_CODED_S2_POS      = (1),

    RATES_HDT4MBPS_BIT      = (1 << 2),
    RATES_HDT4MBPS_POS      = (2),

    RATES_HDT6MBPS_BIT      = (1 << 3),
    RATES_HDT6MBPS_POS      = (3),

    RATES_HDT7500KBPS_BIT   = (1 << 4),
    RATES_HDT7500KBPS_POS   = (4),
};

/// Preferred packet format indicator modes for HDT
enum HDT_PREF_PFI_MODE
{
    /// No preference for PFI
    HDT_NO_PREF_PFI,
    /// Prefer to use PFI0 (packet Format-0)
    HDT_PREF_USE_PFI0,
    /// Prefer to use PFI1 (packet Format-1)
    HDT_PREF_USE_PFI1
};
/// Specify what PHY the Controller has changed for TWS Relay
enum le_tws_relay_phy_value
{
    PHY_TWS_RELAY_LE_GFSK_VALUE  = 0,
    PHY_TWS_RELAY_HDT_VALUE      = 1,
    PHY_TWS_RELAY_HDTP_VALUE     = 2,
    PHY_TWS_RELAY_HB_HDT_VALUE   = 3,
    PHY_TWS_RELAY_HB_HDTP_VALUE  = 4,

    LE_TWS_RELAY_PHY_VALUE_NB,
};
struct dbg_set_tws_relay_setting_cmd
{
    uint8_t tws_use_relay_link;
    uint8_t tws_relay_max_retry;
    uint8_t clk_isr_ahead_slots;
    uint8_t relay_prog_stop_latency;
    bool    sco_relay_en;
    /// Relay Initial PHY (see @enum le_tws_relay_phy_value)
    uint8_t  relay_init_phy;
    /// 0: Unencrypted, 1: Encrypted
    bool     encryption;
    /// Preferred HDT PFI value (see @enum HDT_PREF_PFI_MODE)
    uint8_t  hdt_pref_pfi;
    /// Preferred PFI mic len
    uint8_t  hdt_pref_mic_len;
    /// Preferred HDT rates for peer device
    uint16_t hdt_pref_rates;
    /// Indicates the number of blocks per payload to be used on the connection by the local Controller when packet format 1 is being used on LE HDT PHY
    uint8_t  hdt_blks_per_pld;
    /// The max number of payloads (minus one per) packet on the ACL; Range from 1-4
    /// Determined by peer device
    uint8_t  hdt_max_tx_plds_per_pkt;
    /// Maximum allowed transmission time on LE HDT PHY
    uint16_t hdt_max_tx_time_us;
    /// Maximum allowed payload length (exclude MIC and CRC) on LE HDT PHY
    uint16_t hdt_max_pdu_len;
    /// Enbale IFH function on LE HDT/HDTplus PHY
    uint8_t  hdtplus_ifh_enable;
}__attribute__((packed));
#endif

extern const int8_t btdrv_rxgain_ths_tbl_le[0xf * 2];
extern const int8_t btdrv_rxgain_ths_tbl_le_2m[0xf * 2];
extern int8_t  btdrv_txpwr_conv_tbl[8];
extern int8_t  btdrv_ble_txpwr_conv_tbl[8];
extern const int8_t btdrv_rxgain_ths_tbl_ecc[0xf * 2];
#ifdef __NEW_SWAGC_MODE__
extern const int8_t btdrv_rxgain_gain_ths_3m[0xf * 2];
#endif

void btdrv_digital_init(void);
void bt_drv_reg_op_for_test_mode_disable(void);
void btdrv_txpower_calib(void);
#ifdef __NEW_SWAGC_MODE__
void bt_drv_rf_set_bt_sync_agc_enable(bool enable);
#endif
void bt_drv_rf_set_ble_sync_agc_enable(bool enable);
void bt_drv_ble_rf_reg_txpwr_set(uint16_t rf_reg, uint16_t val);
void bt_drv_reg_op_ble_sync_agc_mode_set(uint8_t en);
void bt_drv_reg_op_low_txpwr(uint8_t enable, uint8_t factor, uint8_t bt_or_ble, uint8_t link_id);
void btdrv_bridge_send_data(const uint8_t *buff,uint8_t len);
void bt_drv_reg_op_set_afh_rxgain(uint8_t rxgain);
void bt_drv_reg_op_per_monitor_params(const uint8_t * per_params);
uint32_t btdrv_reg_op_cig_anchor_timestamp(uint8_t link_id);
uint32_t btdrv_reg_op_cig_subevt_anchor_timestamp(uint8_t link_id);
uint32_t btdrv_reg_op_big_anchor_timestamp(uint8_t link_id);
void bt_drv_reg_op_init(void);
void bt_drv_reg_op_rf_impedance_en(bool en, uint8_t interval_factor);
void bt_drv_reg_op_sel_btc_intersys(bool sel_sys_flag);
void btdrv_restart_bt(void);
void btdrv_temperature_dig_comp(const uint16_t dig_gain);
bool btdrv_reg_op_check_btc_boot_finish(void);
void btdrv_clear_spi_trig_pos_enable(void);
#ifdef __RF_APB_RESTORE_SUPPORT__
void bt_drv_rf_inf_enable_auto_power_down(bool enable);
#endif
void bes_1702_vco_workaround(void);
void dc_iq_calib_1702(void);
void dc_iq_reg_fullband(void);
void br_drv_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm);
void bt_drv_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm);
void bt_drv_rf_edr_txpwr_set(uint8_t idx, int8_t val_in_dbm);
void br_drv_reg_op_rf_bt_txpwr_set(uint8_t idx, int8_t val_in_dbm);
void bt_drv_reg_op_rf_ble_txpwr_set(uint8_t idx, int8_t val_in_dbm);
void bt_drv_reg_op_rf_edr_txpwr_set(uint8_t idx, int8_t val_in_dbm);
bool btdrv_get_two_point_mode_flag(void);
#ifdef __cplusplus
}
#endif

#endif
