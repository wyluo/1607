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
#ifndef __ACTIVITY_MANAGER_H__
#define __ACTIVITY_MANAGER_H__

#include "CppObject.h"
#include "cmsis_os.h"

/**
 * @attention Please do not use in interrupt. Not interrupt safe.
 *
 */

/**
 * @brief Define max activity items in each activity manager object
 *
 */
#define MAX_ACTIVITY_SIZE (5)

/**
 * @brief Define invalid activity ID
 *
 */
#define INVALID_ACTIVITY_ID (-1)

/**
 * @brief Activity Manager State Machine State Define.
 *
 *        IDLE   --->   ENTRY
 *         ^              V
 *         ^              v
 *      EXITING  <---   ACTIVE
 */
enum ActivityState {
    ACTIVITY_IDLE,
    ACTIVITY_ENTRYING,
    ACTIVITY_ACTIVE,
    ACTIVITY_EXITING
};

/**
 * @brief Activity Manager State Machine Event Define.
 *
 */
enum ActivityEvt {
    ACTIVITY_EV_SWITCH,
    ACTIVITY_EV_ENTRY,
    ACTIVITY_EV_ENTRY_DONE,
    ACTIVITY_EV_EXIT,
    ACTIVITY_EV_EXIT_DONE,
    ACTIVITY_EV_STATE_ENTRY,
    ACTIVITY_EV_STATE_EXIT
};

/**
 * @brief define function type for entry/exit done callback
 *
 * @param void *obj             -The pointer to the ActivityManager Object
 * @param int ID                -Activity ID
 */
typedef void (*indicator_func)(void *obj, int ID);

/**
 * @brief Define function type for Activity Ready callback
 *
 * @param int ID                -Activity ID
 */
typedef void (*activity_ready_func)(int ID);

/**
 * @brief Activity structer.
 *
 * @param const char *name      -Activity Name
 * @param int ID                -Activity ID
 * @param bool (*entry)()       -Entry function pointer
 * @param void (*reg_entry_done_cb)(indicator_func fun, void *obj)
 *                              -Register entry done function pointer
 * @param bool (*exit)()        -Exit function pointer
 * @param void (*reg_exit_done_cb)(indicator_func fun, void *obj)
 *                              -Register exit done function pointer
 */
typedef struct
{
    const char *name;
    int ID;
    bool (*entry)();
    void (*reg_entry_done_cb)(indicator_func fun, void *obj);
    bool (*exit)();
    void (*reg_exit_done_cb)(indicator_func fun, void *obj);
} activity_t;

class ActivityManager : public CppObject
{
private:
    static osMutexId smMutex;

    const int itemArraySize = MAX_ACTIVITY_SIZE;
    activity_t itemArray[MAX_ACTIVITY_SIZE];
    activity_t *currActivity = nullptr;
    activity_t *destActivity = nullptr;

    activity_ready_func readyInd = nullptr;

    ActivityState state = ACTIVITY_IDLE;
    void smRun(ActivityEvt evt);
    void smHandle(ActivityEvt evt);
    void smTrans(ActivityState destState);
    void smIdle(ActivityEvt evt);
    void smEntry(ActivityEvt evt);
    void smActive(ActivityEvt evt);
    void smExit(ActivityEvt evt);

    activity_t *find(int ID);

public:
    ActivityManager();
    ~ActivityManager();

    static void entryDoneCb(void *obj, int ID);
    static void exitDoneCb(void *obj, int ID);
    static const char *state2string(ActivityState state);
    static const char *event2string(ActivityEvt event);

    /**
     * @brief Register Activity Ready Callback.
     *
     * @param cb                -Activity Ready Function Pointer
     */
    void regReadyCb(activity_ready_func cb);

    /**
     * @brief Create activity and add activity to the manager
     *
     * @param activity           -Activity Object
     * @return int              -Return Activity ID
     */
    int create(activity_t &activity);

    /**
     * @brief Switch to Activity(ID)
     *
     * @param ID                -Dest activity ID
     * @return true             -Start switch success
     * @return false            -Start switch failed
     */
    bool trans(int ID);

    /**
     * @brief Check whether activity(ID) is ready.
     *
     * @param ID                -Activity ID
     * @return true             -The activity is ready
     * @return false            -The activity not ready
     */
    bool isReady(int ID);
};

#endif /*__ACTIVITY_MANAGER_H__ */
