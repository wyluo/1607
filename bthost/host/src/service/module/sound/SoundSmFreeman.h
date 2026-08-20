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
#ifndef __SOUND_SM_FREEMAN_H__
#define __SOUND_SM_FREEMAN_H__

#include "SoundSm.h"

class SoundSmFreeman : public SoundSm
{
private:
    reportFunc entryDoneReport = nullptr;
    reportFunc exitDoneReport = nullptr;
    void *parent = nullptr;

public:
    SoundSmFreeman();
    ~SoundSmFreeman();

    bool entry(SoundSmType from);
    void regEntryDoneCb(reportFunc func, void *obj);
    bool exit(SoundSmType to);
    void regExitDoneCb(reportFunc func, void *obj);
    void eventHandle(SoundEvtPkt &pkt);
};

#endif /*__SOUND_SM_FREEMAN_H__ */
