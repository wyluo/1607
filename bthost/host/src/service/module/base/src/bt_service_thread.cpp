/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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

/*****************************header include********************************/
#include <stdlib.h>
#include <string.h>
#include "cmsis_os.h"

#include "bthost_logger.h"
#include "bt_service_buf.h"
#include "bt_service_thread.h"

/*********************external function declaration*************************/

/************************private macro defination***************************/
#define BT_SVC_THREAD_SIGNAL         1
#define BT_SVC_THREAD_NAME           "bt_service_thread"
#define BT_SVC_THREAD_PRIORITY       osPriorityAboveNormal
#ifndef BT_SVC_THREAD_STACK_SIZE
#define BT_SVC_THREAD_STACK_SIZE     (1024*3)
#endif

#define BT_SVC_THREAD_TASK_MAX       10

#define BT_SVC_THREAD_MAIL_MAX       60

/************************private type defination****************************/
typedef struct
{
    void     (*func)(uint8_t* param, int param_len);
    uint32_t param_len;
    uint8_t  *param;
} bt_svc_base_mbox_pkt_t;

typedef struct
{
    osMailQId      mail_id;

    osMutexId      mutex_id;
    osMutexAttr_t  mutex_attr;
    osMutexId      msg_mutex_id;
    osMutexAttr_t  msg_mutex_attr;

    osThreadAttr_t thread_attr;
    osThreadId     thread_id;

    void (*task_func[BT_SVC_THREAD_TASK_MAX])(void);
    uint8_t stack_buffer[BT_SVC_THREAD_STACK_SIZE] __attribute__((aligned(8)));
} bt_svc_base_thread_env_t;

/**********************private function declaration*************************/

/************************private variable defination************************/
osMailQDef(bt_svc_thread_mbox, BT_SVC_THREAD_MAIL_MAX, bt_svc_base_mbox_pkt_t);
static bt_svc_base_thread_env_t bt_svc_thread_env = {0};

static void bt_svc_base_thread_msg_free(bt_svc_base_mbox_pkt_t* msg)
{
    osMutexAcquire(bt_svc_thread_env.msg_mutex_id, osWaitForever);
    if (msg && msg->param && (msg->param_len > sizeof(uint8_t*)))
    {
        bt_svc_base_buf_free(msg->param);
    }
    osMailFree(bt_svc_thread_env.mail_id, msg);
    osMutexRelease(bt_svc_thread_env.msg_mutex_id);
}

static bt_svc_base_mbox_pkt_t* bt_svc_base_thread_msg_get()
{
    osEvent evt;
    bt_svc_base_mbox_pkt_t* mail = NULL;

    osMutexAcquire(bt_svc_thread_env.msg_mutex_id, osWaitForever);
    evt = osMailGet(bt_svc_thread_env.mail_id, 0);
    if (evt.status == osEventMail)
    {
        mail = (bt_svc_base_mbox_pkt_t *)evt.value.p;
    }
    osMutexRelease(bt_svc_thread_env.msg_mutex_id);

    return mail;
}

static bool bt_svc_base_thread_msg_push(void (*func)(uint8_t *param, int param_len),
                uint8_t *param, uint32_t param_len)
{
    uint8_t* temp_buf = 0;
    osStatus status = (osStatus)osErrorValue;
    bt_svc_base_mbox_pkt_t* mail = NULL;

    osMutexAcquire(bt_svc_thread_env.msg_mutex_id, osWaitForever);
    if(!bt_svc_thread_env.thread_id)
    {
        LOG_W("[%s][%d]: ", __FUNCTION__, __LINE__);
        goto RETURN_END;
    }

    mail = (bt_svc_base_mbox_pkt_t*)osMailAlloc(bt_svc_thread_env.mail_id, 0);
    if (mail == NULL)
    {
        RUNTIME_ASSERT(0, "[%s][%d]: MailCAlloc fail", __FUNCTION__, __LINE__);
        goto RETURN_END;
    }

    memset(mail, 0, sizeof(bt_svc_base_mbox_pkt_t));

    mail->func = func;
    if (param && param_len)
    {
        if (param_len > sizeof(uint8_t*))
        {
            mail->param = bt_svc_base_buf_malloc(param_len);
            if(!mail->param)
            {
                osMailFree(bt_svc_thread_env.mail_id, mail);
                RUNTIME_ASSERT(0, "[%s][%d]: malloc fail", __FUNCTION__, __LINE__);
                goto RETURN_END;
            }
            memcpy(mail->param, param, param_len);
        }
        else
        {
            temp_buf = (uint8_t*)&mail->param;
            memcpy(temp_buf, param, param_len);
        }

        mail->param_len = param_len;
    }

    status = osMailPut(bt_svc_thread_env.mail_id, mail);
    if (osOK != status)
    {
        if (mail->param_len > sizeof(uint8_t*))
        {
            bt_svc_base_buf_free(mail->param);
        }
        osMailFree(bt_svc_thread_env.mail_id, mail);
        RUNTIME_ASSERT(0, "[%s][%d]: MailPut fail !", __FUNCTION__, __LINE__);
        goto RETURN_END;
    }

RETURN_END:
    osMutexRelease(bt_svc_thread_env.msg_mutex_id);

    bt_svc_base_thread_send_signal();

    return (status == osOK)? true:false;
}

static void bt_svc_base_thread_msg_init()
{
    bt_svc_thread_env.mail_id = osMailCreate(osMailQ(bt_svc_thread_mbox), NULL);
    RUNTIME_ASSERT(bt_svc_thread_env.mail_id, "%s:%d: failed! ", __FUNCTION__, __LINE__);
    bt_svc_thread_env.msg_mutex_attr.attr_bits =osMutexRecursive;
    bt_svc_thread_env.msg_mutex_id = osMutexNew(&bt_svc_thread_env.msg_mutex_attr);
    RUNTIME_ASSERT(bt_svc_thread_env.msg_mutex_id, "%s:%d: failed! ", __FUNCTION__, __LINE__);
}

static void bt_svc_base_thread_msg_deinit()
{
    bt_svc_base_mbox_pkt_t* mail = NULL;

    osMutexAcquire(bt_svc_thread_env.msg_mutex_id, osWaitForever);
    do
    {
        mail = bt_svc_base_thread_msg_get();
        bt_svc_base_thread_msg_free(mail);
    } while(mail);
    osMutexRelease(bt_svc_thread_env.msg_mutex_id);
    osMutexDelete(bt_svc_thread_env.msg_mutex_id);
}

static void bt_svc_base_thread_handle(void *arg)
{
    uint8_t* temp_buf = 0;
    bt_svc_base_mbox_pkt_t* mail = NULL;

    LOG_D("[%s][%d]: ", __FUNCTION__, __LINE__);
    while(1)
    {
        osSignalWait(BT_SVC_THREAD_SIGNAL, osWaitForever);

        osMutexAcquire(bt_svc_thread_env.mutex_id, osWaitForever);
        for (int i=0; i<BT_SVC_THREAD_TASK_MAX; i++)
        {
            if(bt_svc_thread_env.task_func[i])
            {
                bt_svc_thread_env.task_func[i]();
            }
        }
        osMutexRelease(bt_svc_thread_env.mutex_id);

        do
        {
            mail = bt_svc_base_thread_msg_get();
            if (mail)
            {
                if (mail->param_len > sizeof(uint8_t*))
                {
                    mail->func(mail->param, mail->param_len);
                }
                else
                {
                    temp_buf = (uint8_t*)&mail->param;
                    mail->func(temp_buf, mail->param_len);
                }

                bt_svc_base_thread_msg_free(mail);
            }
        } while(mail);

    }
    LOG_D("[%s][%d]: ", __FUNCTION__, __LINE__);
}

void bt_svc_base_thread_init()
{
    if(bt_svc_thread_env.thread_id)
    {
        return;
    }

    bt_svc_thread_env.thread_attr.name       = BT_SVC_THREAD_NAME;
    bt_svc_thread_env.thread_attr.attr_bits  = osThreadDetached;
    bt_svc_thread_env.thread_attr.priority   = BT_SVC_THREAD_PRIORITY;
    bt_svc_thread_env.thread_attr.stack_size = BT_SVC_THREAD_STACK_SIZE;
    bt_svc_thread_env.thread_attr.stack_mem = bt_svc_thread_env.stack_buffer;
    bt_svc_thread_env.thread_attr.tz_module = 1;
    bt_svc_thread_env.thread_id = osThreadNew(bt_svc_base_thread_handle,
                                    NULL, &bt_svc_thread_env.thread_attr);
    RUNTIME_ASSERT(bt_svc_thread_env.thread_id, "bt_svc_base_thread creat failed");

    bt_svc_base_thread_msg_init();

    bt_svc_thread_env.mutex_attr.name = "bt_svc_thread_mutex";
    bt_svc_thread_env.mutex_attr.attr_bits = osMutexRecursive;
    bt_svc_thread_env.msg_mutex_attr.cb_mem = NULL;
    bt_svc_thread_env.msg_mutex_attr.cb_size = 0U;
    bt_svc_thread_env.mutex_id = osMutexNew(&bt_svc_thread_env.mutex_attr);
    RUNTIME_ASSERT(bt_svc_thread_env.mutex_id, "%s:%d: failed! ", __FUNCTION__, __LINE__);
}

void bt_svc_base_thread_deinit()
{
    osStatus evt;

    bt_svc_base_thread_msg_deinit();

    osMutexAcquire(bt_svc_thread_env.mutex_id, osWaitForever);
    if(bt_svc_thread_env.thread_id)
    {
        evt = osThreadTerminate(bt_svc_thread_env.thread_id);
        if (evt != osOK)
        {
            osMutexRelease(bt_svc_thread_env.mutex_id);
            LOG_E("[%s][%d]: fail!!!", __FUNCTION__, __LINE__);
            return;
        }
    }

    LOG_D("[%s][%d]: ", __FUNCTION__, __LINE__);
    bt_svc_thread_env.thread_id = NULL;
    osMutexRelease(bt_svc_thread_env.mutex_id);
    osMutexDelete(bt_svc_thread_env.mutex_id);

    memset(&bt_svc_thread_env, 0, sizeof(bt_svc_thread_env));
}

osThreadId_t bt_svc_base_thread_get_id()
{
    return bt_svc_thread_env.thread_id;
}

bool bt_svc_base_thread_add_task(void (*func)(void))
{
    bool ret = false;

    osMutexAcquire(bt_svc_thread_env.mutex_id, osWaitForever);
    for (int i=0; i<BT_SVC_THREAD_TASK_MAX; i++)
    {
        if(!bt_svc_thread_env.task_func[i])
        {
            bt_svc_thread_env.task_func[i] = func;
            ret = true;
            break;
        }
    }
    osMutexRelease(bt_svc_thread_env.mutex_id);

    LOG_D("[%s][%d]: ", __FUNCTION__, __LINE__);
    return ret;
}

bool bt_svc_base_thread_delete_task(void (*func)(void))
{
    bool ret = false;

    osMutexAcquire(bt_svc_thread_env.mutex_id, osWaitForever);
    for (int i=0; i<BT_SVC_THREAD_TASK_MAX; i++)
    {
        if(bt_svc_thread_env.task_func[i] == func)
        {
            bt_svc_thread_env.task_func[i] = NULL;
            ret = true;
            break;
        }
    }
    osMutexRelease(bt_svc_thread_env.mutex_id);

    LOG_D("[%s][%d]: ", __FUNCTION__, __LINE__);
    return ret;
}

void bt_svc_base_thread_set_priority(uint32_t priority)
{
    osThreadSetPriority(bt_svc_thread_env.thread_id, (osPriority)priority);
}

void bt_svc_base_thread_send_signal()
{
    if (bt_svc_thread_env.thread_id)
    {
        osSignalSet(bt_svc_thread_env.thread_id, BT_SVC_THREAD_SIGNAL);
    }
}

bool bt_svc_base_thread_run_func(void (*func)(uint8_t *param, int param_len),
        uint8_t *param, int param_len)
{
    if (!func)
    {
        return false;
    }

    return bt_svc_base_thread_msg_push(func, param, param_len);
}


