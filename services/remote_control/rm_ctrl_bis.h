/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __RM_CTRL_BIS_H__
#define __RM_CTRL_BIS_H__

#include "rm_ctrl.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Starts PAwR (Periodic Advertising with Responses) advertising as
 *        the BIS sender role, carrying the RM_CTRL_PAWR_SERVICE_UUID in the
 *        advertising data. Does nothing if PAwR advertising is already
 *        running.
 */
void rm_ctrl_bis_start_pawr(void);

/**
 * @brief Stops the PAwR advertising set started by rm_ctrl_bis_start_pawr().
 */
void rm_ctrl_bis_stop_pawr(void);

/**
 * @brief Starts periodic advertising (PA) with the RM_CTRL_SERVICE_UUID in
 *        the advertising data, used by peers to establish BIG sync. Does
 *        nothing if PA is already running.
 */
void rm_ctrl_bis_start_pa(void);

/**
 * @brief Stops the periodic advertising set started by rm_ctrl_bis_start_pa().
 */
void rm_ctrl_bis_stop_pa(void);

/**
 * @brief Starts legacy BLE advertising as the BIS sink role with the
 *        RM_CTRL_SERVICE_UUID in the advertising data. Does nothing if
 *        advertising is already running.
 */
void rm_ctrl_bis_start_adv(void);

/**
 * @brief Stops the advertising set started by rm_ctrl_bis_start_adv().
 */
void rm_ctrl_bis_stop_adv(void);

/**
 * @brief Sends the BIS remote control packet (\c BIS_CTRL_DATA payload,
 *        RM_CTRL_DATA_LEN bytes) to the connected peer over the HCI
 *        transport, as an ISO data packet on the current BIG BIS stream.
 *        Does nothing if no BIS stream is established.
 */
void rm_ctrl_bis_send_data(void);

/**
 * @brief Starts extended scanning as the BIS sink role to synchronize with
 *        the peer's PAwR and PA (BIG info). After synchronization completes,
 *        the BIG/BIS streams are created automatically. Does nothing if
 *        both PA and PAwR are already synchronized.
 */
void rm_ctrl_start_sync(void);

/**
 * @brief Terminates the PAwR sync (and the associated BIG/BIS stream)
 *        established by rm_ctrl_start_sync().
 */
void rm_ctrl_stop_sync_pawr(void);

/**
 * @brief Terminates the PA sync (and the associated BIG/BIS stream)
 *        established by rm_ctrl_start_sync().
 */
void rm_ctrl_stop_sync_pa(void);

/**
 * @brief Called when the BIS remote control packet (\c BIS_CTRL_DATA) is
 *        received: arms the BT playback trigger on the BIS anchor point so
 *        that the audio path is synchronized to the BIG timing.
 */
void rm_ctrl_bis_recv_data_callback(void);

#ifdef __cplusplus
}
#endif

#endif /* __RM_CTRL_BIS_H__ */
