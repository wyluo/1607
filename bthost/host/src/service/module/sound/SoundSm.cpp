/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.02.15         v1.0
 *
 ****************************************************************************/

#include "SoundSm.h"

#include "SoundAdaptor.h"
#include "bthost_logger.h"
#include "cmsis_os.h"
#include "string.h"

/**
 * @brief Sm mutex define
 *
 */
osMutexDef(SOUND_SM_MUTEX);

/**
 * @brief static member define
 */
osMutexId SoundSm::mutex = nullptr;
SoundTWSInfo SoundSm::twsInfo;

SoundSm::SoundSm()
{
    if (mutex == nullptr) {
        mutex = osMutexCreate(osMutex(SOUND_SM_MUTEX));
    }
}

SoundSm::~SoundSm()
{
}

void SoundSm::run(SoundEvtPkt &pkt)
{
    osMutexWait(mutex, osWaitForever);
    eventHandle(pkt);
    osMutexRelease(mutex);
}

void SoundSm::updateTwsInfo(SoundTWSInfo *info)
{
    memcpy((uint8_t *)&twsInfo, (uint8_t *)info, sizeof(SoundTWSInfo));
    const uint8_t *pd = twsInfo.btaddr.address;
    LOG_I("TWS_INFO:Addr=%02x:%02x:%02x:%02x:%02x:%02x", pd[0], pd[1], pd[2], pd[3], pd[4], pd[5]);
    LOG_I("TWS_INFO:Role=%s Side=%s", soundRole2str(twsInfo.role), soundSide2str(twsInfo.side));
    LOG_I("TWS_INFO:Name=%s,%d", twsInfo.nameStr, twsInfo.nameLen);
}
