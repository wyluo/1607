/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifndef __RPC_BTH_DSP_H__
#define __RPC_BTH_DSP_H__

#include "rpc_common.h"

#ifdef __cplusplus
extern "C" {
#endif

#define RPC_BTH_DSP_TASK_CMD_TO_ADD(cmdCode,                            \
                                    cmd_code_str,                   \
                                    cmd_transmit_handler,   \
                                    cmd_received_handler,                         \
                                    cmd_wait_rsp_timeout_ms,                \
                                    cmd_wait_rsp_timeout_handle,    \
                                    cmd_rsp_received_handle,                 \
                                    cmd_transmit_done_handler)   \
                                    static const rpc_cmd_inst_t cmdCode##task##_entry  \
                                    __attribute__((used, section(".rpc_bth_dsp_cmd_table"))) =     \
                                    {(cmdCode),       \
                                    (cmd_code_str),                         \
                                    (cmd_transmit_handler),         \
                                    (cmd_received_handler),                               \
                                    (cmd_wait_rsp_timeout_ms),                      \
                                    (cmd_wait_rsp_timeout_handle),  \
                                    (cmd_rsp_received_handle),               \
                                    (cmd_transmit_done_handler)};

typedef enum {
    // bth<--> dsp demo cmd
    BTH_DSP_TASK_CMD_RSP                        = 0x01,
    BTH_DSP_TASK_CMD_DEMO_REQ_RSP               = 0x02,
    BTH_DSP_TASK_CMD_DEMO_REQ_NO_RSP            = 0x03,

    BTH_DSP_TASK_CMD_SMF_NO_RSP                 = 0x08,
    BTH_DSP_TASK_CMD_SMF_RSP                    = 0x09,

    BTH_DSP_TASK_CMD_HA_INIT_NO_RSP             = 0x0a,
    BTH_DSP_TASK_CMD_HA_DEINIT_NO_RSP           = 0x0b,
    BTH_DSP_TASK_CMD_HA_CAPTURE_NO_RSP          = 0x0c,
    BTH_DSP_TASK_CMD_HA_PLAYBACK_NO_RSP         = 0x0d,

    // ANC ASSIST BTH <--> HIFI
    BTH_DSP_TASK_CMD_ANC_ASSIST_RSP             = 0x0f,
    BTH_DSP_TASK_CMD_ANC_ASSIST_NO_RSP          = 0x10,
#if 0
#if !defined(APP_RPC_MCU_SENSOR_EN)
    MCU_BTH_M55_TASK_CMD_ESHELL_TRANSMIT_DATA   = 0x14,
    MCU_TO_BTH_TASK_CMD_BT_IF_COMM              = 0x15,
    BTH_TO_MCU_TASK_CMD_BT_IF_COMM              = 0x16,
    BTH_CORE_ALIVE_POLL_CMD                     = 0x17,
    BTH_TASK_CMD_STACK_READY_IND                = 0x18,
#endif
#endif

    // MCPP BTH <--> HIFI
    BTH_DSP_TASK_CMD_MCPP_RSP                   = 0x19,
    BTH_DSP_TASK_CMD_MCPP_NO_RSP                = 0x1a,

    // MCX BTH <--> HIFI
    BTH_DSP_TASK_CMD_MCX_RSP                   = 0x49,
    BTH_DSP_TASK_CMD_MCX_NO_RSP                = 0x4a,

    BTH_DSP_TASK_CMD_DISABLE_DSP                = 0x1b,
    BTH_DSP_TASK_CMD_AXI_SYSFREQ_REQ            = 0x1c,
#if 0
#if defined(A2DP_DECODER_CROSS_CORE_USE_HIFI) || defined(A2DP_ENCODER_CROSS_CORE_USE_HIFI)
    CROSS_CORE_TASK_CMD_A2DP_INIT_WAITING_RSP   = 0x1d,
    CROSS_CORE_TASK_CMD_A2DP_DEINIT_WAITING_RSP = 0x1f,

    // bth to off-bth core, no waiting but keep the a2dp encoded data buffer
    CROSS_CORE_TASK_CMD_A2DP_FEED_ENCODED_DATA_PACKET = 0x20,

    // off-bth core to bth after copying data to local buffer
    CROSS_CORE_TASK_CMD_A2DP_ACK_FED_ENCODED_DATA_PACKET = 0x21,

    // off-bth core to bth after decoding the data, no waiting but keep the
    // pcm data buffer
    CROSS_CORE_TASK_CMD_A2DP_FEED_PCM_DATA_PACKET = 0x22,

    // bth to off-bth core after consuming the pcm data to codec dma
    CROSS_CORE_TASK_CMD_A2DP_ACK_FED_PCM_DATA_PACKET = 0x23,

    CROSS_CORE_TASK_CMD_A2DP_RETRIGGER_REQ_NO_RSP = 0x24,

    CROSS_CORE_TASK_CMD_A2DP_REMOVE_SPECIFIC_FRAME = 0x25,

    CROSS_CORE_TASK_CMD_A2DP_BOOST_FREQ_REQ = 0x26,

    CROSS_CORE_TASK_CMD_A2DP_BOOST_FREQ_DONE = 0x27,

    CROSS_CORE_TASK_CMD_A2DP_SCALABLE_SBM_TO_OFF_BTH = 0x28,

    CROSS_CORE_TASK_CMD_A2DP_SCALABLE_SBM_TO_BTH = 0x29,

    CROSS_CORE_TASK_CMD_A2DP_SCALABLE_SBM_STATUS = 0x30,
#endif
    CROSS_CORE_TASK_CMD_A2DP_SET_TRIGGERED_STATE = 0x31,
#ifdef GAF_ENCODER_CROSS_CORE_USE_HIFI
    CROSS_CORE_TASK_CMD_GAF_ENCODE_INIT_WAITING_RSP = 0x32,
    CROSS_CORE_TASK_CMD_GAF_ENCODE_DEINIT_WAITING_RSP = 0x33,

    // core to off core (M55), no waiting but keep the gaf audio pcm data buffer
    CROSS_CORE_TASK_CMD_GAF_ENCODE_FEED_PCM_DATA_PACKET = 0x34,

    // M55 ack feed pcm data to core cpu after copying data to local buffer
    CROSS_CORE_TASK_CMD_GAF_ACK_ENCODE_FEED_PCM_DATA_PACKET = 0x35,

    // ask to mcu core to retriggle audio media
    CROSS_CORE_TASK_CMD_GAF_RETRIGGER_REQ_NO_RSP = 0x36,

    // m55 feed encoded data to mcu after encoding the pcm data, no waiting
    CROSS_CORE_TASK_CMD_GAF_FEED_ENCODED_DATA_TO_CORE = 0x37,

    // mcu core ack M55 about encoding the pcm data
    CROSS_CORE_TASK_CMD_GAF_ACK_FEED_ENCODED_DATA_TO_CORE = 0x38,

    // m55 ack feed pcm data to core cpu after copying data to local buffer, when m55 not open.
    CROSS_CORE_TASK_CMD_GAF_ACK_FEED_PCM_DATA_SUCCEED = 0x39,

#endif

#ifdef GAF_DECODER_CROSS_CORE_USE_HIFI
    // mcu core ask m55 to decoder init, has waiting rsp
    CROSS_CORE_INSTANT_CMD_GAF_DECODE_INIT_WAITING_RSP = 0x40,

    // mcu core ask m55 to decoder deinit, has waiting rsp
    CROSS_CORE_TASK_CMD_GAF_DECODE_DEINIT_WAITING_RSP = 0x41,

    // core to off core (M55), no waiting but keep the gaf audio emcoded data buffer
    CROSS_CORE_TASK_CMD_GAF_DECODE_FEED_ENCODED_DATA_PACKET = 0x42,
    // bth core to m55 after copying data to local buffer
    CROSS_CORE_TASK_CMD_GAF_DECODE_ACK_FEED_ENCODED_DATA_PACKET = 0x43,

    // ask to mcu core to retrigger audio media
    CROSS_CORE_TASK_CMD_GAF_DECODE_RETRIGGER_REQ_NO_RSP = 0x44,

    // m55 core to bth after decoding the data, no waiting but keep the pcm data buffer
    CROSS_CORE_TASK_CMD_GAF_DECODE_FEED_PCM_DATA_PACKET = 0x45,

    // bth to m55 core after consuming the pcm data to codec dma
    CROSS_CORE_TASK_CMD_GAF_DECODE_ACK_FED_PCM_DATA_PACKET = 0x46,

    // mcu ask to remove specfic frame
    CROSS_CORE_TASK_CMD_GAF_DECODE_REMOVE_SPECIFIC_FRAME = 0x47,

    // m55 send decoder init rsp signal to bth
    CROSS_CORE_INSTANT_CMD_GAF_DECODE_INIT_RSP_TO_CORE = 0x48,
#endif
#endif
    BTH_DSP_TASK_CMD_QTY = CROSS_CORE_CMD_END,
} RPC_BTH_DSP_CMD_CODE_E;

int32_t rpc_bth_dsp_send_cmd(uint16_t cmdcode, const uint8_t *p_buff, uint16_t length);
void rpc_bth_dsp_fetch_txcmd(uint16_t cmd_code, uint8_t *buffer, uint16_t *length, uint16_t threshold);
int32_t rpc_bth_dsp_send_data_no_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length);
int32_t rpc_bth_dsp_send_data_wait_rsp(uint16_t cmdcode, uint8_t *p_buff, uint16_t length);
int32_t rpc_bth_dsp_send_cmd_rsp(uint16_t rsp_code, uint8_t *p_buff, uint16_t length);

void rpc_bth_dsp_rx_queue_data_process_handler(void);

unsigned int bth_dsp_data_received(const void* data, unsigned int len);
void bth_dsp_data_tx_done(const void* data, unsigned int len);
void bth_dsp_core_open(void);

void rpc_bth_dsp_ctx_init(void);
void rpc_bth_dsp_ctx_deinit(void);

bool rpc_bth_dsp_ctx_inited(void);

uint16_t rpc_get_tx_queue_length(void);

typedef void (*app_dsp_hifi_init_done_callback)(void);
void app_dsp_hifi_register_init_done_callback(app_dsp_hifi_init_done_callback cb);
#ifdef __cplusplus
}
#endif
#endif
