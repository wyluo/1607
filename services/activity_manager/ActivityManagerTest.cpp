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
 * @date 2023.02.14         v1.0
 *
 ****************************************************************************/
#include "ActivityManagerTest.h"

#include "ActivityManager.h"
#include "ActivityManagerDebug.h"
#include "cmsis_os.h"

#ifdef ENABLE_ACTIVITY_MANAGER_TEST

static void context_manager_test_timer_callback(void const *param);
osTimerDef(TEST_SM_TIMER, context_manager_test_timer_callback);

static bool _entry = true;
static indicator_func _entry_done_func = NULL;
static indicator_func _exit_done_func = NULL;
static void *_obj;
static osTimerId _timer = NULL;
static activity_t *pctx = NULL;

bool ctxA_entry();
bool ctxA_exit();
void ctxA_reg_entry_done_ind(indicator_func fun, void *obj);
void ctxA_reg_exit_done_ind(indicator_func fun, void *obj);

bool ctxB_entry();
bool ctxB_exit();
void ctxB_reg_entry_done_ind(indicator_func fun, void *obj);
void ctxB_reg_exit_done_ind(indicator_func fun, void *obj);

activity_t ctxA = {
    .name = "A",
    .ID = INVALID_ACTIVITY_ID,
    .entry = ctxA_entry,
    .reg_entry_done_cb = ctxA_reg_entry_done_ind,
    .exit = ctxA_exit,
    .reg_exit_done_cb = ctxA_reg_exit_done_ind,
};

activity_t ctxB = {
    .name = "B",
    .ID = INVALID_ACTIVITY_ID,
    .entry = ctxB_entry,
    .reg_entry_done_cb = ctxB_reg_entry_done_ind,
    .exit = ctxB_exit,
    .reg_exit_done_cb = ctxB_reg_exit_done_ind,
};

bool ctxA_entry()
{
    if (_timer == NULL)
        _timer = osTimerCreate(osTimer(TEST_SM_TIMER), osTimerOnce, NULL);

    LOG_I("[TEST] A Entry start");

    _entry = true;
    pctx = &ctxA;
    osTimerStart(_timer, 2000);

    return false;
}

bool ctxA_exit()
{
    if (_timer == NULL)
        _timer = osTimerCreate(osTimer(TEST_SM_TIMER), osTimerOnce, NULL);

    LOG_I("[TEST] A Exit");

    _entry = false;
    pctx = &ctxA;
    osTimerStart(_timer, 4000);

    return false;
}

void ctxA_reg_entry_done_ind(indicator_func fun, void *obj)
{
    _entry_done_func = fun;
    _obj = obj;
}

void ctxA_reg_exit_done_ind(indicator_func fun, void *obj)
{
    _exit_done_func = fun;
    _obj = obj;
}

// ctxB
bool ctxB_entry()
{
    if (_timer == NULL)
        _timer = osTimerCreate(osTimer(TEST_SM_TIMER), osTimerOnce, NULL);

    LOG_I("[TEST] B Entry start");

    _entry = true;
    pctx = &ctxB;
    osTimerStart(_timer, 2000);

    return false;
}

bool ctxB_exit()
{
    if (_timer == NULL)
        _timer = osTimerCreate(osTimer(TEST_SM_TIMER), osTimerOnce, NULL);

    LOG_I("[TEST] B Exit");

    _entry = false;
    pctx = &ctxB;
    osTimerStart(_timer, 4000);

    return false;
}

void ctxB_reg_entry_done_ind(indicator_func fun, void *obj)
{
    _entry_done_func = fun;
    _obj = obj;
}

void ctxB_reg_exit_done_ind(indicator_func fun, void *obj)
{
    _exit_done_func = fun;
    _obj = obj;
}

void context_ready_cb(int ID)
{
    LOG_I("[TEST] [ID:%d] ctx%s is ready!!!!!!", ID, pctx->name);
}

static void context_manager_test_timer_callback(void const *param)
{
    if (_entry) {
        LOG_I("[TEST] %s Entry Done", pctx->name);
        _entry_done_func(_obj, pctx->ID);
    } else {
        LOG_I("[TEST] %s Exit Done", pctx->name);
        _exit_done_func(_obj, pctx->ID);
    }
}

int idA;
int idB;

class ActivityManagerTest : public CppObject
{
private:
    /* data */
    ActivityManager *pctxMgr;

public:
    ActivityManagerTest(/* args */);
    ~ActivityManagerTest();

    void test();
};

ActivityManagerTest::ActivityManagerTest(/* args */)
{
    pctxMgr = new ActivityManager();
    pctxMgr->regReadyCb(context_ready_cb);
    LOG_I("[TEST] Create CTX_A");
    idA = pctxMgr->create(ctxA);
    LOG_I("[TEST] Create CTX_B");
    idB = pctxMgr->create(ctxB);

    LOG_I("[TEST] Prepare switch to CTX_A");
    pctxMgr->trans(idA);
}

ActivityManagerTest::~ActivityManagerTest()
{
}

void ActivityManagerTest::test()
{
    LOG_I("[TEST] Prepare switch to CTX_B");
    pctxMgr->trans(idB);
}

constexpr size_t cpp_heap_size = 2048;
static uint8_t cpp_heap_buffer[cpp_heap_size];

#endif

void activityManageTestFunc()
{
#ifdef ENABLE_ACTIVITY_MANAGER_TEST
    CppObject::register_pool_buffer(cpp_heap_buffer, cpp_heap_size);
    ActivityManagerTest *pTest = new ActivityManagerTest();
    osDelay(20000);
    pTest->test();
#endif
}
