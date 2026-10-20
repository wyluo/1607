/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _RWNX_TXRX_DEBUG_H_
#define _RWNX_TXRX_DEBUG_H_

#define NET_DEBUG_BUF_TYPE_80211MAC           (1<<0)  // set BIT0 is 1, the buf is a 80211MAC, otherwise is 802.3 head.
#define NET_DEBUG_BUF_TX                      (1<<31) // set BIT31 is 1, the buf is a tx, otherwise is a rx.

/**
 * printf  txrx debug info from the frame.
 * @frame: tx/rx frame buf.
 * @len: the length of the frame.
 * @flag:
 *       set BIT0 is 1, the buf is a 80211MAC, otherwise is 802.3 head.
 *       set BIT31 is 1, the buf is a tx, otherwise is a rx.
 * @ack:
 *       when the frame is tx. if is 1 tx success,  if is 0 tx fail.
 *       when the frame is rx. default set ack=1.
 * Returns: 0 is success, -1 is fail.
 */
int rwnx_txrx_debug_info(const u8 *frame, int len, int flag, int ack);

#endif
