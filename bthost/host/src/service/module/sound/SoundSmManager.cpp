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

#include "SoundSmManager.h"

#include "SoundAdaptor.h"
#include "bthost_logger.h"

osMutexId SoundSmManager::smMutex = nullptr;
osMutexDef(SMMANAGER_MUTEX);

SoundSmManager::SoundSmManager(/* args */)
{
    for (int i = 0; i < SM_MAX; i++) {
        smArray[i].valid = false;
    }

    if (smMutex == nullptr) {
        smMutex = osMutexCreate(osMutex(SMMANAGER_MUTEX));
    }
}

SoundSmManager::~SoundSmManager()
{
}

void SoundSmManager::entryDoneCb(void *obj, int ID)
{
    SoundSmManager *pctx = (SoundSmManager *)obj;

    pctx->smRun(SMMANAGER_EV_ENTRY_DONE);
}

void SoundSmManager::exitDoneCb(void *obj, int ID)
{
    SoundSmManager *pctx = (SoundSmManager *)obj;

    pctx->smRun(SMMANAGER_EV_EXIT_DONE);
}

const char *SoundSmManager::state2str(SmManagerState state)
{
    switch (state) {
        case SMMANAGER_IDLE:
            return "SM-IDLE";
        case SMMANAGER_ENTRYING:
            return "SM-ENTRYING";
        case SMMANAGER_ACTIVE:
            return "SM-ACTIVE";
        case SMMANAGER_EXITING:
            return "SM-EXITING";
        default:
            return "SM-UNKNOWN";
    }
}

const char *SoundSmManager::event2str(SmManagerEvt event)
{
    switch (event) {
        case SMMANAGER_EV_SWITCH:
            return "EV_SWITCH";
        case SMMANAGER_EV_ENTRY:
            return "EV_ENTRY";
        case SMMANAGER_EV_ENTRY_DONE:
            return "EV_ENTRY_DONE";
        case SMMANAGER_EV_EXIT:
            return "EV_EXIT";
        case SMMANAGER_EV_EXIT_DONE:
            return "EV_EXIT_DONE";
        case SMMANAGER_EV_STATE_ENTRY:
            return "EV_STATE_ENTRY";
        case SMMANAGER_EV_STATE_EXIT:
            return "EV_STATE_EXIT";
        default:
            return "EV_KNOWN";
    }
}

bool SoundSmManager::findSm(SoundSmType type)
{
    return smArray[type].valid;
}

void SoundSmManager::create(SoundSm *sm, SoundSmType type)
{
    smArray[type].valid = true;
    smArray[type].pSm = sm;
}

SoundSm *SoundSmManager::activeSm()
{
    if (currSm == nullptr) {
        return nullptr;
    }

    return currSm->pSm;
}

bool SoundSmManager::trans(SoundSmType type)
{
    if (!findSm(type)) {
        return false;
    }

    if (destSm) {
        LOG_I("SM-MGR:Warning, Already in switch");
        return false;
    }

    destSm = &smArray[type];

    if (currSm == destSm) {
        destSm = nullptr;
        return false;
    }

    destType = type;

    smRun(SMMANAGER_EV_SWITCH);

    return true;
}

bool SoundSmManager::handle(SoundEvtPkt &evtpkt)
{
    currSm->pSm->run(evtpkt);

    return true;
}

void SoundSmManager::regReadyCb(smReadyFunc cb)
{
    smReadyInd = cb;
}

bool SoundSmManager::isReady(SoundSmType type)
{
    if (!findSm(type)) {
        return false;
    }

    if (currSm == &smArray[type] && state == SMMANAGER_ACTIVE) {
        return true;
    }

    return false;
}

void SoundSmManager::smRun(SmManagerEvt evt)
{
    osMutexWait(smMutex, osWaitForever);
    smHandle(evt);
    osMutexRelease(smMutex);
}

void SoundSmManager::smHandle(SmManagerEvt evt)
{
    LOG_I("SM-MGR:[%s] on [%s]", state2str(state), event2str(evt));
    switch (state) {
        case SMMANAGER_IDLE:
            smIdle(evt);
            break;
        case SMMANAGER_ENTRYING:
            smEntry(evt);
            break;
        case SMMANAGER_ACTIVE:
            smActive(evt);
            break;
        case SMMANAGER_EXITING:
            smExit(evt);
            break;
        default:
            break;
    }
}

void SoundSmManager::smTrans(SmManagerState destState)
{
    smHandle(SMMANAGER_EV_STATE_EXIT);
    state = destState;
    smHandle(SMMANAGER_EV_STATE_ENTRY);
}

void SoundSmManager::smIdle(SmManagerEvt evt)
{
    switch (evt) {
        case SMMANAGER_EV_STATE_ENTRY:
        case SMMANAGER_EV_SWITCH:
        case SMMANAGER_EV_ENTRY:
            if (destSm == nullptr) {
                LOG_I("SM-MGR:Warning, no need to switch");
                break;
            }
            destSm->pSm->regEntryDoneCb(SoundSmManager::entryDoneCb, this);
            destSm->pSm->regExitDoneCb(SoundSmManager::exitDoneCb, this);
            smTrans(SMMANAGER_ENTRYING);
            break;

        default:
            break;
    }
}

void SoundSmManager::smEntry(SmManagerEvt evt)
{
    switch (evt) {
        case SMMANAGER_EV_STATE_ENTRY:
            if (!destSm->pSm->entry(currType)) {
                break;
            }
            // fall through
        case SMMANAGER_EV_ENTRY_DONE:
            smTrans(SMMANAGER_ACTIVE);
            break;
        default:
            break;
    }
}

void SoundSmManager::smActive(SmManagerEvt evt)
{
    switch (evt) {
        case SMMANAGER_EV_STATE_ENTRY:
            currSm = destSm;
            currType = destType;
            destSm = nullptr;
            if (smReadyInd) {
                smReadyInd(destType);
            }
            if (accessModeStashed) {
                saBtPopAccessMode();
            }
            break;
        case SMMANAGER_EV_SWITCH:
        case SMMANAGER_EV_EXIT:
            accessModeStashed = saBtStashAccessMode();
            smTrans(SMMANAGER_EXITING);
            break;
        default:
            break;
    }
}

void SoundSmManager::smExit(SmManagerEvt evt)
{
    switch (evt) {
        case SMMANAGER_EV_STATE_ENTRY:
            if (!currSm->pSm->exit(destType)) {
                break;
            }
        // fall through
        case SMMANAGER_EV_EXIT_DONE:
            currSm->pSm->regEntryDoneCb(nullptr, nullptr);
            currSm->pSm->regExitDoneCb(nullptr, nullptr);
            currSm = nullptr;
            smTrans(SMMANAGER_IDLE);
            break;
        default:
            break;
    }
}