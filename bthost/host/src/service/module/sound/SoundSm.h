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
#ifndef __SOUND_SM_H__
#define __SOUND_SM_H__

#include "SoundDef.h"
#include "CppObject.h"

class SoundSm : public CppObject
{
public:
    SoundSm();
    ~SoundSm();

    bool exiting;

    static osMutexId mutex;
    static SoundTWSInfo twsInfo;

    static void updateTwsInfo(SoundTWSInfo *info);

    virtual bool entry(SoundSmType from) = 0;                    /*!< pure virtual */
    virtual void regEntryDoneCb(reportFunc func, void *obj) = 0; /*!< pure virtual */
    virtual bool exit(SoundSmType to) = 0;                       /*!< pure virtual */
    virtual void regExitDoneCb(reportFunc func, void *obj) = 0;  /*!< pure virtual */
    virtual void eventHandle(SoundEvtPkt &pkt) = 0;              /*!< pure virtual */

    virtual void run(SoundEvtPkt &pkt) final;
};

#endif /*__SOUND_SM_H__ */
