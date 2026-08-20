/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __BTHCI_FACTORY_H__
#define __BTHCI_FACTORY_H__

#ifdef __cplusplus
extern "C" {
#endif

#define bt_mp_start 0x01
#define bt_hci_reset 0x02
#define bt_bdr_tx_signal 0x03
#define bt_set_bdr_power 0x04
#define bt_edr_tx_signal 0x05
#define bt_set_edr_power 0x06
#define bt_le_transmitter_test 0x07
#define bt_le_test_end 0x08
#define bt_bdr_rx_signal 0x09
#define bt_stop_rx_signal 0x10
#define bt_edr_rx_signal 0x11
#define bt_le_receiver_test 0x12
#define bt_enter_signal_mode 0x13
#define bt_scan 0x14
#define bt_read_reg 0x15
#define bt_write_reg 0x16
#define bt_ble_nosignal_start 0x17
#define bt_ble_nosignal_stop 0x18
#define bt_save_bdr_power 0x19
#define bt_save_edr_power 0x1a
#define bt_set_power_cali_flag 0x1b
#define bt_get_bdr_power_cali 0x1c
#define bt_get_edr_power_cali 0x1d
#define bt_set_bt_addr 0x1e
#define bt_get_bt_addr 0x1f
#define bt_set_ble_addr 0x20
#define bt_get_ble_addr 0x21
#define bt_reboot_mcu 0x22

enum bt_power_sel {
    BDR_POWER = 0,
    EDR_POWER,
};

enum bt_power_save_mode {
    BT_POWER_SAVE_TO_LINUX = 0,
    BT_POWER_SAVE_TO_EFUSE,
    BT_POWER_SAVE_TO_FLASH,
};

struct factory_head_t {
    uint16_t magic;
    uint16_t version;
    uint32_t crc;
};

struct factory_data_t {
    uint32_t iQ_offset;
    uint16_t freq_cal;
    /**
     * index 0-2
     * 11n ch1, 11n ch7, 11n ch13
     */
    uint16_t tx_power_ch[3];

    /**
     * freq_cal_flags 0 - chip not calibrated
     * freq_cal_flags 1 - chip has been calibrated
     */
    uint8_t freq_cal_flags;

    /**
     * tx_power_type 0 - save bgn 1,7,13 power
     * tx_power_type 1 - save bgn 1-13 power
     * tx_power_type 0xff - not calibration
     */
    uint8_t tx_power_type;
    uint16_t temperature;

    /**
     * 11n
     * 0   36~40:1    44~48:2    52~56:3    60~64;
     * 4   100~104:5    108~112:6    116~120;
     * 7   124~128:8    132~136:9    140~144
     * 10    149~153; 11   157~161:12   165~169
     */
    uint16_t tx_power_ch_5G[13];
    /**
     * 0- it means that power not calib
     * 1- it means that power have clibrated
     */
    uint16_t tx_power_flags_5G;


    uint32_t bt_tx_power[4];
    /* The temperature after 5G clibrating. */
    uint16_t temperature_5G;
};

struct factory_calib_t {
    struct factory_head_t head;
    struct factory_data_t data;
};


/* fatory power & freq cali save status code */
enum factory_cali_status {
    FACTORY_SAVE_SUCCESS                = 0,
    FACTORY_SAVE_FILE_NOT_EXIST         = 1,
    FACTORY_SAVE_MODE_ERR               = 2,
    FACTORY_SAVE_CH_ERR                 = 3,
    FACTORY_SAVE_POWER_ERR              = 4,
    FACTORY_SAVE_FREQ_ERR               = 5,
    FACTORY_SAVE_EFUSE_CALIED           = 6,
    FACTORY_SAVE_WRITE_ERR              = 7,
    FACTORY_GET_CALIB_FROM_EFUSE_ERR    = 8,
    FACTORY_GET_FREQ_FROM_EFUSE_ERR     = 9,
    FACTORY_GET_POWER_FROM_EFUSE_ERR    = 10,
    FACTORY_GET_POWER_FROM_FLASH_ERR    = 11,
    FACTORY_GET_FREQ_FROM_FLASH_ERR     = 12,
    FACTORY_SET_POWER_CALI_FLAG_ERR     = 13,
    FACTORY_SET_FREQ_CALI_FLAG_ERR      = 14,
    FACTORY_SAVE_READ_ERR               = 15,
    FACTORY_GET_INPUT_NULL_POINTER      = 16,
    FACTORY_FACTORY_TXT_CREATE_FAIL     = 17,
    /* add new here, and numbered sequentially */
};

bool bthci_ble_nosig_is_start(void);
int16_t hci_get_vendor_cmd_frame_len(uint8_t *buff, uint16_t len);
int bthci_vendor_frame_process(uint8_t vendor_cmd, uint8_t *tx_buf, uint16_t* len);
int bthci_print_factory_event(const uint8_t *buf, uint32_t len);

#if defined(USE_CALIB_DATA)
#ifdef USE_CALIB_DATA_FROM_EFUSE
void bthci_config_power_cali_from_efuse(void);
void bthci_config_freq_calib_from_efuse(void);
#elif defined(USE_CALIB_DATA_FROM_FLASH)
void bthci_config_power_cali_from_flash(void);
void bthci_config_freq_calib_from_flash(void);
#elif defined(USE_CALIB_DATA_FROM_LINUX)
void bthci_config_factory_cali_from_linux(void);
#endif
#endif /* USE_CALIB_DATA */

uint8_t* bthci_factory_get_bt_address(void);
uint8_t* bthci_factory_get_ble_address(void);

#ifdef __cplusplus
}
#endif

#endif