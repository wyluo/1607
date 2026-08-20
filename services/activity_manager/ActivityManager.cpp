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
 * @date 2023.02.13         v1.0
 *
 ****************************************************************************/

#include "ActivityManager.h"

#include "ActivityManagerDebug.h"

/**
 * @brief activity manager mutex define
 *
 */
osMutexId ActivityManager::smMutex = nullptr;
osMutexDef(ACTIVITY_MUTEX);

ActivityManager::ActivityManager()
{
    for (int i = 0; i < itemArraySize; i++) {
        itemArray[i].ID = INVALID_ACTIVITY_ID;
    }

    if (smMutex == nullptr) {
        smMutex = osMutexCreate(osMutex(ACTIVITY_MUTEX));
    }
}

ActivityManager::~ActivityManager()
{
}

void ActivityManager::entryDoneCb(void *obj, int ID)
{
    ActivityManager *pctx = (ActivityManager *)obj;

    pctx->smRun(ACTIVITY_EV_ENTRY_DONE);
}

void ActivityManager::exitDoneCb(void *obj, int ID)
{
    ActivityManager *pctx = (ActivityManager *)obj;

    pctx->smRun(ACTIVITY_EV_EXIT_DONE);
}

const char *ActivityManager::state2string(ActivityState state)
{
    switch (state) {
    case ACTIVITY_IDLE:
        return "SM-IDLE";
    case ACTIVITY_ENTRYING:
        return "SM-ENTRYING";
    case ACTIVITY_ACTIVE:
        return "SM-ACTIVE";
    case ACTIVITY_EXITING:
        return "SM-EXITING";
    default:
        return "SM-UNKNOWN";
    }
}

const char *ActivityManager::event2string(ActivityEvt event)
{
    switch (event) {
    case ACTIVITY_EV_SWITCH:
        return "EV_SWITCH";
    case ACTIVITY_EV_ENTRY:
        return "EV_ENTRY";
    case ACTIVITY_EV_ENTRY_DONE:
        return "EV_ENTRY_DONE";
    case ACTIVITY_EV_EXIT:
        return "EV_EXIT";
    case ACTIVITY_EV_EXIT_DONE:
        return "EV_EXIT_DONE";
    case ACTIVITY_EV_STATE_ENTRY:
        return "EV_STATE_ENTRY";
    case ACTIVITY_EV_STATE_EXIT:
        return "EV_STATE_EXIT";
    default:
        return "EV_KNOWN";
    }
}

activity_t *ActivityManager::find(int ID)
{
    for (int i = 0; i < itemArraySize; i++) {
        if (itemArray[i].ID == ID) {
            return &itemArray[i];
        }
    }
    return nullptr;
}

void ActivityManager::regReadyCb(activity_ready_func cb)
{
    readyInd = cb;
}

int ActivityManager::create(activity_t &activity)
{
    for (int i = 0; i < itemArraySize; i++) {
        if (itemArray[i].ID == INVALID_ACTIVITY_ID) {
            itemArray[i].name = activity.name;
            itemArray[i].ID = i;
            itemArray[i].entry = activity.entry;
            itemArray[i].reg_entry_done_cb = activity.reg_entry_done_cb;
            itemArray[i].exit = activity.exit;
            itemArray[i].reg_exit_done_cb = activity.reg_exit_done_cb;
            return i;
        }
    }
    return INVALID_ACTIVITY_ID;
}

bool ActivityManager::trans(int ID)
{
    activity_t *ctx = find(ID);
    if (ctx == nullptr) {
        return false;
    }

    if (destActivity) {
        LOG_I("Already in switch, replace dest activity");
    }

    destActivity = ctx;

    if (currActivity == destActivity) {
        return false;
    }

    smRun(ACTIVITY_EV_SWITCH);

    return true;
}

bool ActivityManager::isReady(int ID)
{
    activity_t *ctx = find(ID);

    if (ctx == nullptr) {
        return false;
    }

    if (currActivity == ctx && state == ACTIVITY_ACTIVE) {
        return true;
    }

    return false;
}

void ActivityManager::smRun(ActivityEvt evt)
{
    osMutexWait(smMutex, osWaitForever);
    smHandle(evt);
    osMutexRelease(smMutex);
}

void ActivityManager::smHandle(ActivityEvt evt)
{
    LOG_I("[%s] on [%s]", state2string(state), event2string(evt));
    switch (state) {
    case ACTIVITY_IDLE:
        smIdle(evt);
        break;
    case ACTIVITY_ENTRYING:
        smEntry(evt);
        break;
    case ACTIVITY_ACTIVE:
        smActive(evt);
        break;
    case ACTIVITY_EXITING:
        smExit(evt);
        break;
    default:
        break;
    }
}

void ActivityManager::smTrans(ActivityState destState)
{
    smHandle(ACTIVITY_EV_STATE_EXIT);
    state = destState;
    smHandle(ACTIVITY_EV_STATE_ENTRY);
}

void ActivityManager::smIdle(ActivityEvt evt)
{
    switch (evt) {
    case ACTIVITY_EV_STATE_ENTRY:
    case ACTIVITY_EV_SWITCH:
    case ACTIVITY_EV_ENTRY:
        if (destActivity == nullptr) {
            LOG_I("Warning, activity is invalid");
            break;
        }
        destActivity->reg_entry_done_cb(ActivityManager::entryDoneCb, this);
        destActivity->reg_exit_done_cb(ActivityManager::exitDoneCb, this);
        smTrans(ACTIVITY_ENTRYING);
        break;

    default:
        break;
    }
}

void ActivityManager::smEntry(ActivityEvt evt)
{
    switch (evt) {
    case ACTIVITY_EV_STATE_ENTRY:
        if (!destActivity->entry()) {
            break;
        }
        // fall through
    case ACTIVITY_EV_ENTRY_DONE:
        smTrans(ACTIVITY_ACTIVE);
        break;
    default:
        break;
    }
}

void ActivityManager::smActive(ActivityEvt evt)
{
    switch (evt) {
    case ACTIVITY_EV_STATE_ENTRY:
        currActivity = destActivity;
        destActivity = NULL;
        if (readyInd) {
            readyInd(currActivity->ID);
        }
        break;
    case ACTIVITY_EV_SWITCH:
    case ACTIVITY_EV_EXIT:
        smTrans(ACTIVITY_EXITING);
        break;
    default:
        break;
    }
}

void ActivityManager::smExit(ActivityEvt evt)
{
    switch (evt) {
    case ACTIVITY_EV_STATE_ENTRY:
        if (!currActivity->exit()) {
            break;
        }
    // fall through
    case ACTIVITY_EV_EXIT_DONE:
        currActivity->reg_entry_done_cb(nullptr, nullptr);
        currActivity->reg_exit_done_cb(nullptr, nullptr);
        currActivity = nullptr;
        smTrans(ACTIVITY_IDLE);
        break;
    default:
        break;
    }
}
