/***************************************************************************
*
* Copyright 2015-2019 BES.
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
****************************************************************************/
#include "cmsis_os.h"
#include <string.h>
#include "hal_timer.h"
#include "bluetooth_bt_api.h"
#include "hci_api.h"
#include "me_api.h"
#include "app_tws_ibrt.h"
#include "app_vendor_cmd_evt.h"
#include "l2cap_api.h"
#include "spp_api.h"
#include "conmgr_api.h"
#include "bt_if.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_tws_ibrt.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_tws_conn.h"
#include "bts_core_if.h"
#include "heap_api.h"
#include "atomic.h"
#include "bthost_logger.h"
#if defined(IBRT)
osThreadId tws_ctrl_tid = NULL;
static void tws_ctrl_thread(const void *arg);
// stacksize is 672 * 4 =  2688 bytes;
osThreadDef(tws_ctrl_thread, osPriorityHigh, 1, (2688), "tws_ctrl");

#if (BT_DEVICE_NUM > 1)
#define TWS_CTRL_MAILBOX_MAX (12)
#else
#define TWS_CTRL_MAILBOX_MAX (7)
#endif

#define TWS_CTRL_MAILBOX_MIN (2)
#define TWS_CTRL_TIMER_MS (50)

osMailQDef (tws_ctl_mailbox, TWS_CTRL_MAILBOX_MAX, TWS_MSG_BLOCK);
osMailQDef (tws_ctl_mailbox2, TWS_CTRL_MAILBOX_MAX, TWS_MSG_BLOCK);

static osMutexId tws_ctrl_mutex_id = NULL;
osMutexDef(tws_ctrl_mutex);

static void (*g_tws_ctrl_cmd_send_fail_cb)(uint16_t evt, uint8_t* buffer, uint16_t len) = NULL;

static osTimerId tws_cmd_send_timer_id = NULL;

void tws_ctrl_send_rsp_cmd_timeout(void const *param)
{
    uint16_t ms = TWS_CTRL_TIMER_MS;
    if (app_ibrt_send_cmd_process_timeout(ms))
        osTimerStart(tws_cmd_send_timer_id,ms);
}

osTimerDef(TWS_RSP_TIMER, tws_ctrl_send_rsp_cmd_timeout);

void *bts_tws_ctrl_mailbox_heap_malloc(uint32_t size)
{
    void *ptr =NULL;
    if (size)
    {
        ptr = bes_bt_buf_malloc(size);
        RUNTIME_ASSERT(ptr, "%s size:%d", __func__, size);
    }
    return ptr;
}

void bts_tws_ctrl_lock(void)
{
    osMutexWait(tws_ctrl_mutex_id, osWaitForever);
}

void bts_tws_ctrl_unlock(void)
{
    osMutexRelease(tws_ctrl_mutex_id);
}

void bts_tws_ctrl_mailbox_heap_free(void *rmem)
{
    if (rmem)
    {
        bes_bt_buf_free((uint8_t*)rmem);
    }
}

static int bts_tws_ctrl_mailbox_get(osMailQId tws_mailbox, uint32_t millisec, TWS_MSG_BLOCK** msg_p)
{
    osEvent evt;
    evt = osMailGet(tws_mailbox, millisec);
    if (evt.status == osEventMail)
    {
        *msg_p = (TWS_MSG_BLOCK *)evt.value.p;
        return 0;
    }
    return -1;
}

int bts_tws_ctrl_mailbox_free(osMailQId tws_mailbox, TWS_MSG_BLOCK* msg_p)
{
    osStatus status;
    if (msg_p == NULL)
    {
        return osOK;
    }

    bts_tws_ctrl_mailbox_heap_free((void *)msg_p->cmd_buff.cmd_buffer);
    status = osMailFree(tws_mailbox, msg_p);
    return (int)status;
}

void bts_tws_ctrl_mailbox_clear(osMailQId tws_mailbox)
{
    TWS_MSG_BLOCK *msg_p = NULL;

    for (uint8_t i=0; i<TWS_CTRL_MAILBOX_MAX; i++)
    {
        if (!bts_tws_ctrl_mailbox_get(tws_mailbox, 0, &msg_p))
        {
            bts_tws_ctrl_mailbox_free(tws_mailbox,msg_p);
        }
    }
}

static void bts_tws_ctrl_mailbox_dump(osMailQId tws_mailbox)
{
    TWS_MSG_BLOCK *msg_p = NULL;

    for (uint8_t i=0; i<TWS_CTRL_MAILBOX_MAX; i++)
    {
        if (bts_tws_ctrl_mailbox_get(tws_mailbox, 0, &msg_p) != 0)
        {
            LOG_I("ctrl_mailbox Alloc find msg err");
            continue;
        }

        const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(msg_p->evt);
        if (cmd_handler)
        {
            LOG_I("ctrl_mailbox:DUMP:%04x cmdcode=%s tim:%08x",
                    msg_p->evt, cmd_handler->log_cmd_code_str, msg_p->system_time);
        }
    }
    RUNTIME_ASSERT(0, "ctrl_mailbox Alloc error");
}

static TWS_MSG_BLOCK *bts_tws_ctrl_mailbox_put(osMailQId tws_mailbox, TWS_MSG_BLOCK* msg_src)
{
    TWS_MSG_BLOCK *msg_p = NULL;
    osStatus status;
    const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(msg_src->evt);
    if (!cmd_handler)
    {
        LOG_W("%s:warning cmdcodet=%04x not register!", __func__, msg_src->evt);
        return NULL;
    }

    msg_p = (TWS_MSG_BLOCK*)osMailAlloc(tws_mailbox, 0);

    if (!msg_p)
    {
        bts_tws_ctrl_mailbox_dump(tws_mailbox);
    }

    msg_p->evt = msg_src->evt;
    msg_p->last_cmdseq = msg_src->last_cmdseq;
    msg_p->arg1 = msg_src->arg1;
    msg_p->system_time = hal_sys_timer_get();
    msg_p->cmd_buff.cmd_buffer = (uint8_t *)bts_tws_ctrl_mailbox_heap_malloc(msg_src->cmd_buff.cmd_len);
    msg_p->cmd_buff.cmd_len = msg_src->cmd_buff.cmd_len;
    memcpy(msg_p->cmd_buff.cmd_buffer, msg_src->cmd_buff.cmd_buffer, msg_src->cmd_buff.cmd_len);

    status = osMailPut(tws_mailbox, msg_p);
    if (osOK != status)
    {
        bts_tws_ctrl_mailbox_heap_free((void *)msg_p->cmd_buff.cmd_buffer);
        osMailFree(tws_mailbox, msg_p);
        LOG_I("%s %d", __func__, status);
    }
    return msg_p;
}

static int bts_tws_ctrl_mailbox_init(void)
{
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    p_tws_ctrl->tws_mailbox = osMailCreate(osMailQ(tws_ctl_mailbox), NULL);
    if (p_tws_ctrl->tws_mailbox == NULL)
    {
        LOG_I("Failed to Create tws_ctl_mailbox\n");
        return -1;
    }
    return 0;
}

static void bts_tws_ctrl_rsp_timer_init(void)
{
    if (tws_cmd_send_timer_id == NULL)
    {
        tws_cmd_send_timer_id = osTimerCreate(osTimer(TWS_RSP_TIMER), osTimerOnce, NULL);
    }
}

void bts_tws_ctrl_rsp_timer_stop(void)
{
    if (osTimerIsRunning(tws_cmd_send_timer_id))
    {
        osTimerStop(tws_cmd_send_timer_id);
    }
}

bool bts_tws_curr_thread_is_tws_ctrl(void)
{
    return (osThreadGetId() == tws_ctrl_tid);
}

void bts_tws_ctrl_thread_init(void)
{
    bts_tws_ctrl_mailbox_init();
    if (tws_ctrl_tid == NULL)
    {
        tws_ctrl_tid = osThreadCreate(osThread(tws_ctrl_thread), NULL);
    }

    if (tws_ctrl_mutex_id == NULL)
    {
        tws_ctrl_mutex_id = osMutexCreate(osMutex(tws_ctrl_mutex));
    }
    bts_tws_ctrl_rsp_timer_init();
}

void bts_tws_ctrl_alloc_cache_msg(TWS_MSG_BLOCK* msg, app_tws_cmd_timer_instance_t *instance)
{
    uint8_t *p_buffer_data = NULL;

    if (!instance || !msg)
    {
        return;
    }

    p_buffer_data = (uint8_t *)bts_tws_ctrl_mailbox_heap_malloc(msg->cmd_buff.cmd_len);
    if (!p_buffer_data)
    {
        LOG_E("ctrl Alloc cmd cache error: msg->cmd_len=%d", msg->cmd_buff.cmd_len);
        return;
    }

    instance->curr_msg.used = true;
    instance->curr_msg.system_time = msg->system_time;
    instance->curr_msg.last_cmdseq = msg->last_cmdseq;
    instance->curr_msg.cmd_buffer = p_buffer_data;
    instance->curr_msg.cmd_len = msg->cmd_buff.cmd_len;
    instance->cmdcode = msg->evt;
    memcpy(p_buffer_data, msg->cmd_buff.cmd_buffer, msg->cmd_buff.cmd_len);
}

void bts_tws_ctrl_add_cache_msg(TWS_MSG_BLOCK* msg, app_tws_cmd_timer_instance_t *instance)
{
    app_tws_cmd_cache_msg_t *p_cache_msg = NULL;
    uint8_t *p_buffer_data = NULL;
    uint8_t i = 0;

    if (!instance || !msg)
    {
        return;
    }

    for (i = 0; i < IBRT_TWS_CMD_MAX_CACHE_MSG; i++)
    {
        if (instance->cache_msg[i].used == false)
        {
            p_cache_msg = &instance->cache_msg[i];
            break;
        }
    }

    if (i == IBRT_TWS_CMD_MAX_CACHE_MSG)
    {
        /* Cache full: peer is unresponsive. Disconnect with 0x14 (LOW_RESOURCES) so the
         * upper-layer FSM treats this as a link-loss and triggers automatic reconnection. */
        LOG_E("tws_ctrl: cmd 0x%x cache full, trigger tws disconnect for reconnect", msg->evt);
        uint16_t connhdl = bts_tws_conn_get_tws_acl_handle();
        btif_me_force_disconnect_link_with_reason(connhdl, BTIF_BEC_LOW_RESOURCES, TRUE);
        return;
    }

    p_buffer_data = (uint8_t *)bts_tws_ctrl_mailbox_heap_malloc(msg->cmd_buff.cmd_len);

    if (!p_buffer_data)
    {
        RUNTIME_ASSERT(0, "ctrl Alloc cmd cache error");
    }

    p_cache_msg->used = true;
    p_cache_msg->system_time = msg->system_time;
    p_cache_msg->last_cmdseq = msg->last_cmdseq;
    p_cache_msg->cmd_buffer = p_buffer_data;
    p_cache_msg->cmd_len = msg->cmd_buff.cmd_len;
    memcpy(p_buffer_data, msg->cmd_buff.cmd_buffer, msg->cmd_buff.cmd_len);
}

void bts_tws_ctrl_refresh_cache_msg(TWS_MSG_BLOCK* msg, app_tws_cmd_timer_instance_t *instance)
{
    app_tws_cmd_cache_msg_t *p_cache_msg = NULL;
    uint8_t *p_buffer_data = NULL;

    if (!instance || !msg)
    {
        return;
    }

    p_cache_msg = &instance->cache_msg[0];

    for (uint8_t i = 0; i < IBRT_TWS_CMD_MAX_CACHE_MSG; i++)
    {
        if (instance->cache_msg[i].used)
        {
            bts_tws_ctrl_mailbox_heap_free((void *)instance->cache_msg[i].cmd_buffer);
            memset(&instance->cache_msg[i], 0, sizeof(app_tws_cmd_cache_msg_t));
        }
    }

    p_buffer_data = (uint8_t *)bts_tws_ctrl_mailbox_heap_malloc(msg->cmd_buff.cmd_len);

    if (!p_buffer_data)
    {
        RUNTIME_ASSERT(0, "ctrl Alloc cmd cache error");
    }

    p_cache_msg->used = true;
    p_cache_msg->system_time = msg->system_time;
    p_cache_msg->last_cmdseq = msg->last_cmdseq;
    p_cache_msg->cmd_buffer = p_buffer_data;
    p_cache_msg->cmd_len = msg->cmd_buff.cmd_len;
    memcpy(p_buffer_data, msg->cmd_buff.cmd_buffer, msg->cmd_buff.cmd_len);
}

void bts_tws_ctrl_update_curr_msg(app_tws_cmd_timer_instance_t *instance)
{
    app_tws_cmd_cache_msg_t *p_cache_msg_front = NULL;
    app_tws_cmd_cache_msg_t *p_cache_msg_rear = NULL;
    uint8_t index = 0;

    if (!instance)
    {
        return;
    }

    if (instance->curr_msg.cmd_buffer)
    {
        bts_tws_ctrl_mailbox_heap_free((void *)instance->curr_msg.cmd_buffer);
        instance->curr_msg.cmd_buffer = NULL;
    }
    memcpy(&instance->curr_msg, &instance->cache_msg[0], sizeof(app_tws_cmd_cache_msg_t));

    for (uint8_t i = 0; i < (IBRT_TWS_CMD_MAX_CACHE_MSG - 1); i++)
    {
        p_cache_msg_front = &instance->cache_msg[i];
        p_cache_msg_rear = &instance->cache_msg[i + 1];
        if (p_cache_msg_rear->used)
        {
            memcpy(p_cache_msg_front, p_cache_msg_rear, sizeof(app_tws_cmd_cache_msg_t));
            index++;
        }
    }

    if (index < IBRT_TWS_CMD_MAX_CACHE_MSG)
    {
        memset(&instance->cache_msg[index], 0, sizeof(app_tws_cmd_cache_msg_t));
    }
    else
    {
        LOG_E("cache_msg index out of range: %d", index);
    }
}
void bts_tws_ctrl_callback_pending_msg_timeout(app_tws_cmd_timer_instance_t *instance, const bt_tws_cmd_instance_t *cmd_handler)
{
    app_tws_cmd_cache_msg_t *p_cache_msg = NULL;

    if (!instance || !cmd_handler || !cmd_handler->rsp_timeout_handler)
    {
        return;
    }

    bts_tws_ctrl_lock();
    for (uint8_t i = 0; i < IBRT_TWS_CMD_MAX_CACHE_MSG; i++)
    {
        p_cache_msg = &instance->cache_msg[i];
        if (p_cache_msg->used)
        {
            LOG_I("%s: rsp_timeout_handler ca:%p", __func__,__builtin_return_address(0));
            if (p_cache_msg->cmd_buffer)
            {
                cmd_handler->rsp_timeout_handler(0, p_cache_msg->cmd_buffer, p_cache_msg->cmd_len);
                bts_tws_ctrl_mailbox_heap_free((void *)p_cache_msg->cmd_buffer);
                p_cache_msg->cmd_buffer = NULL;
            }
            memset(p_cache_msg, 0, sizeof(app_tws_cmd_cache_msg_t));
            p_cache_msg->used = false;
        }
    }
    bts_tws_ctrl_unlock();
}

void bts_tws_remove_cmd_timer_instance(app_tws_cmd_timer_instance_t *instance)
{
    app_tws_cmd_cache_msg_t *p_cache_msg = NULL;
    if (!instance)
    {
        return;
    }

    bts_tws_ctrl_lock();
    colist_delete(&instance->node);

    if (instance->curr_msg.cmd_buffer)
    {
        bts_tws_ctrl_mailbox_heap_free((void *)instance->curr_msg.cmd_buffer);
        instance->curr_msg.cmd_buffer = NULL;
    }
    memset(&instance->curr_msg, 0, sizeof(app_tws_cmd_cache_msg_t));

    for (uint8_t i = 0; i < IBRT_TWS_CMD_MAX_CACHE_MSG; i++)
    {
        p_cache_msg = &instance->cache_msg[i];
        if (p_cache_msg->used && p_cache_msg->cmd_buffer)
        {
            bts_tws_ctrl_mailbox_heap_free((void *)p_cache_msg->cmd_buffer);
            p_cache_msg->cmd_buffer = NULL;
        }
        memset(p_cache_msg, 0, sizeof(app_tws_cmd_cache_msg_t));
    }

    memset(instance, 0, sizeof(app_tws_cmd_timer_instance_t));
    bts_tws_ctrl_mailbox_heap_free((void *)instance);
    instance = NULL;
    bts_tws_ctrl_unlock();
}


/*****************************************************************************
 Prototype    : tws_ctrl_thread
 Description  : send tws cmd main thread
 Input        : const void *arg
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/18
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void tws_ctrl_thread(const void *arg)
{
    TWS_MSG_BLOCK *msg_p = NULL;

    while (1)
    {
        bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
        while (!bts_tws_ctrl_mailbox_get(p_tws_ctrl->tws_mailbox, osWaitForever,&msg_p))
        {
            const bt_tws_cmd_instance_t *cmd_handler = bts_tws_find_cmd_instance(msg_p->evt);
            app_tws_cmd_timer_instance_t *p_timer = NULL;
            if (bts_tws_conn_is_besaud_connnected())
            {
                if (cmd_handler->timeout_ms)
                {
                    p_timer = bts_tws_get_cmd_timer_instance(msg_p->evt);
                    if (p_timer)
                    {
                        if (msg_p->arg1)
                        {
                            LOG_I("tws_ctrl_thread:free rsp message 0x%x %p", msg_p->evt, msg_p);
                            bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox,msg_p);
                            //check pend tws cmd msg
                            if (p_timer->cache_msg[0].used)
                            {
                                bts_tws_ctrl_update_curr_msg(p_timer);
                                if(!osTimerIsRunning(tws_cmd_send_timer_id))
                                    osTimerStart(tws_cmd_send_timer_id,TWS_CTRL_TIMER_MS);
                                cmd_handler->tws_cmd_send(p_timer->curr_msg.cmd_buffer, p_timer->curr_msg.cmd_len);
                            }
                            else
                            {
                                bts_tws_ctrl_callback_pending_msg_timeout(p_timer, cmd_handler);
                                bts_tws_remove_cmd_timer_instance(p_timer);
                            }
                        }
                        else
                        {
                            LOG_I("tws_ctrl_thread:locked message timer 0x%x %p refresh=%d", msg_p->evt, msg_p, cmd_handler->param);
                            //need to refresh tws cmd
                            if ((cmd_handler->param & APP_TWS_CMD_REFRESH_MASK) == APP_TWS_CMD_REFRESH_MASK)
                            {
                                //Refresh new msg_p, free old msg_p
                                bts_tws_ctrl_refresh_cache_msg(msg_p, p_timer);
                                bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox,msg_p);
                            }
                            else //No need to refresh tws cmd
                            {
                                bts_tws_ctrl_add_cache_msg(msg_p, p_timer);
                                bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox,msg_p);
                            }
                        }
                    }
                    else
                    {
                        app_tws_cmd_timer_instance_t *p_timer_instance = \
                                (app_tws_cmd_timer_instance_t *)bts_tws_ctrl_mailbox_heap_malloc(sizeof(app_tws_cmd_timer_instance_t));
                        LOG_I("tws_ctrl_thread:send rsp message 0x%x %p %p", msg_p->evt, msg_p, p_timer_instance);
                        memset(p_timer_instance, 0, sizeof(app_tws_cmd_timer_instance_t));
                        bts_tws_ctrl_alloc_cache_msg(msg_p, p_timer_instance);
                        bts_tws_add_cmd_timer_instance(p_timer_instance);

                        if(!osTimerIsRunning(tws_cmd_send_timer_id))
                            osTimerStart(tws_cmd_send_timer_id,TWS_CTRL_TIMER_MS);
                        cmd_handler->tws_cmd_send(msg_p->cmd_buff.cmd_buffer, msg_p->cmd_buff.cmd_len);
                        bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox,msg_p);
                    }

                }
                else
                {
                    if ((cmd_handler->param & APP_TWS_CMD_REFRESH_MASK) == APP_TWS_CMD_REFRESH_MASK)
                    {
                        p_timer = bts_tws_get_without_cmd_timer_instance(msg_p->evt);
                        if (p_timer)
                        {
                            //need to refresh tws cmd
                            //Refresh new msg_p, free old msg_p
                            bts_tws_ctrl_refresh_cache_msg(msg_p, p_timer);
                            bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox,msg_p);
                        }
                        else
                        {
                            app_tws_cmd_timer_instance_t *p_timer_instance = \
                                    (app_tws_cmd_timer_instance_t *)bts_tws_ctrl_mailbox_heap_malloc(sizeof(app_tws_cmd_timer_instance_t));
                            LOG_I("tws_ctrl_thread:send without rsp message 0x%x %p %p", msg_p->evt, msg_p, p_timer_instance);
                            uint16_t len = msg_p->cmd_buff.cmd_len;
                            memset(p_timer_instance, 0, sizeof(app_tws_cmd_timer_instance_t));
                            INIT_LIST_HEAD(&p_timer_instance->node);
                            msg_p->cmd_buff.cmd_len = 1;
                            bts_tws_ctrl_alloc_cache_msg(msg_p, p_timer_instance);
                            bts_tws_add_without_cmd_timer_instance(p_timer_instance);
                            msg_p->cmd_buff.cmd_len = len;
                            cmd_handler->tws_cmd_send(msg_p->cmd_buff.cmd_buffer, msg_p->cmd_buff.cmd_len);
                            bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox, msg_p);
                        }
                    }
                    else
                    {
                        cmd_handler->tws_cmd_send(msg_p->cmd_buff.cmd_buffer, msg_p->cmd_buff.cmd_len);
                        bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox, msg_p);
                    }
                }
            }
            else
            {
                LOG_I("tws_ctrl_thread:tws link loss cmdCode  0x%x 0x%p", msg_p->evt, msg_p);
                if (g_tws_ctrl_cmd_send_fail_cb)
                {
                    g_tws_ctrl_cmd_send_fail_cb(msg_p->evt, msg_p->cmd_buff.cmd_buffer, msg_p->cmd_buff.cmd_len);
                }

                if (cmd_handler->timeout_ms)
                {
                    p_timer = bts_tws_get_cmd_timer_instance(msg_p->evt);
                    LOG_I("tws_cmd: clr send fail tws cmd 0x%x msg %p", cmd_handler->cmdcode, msg_p);
                    if (!p_timer && cmd_handler->rsp_timeout_handler)
                    {
                        cmd_handler->rsp_timeout_handler(msg_p->last_cmdseq, msg_p->cmd_buff.cmd_buffer, msg_p->cmd_buff.cmd_len);
                    }
                }
                bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox, msg_p);
            }
            break;
        }
    }
}

/*****************************************************************************
 Prototype    : bts_tws_ctrl_free_cmd
 Description  : free already in tws_ctrl mail box cmd
 Input        : app_tws_cmd_code_e cmd_code
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2023/2/21
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void bts_tws_ctrl_free_cmd(uint32_t cmd_code)
{
    TWS_MSG_BLOCK *msg_p = NULL;
    int tws_cmd_count = 0;
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

    tws_cmd_count = osMailGetCount(p_tws_ctrl->tws_mailbox);

    if (tws_cmd_count < TWS_CTRL_MAILBOX_MIN)
    {
        return;//too short, no need filter
    }

    LOG_I("[%s]: code_cmd:%04x, mail_cnt:%d",__func__ ,cmd_code, tws_cmd_count);
    TWS_MSG_BLOCK msg = {0,};

    for (uint8_t i=0; i < tws_cmd_count; i++)
    {
        bts_tws_ctrl_mailbox_get(p_tws_ctrl->tws_mailbox, 0, &msg_p);
        if (msg_p)
        {
            msg.evt = msg_p->evt;
            msg.last_cmdseq = msg_p->last_cmdseq;
            msg.arg1 = msg_p->arg1;
            msg.system_time = msg_p->system_time;
            msg.cmd_buff = msg_p->cmd_buff;

            bts_tws_ctrl_mailbox_free(p_tws_ctrl->tws_mailbox, msg_p);
            if (msg.evt != cmd_code)
            {
                bts_tws_ctrl_mailbox_put(p_tws_ctrl->tws_mailbox, &msg);
            }
        }
    }
}

/*****************************************************************************
 Prototype    : bts_tws_ctrl_send_cmd
 Description  : tws ctrl send cmd
 Input        : app_tws_cmd_code_e cmd_code
                uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/17
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
int bts_tws_ctrl_send_cmd(uint32_t cmd_code, uint8_t *p_buff, uint16_t length)
{
    TWS_MSG_BLOCK *p_msg = NULL;
    TWS_MSG_BLOCK msg = {0,};
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    int nRet = 0;
    int tws_cmd_count = 0;

    RUNTIME_ASSERT(p_tws_ctrl, "p_tws_ctrl error");
    RUNTIME_ASSERT(length <= APP_TWS_CTRL_BUFFER_MAX_LEN, "%s p_buff overflow %d", __func__, length);

    tws_cmd_count = osMailGetCount(p_tws_ctrl->tws_mailbox);

    if (tws_cmd_count >= TWS_CTRL_MAILBOX_MAX)
    {
        LOG_I("tws mailbox space in shortage!!!");
        LOG_I("Need=%d, Count=%d, Max=%d", length, tws_cmd_count, TWS_CTRL_MAILBOX_MAX);

        if (tws_cmd_count == TWS_CTRL_MAILBOX_MAX)
        {
            bts_tws_ctrl_mailbox_dump(p_tws_ctrl->tws_mailbox);
        }

        return -1;
    }

    msg.cmd_buff.cmd_len = length;
    msg.cmd_buff.cmd_buffer = p_buff;
    msg.evt = cmd_code&APP_IBRT_FULL_CMD_MASK;
    msg.arg1 = cmd_code&APP_IBRT_CMD_RSP_MASK;

    osMutexWait(tws_ctrl_mutex_id, osWaitForever);
    p_msg = bts_tws_ctrl_mailbox_put(p_tws_ctrl->tws_mailbox, &msg);
    osMutexRelease(tws_ctrl_mutex_id);

    if (!p_msg)
    {
        nRet = -1;
    }
    return nRet;
}

/*****************************************************************************
 Prototype    : bts_tws_ctrl_send_rsp
 Description  : bts_tws_ctrl_send_rsp
 Input        : rsp_code
                uint8_t *p_buff
                uint16_t length
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/17
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
int bts_tws_ctrl_send_rsp(uint16_t rsp_code, uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    TWS_MSG_BLOCK msg = {0,};
    const bt_tws_cmd_instance_t *cmd_handler = NULL;

    RUNTIME_ASSERT(length + sizeof(rsp_code) <= APP_TWS_CTRL_BUFFER_MAX_LEN, "%s p_buff overflow: %u", __func__, length);

    if (!bts_tws_conn_is_besaud_connnected())
    {
        //no tws link, return directly
        LOG_D("ibrt_core:tws cmd send failed, tws link missing rsp_code:%04x", rsp_code);
        return -1;
    }

    msg.cmd_buff.cmd_len = length + sizeof(rsp_code) + sizeof(rsp_seq);
    msg.cmd_buff.cmd_buffer = (uint8_t *)bts_tws_ctrl_mailbox_heap_malloc(msg.cmd_buff.cmd_len);
    *(uint16_t *)msg.cmd_buff.cmd_buffer = rsp_code;
    *(uint16_t *)(msg.cmd_buff.cmd_buffer + sizeof(rsp_code)) = rsp_seq;
    memcpy(msg.cmd_buff.cmd_buffer + sizeof(rsp_code) + sizeof(rsp_seq), p_buff, length);

    msg.evt = APP_TWS_CMD_RSP;

    app_ibrt_send_cmd_rsp(msg.cmd_buff.cmd_buffer, msg.cmd_buff.cmd_len);

    cmd_handler = bts_tws_find_cmd_instance(rsp_code);

    LOG_I("ibrt_core:-------TRS:%04x RSP cmdcode=%s------->", rsp_seq, cmd_handler->log_cmd_code_str);
    bts_tws_ctrl_mailbox_heap_free(msg.cmd_buff.cmd_buffer);

    return 0;
}

uint32_t bts_tws_ctrl_get_mtu_size(void)
{
    if (bts_tws_conn_is_besaud_connnected())
    {
        bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();

        if ((p_tws_ctrl->acl_slot_num >= 8) || (0 == p_tws_ctrl->acl_slot_num))
        {
            // 2DH5
            return 672;
        }
        else
        {
            // 2DH3
            return 360;
        }
    }
    else
    {
        return APP_TWS_CTRL_BUFFER_MAX_LEN;
    }
}

void bts_tws_ctrl_register_send_status_callback(void (*cb)(uint16_t evt, uint8_t* buffer, uint16_t len))
{
    g_tws_ctrl_cmd_send_fail_cb = cb;
}
#endif
