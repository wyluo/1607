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
#ifndef __HAL_I2S_H__
#define __HAL_I2S_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"
#include "hal_aud.h"
#include "hal_cmu.h"

enum HAL_I2S_MODE_T {
    HAL_I2S_MODE_NULL,
    HAL_I2S_MODE_MASTER,
    HAL_I2S_MODE_SLAVE,
};

enum HAL_I2S_SYNC_TYPE_T {
    HAL_I2S_SYNC_TYPE_NONE,
    HAL_I2S_SYNC_TYPE_BT,
    HAL_I2S_SYNC_TYPE_GPIO,
    HAL_I2S_SYNC_TYPE_WIFI,
};

enum HAL_I2S_FIFO_STATUS_T {
    // Rx FIFO reaches threshold
    HAL_I2S_FIFO_RX_DATA_AVAIL  = (1 << 0),
    // Rx FIFO overflow or underflow
    HAL_I2S_FIFO_RX_ERR         = (1 << 1),
    // Tx FIFO reaches threshold
    HAL_I2S_FIFO_TX_EMPTY       = (1 << 4),
    // Tx FIFO overflow or underflow
    HAL_I2S_FIFO_TX_ERR         = (1 << 5),
};

enum HAL_I2S_WS_TRIG_T {
    HAL_I2S_WS_TRIG_NONE,
    HAL_I2S_WS_TRIG_ANY,
    HAL_I2S_WS_TRIG_RX,
    HAL_I2S_WS_TRIG_TX,

    HAL_I2S_WS_TRIG_QTY,
};

enum HAL_I2S_SCLK_CAP_T {
    HAL_I2S_SCLK_CAP_NONE,
    HAL_I2S_SCLK_CAP_DMA,
    HAL_I2S_SCLK_CAP_CODEC,
    HAL_I2S_SCLK_CAP_GPIO,

    HAL_I2S_SCLK_CAP_QTY,
};

enum HAL_I2S_EXTERNAL_MCLK_FREQ_T {
    HAL_I2S_MCLK_1P032M  = 1032000,
    HAL_I2S_MCLK_1P536M  = 1536000,
    HAL_I2S_MCLK_3P072M  = 3072000,
    HAL_I2S_MCLK_6P144M  = 6144000,
    HAL_I2S_MCLK_12P288M = 12288000,
    HAL_I2S_MCLK_24P576M = 24576000,
};

struct HAL_I2S_CONFIG_T {
    bool use_dma;
    bool chan_sep_buf;
    bool sync_start;
    uint8_t cycles;
    uint8_t bits;
    uint8_t channel_num;
    enum AUD_CHANNEL_MAP_T channel_map;
    uint32_t sample_rate;
    uint32_t ext_mclk_freq;
};

int hal_i2s_open(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream, enum HAL_I2S_MODE_T mode);
int hal_i2s_close(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream);
int hal_i2s_start_stream(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream);
int hal_i2s_stop_stream(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream);
int hal_i2s_setup_stream(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream, const struct HAL_I2S_CONFIG_T *cfg);
int hal_i2s_send(enum HAL_I2S_ID_T id, const uint8_t *value, uint32_t value_len);
uint8_t hal_i2s_recv(enum HAL_I2S_ID_T id, uint8_t *value, uint32_t value_len);

enum HAL_I2S_FIFO_STATUS_T hal_i2s_get_fifo_status(enum HAL_I2S_ID_T id);
int hal_i2s_clear_fifo_error_status(enum HAL_I2S_ID_T id);

void hal_i2s_resample_enable(enum HAL_I2S_ID_T id);
void hal_i2s_resample_disable(enum HAL_I2S_ID_T id);

void hal_i2s_enable_delay(enum HAL_I2S_ID_T id);
void hal_i2s_disable_delay(enum HAL_I2S_ID_T id);
void hal_i2s_enable(enum HAL_I2S_ID_T id);

void hal_i2s_ws_codec_enable(enum HAL_I2S_ID_T id);
void hal_i2s_ws_codec_disable(enum HAL_I2S_ID_T id);

int hal_i2s_set_codec_trig_master_clock(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream, bool enable);
int hal_i2s_set_ws_trig_codec(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream, enum HAL_I2S_WS_TRIG_T type);
int hal_i2s_set_sclk_cnt_cap(enum HAL_I2S_ID_T id, enum AUD_STREAM_T stream, enum HAL_I2S_SCLK_CAP_T type);
uint32_t hal_i2s_get_sclk_cnt(enum HAL_I2S_ID_T id);

void hal_i2s_tx_sync_enable(enum HAL_I2S_ID_T id, enum HAL_I2S_SYNC_TYPE_T type);
void hal_i2s_tx_sync_disable(enum HAL_I2S_ID_T id);
void hal_i2s_rx_sync_enable(enum HAL_I2S_ID_T id, enum HAL_I2S_SYNC_TYPE_T type);
void hal_i2s_rx_sync_disable(enum HAL_I2S_ID_T id);
void hal_i2s_clk_sync_enable(enum HAL_I2S_ID_T id, enum HAL_I2S_SYNC_TYPE_T type);
void hal_i2s_clk_sync_disable(enum HAL_I2S_ID_T id);
void hal_i2s_event_config(enum HAL_I2S_ID_T id, uint32_t event);
void hal_i2s_tsf_event_config(enum HAL_I2S_ID_T id, uint32_t tsf_event);
void hal_i2s_trig_route_config(enum HAL_I2S_ID_T id, uint32_t route);

//================================================================================
// I2S Packet Mode
//================================================================================
int hal_i2s_packet_open(void);
int hal_i2s_packet_close(void);
int hal_i2s_start_transfer(void);
int hal_i2s_stop_transfer(void);

#ifdef __cplusplus
}
#endif

#endif
