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
#ifndef __SOUND_SM_FACTORY_H__
#define __SOUND_SM_FACTORY_H__

#include "SoundSmBis.h"
#include "SoundSmFreeman.h"
#include "SoundSmManager.h"
#include "SoundSmTws.h"

class AppSoundSmFactory
{
public:
    static void createSm(SoundSmManager* mgr, SoundSmType SmType)
    {
        SoundSm* state = nullptr;

        switch (SmType) {
            case SM_Freeman:
                state = new SoundSmFreeman();
                break;
            case SM_TWS:
                state = new SoundSmTws();
                break;
#ifdef BT_SVC_MODULE_LEA_BC_SRC_ENABLED
            case SM_BIS:
                state = new SoundSmBis();
#endif
                break;
            default:
                break;
        }

        mgr->create(state, SmType);
    }
};

#endif /*__SOUND_SM_FACTORY_H__ */
