/***************************************************************************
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
 ***************************************************************************/
#ifndef __APP_CROSS_CORE_H__
#define __APP_CROSS_CORE_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "mcu_cross_core.h"
enum CROSS_CORE_IRQ_HDLR_ID_T {
    CROSS_CORE_IRQ_HDLR_ID_0,
    CROSS_CORE_IRQ_HDLR_ID_1,

    CROSS_CORE_IRQ_HDLR_ID_QTY
};

typedef enum{
    MCU_BTH_M55_TASK_CMD_ESHELL_TRANSMIT_DATA   = 0x14,
    MCU_TO_BTH_TASK_CMD_BT_IF_COMM              = 0x15,
    BTH_TO_MCU_TASK_CMD_BT_IF_COMM              = 0x16,
    BTH_CORE_ALIVE_POLL_CMD                     = 0x17,
    BTH_TASK_CMD_STACK_READY_IND                = 0x18,
} MCU_SENSOR_CMD_E;

typedef enum {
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

    CROSS_CORE_TASK_CMD_A2DP_SET_TRIGGERED_STATE = 0x31,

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

    // mcu core ask m55 to decoder init, has waiting rsp
#ifdef GAF_DECODER_CROSS_CORE_USE_M55
    CROSS_CORE_INSTANT_CMD_GAF_DECODE_INIT_WAITING_RSP = 0x140,
#else
    CROSS_CORE_INSTANT_CMD_GAF_DECODE_INIT_WAITING_RSP = 0x40,
#endif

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
#ifdef GAF_DECODER_CROSS_CORE_USE_M55
    CROSS_CORE_INSTANT_CMD_GAF_DECODE_INIT_RSP_TO_CORE = 0x148,
#else
    CROSS_CORE_INSTANT_CMD_GAF_DECODE_INIT_RSP_TO_CORE = 0x48,
#endif

#if defined(A2DP_LHDC_ON) || defined(A2DP_LHDCV5_ON) //LHDC_DSP_LIC_CHECK
    CROSS_CORE_TASK_CMD_LHDC_FED_DATA_PACKET = 0x49,
#endif

#ifdef GAF_DECODER_CROSS_CORE_USE_M55
    CROSS_CORE_INSTANT_CMD_GAF_ENCODE_DATA_NOTIFY = 0x150,

    CROSS_CORE_INSTANT_CMD_GAF_DECODE_DATA_NOTIFY = 0x151,

    CROSS_CORE_INSTANT_CMD_GAF_OPEN_BTC_INTERSYS2 = 0x152,
#else
    CROSS_CORE_INSTANT_CMD_GAF_ENCODE_DATA_NOTIFY = 0x50,

    CROSS_CORE_INSTANT_CMD_GAF_DECODE_DATA_NOTIFY = 0x51,
#endif
    CROSS_CORE_CMD_END,
} CROSS_CORE_CMD_CODE_E;

typedef unsigned int (*cross_core_rx_irq_handler_t)(const void*, unsigned int);
typedef void (*cross_core_tx_done_irq_handler_t)(const void*, unsigned int);

int app_cross_core_send(APP_CROSS_CORE_E core, const void *data, unsigned int len);

void app_cross_core_register_tx_done_irq_handler(APP_CROSS_CORE_E core, \
                                                enum CROSS_CORE_IRQ_HDLR_ID_T id, \
                                                cross_core_tx_done_irq_handler_t irqHandler);
void app_cross_core_register_rx_irq_handler(APP_CROSS_CORE_E core, \
                                            enum CROSS_CORE_IRQ_HDLR_ID_T id, \
                                            cross_core_rx_irq_handler_t irqHandler);

#ifdef __cplusplus
}
#endif
#endif
