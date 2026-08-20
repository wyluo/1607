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

#include "SoundSmTws.h"

#include "Sound.h"
#include "SoundAdaptor.h"
#include "SoundApiInternal.h"
#include "bthost_logger.h"

SoundSmTws::SoundSmTws()
{
    LOG_I("TWS:Init");
}

SoundSmTws::~SoundSmTws()
{
}

void SoundSmTws::eventHandle(SoundEvtPkt &pkt)
{
    LOG_I("TWS:on event %s", AppSound::event2str(pkt));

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
            LOG_I("TWS:ext event=[%s]", soundEvt2str(pkt.data.extEvt));
            if (exiting && (pkt.data.extEvt == SoundEvBtDiscAll || pkt.data.extEvt == SoundEvBtKeepOnlyMob)) {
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

bool SoundSmTws::entry(SoundSmType from)
{
    LOG_I("TWS:[entry]");

    exiting = false;

    if (!saTwsEnabledInRecord()) {
        saBtUpdateTwsInfo(&twsInfo.btaddr, twsInfo.role, twsInfo.side, twsInfo.nameStr, twsInfo.nameLen);
    }

    return true;
}

void SoundSmTws::regEntryDoneCb(reportFunc func, void *obj)
{
    entryDoneReport = func;
    parent = obj;
}

bool SoundSmTws::exit(SoundSmType to)
{
    LOG_I("TWS:[exit]");
    if (to == SM_Freeman) {
        exiting = true;
        if (saTwsIsNvSlave()) {
            LOG_D("TWS:Destroy all links");
            saPopRecord();
            saBtDisconnectAll();
        } else {
            LOG_D("TWS:Keep only mobile links");
            saBtKeepOnlyMobileLink();
        }
        saDeleteTwsConnRecord();
        return false;
    }
    return true;
}

void SoundSmTws::regExitDoneCb(reportFunc func, void *obj)
{
    exitDoneReport = func;
    parent = obj;
}
