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

#include "SoundSmFreeman.h"

#include "Sound.h"
#include "SoundAdaptor.h"
#include "SoundApiInternal.h"
#include "bthost_logger.h"

SoundSmFreeman::SoundSmFreeman()
{
    LOG_I("Freeman:Init");
}

SoundSmFreeman::~SoundSmFreeman()
{
}

void SoundSmFreeman::eventHandle(SoundEvtPkt &pkt)
{
    LOG_I("Freeman:on event %s", AppSound::event2str(pkt));

    switch (pkt.evt) {
        case SoundEvBtEnable:
            saBtEnable();
            break;
        case SoundEvBtPairing:
            saBtPairing();
            break;
        case SoundEvBtDisable:
            saBtDisable();
            break;
        case SoundEvSmSubComplete:
            LOG_I("Freeman:ext event=[%s]", soundEvt2str(pkt.data.extEvt));
            if (exiting && pkt.data.extEvt == SoundEvBtDiscAll) {
                exiting = false;
                if (exitDoneReport && parent) {
                    exitDoneReport(parent, 0);
                }
                break;
            }
            soundComplete(pkt.data.extEvt);
            break;
        default:
            break;
    }
}

bool SoundSmFreeman::entry(SoundSmType from)
{
    LOG_I("Freeman:[entry]");

    exiting = false;

    if (saTwsEnabledInRecord()) {
        saDeleteTwsConnRecord();
        saBtResetOrigin();
    }

    saBtLoadDeviceFromRecord();

    return true;
}

void SoundSmFreeman::regEntryDoneCb(reportFunc func, void *obj)
{
    entryDoneReport = func;
    parent = obj;
}

bool SoundSmFreeman::exit(SoundSmType to)
{
    LOG_I("Freeman:[exit]");

    if (to == SM_TWS) {
        if (twsInfo.role == RoleSlave) {
            LOG_I("Freeman:Destroy all links");
            exiting = true;
            saStashRecord();
            saBtDisconnectAll();
            return false;
        }
    }

    return true;
}

void SoundSmFreeman::regExitDoneCb(reportFunc func, void *obj)
{
    exitDoneReport = func;
    parent = obj;
}
