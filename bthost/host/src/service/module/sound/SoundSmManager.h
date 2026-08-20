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
 * @date 2023.02.17         v1.0
 *
 ****************************************************************************/
#ifndef __SOUND_SM_MANAGER_H__
#define __SOUND_SM_MANAGER_H__

#include "SoundDef.h"
#include "SoundSm.h"
#include "cmsis_os.h"

/**
 * @brief Activity Manager State Machine State Define.
 *
 *        IDLE   --->   ENTRY
 *         ^              V
 *         ^              v
 *      EXITING  <---   ACTIVE
 */
enum SmManagerState {
    SMMANAGER_IDLE,
    SMMANAGER_ENTRYING,
    SMMANAGER_ACTIVE,
    SMMANAGER_EXITING
};

enum SmManagerEvt {
    SMMANAGER_EV_SWITCH,
    SMMANAGER_EV_ENTRY,
    SMMANAGER_EV_ENTRY_DONE,
    SMMANAGER_EV_EXIT,
    SMMANAGER_EV_EXIT_DONE,
    SMMANAGER_EV_STATE_ENTRY,
    SMMANAGER_EV_STATE_EXIT
};

typedef struct
{
    SoundSm *pSm;
    bool valid;
} smItem;

typedef void (*smReadyFunc)(SoundSmType type);

class SoundSmManager : public CppObject
{
private:
    static osMutexId smMutex;
    bool accessModeStashed = false;

    smItem smArray[SM_MAX];
    smItem *currSm = nullptr;
    smItem *destSm = nullptr;
    SoundSmType currType = SM_MAX;
    SoundSmType destType = SM_MAX;

    smReadyFunc smReadyInd = nullptr;

    SmManagerState state = SMMANAGER_IDLE;

    void smRun(SmManagerEvt evt);
    void smHandle(SmManagerEvt evt);
    void smTrans(SmManagerState destState);
    void smIdle(SmManagerEvt evt);
    void smEntry(SmManagerEvt evt);
    void smActive(SmManagerEvt evt);
    void smExit(SmManagerEvt evt);

    bool findSm(SoundSmType type);

public:
    SoundSmManager();
    ~SoundSmManager();

    static void entryDoneCb(void *obj, int ID);
    static void exitDoneCb(void *obj, int ID);
    static const char *state2str(SmManagerState state);
    static const char *event2str(SmManagerEvt event);

    void create(SoundSm *sm, SoundSmType type);

    SoundSm *activeSm();

    bool trans(SoundSmType type);

    bool handle(SoundEvtPkt &evtpkt);

    void regReadyCb(smReadyFunc cb);

    bool isReady(SoundSmType type);
};

#endif /*__SOUND_SM_MANAGER_H__ */
