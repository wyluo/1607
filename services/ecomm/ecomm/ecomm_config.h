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
#ifndef __ECOMM_CONFIG_H__
#define __ECOMM_CONFIG_H__

#define ECOMM_CFG_CHANNEL_QTY                           (4)
#define ECOMM_CFG_TRANSPORT_MTU_SIZE                    (8192)
#define ECOMM_CFG_PACK_RESV_HEAD_SIZE                   (4) // 16bit length, 8bit seq, 8bit channel
#define ECOMM_CFG_PACK_RESV_TAIL_SIZE                   (8) // 32bit CRC
#define ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE    (16) // 2 32bit dummy
#if defined(ECOMM_TRANSPORT_WIN32_COMPORT)
#define ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE    (12) // 12bytes head
#else
#define ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE    (12) // 32bit SPI address, 32bit seq+channel+length+length, 32bit CRC
#endif
#define ECOMM_CFG_RECV_BUFF_RESV_SIZE                   (ECOMM_CFG_PACK_RESV_HEAD_SIZE+ECOMM_CFG_PACK_RESV_TAIL_SIZE+ECOMM_CFG_RECV_BUFF_TRANSPORT_RESV_HEAD_SIZE)
#define ECOMM_CFG_SEND_BUFF_RESV_SIZE                   (ECOMM_CFG_PACK_RESV_HEAD_SIZE+ECOMM_CFG_PACK_RESV_TAIL_SIZE+ECOMM_CFG_SEND_BUFF_TRANSPORT_RESV_HEAD_SIZE)
#define ECOMM_CFG_INTERNAL_RECV_PACK_NUM                (6)
#define ECOMM_CFG_INTERNAL_RECV_PACK_SIZE               (48)
#define ECOMM_CFG_INTERNAL_SEND_PACK_SIZE               (48)
#define ECOMM_CFG_SEND_RECV_IN_IRQ_CONTEXT

#endif /* __ECOMM_CONFIG_H__ */
