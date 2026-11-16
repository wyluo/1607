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
#include <besbt_string.h>
#include "bt_drv.h"
#include "hal_chipid.h"
#ifdef BT_LOG_POWEROFF
#include "hal_psc.h"
#endif
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_internal.h"

//CHIP related
#include "bt_drv_1702_internal.h"
#include "bt_1702_reg_map.h"
#include "bt_drv_1702_config.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)
#include "string.h"
#ifdef BT_COEX_SUPPORT
#include CHIP_SPECIFIC_HDR(coex_cfg)
#endif

const int8_t btdrv_rf_env[]=
{
    0x01,0x00,  //rf api
    0x01,   //rf env
    185,     //rf length
    BT_MAX_TX_PWR_IDX,     //txpwr_max
    -1,    ///rssi high thr
    -2,   //rssi low thr
    -100,  //rssi interf thr
    0xf,  //rssi interf gain thr
    2,  //wakeup delay
    BLE_MIN_TX_PWR_IDX, //ble_txpwr_min
    BLE_MAX_TX_PWR_IDX, //ble_txpwr_max
    0xe8,0x3,    //ble agc inv thr
    BTC_HW_AGC_ENABLE_FLAG,
    0xff,//sw gain set
    0xff,    //sw gain set
    -85,//bt_inq_page_iscan_pscan_dbm
    0x7f,//ble_scan_adv_dbm
    BT_MIN_TX_PWR_IDX,    //txpwr_min
    -20,   //le_rssi_high_thr in dbm
    -60,   //le_rssi_low_thr in dbm
    1,  //bt interfere  detector en
    0,  //ble interfere detector en

#ifdef __HW_AGC__
    49,0,0,
    43,0,0,
    37,0,0,
    32,0,0,
    27,0,0,
    22,0,0,
    16,0,0,
    5,0,0,  //rx hwgain tbl ptr hw
#else
    0,0,0,
    3,3,12,
    6,6,28,
    9,9,28,
    12,12,28,
    15,15,28,
    18,18,28,
    21,21,28,
#endif

    0x7f,24,0x7f,
    0x7f,27,0x7f,
    0x7f,30,0x7f,
    0x7f,33,0x7f,
    0x7f,36,0x7f,
    0x7f,39,0x7f,
    0x7f,42,0x7f,  //rx hwgain tbl ptr sw

    59,0,-80,
    45,0,-80,
    40,0,-80,
    33,0,-80,
    27,0,-80,
    20,0,-80,
    15,0,-80,
    9,0,-80,

    0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,
    0x7f,0x7f,0x7f,  //rx gain tbl ptr

    -92,-92,
    -85,-85,
    -78,-78,
    -72,-72,
    -66,-66,
    -61,-61,
    -58,-58,
    -25,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,    //rx gain ths tbl ptr

    0,0,
    0,0,
    0,0,
    0,0,
    0,0,
    0,1,
    0,2,
    0,2,
    0,2,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,    //flpha filter factor ptr
    -23,-20,-17,-14,-11,-8,-5,-2,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,0x7f,   //tx pw onv tbl ptr
};

const int8_t btdrv_rxgain_gain_ths_3m[] = {
    -83,-83,
    -76,-76,
    -69,-69,
    -63,-63,
    -57,-57,
    -52,-52,
    -49,-49,
    -25,0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,    //rx gain ths tbl ptr
};

const int8_t btdrv_rxgain_ths_tbl_le[0xf * 2] = {
    -92,-92,
    -85,-85,
    -78,-78,
    -72,-72,
    -66,-66,
    -61,-61,
    -58,-58,
    -25,0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f, //ble rx gain ths tbl ptr
};

const int8_t btdrv_rxgain_ths_tbl_le_2m[0xf * 2] = {
    -83,-83,
    -76,-76,
    -69,-69,
    -63,-63,
    -57,-57,
    -52,-52,
    -49,-49,
    -25,0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f,
    0x7f, 0x7f, //ble rx gain ths tbl ptr
};

const int8_t btdrv_rxgain_ths_tbl_ecc[0xf * 2] = {
    -92,-92,
    -85,-85,
    -78,-78,
    -72,-72,
    -66,-66,
    -61,-61,
    -58,-58,
    -25,0x7f,

    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,
    0x7f,0x7f,    //ECC rx gain ths tbl ptr
};

//BT txpwr convert
int8_t  btdrv_txpwr_conv_tbl[8] = {
        [0] = -4,
        [1] = 0,
        [2] = 3,
        [3] = 7,
        [4] = 11,
        [5] = 16,
        [6] = 16,
        [7] = 16
};

//ble txpwr convert
int8_t  btdrv_ble_txpwr_conv_tbl[8] = {
        [0] = -4,
        [1] = 0,
        [2] = 3,
        [3] = 7,
        [4] = 11,
        [5] = 16,
        [6] = 16,
        [7] = 16
};

const uint8_t lpclk_drift_jitter[] =
{
    0xfa,0x00,  //  drift  250ppm
    0x0a,0x00    //jitter  +-10us

};

uint8_t  sleep_param[] =
{
    0,    // sleep_en;
    1,    // exwakeup_en;
    0xd0,0x7,    //  lpo_calib_interval;   lpo calibration interval
    0x32,0,0,0,    // lpo_calib_time;  lpo count lpc times
};

void btdrv_sleep_config(uint8_t sleep_en)
{
    sleep_param[0] = sleep_en;
    btdrv_send_cmd(HCI_DBG_SET_SLEEP_SETTING_CMD_OPCODE,8,sleep_param);
    btdrv_delay(1);
}

const uint8_t  sync_config[] =
{
    1,1,   //sco path config   0:hci  1:pcm
    0,      //sync use max buff length   0:sync data length= packet length 1:sync data length = host sync buff len
    0,        //cvsd bypass     0:cvsd2pcm   1:cvsd transparent
};

//pcm general ctrl
#define PCM_PCMEN_POS            15
#define PCM_LOOPBCK_POS          14
#define PCM_MIXERDSBPOL_POS      11
#define PCM_MIXERMODE_POS        10
#define PCM_STUTTERDSBPOL_POS    9
#define PCM_STUTTERMODE_POS      8
#define PCM_CHSEL_POS            6
#define PCM_MSTSLV_POS           5
#define PCM_PCMIRQEN_POS         4
#define PCM_DATASRC_POS          0


//pcm phy ctrl
#define PCM_LRCHPOL_POS     15
#define PCM_CLKINV_POS      14
#define PCM_IOM_PCM_POS     13
#define PCM_BUSSPEED_LSB    10
#define PCM_SLOTEN_MASK     ((uint32_t)0x00000380)
#define PCM_SLOTEN_LSB      7
#define PCM_WORDSIZE_MASK   ((uint32_t)0x00000060)
#define PCM_WORDSIZE_LSB    5
#define PCM_DOUTCFG_MASK    ((uint32_t)0x00000018)
#define PCM_DOUTCFG_LSB     3
#define PCM_FSYNCSHP_MASK   ((uint32_t)0x00000007)
#define PCM_FSYNCSHP_LSB    0

/// Enumeration of PCM status
enum PCM_STAT
{
    PCM_DISABLE = 0,
    PCM_ENABLE
};

/// Enumeration of PCM channel selection
enum PCM_CHANNEL
{
    PCM_CH_0 = 0,
    PCM_CH_1
};

/// Enumeration of PCM role
enum PCM_MSTSLV
{
    PCM_SLAVE = 0,
    PCM_MASTER
};

/// Enumeration of PCM data source
enum PCM_SRC
{
    PCM_SRC_DPV = 0,
    PCM_SRC_REG
};

/// Enumeration of PCM left/right channel selection versus frame sync polarity
enum PCM_LR_CH_POL
{
    PCM_LR_CH_POL_RIGHT_LEFT = 0,
    PCM_LR_CH_POL_LEFT_RIGHT
};

/// Enumeration of PCM clock inversion
enum PCM_CLK_INV
{
    PCM_CLK_RISING_EDGE = 0,
    PCM_CLK_FALLING_EDGE
};

/// Enumeration of PCM mode selection
enum PCM_MODE
{
    PCM_MODE_PCM = 0,
    PCM_MODE_IOM
};

/// Enumeration of PCM bus speed
enum PCM_BUS_SPEED
{
    PCM_BUS_SPEED_128k = 0,
    PCM_BUS_SPEED_256k,
    PCM_BUS_SPEED_512k,
    PCM_BUS_SPEED_1024k,
    PCM_BUS_SPEED_2048k
};

/// Enumeration of PCM slot enable
enum PCM_SLOT
{
    PCM_SLOT_NONE = 0,
    PCM_SLOT_0,
    PCM_SLOT_0_1,
    PCM_SLOT_0_2,
    PCM_SLOT_0_3
};

/// Enumeration of PCM word size
enum PCM_WORD_SIZE
{
    PCM_8_BITS = 0,
    PCM_13_BITS,
    PCM_14_BITS,
    PCM_16_BITS
};

/// Enumeration of PCM DOUT pad configuration
enum PCM_DOUT_CFG
{
    PCM_OPEN_DRAIN = 0,
    PCM_PUSH_PULL_HZ,
    PCM_PUSH_PULL_0
};

/// Enumeration of PCM FSYNC physical shape
enum PCM_FSYNC
{
    PCM_FSYNC_LF = 0,
    PCM_FSYNC_FR,
    PCM_FSYNC_FF,
    PCM_FSYNC_LONG,
    PCM_FSYNC_LONG_16
};

const uint32_t pcm_setting[] =
{
//pcm_general_ctrl
    (PCM_DISABLE<<PCM_PCMEN_POS) |                      //enable auto
    (PCM_DISABLE << PCM_LOOPBCK_POS)  |                 //LOOPBACK test
    (PCM_DISABLE << PCM_MIXERDSBPOL_POS)  |
    (PCM_DISABLE << PCM_MIXERMODE_POS)  |
    (PCM_DISABLE <<PCM_STUTTERDSBPOL_POS) |
    (PCM_DISABLE <<PCM_STUTTERMODE_POS) |
    (PCM_CH_0<< PCM_CHSEL_POS) |
    (PCM_MASTER<<PCM_MSTSLV_POS) |                      //BT clock
    (PCM_DISABLE << PCM_PCMIRQEN_POS) |
    (PCM_SRC_DPV<<PCM_DATASRC_POS),

//pcm_phy_ctrl
    (PCM_LR_CH_POL_RIGHT_LEFT << PCM_LRCHPOL_POS) |
    (PCM_CLK_FALLING_EDGE << PCM_CLKINV_POS) |
    (PCM_MODE_PCM << PCM_IOM_PCM_POS) |
    (PCM_BUS_SPEED_2048k << PCM_BUSSPEED_LSB) |         //8k sample rate; 2048k = slot_num * sample_rate * bit= 16 * 8k * 16
    (PCM_SLOT_0_1 << PCM_SLOTEN_LSB) |
    (PCM_16_BITS << PCM_WORDSIZE_LSB) |
    (PCM_PUSH_PULL_0 << PCM_DOUTCFG_LSB) |
    (PCM_FSYNC_LF << PCM_FSYNCSHP_LSB),
};

const uint8_t local_feature[] =
{
#if defined(__3M_PACK__)
    0xBF, 0xeE, 0x4D,0xFe,0xdb,0xFd,0x7b,0x87
#else
    0xBF, 0xeE, 0x4D,0xFa,0xdb,0xbd,0x7b,0x87

    //0xBF,0xFE,0x4D,0xFa,0xDB,0xFd,0x73,0x87   // disable simple pairing
#endif
};

const uint8_t local_ex_feature_page2[] =
{
    2,   //page
    0x1f,0x03,0x00,0x00,0x00,0x00,0x00,0x00,   //page 2 feature
};

const uint8_t bt_rf_timing[] =
{
    0x37,// rxpwrupct;
    0x0C,// txpwrdnct;
    0x26,// txpwrupct;
    0x00,// rxpathdly;
    0x10,// txpathdly;
    0x00,// sync_position;
    0x18,// edr_rxgrd_timeout;
};

// LE 1M:uncoded PHY at 1Mbps
// LE 2M:uncoded PHY at 2Mbps
const uint8_t ble_rf_timing[] =
{
    0x00,  //LE 1M syncposition0
    0x37,  //LE 1M rxpwrup0
    0x0C,  //LE 1M txpwrdn0
    0x26,  //LE 1M txpwrup0

    0x00,  //LE 2M syncposition1
    0x37,  //LE 2M rxpwrup1
    0x0C,  //LE 2M txpwrdn1
    0x26,  //LE 2M txpwrup1

    0x00,  //coded PHY at 125kbps and 500kbps syncposition2
    0x37,  //coded PHY at 125kbps and 500kbps rxpwrup2
    0x0C,  //coded PHY at 125kbps txpwrdn2
    0x26,  //coded PHY at 125kbp txpwrup2

    0x0C,  //coded PHY at 500kbps txpwrdn3
    0x26,  //coded PHY at 500kbps txpwrup3

    0x0b,  //LE 1M rfrxtmda0
    0x0b,  //LE 1M rxpathdly0
    0x05,  //LE 1M txpathdly0

    0x06,  //LE 2M rfrxtmda1
    0x06,  //LE 2M rxpathdly1
    0x04,  //LE 2M txpathdly1

    0x1f,  //coded PHY at 125kbps rxflushpathdly2
    0x8c,  //coded PHY at 125kbps rfrxtmda2
    0x0a,  //coded PHY at 125kbps rxpathdly2
    0x05,  //coded PHY at 125kbps txpathdly2

    0x1f,  //coded PHY at 500kbps rxflushpathdly3
    0x00,  //coded PHY at 500kbps rfrxtmda3
    0x05,  //coded PHY at 500kbps txpathdly3

    /*   AoA/AoD Registers */
    0x08,  //rxsampstinst01us
    0x18,  //rxswstinst01us
    0x19,  //txswstinst01us

    0x08,  //rxsampstinst02us
    0x18,  //rxswstinst02us
    0x19,  //txswstinst02us

    0x08,  //rxsampstinst11us
    0x18,  //rxswstinst11us
    0x19,  //txswstinst11us

    0x08,  //rxsampstinst12us
    0x18,  //rxswstinst12us
    0x19,  //txswstinst12us

    0x00,  //rxprimidcntlen
    0x00,  //rxprimantid
    0x00,  //txprimidcntlen
    0x00,  //txprimantid
};

#ifdef __BT_RAMRUN_NEW__
const uint8_t bt_common_setting_1702[43] =
{
#ifdef BT_COEX_SUPPORT
    0x00,0x01, //tports_level
#else
    0x00,0x00, //tports_level
#endif
    0xb0,0x02, //comp_id
    0x00,0x08, //max_hdc_adv_dur in slots
    0x40,0x05,//sniff_interval_max
    0x03, //trace_level
    0x01, //trace_output
    0x06, //wesco_nego
    0x01, //esco_retx_after_establish
    0x00, //sco_start_delay
    0x01, //msbc_pcmdout_zero_flag
    0x01, //master_2_poll
    0x01, //pca_disable_in_nosync
    BT61_VERSION, //version_major
#ifdef mHDT_SUPPORT
    0x04, //version_minor
    0x15, //version_build chip=1504
#else
    0x02, //version_minor
    0x17, //version_build chip=1702
#endif
    0x00, //address_reset
    0x02, //ibrt_relay_traffic
    0x05, //lmp_to_before_complete
    0x08, //fastpcm_interval
    0x01, //lm_env_reset_local_name
    0xc8, //seq_error_num
    #ifdef mHDT_SUPPORT
    0x00, //delay_process_lmp_to
    #else
    0x0a, //delay_process_lmp_to 10*100 halt slot
    #endif
    0x01, //ignore_pwr_ctrl_sm_state
    0x01, //iso_host_to_controller_flow
    0x03, //enable_assert
    0x00, //ble_aux_adv_ind_update
    0x10, //page_max_duration_in_a2dp
    0x06, //ble_cis_conn_event_cnt_distance (in connect interval)
    0x0c, //ble_ci_alarm_init_distance (in half slots)
    0x00, //btc_send_name_req
    0x00, //read_name_from_peer
    0x01, //ble_adv_buf_malloc
    0x20, //pscan_gap_slot_in_a2dp
    0x14, //page_gap_slot_in_a2dp
    0x00, 0x00, 0x00, 0x00, // @off_tport_bit_mask
    0x5a, // ull_bis_ifs_val
};
#else
const uint8_t bt_common_setting_1702[38] =
{
#ifdef BT_COEX_SUPPORT
    0x00,0x01, //tports_level
#else
    0x00,0x00, //tports_level
#endif
    0xb0,0x02, //comp_id
    0x00,0x08, //max_hdc_adv_dur in slots
    0x40,0x05,//sniff_interval_max
    0x03, //trace_level
    0x01, //trace_output
    0x06, //wesco_nego
    0x01, //esco_retx_after_establish
    0x00, //sco_start_delay
    0x01, //msbc_pcmdout_zero_flag
    0x01, //master_2_poll
    0x01, //pca_disable_in_nosync
    BT61_VERSION, //version_major
    #ifdef mHDT_SUPPORT
    0x04, //version_minor
    0x15, //version_build chip=1504
    #else
    0x02, //version_minor
    0x17, //version_build chip=1702
    #endif
    0x00, //address_reset
    0x02, //ibrt_relay_traffic
    0x05, //lmp_to_before_complete
    0x08, //fastpcm_interval
    0x01, //lm_env_reset_local_name
    0xc8, //seq_error_num
    #ifdef mHDT_SUPPORT
    0x00, //delay_process_lmp_to
    #else
    0x0a, //delay_process_lmp_to 10*100 halt slot
    #endif
    0x01, //ignore_pwr_ctrl_sm_state
    0x01, //iso_host_to_controller_flow
    0x03, //enable_assert
    0x00, //ble_aux_adv_ind_update
    0x10, //page_max_duration_in_a2dp
    0x06, //ble_cis_conn_event_cnt_distance (in connect interval)
    0x0c, //ble_ci_alarm_init_distance (in half slots)
    0x00, //btc_send_name_req
    0x00, //read_name_from_peer
    0x01, //ble_adv_buf_malloc
    0x20, //pscan_gap_slot_in_a2dp
    0x14, //page_gap_slot_in_a2dp
};
#endif /*__BT_RAMRUN_NEW__ */

const uint8_t bt_common_setting_t2_1702[54] =
{
    0x64,0x00, //mhdt_instant;
    0xff,0x00, //walkie_talkie_pa_data_size;
    0x40,0x1f, //afh_reporting_interval; // slot unit
    0xf4,0x01, //ecc_no_sync_timeout;
    0x91,0x00, //bw2m_2dh_len;
    0xdc,0x00, //bw2m_3dh_len;
    0x40,0x06, //tws_resync_clk_info;
    0x00,0x00, //ibrt_salve_extra_window;
    0x40,0x01, //twp_a2dp_heavy_interval;
    0x00,     //bw2m_enable;
    0x00,     //bw2m_test_flag;
    0x01,     //change_txtype_mode;
    0x01,     //fa_rx_isr_en;
    -90 ,     //ecc_no_sync_rssi;
    0x0a,     //ecc_no_sync_cnt_thr;
    -60 ,     //antenna_low_thr;
    0x00,     //page_no_prio_inc;
    0x00,     //pscan_no_prio_inc;
    0xff,0xff,0xff,0xff,0xff,  //dbg_evt_filter[HCI_FILTER]
    0x01,     //bt_sync_found_hecerror_check;
    0x05,     //wait_setup_cmp_to;
    0x01,     //ignore_pa_status_for_pa_data;
    0x01,     //reject_setup_sync_cmd;
    0x05,     //(s)wait_tx_empty_to;
    0x01,     //sco_open_rx_isr;
    0x01,     //twp_enable;
    0x01,     //twp_a2dp_heavy_enable;
    0x00,     //ibrt_sync_mobile_clk_enable;
    0x14,     //(us)ibrt_sync_mobile_clk_diff_in_hus;
    0x00,     //ble2bt_isr_en;
    0x00,     //bt2ble_isr_en;
    0x00,     //en_sec_con_base_on_le_aud_sup;
    0x6e,     //tws_coex_with_sniff_prio;
    0x00,     //tws_resync_clk_en;
    0x00,     //bt_master_sleep_en;
    0x00,     //bt_master_tx_silence_en;
    0x00,     //check_host_iso_packet_late;
    0x00,     //compatible_fa_window;
    0x00,     //walkie_talkie_pa_offset_info;
    0x00,     //cis_sco_coex_anchor_tuning;
    0x00,     //ull_cig_enable;
};

const uint8_t bt_sche_setting_1702[24] =
{
    0x9c,0x00, //acl_interv_in_ibrt_sco_mode
    0x68,0x00, //acl_interv_in_ibrt_normal_mode
    0x40,0x06, //acl_switch_to_threshold
    0x60,0x00, //sniff_priority_interv_thd
    0x64,0x00, //unsniff_trans_interval
    0xff, //music_playing_link
    0x08, //default_tpoll
    0x08, //acl_slot_in_ibrt_mode
    0x01, //ble_wrong_packet_lantency
    0x02, //double_pscan_in_sco
    0x06, //reduce_rext_for_sniff_thd
    0x06, //reduce_att_for_sco_thd
    0x01, //reduce_att_space_adjust
    0x01, //bandwidth_check_ignore_retx
    0x02, //ble_slot
    0x02, //sniff_max_frm_time
    0x01, //unsniff_schdule_more
    120,  //tws_acl_prio_in_sco
    144,  //tws_acl_prio_in_normal
};

const uint8_t bt_ibrt_setting_1702[17] =
{
    0x01, //hci_auto_accept_tws_link_en
    0x6c, //sync_win_size hus
    0x16, //magic_cal_bitoff
    0x3f, //role_switch_packet_br
    0x2b, //role_switch_packet_edr
    0x00, //relay_sam_info_in_start_snoop
    0x02, //slave_rx_traffic_siam
    0x02, //ibrt_lmp_to
    0x00, //fa_use_twslink_table
    0x06, //ibrt_afh_instant_adjust
    0x06, //ibrt_detach_send_instant
    0x03, //ibrt_detach_receive_instant
    0x03, //ibrt_detach_txcfm_instant
    0x01, //ibrt_auto_accept_sco
    0x03, //ibrt_second_sco_decision
    0x01, //accept_remote_enter_sniff
    0x96, //avg_rssi_cnt
};

const uint8_t bt_hw_feat_setting_1702[36] =
{
    0x55,0x00,0x00,0x00, //fa_to_type
    0x50,0x00,0x00,0x00, //fa_disable_type
    0x05,0x00,//apb_rf_reg_table_num
    0x01, //rxheader_int_en
    0x00, //rxdone_bt_int_en
    0x00, //txdone_bt_int_en
    0x01, //rxsync_bt_int_en
    0x01, //rxsync_ble_int_en
#ifdef __NEW_SWAGC_MODE__
    0x01, //bt_sync_swagc_en
#else
    0x00, //bt_sync_swagc_en
#endif
    0x00, //le_sync_swagc_en
    0x00, //fa_to_en
#ifdef __BES_FA_MODE__
    0x01, //fa_dsb_en
#else
    0x00, //fa_dsb_en
#endif
    0x0F, //fa_to_num
#ifdef __FIX_FA_RX_GAIN___
    0x01, //fa_rxgain
#else
    0xff, //fa_rxgain
#endif
    0xff, //fa_txpwr
    0x00, //rx_noise_chnl_assess_en
    0x14, //rx_noise_thr_good
    0x0a, //rx_noise_thr_bad
    0x00, //snr_chnl_assess_en
    0x14, //snr_good_thr_value
    0x28, //snr_bad_thr_value
    0x00, //new_agc_adjust_dbm
    0x0f, //ble_rssi_noise_thr
    0x01, //ble_rxgain_adjust_once
    0x00, //trig_open_pcm_flag
    0x00, //sco_sw_mute_en
    0x00, //hwspi_bt_en
    0x00, //hwspi_ble_en
#ifdef ISO_USE_INTERSYS2
    0x01, //iso_use_intersys2
#else
    0x00, //iso_use_intersys2
#endif
};

const uint8_t bt_txrx_gain_setting[] =
{
    BT_INIT_TX_PWR_IDX,//bt_init_txpwr
    0x01,//bt_inq_rxgain
    0x01,//bt_page_rxgain
    0x06,//bt_page_txpwr
    0x01,//bt_iscan_rxgain
    0xff,//bt_iscan_txpwr
    0x01,//bt_pscan_rxgain
    0xff,//bt_pscan_txpwr
    0x00,//bt_ibrt_rxgain
    0xff,//ble_adv_txpwr
    0x00,//ble_adv_rxgain
    0xff,//ble_bis_txpwr
    0x00,//ble_bis_rxgain
    0xff,//ble_adv_per_txpwr
    0x00,//ble_adv_per_rxgain
    0xff,//ble_testmode_txpwr
    0x00,//ble_testmode_rxgain
    0xff,//ble_con_txpwr
    0x00,//ble_con_rxgain
    0xff,//ble_con_init_txpwr
    0x00,//ble_con_init_rxgain
    0xff,//ble_scan_txpwr
    0x00,//ble_scan_rxgain
};

const uint8_t bt_peer_txpwr_dft_thr[]=
{
    0x64,00,//uint16_t rssi_avg_nb_pkt;
    -1,//rssi_high_thr;
    -2,//rssi_low_thr;
    5,//rssi_below_low_thr;
    50,//unused rssi_interf_thr;
};

const struct rssi_txpower_link_thd tws_link_txpwr_thd =
{
    0x32,//uint16_t rssi_avg_nb_pkt;
    -40,//rssi_high_thr;
    -50,//rssi_low_thr;
    5,//rssi_below_low_thr;
    50,//unused rssi_interf_thr;
};

const struct rssi_txpower_link_thd* btdrv_get_tws_link_txpwr_thd_ptr(void)
{
    return &tws_link_txpwr_thd;
}

const uint8_t bt_sw_rssi_setting[] =
{
     0,  //.sw_rssi_en = false
    80,00,00,00,//.link_agc_thd_mobile = 80,
    100,00,00,00,//.link_agc_thd_mobile_time = 100,
    80,00,00,00,//.link_agc_thd_tws = 80,
    100,00,00,00,//.link_agc_thd_tws_time = 100,
    3,//.rssi_mobile_step = 3,
    3,//.rssi_tws_step = 3,
    -100,//.rssi_min_value_mobile = -100,
    -100,//.rssi_min_value_tws = -100,

    0,//.ble_sw_rssi_en = 0,
    80,00,00,00,//.ble_link_agc_thd = 80,
    100,00,00,00,//.ble_link_agc_thd_time = 100,//(in BT half-slots)
    3,//.ble_rssi_step = 3,
    -100,//.ble_rssidbm_min_value = -100,

    1,//.bt_no_sync_en = 1,
    -90,//.bt_link_no_sync_rssi= -90,
    80,00,//.bt_link_no_snyc_thd = 0x50,
    200,00,//.bt_link_no_sync_timeout = 200,

    1,//.ble_no_sync_en = 1,
    -90,//.ble_link_no_sync_rssi= -90,
    20,00,//.ble_link_no_snyc_thd = 20,
    0x20,0x03,//.ble_link_no_sync_timeout = 800,
};

#ifdef CHIP_SUBSYS_BTH
const uint8_t bt_set_intersys_msg_id[]=
{
    MCU_INTERSYS_ID_0,// intersys msg id used by h4tl channel 'H4TL_CHANNEL_INTERSYS0'

    MCU_INTERSYS_ID_0,// intersys msg id used by h4tl channel 'H4TL_CHANNEL_INTERSYS1'

    0,// reserved for future

    0,// reserved for future
};
#else
const uint8_t bt_set_intersys_msg_id[]=
{
    SYS_INTERSYS_ID_0,// intersys msg id used by h4tl channel 'H4TL_CHANNEL_INTERSYS0'

#ifdef ISO_USE_INTERSYS2
    SYS_INTERSYS_ID_2,
#else
    SYS_INTERSYS_ID_0,// intersys msg id used by h4tl channel 'H4TL_CHANNEL_INTERSYS1'
#endif

    0,// reserved for future

    0,// reserved for future
};
#endif

#ifdef BT_COEX_SUPPORT
// LTV format
const uint8_t bt_coexist_cfg[19] =
{
    18,
    // Coexistence enable flag
    2, COEX_CFG_ENABLE_C, COEX_CFG_VERSION,

    // Transport protocol type (e.g., 0->TRANSQ 1->WCI)
    2, COEX_CFG_TRANS_TYPE_C, 0,

    // PTA switch time
    2, COEX_CFG_PTA_SWITCH_TIME_C, 220,

    // Priority level for BLE advertising
    2, COEX_CFG_ADV_PARAM_C, 17,

    // AON Base address
    5, COEX_CFG_AON_BASE_ADDRESS_C, GET_32BIT_0BYTE(COEX_CFG_TRANSQ_AON_MEMORY), GET_32BIT_1BYTE(COEX_CFG_TRANSQ_AON_MEMORY),
    GET_32BIT_2BYTE(COEX_CFG_TRANSQ_AON_MEMORY), GET_32BIT_3BYTE(COEX_CFG_TRANSQ_AON_MEMORY),
};

#endif /* BT_COEX_SUPPORT */

struct bt_cmd_chip_config_t g_bt_drv_btstack_chip_config = {
    HCI_DBG_SET_SYNC_CONFIG_CMD_OPCODE,
    HCI_DBG_SET_SCO_SWITCH_CMD_OPCODE,
};

const uint8_t mtk_local_feature[] =
{
#ifdef mHDT_SUPPORT
    0x07,   //EDR 4/6/8
    0x01,0x01,0x00,0x00, //le_mtk_feature
#else
    0x00,   //EDR 4/6/8
    0x00,0x00,0x00,0x00, //le_mtk_feature
#endif
};

#ifdef mHDT_SUPPORT
const uint8_t bt_ble_buf_env_param[] =
{
    GET_16BIT_0BYTE(BT_ACL_DATA_RX_BUF_SIZE),
    GET_16BIT_1BYTE(BT_ACL_DATA_RX_BUF_SIZE),
    GET_16BIT_0BYTE(BT_ACL_DATA_TX_BUF_SIZE),
    GET_16BIT_1BYTE(BT_ACL_DATA_TX_BUF_SIZE),
    BT_ACL_DATA_RX_BUF_NB,
    BT_ACL_DATA_TX_BUF_NB,
    GET_16BIT_0BYTE(BLE_ACL_DATA_RX_BUF_SIZE),
    GET_16BIT_1BYTE(BLE_ACL_DATA_RX_BUF_SIZE),
    GET_16BIT_0BYTE(BLE_ACL_DATA_TX_BUF_SIZE),
    GET_16BIT_1BYTE(BLE_ACL_DATA_TX_BUF_SIZE),
    BLE_ACL_DATA_RX_BUF_NB,
    BLE_ACL_DATA_TX_BUF_NB,
};
#endif

#ifdef IBRT_RELAY_ENABLED
const struct dbg_set_tws_relay_setting_cmd relay_param = {
    #ifdef IBRT_RELAY_TWS_ENABLE
    .tws_use_relay_link = true,
    #else
    .tws_use_relay_link = false,
    #endif
    .tws_relay_max_retry = TWS_RELAY_MAX_RETRY,
    .clk_isr_ahead_slots = 2,
    .relay_prog_stop_latency = 5,
    #ifdef IBRT_RELAY_SCO_ENABLE
    .sco_relay_en = true,
    #else
    .sco_relay_en = false,
    #endif
    .relay_init_phy = PHY_TWS_RELAY_LE_GFSK_VALUE,
    .encryption = false,
    .hdt_pref_pfi = HDT_PREF_USE_PFI1,
    .hdt_pref_mic_len = HDT_MIC_LEN_64_BITS,
    .hdt_pref_rates = RATES_HDT3MBPS_BIT | RATES_HDT4MBPS_BIT | RATES_HDT6MBPS_BIT | RATES_HDT7500KBPS_BIT,
    .hdt_blks_per_pld = 0x08,
    .hdt_max_tx_plds_per_pkt = 0x04,
    .hdt_max_tx_time_us = 3000,
    .hdt_max_pdu_len = EM_BLE_RELAY_TXBUF_SIZE,
    .hdtplus_ifh_enable = false,
};
#endif

#ifdef _TWS_FIX_PAGE_PSCAN_CHANNEL_
const uint8_t bt_fix_pagepscan_freq_cfg[9] =
{
    1,//enable
    3,//nb
    0, 39, 78, 0,//freq_tab
    0x4,0x0,//tws_fix_freq_win_dur
    0,//tws_fix_freq_only
};

#endif

#ifdef __BESTRX_SUPPORT__
static void btdrv_bestrx_en(void)
{
    struct hci_dbg_set_bestrx_en_cmd param;

    param.enable = true;
    param.mode = 0;

    btdrv_send_cmd(HCI_DBG_SET_BESTRX_EN_CMD_OPCODE, sizeof(struct hci_dbg_set_bestrx_en_cmd),(const uint8_t *)&param);
}

void btdrv_bestrx_rf_timin_config(void)
{
    struct hci_dbg_set_bestrx_rf_setting_cmd param;
    param.offset = BESTRX_OFFSET;
    param.txsetuptime = BESTRX_TXPWRUP_CNT;
    param.rxsetuptime = BESTRX_RXPWRUP_CNT;
    param.rxwin = BESTRX_MASTER_RX_WINSIZE;
    param.ifs = BESTRX_TIFS;

    btdrv_send_cmd(HCI_DBG_SET_BESTRX_RF_SETTING_CMD_OPCODE, sizeof(struct hci_dbg_set_bestrx_rf_setting_cmd),(const uint8_t *)&param);
}

void btdrv_bestrx_config_init(void)
{
    btdrv_bestrx_en();
    btdrv_bestrx_rf_timin_config();
}
#endif

static BTDRV_CFG_TBL_STRUCT  btdrv_cfg_tbl[] = {
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_INTERSYS_MSG_ID_CMD_OPCODE,sizeof(bt_set_intersys_msg_id),(uint8_t *)&bt_set_intersys_msg_id},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_FUNC_PATCH_CMD_OPCODE, 0, NULL},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_SLEEP_SETTING_CMD_OPCODE,sizeof(sleep_param),sleep_param},
    {BTDRV_CONFIG_ACTIVE,HCI_RD_LOCAL_VER_INFO_CMD_OPCODE, 0, NULL},
#ifdef mHDT_SUPPORT
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BUF_ENV_CMD_OPCODE,sizeof(bt_ble_buf_env_param),bt_ble_buf_env_param},
#endif
#ifdef _TWS_FIX_PAGE_PSCAN_CHANNEL_
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_PAGE_PAGESCAN_FIXED_CHANNEL_CMD_OPCODE,sizeof(bt_fix_pagepscan_freq_cfg),bt_fix_pagepscan_freq_cfg},
#endif
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_LOCAL_FEATURE_CMD_OPCODE,sizeof(local_feature),local_feature},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BT_SETTING_CMD_OPCODE,sizeof(bt_common_setting_1702),bt_common_setting_1702},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BT_SCHE_SETTING_CMD_OPCODE,sizeof(bt_sche_setting_1702),bt_sche_setting_1702},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BT_IBRT_SETTING_CMD_OPCODE,sizeof(bt_ibrt_setting_1702),bt_ibrt_setting_1702},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BT_HW_FEAT_SETTING_CMD_OPCODE,sizeof(bt_hw_feat_setting_1702),bt_hw_feat_setting_1702},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_CUSTOM_PARAM_CMD_OPCODE,189,(uint8_t *)&btdrv_rf_env},
#ifdef _SCO_BTPCM_CHANNEL_
    {BTDRV_CONFIG_INACTIVE,HCI_DBG_SET_SYNC_CONFIG_CMD_OPCODE,sizeof(sync_config),(uint8_t *)&sync_config},
    {BTDRV_CONFIG_INACTIVE,HCI_DBG_SET_PCM_SETTING_CMD_OPCODE,sizeof(pcm_setting),(uint8_t *)&pcm_setting},
#endif
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_LOCAL_EX_FEATURE_CMD_OPCODE,sizeof(local_ex_feature_page2),(uint8_t *)&local_ex_feature_page2},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BT_RF_TIMING_CMD_OPCODE,sizeof(bt_rf_timing),(uint8_t *)&bt_rf_timing},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BLE_RF_TIMING_CMD_OPCODE,sizeof(ble_rf_timing),(uint8_t *)&ble_rf_timing},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_RSSI_TX_POWER_DFT_THR_CMD_OPCODE,sizeof(bt_peer_txpwr_dft_thr),(uint8_t *)&bt_peer_txpwr_dft_thr},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_BT_BLE_TXRX_GAIN_CMD_OPCODE,sizeof(bt_txrx_gain_setting),(uint8_t *)bt_txrx_gain_setting},
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_MTK_LOCAL_FEATURE_CMD_OPCODE,sizeof(mtk_local_feature),(uint8_t *)&mtk_local_feature},
#ifdef BT_COEX_SUPPORT
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_COEX_PARAM_CMD_OPCODE,sizeof(bt_coexist_cfg),bt_coexist_cfg},
#endif /* BT_COEX_SUPPORT */
#if defined(IBRT_RELAY_ENABLED)
    {BTDRV_CONFIG_ACTIVE,HCI_DBG_SET_TWS_RELAY_SETTING_CMD_OPCODE,sizeof(relay_param),(uint8_t *)&relay_param},
#endif
};

#if (defined(__RF_APB_RESTORE_SUPPORT__) && defined(BT_LOG_POWEROFF))
//demo code
const uint16_t rf_init_tbl_apb_rel[][2] =
{
    {0x0001, 0x0601},    //timing_t1
    {0x0009, 0x4456},    //precharge time
    {0x000A, 0x0C06},    //bt_timing_r1=3
    {0x000F, 0x0000},    //pa pwd
    {0x0011, 0x4000},
    {0x0013, 0x0000},    //capbank d
};

const uint8_t rf_init_tbl_apb[] =
{
    0x06, //reg_number
    0x01,0x00,0x01,0x06,
    0x09,0x00,0x56,0x44,
    0x0A,0x00,0x06,0x0C,
    0x0F,0x00,0x00,0x00,
    0x11,0x00,0x00,0x40,
    0x13,0x00,0x00,0x00,
};

static void btdrv_hci_config_apb_rf_restore(void)
{
    hal_psc_rf_inf_enable_auto_power_down();

    bt_drv_rf_inf_enable_auto_power_down(true);

    btdrv_send_cmd(HCI_DBG_SET_POWEROFF_BACKUP_RF_REG_CMD_OPCODE, sizeof(rf_init_tbl_apb),(const uint8_t *)&rf_init_tbl_apb);
    btdrv_delay(1);
}
#endif

#define BT_CMU_26M_READY_TIMEOUT_US    (HAL_CMU_OSC_STABLE_TIME + HAL_CMU_X4_LOCKED_TIMEOUT_US)
#define BT_CMU_OSC_READY_TIMEOUT_US    (HAL_CMU_OSC_STABLE_TIME + HAL_CMU_X4_LOCKED_TIMEOUT_US + 100)

static void btdrv_hci_init_sleep_wakeup_param(void)
{
#ifdef BT_LOG_POWEROFF
    uint16_t wait_26m_cnt = LPU_TIMER_US(BT_CMU_26M_READY_TIMEOUT_US);
    uint16_t twosc_cnt = wait_26m_cnt + 16;
    uint16_t twext_cnt = wait_26m_cnt + 16;
#else
   uint16_t wait_26m_cnt = LPU_TIMER_US(BT_CMU_26M_READY_TIMEOUT_US);
   uint16_t twosc_cnt = wait_26m_cnt + 10;
   uint16_t twext_cnt = wait_26m_cnt + 10;
#endif

    struct hci_dbg_set_sleep_para_cmd sleep_wakeup_param;
    sleep_wakeup_param.twrm = twosc_cnt; //no used
    sleep_wakeup_param.twosc = twosc_cnt;
    sleep_wakeup_param.twext = twext_cnt;
    sleep_wakeup_param.rwip_prog_delay = IP_PROG_DELAY_DFT;
    sleep_wakeup_param.clk_corr = 2;
    sleep_wakeup_param.wait_26m_cnt_us = wait_26m_cnt;
    sleep_wakeup_param.slp_cfg = 0;
    sleep_wakeup_param.reserved = 0;//no used
    sleep_wakeup_param.poweroff_flag = BTC_LP_MODE;
    btdrv_send_cmd(HCI_DBG_SET_WAKEUP_TIME_CMD_OPCODE, sizeof(struct hci_dbg_set_sleep_para_cmd),(const uint8_t *)&sleep_wakeup_param);
    btdrv_delay(1);
    BT_DRV_TRACE(1, "%s,wait26m cycle=%d,twosc=%d",__func__, wait_26m_cnt, twosc_cnt);
}

void btdrv_hci_set_ble_rpl_tx_pwr_conv_tbl(void)
{
    struct dbg_set_ble_rpl_tx_pwr_conv_tbl_cmd ble_rpl_tx_pwr;
    memcpy(&ble_rpl_tx_pwr.rf_rpl_tx_pw_conv_tbl[0], &btdrv_txpwr_conv_tbl[0], 8);
    memcpy(&ble_rpl_tx_pwr.rf_ble_tx_pw_conv_tbl[0], &btdrv_ble_txpwr_conv_tbl[0], 8);
    btdrv_send_cmd(HCI_DBG_SET_BLE_PRL_TX_PWR_CONV_TBL_CMD_OPCODE, sizeof(struct dbg_set_ble_rpl_tx_pwr_conv_tbl_cmd),(const uint8_t *)&ble_rpl_tx_pwr);
    btdrv_delay(1);
}

#ifdef __BT_FAST_ACK_EN__

void btdrv_fa_syncword_phy_setting(uint8_t syncword_len)
{
    if (syncword_len == FA_SYNCWORD_32BIT)
    {
        //PHY using 32 bit FA
        BTDIGITAL_REG_SET_FIELD(BESMDM_FASTACK_TXEX_ADDR, 1, 29, 1);
        BTDIGITAL_REG_SET_FIELD(BESMDM_FASTACK_TXEX_ADDR, 1, 30, 1);
        besmdm_sync_parameter_4_pack(0x3, 0x2, 0x64, 0x32);
    }
    else if (syncword_len == FA_SYNCWORD_64BIT)
    {
        //PHY using 64 bit FA
        BTDIGITAL_REG_SET_FIELD(BESMDM_FASTACK_TXEX_ADDR, 1, 29, 0);
        BTDIGITAL_REG_SET_FIELD(BESMDM_FASTACK_TXEX_ADDR, 1, 30, 0);
        besmdm_sync_parameter_4_pack(0x3, 0xA, 0xC8, 0x64);
    }
}

void btdrv_fa_config_tx_gain(bool tx_gain_en, uint8_t tx_gain_idx)//false :disable tx gain
{
    if(tx_gain_en == true)
    {
        bt_bes_cntl3_reg_fa_txpwr_en_setf(1);
        bt_bes_cntl3_reg_fatxpwr_setf(tx_gain_idx);
    }
    else
    {
        bt_bes_cntl3_reg_fa_txpwr_en_setf(0);
    }
}

void btdrv_fa_config_rx_gain(bool rx_gain_en, uint8_t rx_gain_idx)//false: disable rx gain
{
    if(rx_gain_en == true)
    {
        bt_bes_cntl3_reg_fa_gain_en_setf(1);
        bt_bes_cntl3_reg_farxgain_setf(rx_gain_idx);
    }
    else
    {
        bt_bes_cntl3_reg_fa_gain_en_setf(0);
    }
}

void btdrv_fa_multi_mode0_enable(bool fa_multi_mode0_en)
{
    if(fa_multi_mode0_en)
    {
        bt_bes_cntl5_multifa_mode_0_setf(1);
        bt_bes_facntl1_reg_fa_rxwinsz_setf(0x66);
    }
    else
    {
        bt_bes_cntl5_multifa_mode_0_setf(0);
    }
}

void btdrv_fa_multi_mode1_enable(bool fa_multi_mode1_en, uint8_t fa_multi_tx_count)
{
    if(fa_multi_mode1_en)
    {
        bt_bes_cntl5_multifa_mode_1_setf(1);
        if(fa_multi_tx_count == 2)
        {
            bt_bes_cntl5_mode_1_fa_times_setf(2);
            bt_bes_facntl1_reg_fa_rxwinsz_setf(0x31);
        }

        if(fa_multi_tx_count == 3)
        {
            bt_bes_cntl5_mode_1_fa_times_setf(3);
            bt_bes_facntl1_reg_fa_rxwinsz_setf(0x5b);
        }
    }
    else
    {
        bt_bes_cntl5_multifa_mode_1_setf(0);
    }
}

void btdrv_fa_margin_timig_setting(uint8_t margin)
{
    bt_bes_cntl2_reg_cnt_pkt_us_setf((margin&0x1f));
    bt_trigreg_reg_cnt_pkt_us_h_setf((margin&0xe0)>>5);
}

void btdrv_fa_basic_config(btdrv_fa_basic_config_t* p_fa_basic_config)
{
    if(p_fa_basic_config != NULL)
    {
        //fa 2M phy
        if(p_fa_basic_config->fa_2m_mode)
        {
            bt_bes_cntl2_reg_fatxpwrupct_setf(FA_BW2M_TXPWRUP_TIMING);
            bt_bes_cntl2_reg_farxpwrupct_setf(FA_BW2M_RXPWRUP_TIMING);
            bt_bes_fa_tx_advance_enable_setf(1);
            bt_bes_fa_tx_advance_value_setf(6);
        }
        else
        {
            bt_bes_cntl2_reg_fatxpwrupct_setf(FA_TXPWRUP_TIMING);
            bt_bes_cntl2_reg_farxpwrupct_setf(FA_RXPWRUP_TIMING);
        }
        //fa 2M mode select
        bt_bes_facntl0_reg__2m_fa_mode_setf(p_fa_basic_config->fa_2m_mode);
        //fa phy setting
        btdrv_fa_syncword_phy_setting(p_fa_basic_config->syncword_len);

        //fa TX power gain set
        btdrv_fa_config_tx_gain(p_fa_basic_config->fa_tx_gain_en, p_fa_basic_config->fa_tx_gain_idx);
#ifdef __FIX_FA_RX_GAIN___
        //fix fa rx gain
        btdrv_fa_config_rx_gain(p_fa_basic_config->fa_rx_gain_en, p_fa_basic_config->fa_rx_gain_idx);
#endif
        //fa syncword len mode
        bt_bes_facntl0_reg_fasync_mode_setf(p_fa_basic_config->syncword_len);
        //fa win size
        bt_bes_facntl1_reg_fa_rxwinsz_setf(p_fa_basic_config->fa_rx_winsz);

        //only use E-Fsync for FA module

        //fa multi mode 0
        btdrv_fa_multi_mode0_enable(p_fa_basic_config->fa_multi_mode0_en);
        //fa multi mode 1
        if(p_fa_basic_config->fa_multi_mode1_en)
        {
            btdrv_fa_multi_mode1_enable(true, p_fa_basic_config->fa_multi_tx_count);
        }
        else
        {
            btdrv_fa_multi_mode1_enable(false,p_fa_basic_config->fa_multi_tx_count);
        }
    }

    btdrv_fa_margin_timig_setting(FA_CNT_PKT_US);
    ble_mtk_mhdt_0_pack_mic_pktlen_setf(MIC_PKTLEN_ENABLE);
    bt_bes_cntl3_reg_fec_comp_bit_setf(0x0);//for DM1
    ASSERT((bt_rf_timing[2] <= 0x28),"%s:BT Fast ack timing need adjust:0x%x",__func__,bt_rf_timing[2]);
}

void btdrv_fast_ack_config(void)
{
    btdrv_fa_basic_config_t fa_config;
    //fast ack config
#ifdef mHDT_SUPPORT
    fa_config.syncword_len = FA_SYNCWORD_32BIT;
    fa_config.fa_2m_mode = true;
#else
    fa_config.syncword_len = FA_SYNCWORD_64BIT;
    fa_config.fa_2m_mode = false;
#endif

    fa_config.fa_tx_gain_en = true;
    fa_config.fa_tx_gain_idx = FA_FIX_TX_GIAN_IDX;
    fa_config.fa_rx_winsz = FA_RX_WIN_SIZE;
#ifdef __FIX_FA_RX_GAIN___
    fa_config.fa_rx_gain_en = true;
    fa_config.fa_rx_gain_idx = FA_FIX_RX_GIAN_IDX;
#endif
    fa_config.fa_multi_mode0_en = false;
    fa_config.fa_multi_mode1_en = false;
    fa_config.fa_multi_tx_count = FA_MULTI_TX_COUNT;

    //setting
    btdrv_fa_basic_config(&fa_config);
}

void btdrv_ecc_config(void)
{
    btdrv_fast_ack_config();
    //no ECC
}
#endif //__BT_FAST_ACK_EN__

#ifdef __AFH_ASSESS__
void btdrv_afh_monitor_config(void)
{
    besmdm_reg_real_win_setf(3);
    bt_bes_enhpcm_cntl_afh_rxgain_setf(AFH_ASSESS_GAIN);
    bt_afh_monitor_win_spacing_setf(4);
    bt_afh_monitor_win_size_setf(60);
}

#endif //__AFH_ASSESS__

#if (BT_COEX_SUPPORT == 4) || (BT_COEX_SUPPORT == 5) || (BT_COEX_SUPPORT == 6)
static void btdrv_pta_set(bool enable, uint8_t abort_bt)
{
    bt_coexifcntl0_wlancoex_en_setf(enable);
    ble_coexifcntl0_wlancoex_en_setf(enable);
    bt_coexifcntl0_wlanrxmsk_setf(abort_bt);
    ble_coexifcntl0_wlanrxmsk_setf(abort_bt);
    bt_bes_cntl_set_reg_epta_enh_time(0x00);
    bt_bes_coex_set_active(1);
}
#endif

static void btdrv_digital_common_config(void)
{
    bt_bes_cntl0_reg_txpwr_index_dr_setf(0);
    bt_bes_cntl0_reg_rxgain_index_dr_setf(0);
    bt_bes_cntl10_sync_update_time_setf(0x14);
#ifdef __BT_FEC_DETECT__
    //enable fec error detect function to decrease error reception
    bt_bes_cntl_190_reg_fec_error_en_setf(1);
    //config reg_fec_error_thr=2, must equal to or bigger than 1
    bt_bes_cntl_190_reg_fec_error_thr_setf(BT_FEC_DETECT_THR);
#endif // __BT_FEC_DETECT__

#ifdef BT_LOG_POWEROFF
    hal_psc_bt_enable_auto_power_down();
#endif //BT_LOG_POWEROFF

#ifdef __AFH_ASSESS__
    btdrv_afh_monitor_config();
#endif
    bt_bes_cntl_15_reg_rfspi_mask_setf(1);
    bt_bes_cntl_15_bus_wait_dsb_setf(1);
#if (BT_COEX_SUPPORT == 4) || (BT_COEX_SUPPORT == 5) || (BT_COEX_SUPPORT == 6)
    btdrv_pta_set(true, PTA_NO_ABORT);
#endif
}

static void btdrv_ble_modem_config(void)
{
    BT_DRV_TRACE(1,"%s",__func__);
    //add BLE modem config here
}

static void btdrv_bt_modem_config(void)
{
    bool two_point_mode_flag = true;
    BT_DRV_TRACE(1,"%s",__func__);
    //add BT modem config here

    two_point_mode_flag = btdrv_get_two_point_mode_flag();
    if (two_point_mode_flag) {
        besmdm_tx_dfe_mode_dr_setf(0x0);
        besmdm_reg_tx_dfe_mode_ble_bw_4m_setf(0x2);
        besmdm_reg_tx_dfe_mode_ble_bw_2m_setf(0x2);
        besmdm_reg_tx_dfe_mode_ble_setf(0x2);
        besmdm_reg_tx_dfe_mode_edr_3m_bw_4m_setf(0x1);
        besmdm_reg_tx_dfe_mode_edr_3m_bw_2m_setf(0x1);
        besmdm_reg_tx_dfe_mode_edr_3m_setf(0x1);
        besmdm_reg_tx_dfe_mode_edr_2m_bw_4m_setf(0x1);
        besmdm_reg_tx_dfe_mode_edr_2m_bw_2m_setf(0x1);
        besmdm_reg_tx_dfe_mode_edr_2m_setf(0x1);
        besmdm_reg_tx_dfe_mode_br_bw_4m_setf(0x2);
        besmdm_reg_tx_dfe_mode_br_bw_2m_setf(0x2);
        besmdm_reg_tx_dfe_mode_br_setf(0x2);
    } else {
        besmdm_tx_dfe_mode_setf(0x1);
        besmdm_tx_dfe_mode_dr_setf(0x1);
    }

    besmdm_rx_iq_swap_setf(0x1);
    besmdm_adc_clk_48m_setf(0x1);
    besmdm_adc_clk_sel_bw_4m_setf(0x1);
    besmdm_adc_clk_sel_bw_2m_setf(0x1);
    besmdm_rx_adc_clock_rate_setf(0x0);
    besmdm_rx_rate_converter_pack(0x1, 0x400000);

    // [polar mode dac in amp]
    besmdm_reg_am_polar_mag_setf(0x4a8);
    // [edr timing delay]
    besmdm_reg_polar_am_chain_delay_setf(0x0);
    besmdm_digital_am_delay_setf(0x1);
    // [tx iqswap_polar]
    besmdm_reg_tx_iqswap_m_4__0_setf(0x1);
    besmdm_reg_tx_iqswap_m_3__0_setf(0x1);
    besmdm_reg_tx_iqswap_m_2__0_setf(0x1);
    besmdm_reg_tx_iqswap_m_1__0_setf(0x1);
    besmdm_reg_tx_iqswap_m_0__0_setf(0x1);

    besmdm_reg_tx_dfe_mode_edr_2m_setf(0x1);
    besmdm_reg_tx_dfe_mode_edr_2m_bw_2m_setf(0x1);
    besmdm_reg_tx_dfe_mode_edr_2m_bw_4m_setf(0x1);
    besmdm_reg_tx_dfe_mode_edr_3m_setf(0x1);
    besmdm_reg_tx_dfe_mode_edr_3m_bw_2m_setf(0x1);
    besmdm_reg_tx_dfe_mode_edr_3m_bw_4m_setf(0x1);

    besmdm_iqimb__2_en_setf(0x0);

    // iq imb dr 0
    besmdm_hdt_int_tx_iqimb_en_polar_setf(0x0);
    besmdm_hdt_int_tx_iqimb_en__2point_setf(0x0);

    besmdm_sync_parameter_1_pack(0x0, 0x0);
    besmdm_sync_parameter_2_pack(0x0, 0xA, 0xC8);
    besmdm_sync_parameter_3_pack(0x3, 0x3, 0x64);

    besmdm_par_th_ble_2m_setf(0x64);
    besmdm_sync_parameter_6_pack(0xA, 0xA);
    besmdm_par_th_bt_setf(0x03219064);
    besmdm_err_sum_max_th_setf(0x9091E);
    besmdm_rx_pwr_th_setf(0x0000);
    besmdm_rxpwr_th_bw_2m_setf(0x0000);
    besmdm_rxpwr_th_bw_4m_setf(0x0000);

    // RC in filter enable
    besmdm_rx_in_filter_en_setf(0x0);

    // EDR_SKY_ON
    besmdm_rx_dpsk_new_mode_en_pack(0x7F, 0x1);
    besmdm_dpsk_k_3_edr_3m_setf(0xC0);
    besmdm_dpsk_k_3_edr_3m_2_setf(0x40);

    // IQmis LMS on
    besmdm_iqmis_comp_en_setf(0x1);
    besmdm_iqmis_comp_setf(0x7);
    besmdm_iqmis_lms_on_3_pack(0xC8, 0x32);

    // valid position
    besmdm_osr__12_valib_posi_setf(0x4);

    // disable ECO logic
    besmdm_sync_pulse_sel_setf(0x0);
    besmdm_rxgfsk_rx_sto_en_setf(0x1);
    // BLE2M4M OSR12 enable
    besmdm_osr_12_ble_2m_setf(0x2);

    besmdm_modem_delay_setf(0x27012727);
    besmdm_rx_startup_delay_pack(0x80, 0x40, 0x9C, 0x4E);
    besmdm_bt_psd_filter_on_2_pack(0x38C, 0x314);
    besmdm_bt_psd_filter_on_3_pack(0x72, 0x2D7);
    besmdm_dpsk_syncoffset_edr_2m_setf(0x0);

    // adc 2m clk 96m
    besmdm_adc_clk_sel_bw_2m_setf(0x1);
    besmdm_edr_gfsk_dsg_nom_pack(0x1, 0x7, 0x59, 0x59);

    // bw4M
    besmdm_rc_step_bw_4m_setf(0x0);
    besmdm_rc_ch_step__4m_setf(0x0);
    besmdm_fsc_if_bw4m_pack(0x1000, 0x0);
    // bw2M
    besmdm_bw_2m_rc_step_setf(0x400000);
    besmdm_bw_2m_rc_ch_step_setf(0x0);
    besmdm_bw_2m_rc_if_value_setf(0x10000000);

    besmdm_dcc_remove_setf(0x257);
    besmdm_reg_sto_index_setf(0x5);

#ifdef __HW_AGC__
    besmdm_hw_agc_pwr_lock_pack(0x0, 0x0);
    besmdm_omega_lock_th_bt_setf(0x0);
    besmdm_omega_lock_th_ble_1m_setf(0x0);
    besmdm_omega_lock_th_ble_2m_setf(0x0);
    besmdm_k_ble_2m_setf(0x20);
    besmdm_omega_lock_th_bt_bw_2m_setf(0x0);
    besmdm_omega_lock_th_bt_bw_4m_setf(0x0);
    besmdm_omega_lock_th_ble_4m_setf(0x0);
    besmdm_k_ble_4m_setf(0x20);
    besmdm_hw_agc_k_ant_pack(0x20, 0x20);
    besmdm_hw_agc_cnt_lock_bt_ble1m_pack(0x1F, 0x1441D4);
    besmdm_hw_agc_cnt_lock_ble2m_blelr_pack(0x1F, 0x5E8240);
    besmdm_cnt_lock_th_bt_bw_2m_bw_4m_setf(0x04800330);
    besmdm_cnt_lock_th_bt_ble_4m_setf(0x450);
    besmdm_cnt_lock_th_ant_1m_pt_1_pt_2_setf(0x01E00180);
    besmdm_cnt_lock_th_ant_2m_pt_1_pt_2_setf(0x030002A0);
    besmdm_hwagc_rrc_gain_sel_setf(0x0);
    besmdm_dig_pdt_mag_th_setf(0x1000);
    besmdm_dig_pdt_rate_sel_setf(0x1);
#endif
    // hdt ifs adjust
    bes_reg_hdt_ifs_adjust_ifs_adjust1_setf(8);

    // CS Modem Config
#ifdef APB_RF_ACCESS
    hal_cmu_rf_access_set_apb_mode();
#endif
    besmdm_cs_rx_sync_dly_12m_setf(8);
    besmdm_cs_rx_sync_dly_dr_setf(1);
    besmdm_cs_pct_gain_setf(0x30);
    besmdm_cs_tx_data_switch_mode_setf(0);

    // CS Tx Polar
    // besmdm_cs_if_det_phase_dfe_setf(0x555);
    // besmdm_cs_if_det_phase_dfe_2m_setf(0x800);
    // besmdm_tx_dfe_mode_cs_setf(0x1B638000);
    // besmdm_tx_iq_swap_cs_setf(0x01122007);

    // CS Mac Config
    chsd_rdtime_set(0x2A2A2A2A);
    chsd_mode0txpwr1m_pack(/* mode0txpwrdn1mfine */ RF_CHSD_TX_PWR_DWN_FINE_DUR,
                           /* mode0txpwrdn1m */ RF_CHSD_TX_PWR_DWN_DUR,
                           /* mode0txpwrup1mfine */ RF_CHSD_TX_PWR_UP_FINE_DUR,
                           /* mode0txpwrup1m*/ RF_CHSD_TX_PWR_UP_DUR);

    chsd_mode0rxpwr1m_pack(/* mode0rxpwrdn1mfine */ RF_CHSD_RX_PWR_DWN_FINE_DUR,
                           /* mode0rxpwrdn1m */ RF_CHSD_RX_PWR_DWN_DUR,
                           /* mode0rxpwrup1mfine */ RF_CHSD_RX_PWR_UP_FINE_DUR,
                           /* mode0rxpwrup1m */ RF_CHSD_RX_PWR_UP_DUR);

    chsd_mode0cssyncdly1m_pack(/* mode0rxcssyncdly1mfine */ RF_CHSD_RX_CS_SYNC_DELAY_FINE,
                               /* mode0rxcssyncdly1m */ RF_CHSD_RX_CS_SYNC_DELAY,
                               /* mode0txcssyncdly1mfine */ RF_CHSD_TX_CS_SYNC_DELAY_FINE,
                               /* mode0txcssyncdly1m */ RF_CHSD_TX_CS_SYNC_DELAY);

    chsd_mode0tonedly1m_pack(/* mode0rxtonedly1mfine */ RF_CHSD_RX_TONE_DELAY_FINE,
                             /* mode0rxtonedly1m */ RF_CHSD_RX_TONE_DELAY,
                             /* mode0txtonedly1mfine */ RF_CHSD_TX_TONE_DELAY_FINE,
                             /* mode0txtonedly1m */ RF_CHSD_TX_TONE_DELAY);

    chsd_mode0txpwr2m_pack(/* mode0txpwrdn2mfine */ 0,
                           /* mode0txpwrdn2m */ RF_CHSD_TX_PWR_DWN2M_DUR,
                           /* mode0txpwrup2mfine */ 0,
                           /* mode0txpwrup2m*/ RF_CHSD_TX_PWR_UP_DUR);

    chsd_mode0rxpwr2m_pack(/* mode0rxpwrdn2mfine */ 0,
                           /* mode0rxpwrdn2m */ RF_CHSD_RX_PWR_DWN_DUR,
                           /* mode0rxpwrup2mfine */ 0,
                           /* mode0rxpwrup2m */ RF_CHSD_RX_PWR_UP_DUR);

    chsd_mode0cssyncdly2m_pack(/* mode0rxcssyncdly2mfine */ RF_CHSD_RX_CS_SYNC2M_DELAY_FINE,
                               /* mode0rxcssyncdly2m */ RF_CHSD_RX_CS_SYNC2M_DELAY,
                               /* mode0txcssyncdly2mfine */ RF_CHSD_TX_CS_SYNC2M_DELAY_FINE,
                               /* mode0txcssyncdly2m */ RF_CHSD_TX_CS_SYNC2M_DELAY);

    chsd_mode0tonedly2m_pack(/* mode0rxtonedly2mfine */ RF_CHSD_RX_TONE_DELAY_FINE,
                             /* mode0rxtonedly2m */ RF_CHSD_RX_TONE_DELAY,
                             /* mode0txtonedly2mfine */ RF_CHSD_TX_TONE_DELAY_FINE,
                             /* mode0txtonedly2m */ RF_CHSD_TX_TONE_DELAY);

    chsd_mode1txpwr1m_pack(/* mode1txpwrdn1mfine */ RF_CHSD_TX_PWR_DWN_FINE_DUR,
                           /* mode1txpwrdn1m */ RF_CHSD_TX_PWR_DWN_DUR,
                           /* mode1txpwrup1mfine */ RF_CHSD_TX_PWR_UP_FINE_DUR,
                           /* mode1txpwrup1m */ RF_CHSD_TX_PWR_UP_DUR);
    chsd_mode1rxpwr1m_pack(/* mode1rxpwrdn1mfine */ RF_CHSD_RX_PWR_DWN_FINE_DUR,
                           /* mode1rxpwrdn1m */ RF_CHSD_RX_PWR_DWN_DUR,
                           /* mode1rxpwrup1mfine */ RF_CHSD_RX_PWR_UP_FINE_DUR,
                           /* mode1rxpwrup1m */ RF_CHSD_RX_PWR_UP_DUR);
    chsd_mode1cssyncdly1m_pack(/* mode1rxcssyncdly1mfine */ RF_CHSD_RX_CS_SYNC_DELAY_FINE,
                               /* mode1rxcssyncdly1m */ RF_CHSD_RX_CS_SYNC_DELAY,
                               /* mode1txcssyncdly1mfine */ RF_CHSD_TX_CS_SYNC_DELAY_FINE,
                               /* mode1txcssyncdly1m */ RF_CHSD_TX_CS_SYNC_DELAY);

    chsd_mode1txpwr2m_pack(/* mode1txpwrdn2mfine */ 0,
                           /* mode1txpwrdn2m */ RF_CHSD_TX_PWR_DWN2M_DUR,
                           /* mode1txpwrup2mfine */ 0,
                           /* mode1txpwrup2m */ RF_CHSD_TX_PWR_UP_DUR);
    chsd_mode1rxpwr2m_pack(/* mode1rxpwrdn2mfine */ 0,
                           /* mode1rxpwrdn2m */ RF_CHSD_RX_PWR_DWN_DUR,
                           /* mode1rxpwrup2mfine */ 0,
                           /* mode1rxpwrup2m */ RF_CHSD_RX_PWR_UP_DUR);
    chsd_mode1cssyncdly2m_pack(/* mode1rxcssyncdly2mfine */ RF_CHSD_RX_CS_SYNC2M_DELAY_FINE,
                               /* mode1rxcssyncdly2m */ RF_CHSD_RX_CS_SYNC2M_DELAY,
                               /* mode1txcssyncdly2mfine */ RF_CHSD_TX_CS_SYNC2M_DELAY_FINE,
                               /* mode1txcssyncdly2m */ RF_CHSD_TX_CS_SYNC2M_DELAY);

    chsd_mode2txpwr_pack(/* mode2txpwrdnfine */ 0,
                         /* mode2txpwrdn */ RF_CHSD_TX_PWR_DWN_DUR,
                         /* mode2txpwrupfine */ 0,
                         /* mode2txpwrup */ RF_CHSD_TX_PWR_UP_DUR);
    chsd_mode2rxpwr_pack(/* mode2rxpwrdnfine */ 0,
                         /* mode2rxpwrdn */ RF_CHSD_RX_PWR_DWN_DUR,
                         /* mode2rxpwrupfine */ 0,
                         /* mode2rxpwrup */ RF_CHSD_RX_PWR_UP_DUR);
    chsd_mode2tonedly_pack(/* mode2rxtonedlyfine */ RF_CHSD_RX_TONE_DELAY_FINE,
                           /* mode2rxtonedly */ RF_CHSD_RX_TONE_DELAY,
                           /* mode2txtonedlyfine */ RF_CHSD_TX_TONE_DELAY_FINE,
                           /* mode2txtonedly */ RF_CHSD_TX_TONE_DELAY);

#ifdef BLE_PLL_LOCK
    besmdm_reg_tx_startupdel_ble_pll_lock_setf(1);
    //le 1M
    bes_ble_pll_lock_1m_rxpwrup_0_fast_setf(BLE_PLL_LOCK_RXPWRUP_1M);
    bes_ble_pll_lock_1m_txpwrup_0_fast_setf(BLE_PLL_LOCK_TXPWRUP_1M);
    bes_ble_pll_lock_1m_txpwrdn_0_fast_setf(BLE_PLL_LOCK_TXPWRDN_1M);
    //le 2M
    bes_ble_pll_lock_2m_rxpwrup_1_fast_setf(BLE_PLL_LOCK_RXPWRUP_2M);
    bes_ble_pll_lock_2m_txpwrup_1_fast_setf(BLE_PLL_LOCK_TXPWRUP_2M);
    bes_ble_pll_lock_2m_txpwrdn_1_fast_setf(BLE_PLL_LOCK_TXPWRDN_2M);
    //le coded 125k
    bes_ble_pll_lock_s8_rxpwrup_2_fast_setf(BLE_PLL_LOCK_RXPWRUP_S8);
    bes_ble_pll_lock_s8_txpwrup_2_fast_setf(BLE_PLL_LOCK_TXPWRUP_S8);
    bes_ble_pll_lock_s8_txpwrdn_2_fast_setf(BLE_PLL_LOCK_TXPWRDN_S8);
    //le coded 500k
    bes_ble_pll_lock_s2_rxpwrup_3_fast_setf(BLE_PLL_LOCK_RXPWRUP_S2);
    bes_ble_pll_lock_s2_txpwrup_3_fast_setf(BLE_PLL_LOCK_TXPWRUP_S2);
    bes_ble_pll_lock_s2_txpwrdn_3_fast_setf(BLE_PLL_LOCK_TXPWRDN_S2);
#endif
}

bool CFG_APB_RFINF = false;
void bes_1702_vco_workaround(void)
{
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();

    if (metal_id == HAL_CHIP_METAL_ID_0) {
#ifdef BT_RF_VCO_WORKROUND_AHB
        CFG_APB_RFINF = true;
        // rf interface use apb mode
        hal_cmu_rf_access_set_apb_mode();
        cmu_reg_setreg_hclk_mode_setf(0x1);
        cmu_reg_setreg_hclk_en_setf(0x1);
        bes_nosync_afh_cfg_rx_trig_cnt_setf(0x3);
        bes_nosync_afh_cfg_tx_trig_cnt_setf(0x3);
        bt_bes_cntl0_reg_setreg_rxneg_en_setf(0x1);
        bt_bes_cntl0_reg_setreg_rxpos_en_setf(0x1);
        bt_bes_cntl0_reg_setreg_txneg_en_setf(0x1);
        bt_bes_cntl0_reg_setreg_txpos_en_setf(0x1);

        // rx on 0x96, 0x212 rx off 0x96, 0x212
        bt_aon_inf_cntl13_rx_trig__9__12_addr_setf(0x400C0258);
        bt_aon_inf_cnlt16_rx_trig__9_data_setf(0x212);
        bt_aon_inf_cnlt17_rx_trig_12_data_setf(0x212);
        // rx on 0x118a, 0x407F rx off 0x118A, 0x4000
        bes_aon_inf_cntl2_rx_trig__10__13_addr_setf(0x400D0628);
        bes_aon_inf_cntl8_rx_trig_10_data_setf(0x407F);
        bes_aon_inf_cntl10_rx_trig_13_data_setf(0x4000);
        // rx on 0x96, 0x12 rx off 0x96, 0x212
        bes_aon_spi_cntl3_rx_trig__11__14_addr_setf(0x400C0258);
        bes_aon_inf_cntl9_rx_trig_11_data_setf(0x12);
        bes_aon_inf_cntl11_rx_trig_14_data_setf(0x212);
        // tx on 0x1244, 0x6FF4 tx off 0x1244, 0x6F54
        bt_aon_inf_cntl12_tx_trig__2__5_addr_setf(0x400D0910);
        bt_aon_inf_cntl14_tx_trig__2_data_setf(0x6FF4);
        bt_aon_inf_cntl15_tx_trig__5_data_setf(0x6F54);
        // tx on 0x125E, 0x1FF tx off 0x125E, 0x1FD
        bes_aon_inf_cntl0_tx_trig__3__6_addr_setf(0x400D0978);
        bes_aon_inf_cntl4_tx_pos_3_data_setf(0x1FF);
        bes_aon_inf_cntl6_tx_trig_6_data_setf(0x1FD);

        bes_nosync_afh_cfg_rxfreq_trig_en_setf(0x1);
        bes_nosync_afh_cfg_txfreq_trig_en_setf(0x1);
#endif
    }
}

#ifdef mHDT_SUPPORT
static void btdrv_mhdt_config(void)
{
    BT_DRV_TRACE(1,"%s",__func__);
    //add MDHT config here

    btdrv_hdt_4m_txpathdly_pack(0x1, 0xC, 0x2A, 0x8);
    btdrv_hdt_4m_rxpathdly_pack(0x0, 0x37, 0x0);
    btdrv_hdt_2m_txpathdly_pack(0xC, 0x2A, 0x8);
    btdrv_hdt_2m_rxpathdly_pack(0x0, 0x37, 0x0);
    ble_mtk_mhdt_0_pack(0x0, 0x0, 0x0, MIC_PKTLEN_ENABLE, 0x1, 0x1, 0x1, 0x0, 0x2A, 0x0C);
    ble_mtk_hdtbw_pack(0x1, 0x8, 0x37, 0x0);

    BTDIGITAL_REG(BT_DIAGCNTL_ADDR) = 0x9797;//import for mHDT 6/8 phy
}
#endif

#ifdef __ANT_DRIVER_SUPPORT__
static void btdrv_ant_config(void)
{
    BT_DRV_TRACE(1,"%s",__func__);
    //add ANT config here
}
#endif

bool btdrv_is_ecc_enable(void)
{
    bool ret = false;

    return ret;
}

#ifdef __BT_DEBUG_TPORTS__
void bt_drv_bt_tport_type_config(void)
{
    uint32_t tport_type = 0xb1b1;

    tport_type = TPORT_TYPE;

    BTDIGITAL_REG(IP_DIAGCNTL_ADDR) = tport_type;

    BT_DRV_TRACE(1,"BT_DRV: tport type=0x%x",tport_type);
}
#endif

#ifdef BT_LOG_POWEROFF
const uint32_t reg_and_val_array[] ={
    //format:reg_address,reg_value
    //e.g 0x6d040c70,0xFE000000
};

const uint32_t reg_array[] ={
    //format:reg_address
    //e.g 0x6d040c70,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_M_0_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_M_1_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_M_2_ADDR,
    BESMDM_BW2M_RC_IF_VALUE_ADDR,
    BESMDM_BT_PSD_FILTER_ON_2_ADDR,
    BESMDM_FSC_IF_BW4M_ADDR,
    BESMDM_BW2M_RC_STEP_ADDR,
    BESMDM_RC_STEP_BW4M_ADDR,
    BESMDM_BW2M_RC_CH_STEP_ADDR,
    BESMDM_RC_CH_STEP__4M_ADDR,
    BESMDM_RX_ADC_ADDR,
    BESMDM_EDR_SKY_ON_ADDR,
    BESMDM_FASTACK_TXEX_ADDR,
    BESMDM_RX_IQ_SWAP_ADDR,
    BESMDM_RX_RATE_CONVERTER_ADDR,
    BESMDM_IQMCNTL_ADDR_CT_ADDR,
    BESMDM_BT_PSD_FILTER_ON_3_ADDR,
    BESMDM_EDR_GFSK_DSG_NOM_ADDR,
    BESMDM_IQIMB2_ADDR,
    BESMDM_DFE_MODE_PACKAGE_ADDR,
    BESMDM_AM_PM_DELAY_TIME_ADDR,
    BESMDM_REG_TX_IQSWAP_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_H_0_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_H_1_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_H_2_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_L_0_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_L_1_ADDR,
    BESMDM_REG_DIG_GAIN_EDR_SCALE_L_2_ADDR,
    BESMDM_REG_DPA_SEL_ADDR,
    BESMDM_TX_DFE_MODE_CS_ADDR,
    BESMDM_TX_IQ_SWAP_CS_ADDR,
    BESMDM_REG_TX_DCCOMP2_H_ADDR,
    BESMDM_REG_TX_DCCOMP_ADDR,
    BESMDM_DIG_PDT_MAG_TH_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_H_0_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_H_1_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_H_2_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_M_0_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_M_1_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_M_2_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_L_0_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_L_1_ADDR,
    BESMDM_REG_DIG_GAIN_BLE_SCALE_L_2_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_H_0_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_H_1_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_H_2_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_M_0_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_M_1_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_M_2_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_L_0_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_L_1_ADDR,
    BESMDM_REG_DIG_GAIN_GFSK_SCALE_L_2_ADDR,
    BESMDM_TX_DFE_MODE_ADDR,
    BESMDM_REG_REAL_WIN_ADDR,
#ifdef REDUCE_EDGE_CHL_TXPWR
    BESMDM_REG_SPTST_FLAG_ADDR,
    BESMDM_REG_DIG_GAIN_POLAR_EDGE_CHL_0_ADDR,
    BESMDM_REG_DIG_GAIN_POLAR_EDGE_CHL_1_ADDR,
    BESMDM_REG_DIG_GAIN_POLAR_EDGE_CHL_2_ADDR,
#endif
    BESMDM_ADC_CLK_ADDR,
#ifdef BT_RF_VCO_WORKROUND_AHB
    BES_NOSYNC_AFH_CFG_ADDR,
    BT_AON_INF_CNTL13_ADDR,
    BT_AON_INF_CNLT16_ADDR,
    BT_AON_INF_CNLT17_ADDR,
    BES_AON_INF_CNTL2_ADDR,
    BES_AON_INF_CNTL8_ADDR,
    BES_AON_INF_CNTL10_ADDR,
    BES_AON_SPI_CNTL3_ADDR,
    BES_AON_INF_CNTL9_ADDR,
    BES_AON_INF_CNTL11_ADDR,
    BT_AON_INF_CNTL12_ADDR,
    BT_AON_INF_CNTL14_ADDR,
    BT_AON_INF_CNTL15_ADDR,
    BES_NOSYNC_AFH_CFG_ADDR,
#endif
    BT_BES_CNTL0_ADDR,
    BT_BES_CNTL10_ADDR,
    CMU_BT_SYSTEM_CLK_MODE_ADDR,
    CMU_BT_SYSTEM_CLK_EN_ADDR,
    BT_CAP_SEL_ADDR,
    BT_BES_TOG_CNTL_ADDR,
    EM_BASE_ADDR,
    BESMDM_DPSK_K3_EDR3M_ADDR,
    BESMDM_SYNC_PARAMETER_9_ADDR,
    BESMDM_CS_RX_SYNC_DLY_ADDR,
    CHSD_CHSDCNTL_ADDR,
    CHSD_RD_TIME_ADDR,
    CHSD_MODE0TXPWR1M_ADDR,
    CHSD_MODE0RXPWR1M_ADDR,
    CHSD_MODE0CSSYNCDLY1M_ADDR,
    CHSD_MODE0TONEDLY1M_ADDR,
    CHSD_MODE1TXPWR1M_ADDR,
    CHSD_MODE1RXPWR1M_ADDR,
    CHSD_MODE1CSSYNCDLY1M_ADDR,
    CHSD_MODE2TXPWR_ADDR,
    CHSD_MODE2RXPWR_ADDR,
    CHSD_MODE2TONEDLY_ADDR,
    CHSD_MODE0TXPWR2M_ADDR,
    CHSD_MODE0RXPWR2M_ADDR,
    CHSD_MODE0CSSYNCDLY2M_ADDR,
    CHSD_MODE0TONEDLY2M_ADDR,
    CHSD_MODE1TXPWR2M_ADDR,
    CHSD_MODE1RXPWR2M_ADDR,
    CHSD_MODE1CSSYNCDLY2M_ADDR,
    BT_DIAGCNTL_ADDR,//import for mHDT 6/8 phy
    BT_FA_TX_ADVANCE_ADDR,
    BES_BLE_PLL_LOCK_1M_ADDR,
    BES_BLE_PLL_LOCK_2M_ADDR,
    BES_BLE_PLL_LOCK_S8_ADDR,
    BES_BLE_PLL_LOCK_S2_ADDR,
    VTOR_REG_ADDR,
#if (BT_COEX_SUPPORT == 4) || (BT_COEX_SUPPORT == 5) || (BT_COEX_SUPPORT == 6)
    BT_COEXIFCNTL0_ADDR,
    BLE_COEXIFCNTL0_ADDR,
    BT_BES_REG_EPTA_ENH_TIME,
#endif
    // modem sync parameter / demod chain restore
    BESMDM_SYNC_PARAMETER_1_ADDR,
    BESMDM_SYNC_PARAMETER_2_ADDR,
    BESMDM_SYNC_PARAMETER_3_ADDR,
    BESMDM_SYNC_PARAMETER_5_ADDR,
    BESMDM_SYNC_PARAMETER_6_ADDR,
    BESMDM_SYNC_PARAMETER_7_ADDR,
    BESMDM_SYNC_PARAMETER_8_ADDR,
    BESMDM_SYNC_PARAMETER_10_ADDR,
    BESMDM_SYNC_PARAMETER_11_ADDR,
    BESMDM_RC_IN_FILTER_ENABLE_ADDR,
    BESMDM_RX_DPSK_NEW_MODE_EN_ADDR,
    BESMDM_IQMIS_LMS_ON_1_ADDR,
    BESMDM_IQMIS_LMS_ON_2_ADDR,
    BESMDM_IQMIS_LMS_ON_3_ADDR,
    BESMDM_VALID_POSITION_ADDR,
    BESMDM_RXGFSK_RX_STO_ADDR,
    BESMDM_INT_OSR12_BLE2M_ADDR,
    BESMDM_MODEM_DELAY_ADDR,
    BESMDM_RX_STARTUP_DELAY_ADDR,
    BESMDM_DCC_REMOVE_ADDR,
    BESMDM_REG_STO_INDEX_ADDR,
    BES_REG_HDT_IFS_ADJUST_ADDR,
    BESMDM_CS_PCT_GAIN_ADDR,
    BESMDM_CS_TX_DATA_SWITCH_ADDR,
    BT_BES_CNTL15_ADDR,
#ifdef __BT_FAST_ACK_EN__
    BESMDM_SYNC_PARAMETER_4_ADDR,
    BT_BES_CNTL2_ADDR,
    BT_BES_CNTL3_ADDR,
    BT_BES_CNTL5_ADDR,
    BT_BES_FACNTL0_ADDR,
    BT_BES_FACNTL1_ADDR,
    BT_TRIGREG_ADDR,
#endif
#ifdef mHDT_SUPPORT
    BT_HDT_4M_TXPATHDLY_ADDR,
    BT_HDT_4M_RXPATHDLY_ADDR,
    BT_HDT_2M_TXPATHDLY_ADDR,
    BT_HDT_2M_RXPATHDLY_ADDR,
    BLE_MTK_MHDT_0_ADDR,
    BLE_MTK_HDTBW_ADDR,
#endif
#ifdef __HW_AGC__
    BESMDM_HW_AGC_PWR_LOCK_ADDR,
    BESMDM_HW_AGC_OMEGA_LOCK_BT_ADDR,
    BESMDM_HW_AGC_OMEGA_LOCK_BLE1M_ADDR,
    BESMDM_HW_AGC_OMEGA_LOCK_BLE2M_ADDR,
    BESMDM_HW_AGC_K_BLE2M_ADDR,
    BESMDM_HW_AGC_OMEGA_LOCK_BT_BW2M_ADDR,
    BESMDM_HW_AGC_OMEGA_LOCK_BW4M_ADDR,
    BESMDM_HW_AGC_OMEGA_LOCK_BLE4M_ADDR,
    BESMDM_HW_AGC_K_BLE4M_ADDR,
    BESMDM_HW_AGC_K_ANT_ADDR,
    BESMDM_HW_AGC_CNT_LOCK_BT_BLE1M_ADDR,
    BESMDM_HW_AGC_CNT_LOCK_BLE2M_BLELR_ADDR,
    BESMDM_HW_AGC_CNT_LOCK_BW2M_BW4M_ADDR,
    BESMDM_HW_AGC_CNT_LOCK_BT_BLE4M_ADDR,
    BESMDM_HW_AGC_CNT_LOCK_ANT1M_ADDR,
    BESMDM_HW_AGC_CNT_LOCK_ANT2M_ADDR,
    BESMDM_HW_AGC_RRC_GAIN_ADDR,
#endif
    BT_BES_CNTL_190_ADDR,
};

/*
*   @brief: set_poweron_reg_param
*   @note:  1. configure poweroff_flag and reg_num by yourself when the mode is CONFIGURE_MODE.
*           2. reg_num_per_page have to be less than or equal to BKP_MAX_REG_NUM_PER_BLK when BACKUP_MODE,
*              less than or equal to CFG_MAX_REG_NUM_PER_BLK when CONFIGURE_MODE
*/
struct hci_dbg_set_poweron_reg_cmd set_poweron_reg_param = {
    .mode = BACKUP_MODE,
    .flush_tbl_flag = 1,
    .poweroff_flag = 1,
    .reg_num_per_page = 30,
    .reg_total_num = 0,
};

void btdrv_hci_set_poweron_reg(void)
{
    uint8_t buff[251];
    uint32_t buff_length = 0;
    uint8_t hci_send_loop = 0;
    uint8_t reg_num_per_page = set_poweron_reg_param.reg_num_per_page;
    uint8_t reg_page_total_num = 0;
    //initial the current reg_num for current HCI
    uint8_t reg_num_cur_cmd = 0;
    uint8_t reg_page_cur_index = 0;
    uint32_t *reg_array_ptr = NULL;
    // Prevent flush_tbl_flag from being altered by the previous call
    set_poweron_reg_param.flush_tbl_flag = 1;
    buff[0] = set_poweron_reg_param.poweroff_flag;
    buff[1] = set_poweron_reg_param.mode;
    buff[2] = set_poweron_reg_param.flush_tbl_flag;
    buff[3] = reg_num_per_page;
    buff[4] = reg_page_cur_index;
    buff[5] = set_poweron_reg_param.reg_total_num;
    if(set_poweron_reg_param.mode == CONFIGURE_MODE)
    {
        uint32_t reg_and_val_array_length;
        //#ifdef CHIP_BEST1503
        if((set_poweron_reg_param.reg_total_num<=CFG_MAX_REG_NUM_PER_BLK) && (reg_num_per_page>set_poweron_reg_param.reg_total_num))
        {
            reg_num_per_page = set_poweron_reg_param.reg_total_num;
            buff[3] = reg_num_per_page;
        }
        //#endif
        set_poweron_reg_param.reg_and_val = reg_and_val_array;
        reg_page_total_num = ( set_poweron_reg_param.reg_total_num + reg_num_per_page - 1) / reg_num_per_page;
        reg_and_val_array_length = sizeof(reg_and_val_array);
        uint32_t check_num = reg_and_val_array_length/8;
        //compare reg_and_val_array with reg_total_num
        if(check_num != set_poweron_reg_param.reg_total_num)
        {
            ASSERT(0, "BT_DRV:ERROR invalid relationship between reg_and_val_array and reg_total_num");
        }
        //check if reg_and_val_array is valid
        if(reg_and_val_array_length%8 != 0)
        {
            ASSERT(0, "BT_DRV:ERROR reg_and_val_array is invalid ");
        }
        //check if reg_num_per_page is valid
        if( (set_poweron_reg_param.reg_num_per_page>CFG_MAX_REG_NUM_PER_BLK) || \
            ((!(set_poweron_reg_param.reg_num_per_page>0)) && (set_poweron_reg_param.reg_total_num>0)) )
        {
            ASSERT(0, "BT_DRV:ERROR reg_num_per_page is invalid for CONFIGURE_MODE");
        }
    }
    else if(set_poweron_reg_param.mode == BACKUP_MODE)
    {
        set_poweron_reg_param.reg_and_val = reg_array;
        set_poweron_reg_param.reg_total_num = sizeof(reg_array)/4;
        // #ifdef CHIP_BEST1503
        if((set_poweron_reg_param.reg_total_num<=BKP_MAX_REG_NUM_PER_BLK) && (reg_num_per_page>set_poweron_reg_param.reg_total_num))
        {
            reg_num_per_page = set_poweron_reg_param.reg_total_num;
            buff[3] = reg_num_per_page;
        }
        //#endif
        buff[5] = set_poweron_reg_param.reg_total_num;
        reg_page_total_num = ( set_poweron_reg_param.reg_total_num + reg_num_per_page - 1) / reg_num_per_page;
        //check if reg_num_per_page is valid
        if( (reg_num_per_page>BKP_MAX_REG_NUM_PER_BLK) || \
            ((!(reg_num_per_page>0)) && (set_poweron_reg_param.reg_total_num>0)) )
        {
            ASSERT(0, "BT_DRV:ERROR reg_num_per_page is invalid for BACKUP_MODE");
        }
    }
    reg_array_ptr = (uint32_t *)set_poweron_reg_param.reg_and_val;
    hci_send_loop = (reg_page_total_num>0)?(reg_page_total_num-1):0;
    do
    {
        buff[4] = reg_page_cur_index;
        //update the reg_num_cur_cmd and reg_array_ptr
        if(reg_page_cur_index < (reg_page_total_num-1))
        {
            reg_num_cur_cmd = reg_num_per_page;
            if(set_poweron_reg_param.mode == CONFIGURE_MODE)
            {
                reg_array_ptr = (uint32_t *)set_poweron_reg_param.reg_and_val+reg_page_cur_index*(reg_num_per_page*2);
            }
            else if(set_poweron_reg_param.mode == BACKUP_MODE)
            {
                reg_array_ptr = (uint32_t *)set_poweron_reg_param.reg_and_val+reg_page_cur_index*reg_num_per_page;
            }
        }
        else if(reg_page_cur_index==(reg_page_total_num-1))
        {
            reg_num_cur_cmd = set_poweron_reg_param.reg_total_num - reg_page_cur_index*reg_num_per_page;
            if(set_poweron_reg_param.mode == CONFIGURE_MODE)
            {
                reg_array_ptr = (uint32_t *)set_poweron_reg_param.reg_and_val+reg_page_cur_index*(reg_num_per_page*2);
            }
            else if(set_poweron_reg_param.mode == BACKUP_MODE)
            {
                reg_array_ptr = (uint32_t *)set_poweron_reg_param.reg_and_val+reg_page_cur_index*reg_num_per_page;
            }
        }
        else
        {
            break;
        }
        if(set_poweron_reg_param.mode == CONFIGURE_MODE)
        {
            buff_length = reg_num_cur_cmd*8;
        }
        else if(set_poweron_reg_param.mode == BACKUP_MODE)
        {
            buff_length = reg_num_cur_cmd*4;
        }
        memcpy(&buff[6],(uint8_t *)(reg_array_ptr),buff_length);
        btdrv_send_cmd(HCI_DBG_SET_POWERON_REG_CMD_OPCODE, buff_length+6,(const uint8_t *)&buff);
        btdrv_delay(2);
        reg_page_cur_index++;
        set_poweron_reg_param.flush_tbl_flag = 0;
        buff[2] = set_poweron_reg_param.flush_tbl_flag;
    } while (hci_send_loop--);
}
#endif

void btdrv_config_end(void)
{
#ifdef BT_ACTIVE_OUTPUT
    hal_iomux_set_bt_active_out();
#endif

#ifdef __BT_POWER_SAVE__
    cmu_en_ant_master_gclk_setf(0);
    cmu_en_sle_master_gclk_setf(0);
    //disable timer/wdt/bus monitor clk
    cmu_reg_setreg_timer_mode_setf(1);
    cmu_reg_setreg_wdt_mode_setf(1);
    cmu_bt_system_clk_clr_wdt_setf(1);
    cmu_bt_system_clk_clr_timer_setf(1);
    cmu_en_uart_gclk_setf(0);
    cmu_en_uart_hclk_setf(0);
    //cmu_en_cpudump_hclk_setf(0);

    //btc 24m only if no channel sounding
    cmu_sel_sys_oscx_2_setf(0);
    cmu_sel_sys_div_2_setf(0);
#endif

}

#ifdef MIXING_HWAGC_ENABLE
RF_MIXING_AGC_JP_BASE_TAG BLE_MIXING_AGC_JP_BASE_TBL=
{
    .rf_bw_jp2_base = -65,
    .rf_bw_jp1_base = -70,
    .rf_bw_jp0_base = -75,
};

RF_MIXING_AGC_JP_OFFSET_TAG BLE_MIXING_AGC_JP_OFFSET_TBL=
{
    .rf_bw4M_jp_offset = 10,
    .rf_bw2M_jp_offset = 5,
    .rf_bw1M_jp_offset = 0,
};

RF_MIXING_AGC_JP_TARGET_GAIN_IDX_TAG BLE_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL=
{
    .rf_bw_jp3_target_gain_idx = 3,
    .rf_bw_jp2_target_gain_idx = 2,
    .rf_bw_jp1_target_gain_idx = 1,
    .rf_bw_jp0_target_gain_idx = 0,
};

RF_MIXING_AGC_JP_BASE_TAG BT_MIXING_AGC_JP_BASE_TBL=
{
    .rf_bw_jp2_base = -65,
    .rf_bw_jp1_base = -70,
    .rf_bw_jp0_base = -75,
};

RF_MIXING_AGC_JP_OFFSET_TAG BT_MIXING_AGC_JP_OFFSET_TBL=
{
    .rf_bw4M_jp_offset = 10,
    .rf_bw2M_jp_offset = 5,
    .rf_bw1M_jp_offset = 0,
};

RF_MIXING_AGC_JP_TARGET_GAIN_IDX_TAG BT_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL=
{
    .rf_bw_jp3_target_gain_idx = 3,
    .rf_bw_jp2_target_gain_idx = 2,
    .rf_bw_jp1_target_gain_idx = 1,
    .rf_bw_jp0_target_gain_idx = 0,
};

RF_MIXING_AGC_JP_BASE_TAG FA_MIXING_AGC_JP_BASE_TBL=
{
    .rf_bw_jp2_base = -65,
    .rf_bw_jp1_base = -70,
    .rf_bw_jp0_base = -75,
};

RF_MIXING_AGC_JP_OFFSET_TAG FA_MIXING_AGC_JP_OFFSET_TBL=
{
    .rf_bw4M_jp_offset = 10,
    .rf_bw2M_jp_offset = 5,
    .rf_bw1M_jp_offset = 0,
};

RF_MIXING_AGC_JP_TARGET_GAIN_IDX_TAG FA_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL=
{
    .rf_bw_jp3_target_gain_idx = 3,
    .rf_bw_jp2_target_gain_idx = 2,
    .rf_bw_jp1_target_gain_idx = 1,
    .rf_bw_jp0_target_gain_idx = 0,
};


void btdrv_hci_set_mixing_agc_for_hwagc(void)
{
    uint8_t buff[251];
    uint8_t buff_length=0;
    uint8_t header_length = 0;


    struct hci_dbg_mixing_agc_for_hwagc_cmd set_dbg_mixing_agc_for_hwagc=
    {
        .all_cntl = 0,
        .bt_cntl = 0,
        .ble_cntl = 0,
        .ant_cntl = 0,
        .ant_scan_rxgain = 0,
        .ant_search_rxgain = 0,
        .ant_adv_rxgain = 0,
        .fa_bw1m_rxgain = 1,
        .fa_bw2m_rxgain = 1,
        .fa_bw4m_rxgain = 1,
        .length = 0,//leave it zero for initialization
        // .params =NULL,
    };

    {
        uint8_t all_cntl = 0;
        SETB(all_cntl, RF_ALL_MIXING_AGC_GAIN_CNTL, RF_MIXING_AGC_ENABLE);//opend

        //select loop calculate
        {
            SETB(all_cntl, RF_LOOP_CAL_MIXING_AGC_GAIN_CNTL, RF_MIXING_AGC_ENABLE);
        }

        //enable FA
        {
            SETB(all_cntl, RF_FA_MIXING_AGC_GAIN_CNTL, RF_MIXING_AGC_ENABLE);
        }

        //enable BT
        {
            SETB(all_cntl, RF_BT_MIXING_AGC_GAIN_CNTL, RF_MIXING_AGC_ENABLE);
            set_dbg_mixing_agc_for_hwagc.bt_cntl = RF_MIXING_AGC_ENABLE;
        }

        //enable BLE
        {
            SETB(all_cntl, RF_BLE_MIXING_AGC_GAIN_CNTL, RF_MIXING_AGC_ENABLE);

            uint16_t ble_cntl = 0;
            {
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_CON_CNTL, RF_MIXING_AGC_ENABLE);
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_BIS_CNTL, RF_MIXING_AGC_ENABLE);
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_CIS_CNTL, RF_MIXING_AGC_ENABLE);
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_SYNC_CNTL, RF_MIXING_AGC_ENABLE);
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_TESTMODE_CNTL, RF_MIXING_AGC_ENABLE);
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_SCAN_CNTL, RF_MIXING_AGC_ENABLE);
                SETB(ble_cntl, MIXING_AGC_BLE_LINK_TYPE_CH_SCAN_CNTL, RF_MIXING_AGC_ENABLE);
            }
            set_dbg_mixing_agc_for_hwagc.ble_cntl = ble_cntl;
        }

        //enable ANT
        {
            SETB(all_cntl, RF_ANT_MIXING_AGC_GAIN_CNTL, RF_MIXING_AGC_ENABLE);
        }

        set_dbg_mixing_agc_for_hwagc.all_cntl = all_cntl;
    }


    buff[0] = set_dbg_mixing_agc_for_hwagc.all_cntl;
    buff[1] = set_dbg_mixing_agc_for_hwagc.bt_cntl & 0xff ;// bt_cntl LSB
    buff[2] = (set_dbg_mixing_agc_for_hwagc.bt_cntl >> 8) & 0xff ;// bt_cntl MSB
    buff[3] = set_dbg_mixing_agc_for_hwagc.ble_cntl & 0xff ;// ble_cntl LSB
    buff[4] = (set_dbg_mixing_agc_for_hwagc.ble_cntl >> 8) & 0xff ;// ble_cntl MSB
    buff[5] = set_dbg_mixing_agc_for_hwagc.ant_cntl;
    buff[6] = set_dbg_mixing_agc_for_hwagc.ant_scan_rxgain;
    buff[7] = set_dbg_mixing_agc_for_hwagc.ant_search_rxgain;
    buff[8] = set_dbg_mixing_agc_for_hwagc.ant_adv_rxgain;
    buff[9] = set_dbg_mixing_agc_for_hwagc.fa_bw1m_rxgain;
    buff[10] = set_dbg_mixing_agc_for_hwagc.fa_bw2m_rxgain;
    buff[11] = set_dbg_mixing_agc_for_hwagc.fa_bw4m_rxgain;
    buff[12] = set_dbg_mixing_agc_for_hwagc.length;
    header_length = 13;
    buff_length = header_length;

    do
    {
        uint8_t mem_length = 0;

        //BT jump base
        mem_length = sizeof(BT_MIXING_AGC_JP_BASE_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&BT_MIXING_AGC_JP_BASE_TBL),mem_length);
        buff_length += mem_length;
        //BLE jump base
        mem_length = sizeof(BLE_MIXING_AGC_JP_BASE_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&BLE_MIXING_AGC_JP_BASE_TBL),mem_length);
        buff_length += mem_length;
        //FA jump base
        mem_length = sizeof(FA_MIXING_AGC_JP_BASE_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&FA_MIXING_AGC_JP_BASE_TBL),mem_length);
        buff_length += mem_length;

        //BT jump offset
        mem_length = sizeof(BT_MIXING_AGC_JP_OFFSET_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&BT_MIXING_AGC_JP_OFFSET_TBL),mem_length);
        buff_length += mem_length;
        //BLE jump offset
        mem_length = sizeof(BLE_MIXING_AGC_JP_OFFSET_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&BLE_MIXING_AGC_JP_OFFSET_TBL),mem_length);
        buff_length += mem_length;
        //FA jump offset
        mem_length = sizeof(FA_MIXING_AGC_JP_OFFSET_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&FA_MIXING_AGC_JP_OFFSET_TBL),mem_length);
        buff_length += mem_length;

        //BT jump target gain
        mem_length = sizeof(BT_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&BT_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL),mem_length);
        buff_length += mem_length;
        //BLE jump target gain
        mem_length = sizeof(BLE_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&BLE_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL),mem_length);
        buff_length += mem_length;
        //FA jump target gain
        mem_length = sizeof(FA_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL);
        memcpy(&buff[buff_length],(uint8_t *)(&FA_MIXING_AGC_JP_TARGET_GAIN_IDX_TBL),mem_length);
        buff_length += mem_length;

        set_dbg_mixing_agc_for_hwagc.length = buff_length-header_length;
        buff[header_length-1] = set_dbg_mixing_agc_for_hwagc.length;
        btdrv_send_cmd(HCI_DBG_MIXING_AGC_FOR_HWAGC_CMD_OPCODE, buff_length,(const uint8_t *)&buff);
        btdrv_delay(5);
    } while (false);
}
#endif

void btdrv_hciprocess(void)
{
    BT_DRV_TRACE(1,"%s", __func__);

    for(uint8_t i=0; i<sizeof(btdrv_cfg_tbl)/sizeof(btdrv_cfg_tbl[0]); i++){
        //BT other config
        if(btdrv_cfg_tbl[i].is_act == BTDRV_CONFIG_ACTIVE){
            btdrv_send_cmd(btdrv_cfg_tbl[i].opcode,btdrv_cfg_tbl[i].parlen,btdrv_cfg_tbl[i].param);
#ifdef NORMAL_TEST_MODE_SWITCH
            btdrv_delay(20);
#else
            btdrv_delay(1);
#endif
        }
    }

    btdrv_hci_init_sleep_wakeup_param();
    btdrv_hci_set_ble_rpl_tx_pwr_conv_tbl();
#ifdef __BESTRX_SUPPORT__
    btdrv_bestrx_config_init();
#endif

#ifdef MIXING_HWAGC_ENABLE
    btdrv_hci_set_mixing_agc_for_hwagc();
#endif

#ifdef BT_LOG_POWEROFF
    btdrv_hci_set_poweron_reg();
#ifdef __RF_APB_RESTORE_SUPPORT__
    btdrv_hci_config_apb_rf_restore();
#endif // __RF_APB_RESTORE_SUPPORT__
#endif // BT_LOG_POWEROFF
#ifdef __BT_DEBUG_TPORTS__
    //cfg tport GPIO
    uint32_t tport_gpio_cfg = TPORT_GPIO_CONFIG;
    btdrv_write_memory(_32_Bit, CFG_GPIO_BASE_ADDR, (uint8_t *)&tport_gpio_cfg, sizeof(uint32_t));
#endif
}

void btdrv_digital_init(void)
{
    BT_DRV_TRACE(1,"%s", __func__);

    btdrv_digital_common_config();

    btdrv_bt_modem_config();

    btdrv_ble_modem_config();
#ifdef __BT_FAST_ACK_EN__
    btdrv_ecc_config();
#endif //__BT_FAST_ACK_EN__

#ifdef mHDT_SUPPORT
    btdrv_mhdt_config();
#endif //mHDT_SUPPORT

#ifdef __ANT_DRIVER_SUPPORT__
    btdrv_ant_config();
#endif //__ANT_DRIVER_SUPPORT__

    btdrv_config_end();
}
