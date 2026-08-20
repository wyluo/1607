/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#if defined(OPENAMP_ENABLE)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include "openamp/open_amp.h"
#include <metal/alloc.h>

#include <metal/irq.h>
#include "rptun/rptun_openamp.h"

#include "hal_trace.h"
#include "system_subsys.h"

#include "cmsis_os.h"
#include "cmsis.h"
#define SHUTDOWN_MSG    0xEF56A55A
#define RPMSG_SERVICE_NAME         "rpmsg-rptun"
/* Globals */
#define rpmsg_Queue_OBJ 4

typedef struct {
    uint8_t Buf[128];
    uint32_t size;
} rpmsg_Queue_OBJ_t;

struct _payload {
    unsigned long size;
    unsigned char data[];
};
POSSIBLY_UNUSED
static char *rpmsg_service_name = NULL;

/*
    openamp thread for target
*/
#ifdef OPENAMP_TARGET
rpmsg_Queue_OBJ_t target_receive_msg;
osMessageQueueId_t target_rpmsg_Queue;
static rpmsg_Queue_OBJ_t target_data;
const osMessageQueueAttr_t target_rpmsg_Queue_Attr =
{
    .name = "target_rpmsg_Queue_ID",
};

static osThreadId target_thread_tid = NULL;
static struct rpmsg_endpoint lept_target;
static int shutdown_req;

struct target_rcv_msg {
    void *data;
    size_t len;
    struct rpmsg_endpoint *ept;
    struct target_rcv_msg *next;
};
static struct target_rcv_msg *rpmsg_list;

static atomic_int target_nokick;

struct target_dev {
    char name[RPMSG_NAME_SIZE];
};

static bool target_receive = false;
static bool target_send = false;
static int rpmsg_endpoint_target_cb(struct rpmsg_endpoint *ept, void *data, size_t len,
                                    uint32_t src, void *priv)
{
    (void)src;
    (void)priv;
    struct target_rcv_msg *rpmsg_node, *p_msg;

    /* On reception of a shutdown we signal the application to terminate */
    if ((*(unsigned int *)(((char *)data)+4)) == SHUTDOWN_MSG) {
        TRACE(0,"shutdown message is received.\r\n");
        shutdown_req = 1;
        return RPMSG_SUCCESS;
    }

    rpmsg_node = metal_allocate_memory(sizeof(*rpmsg_node));
    if (!rpmsg_node) {
        TRACE(0,"rpmsg_node allocation failed\r\n");
        return -1;
    }
    rpmsg_hold_rx_buffer(ept, data);
    rpmsg_node->ept = ept;
    rpmsg_node->data = data;
    rpmsg_node->len = len;
    rpmsg_node->next = NULL;

    target_data.size = ((struct _payload *)rpmsg_node->data)->size;
    for(int i = 0;i < target_data.size;i++)
        target_data.Buf[i] = ((struct _payload *)rpmsg_node->data)->data[i];


    target_receive = true;

    // TRACE(0,"target_receive_str = %s \n",((char *)(rpmsg_node->data))+4);
    if (!rpmsg_list)
        rpmsg_list = rpmsg_node;
    else {
        p_msg = rpmsg_list;
        while (p_msg->next)
            p_msg = p_msg->next;
        p_msg->next = rpmsg_node;
    }
    atomic_flag_clear(&target_nokick);
    osSignalSet(target_thread_tid,0x10);
    return RPMSG_SUCCESS;
}

static void rpmsg_target_unbind(struct rpmsg_endpoint *ept)
{
    (void)ept;
    TRACE(0,"unexpected Remote endpoint destroy\r\n");
    shutdown_req = 1;
    atomic_flag_clear(&target_nokick);
}

static int app_target(void *priv)
{
    int ret;
    struct target_rcv_msg *rpmsg_node;
    struct rpmsg_device *rdev;
    uint32_t max_size;

    TRACE(0,"Waiting for rpmsg endpoint ready...\r\n");

    while (!is_rpmsg_ept_ready(&lept_target))
        hal_sys_timer_delay(MS_TO_TICKS(10));

    TRACE(0,"Successfully binding rpmsg endpoint.\r\n");
    rdev = lept_target.rdev;

    max_size = rpmsg_virtio_get_buffer_size(rdev);
    if ((int32_t) max_size < 0) {
        TRACE(0,"No available buffer size.\r\n");
        return -1;
    }
    max_size -= sizeof(struct _payload);
    struct _payload *i_payload;
    i_payload = rpmsg_get_tx_payload_buffer(&lept_target, &max_size, 1);

    while(1) {
        if(target_send){ //target send to controller
            target_send = false;
            osMessageQueueGet(target_rpmsg_Queue,&target_receive_msg,NULL,osWaitForever);
            uint32_t flags = metal_irq_save_disable();

            if (!i_payload) {
                TRACE(0,"Failed to get payload...\r\n");
                break;
            }

            i_payload->size = target_receive_msg.size;
            /* Mark the data buffer. */
            for(int j = 0;j < 128;j++)
            {
                i_payload->data[j] = target_receive_msg.Buf[j];
            }

            // TRACE(0,"target_send_str = %s \n",i_payload->data);

            metal_sleep_usec(100 * 1000);

            ret = rpmsg_send(&lept_target, i_payload,
                    (sizeof(unsigned long)) + i_payload->size);
            if (ret < 0) {
                TRACE(0,"rpmsg_send failed\r\n");
                return ret;
            }
            metal_irq_restore_enable(flags);
        }else if(target_receive){
            target_receive = false;

            uint32_t flags = metal_irq_save_disable();
            while (rpmsg_list) {
                /* Send data back to host */
                ret = rpmsg_send(rpmsg_list->ept, rpmsg_list->data,
                        rpmsg_list->len);
                if (ret < 0) {
                    TRACE(0,"rpmsg_send failed\r\n");
                    return ret;
                }
                rpmsg_release_rx_buffer(rpmsg_list->ept,
                        rpmsg_list->data);

                rpmsg_node = rpmsg_list;
                rpmsg_list = rpmsg_list->next;

                metal_free_memory(rpmsg_node);
            }
            metal_irq_restore_enable(flags);
        }
        /* we got a shutdown request, exit */
        if (shutdown_req) {
            break;
        }
    }
    rpmsg_destroy_ept(&lept_target);

    return 0;
}

static void rpmsg_target_created(struct rpmsg_device *rdev, void *priv)
{
    int ret;
    TRACE(0,"%s annouce the serice", __func__);
    ret = rpmsg_create_ept(&lept_target, rdev, rpmsg_service_name,
                   RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
                   rpmsg_endpoint_target_cb, rpmsg_target_unbind);
    if (ret) {
        TRACE(0,"Failed to create endpoint.\r\n");
        return;
    }
    //remoteproc
    lept_target.priv = priv;
    return;
}

static void rpmsg_target_destroy(struct rpmsg_device *rdev, void *priv)
{
    TRACE(0,"%s", __func__);
}

static bool rpmsg_target_ns_match(struct rpmsg_device *rdev,
                       void *priv,
                       const char *name, uint32_t dest)
{
    struct target_dev *dev = priv;

    TRACE(0,"echo ns match %s dev name %s dest %d", name, dev->name, dest);
    return !strcmp(name, dev->name);
}

static void rpmsg_target_ns_bind(struct rpmsg_device *rdev,
                      void *priv,
                      const char *name, uint32_t dest)
{
    TRACE(0,"echo ns bind %s %d", name, dest);
}

static void rpmsg_target(void *arg)
{
    static struct target_dev target_dev;

    atomic_init(&target_nokick, 1);
    rpmsg_list = NULL;

    target_rpmsg_Queue = osMessageQueueNew(rpmsg_Queue_OBJ,sizeof(target_receive_msg),&target_rpmsg_Queue_Attr);

    target_thread_tid = osThreadGetId();

    strncpy(&target_dev.name[0], rpmsg_service_name, sizeof(target_dev.name));

    TRACE(0,"Starting rpmsg_target\r\n");

    rpmsg_register_callback(&target_dev,
                rpmsg_target_created,
                rpmsg_target_destroy,
                rpmsg_target_ns_match,
                rpmsg_target_ns_bind);
    app_target(&target_dev);

    TRACE(0,"Stopping rpmsg_target\r\n");

    osThreadExit();
}

int rpmsg_target_init(char *str)
{
    if(str == NULL)
        rpmsg_service_name = RPMSG_SERVICE_NAME;
    else
        rpmsg_service_name = str;

    osThreadAttr_t threadattr_rpmsg_target;
    memset(&threadattr_rpmsg_target, 0, sizeof(osThreadAttr_t));
    threadattr_rpmsg_target.name = "rpmsg_target";
    threadattr_rpmsg_target.attr_bits = osThreadDetached;
    threadattr_rpmsg_target.stack_size = 4096;
    threadattr_rpmsg_target.priority = osPriorityLow;
    osThreadNew((osThreadFunc_t)rpmsg_target, NULL, &threadattr_rpmsg_target);

    return 0;
}

osStatus_t rpmsg_target_put_rawdata(const void *data, uint32_t size)
{
    rpmsg_Queue_OBJ_t *msg;
    osStatus_t status = osErrorOS;

    if(size > 128)
        return status;

    target_send = true;

    msg = (rpmsg_Queue_OBJ_t *)data;
    msg->size = size;

    status = osMessageQueuePut(target_rpmsg_Queue, msg, 0U, osWaitForever);

    osSignalSet(target_thread_tid,0x01);

    return status;
}

void *rpmsg_get_target_rawdata(void)
{
    return (void *)(&target_data);
}
#endif/* OPENAMP_TARGET */


/*
    openamp thread for controller
*/
#if defined(OPENAMP_CONTROLLER)
rpmsg_Queue_OBJ_t controller_receive_msg;
osMessageQueueId_t controller_rpmsg_Queue;
static rpmsg_Queue_OBJ_t controller_data;
const osMessageQueueAttr_t controller_rpmsg_Queue_Attr =
{
    .name = "controller_rpmsg_Queue_ID",
};

static osThreadId controller_thread_tid = NULL;

static atomic_int controller_nokick;

struct controller_dev {
    char name[RPMSG_NAME_SIZE];
};

struct controller_rcv_msg {
    struct _payload *payload;
    size_t len;
    struct rpmsg_endpoint *ept;
};
static struct controller_rcv_msg rcv_msg;

static struct rpmsg_endpoint lept_controller;
static int ept_deleted;
static int rpmsg_check_controller_rcv_msg(struct controller_rcv_msg *rcv_msg, uint32_t exp_num)
{
    int i, ret = RPMSG_SUCCESS;
    struct _payload *r_payload = rcv_msg->payload;

    if (r_payload->size == 0) {
        TRACE(0," Invalid size of package is received.\r\n");
        ret = RPMSG_ERR_PARAM;
        goto out;
    }

    /* Validate data buffer integrity. */
    for (i = 0; i < (int)r_payload->size; i++) {
        if (r_payload->data[i] != controller_receive_msg.Buf[i]) {
            TRACE(0,"Data corruption at index %d\r\n", i);
            ret = RPMSG_ERR_PARAM;
            goto out;
        }
    }
out:
    rpmsg_release_rx_buffer(rcv_msg->ept, r_payload);
    return ret;
}

static int rpmsg_endpoint_controller_cb(struct rpmsg_endpoint *ept, void *data, size_t len,
                 uint32_t src, void *priv)
{
    (void)src;
    (void)priv;

    rpmsg_hold_rx_buffer(ept, data);
    rcv_msg.ept = ept;
    rcv_msg.payload = (struct _payload *)data;
    rcv_msg.len = len;

    memset(&controller_data, 0, sizeof(controller_data));
    controller_data.size = rcv_msg.payload->size;
    for(int i = 0;i < rcv_msg.payload->size;i++)
        controller_data.Buf[i] = rcv_msg.payload->data[i];

    osSignalSet(controller_thread_tid,0x10);

    atomic_flag_clear(&controller_nokick);
    return RPMSG_SUCCESS;
}

static void rpmsg_controller_unbind(struct rpmsg_endpoint *ept)
{
    (void)ept;
    rpmsg_destroy_ept(&lept_controller);
    TRACE(0,"echo test: service is destroyed\r\n");
    ept_deleted = 1;
}

static int app_controller(void *priv)
{
    int ret;
    uint32_t max_size;
    int expect_rnum = -1;
    struct rpmsg_device *rdev;
    osEvent wait_event;

    while (!is_rpmsg_ept_ready(&lept_controller))
        hal_sys_timer_delay(MS_TO_TICKS(10));

    rdev = lept_controller.rdev;

    max_size = rpmsg_virtio_get_buffer_size(rdev);
    if ((int32_t) max_size < 0) {
        TRACE(0,"No available buffer size.\r\n");
        return -1;
    }
    max_size -= sizeof(struct _payload);
    TRACE(0,"RPMSG endpoint is binded with remote.\r\n");

    while(1){
        wait_event = osSignalWait(0x0, osWaitForever);

        if(wait_event.value.signals & 0x01){ //controller send to target
            struct _payload *i_payload;
            i_payload = rpmsg_get_tx_payload_buffer(&lept_controller, &max_size, 1);
            if (!i_payload) {
                TRACE(0,"Failed to get payload...\r\n");
                break;
            }
            osMessageQueueGet(controller_rpmsg_Queue,&controller_receive_msg,NULL,osWaitForever);

            i_payload->size = controller_receive_msg.size;
            /* Mark the data buffer. */
            for(int j = 0;j < 128;j++)
            {
                i_payload->data[j] = controller_receive_msg.Buf[j];
            }

            // TRACE(0,"controller_send_str = %s \n",i_payload->data);

            metal_sleep_usec(100 * 1000);

            ret = rpmsg_send_nocopy(&lept_controller, i_payload,
                    (sizeof(unsigned long)) + i_payload->size);
            if (ret < 0) {
                TRACE(0,"Failed to send data...\r\n");
                break;
            }
            expect_rnum++;

            osSignalWait(0x10, osWaitForever);

            rpmsg_check_controller_rcv_msg(&rcv_msg, expect_rnum);
        }
        else if(wait_event.value.signals & 0x10){
            // TRACE(0,"controller_receive_str = %s \n",controller_data.Buf);
            rpmsg_release_rx_buffer(rcv_msg.ept, rcv_msg.payload);
            TRACE(0,"target send data to controller\r\n");
        }

        if (ept_deleted)
            break;
    }
    /* Destroy the RPMsg endpoint */
    rpmsg_destroy_ept(&lept_controller);

    return 0;
}

static bool rpmsg_controller_ns_match(struct rpmsg_device *rdev,
                       void *priv,
                       const char *name, uint32_t dest)
{
    struct controller_dev *dev = priv;

    TRACE(0,"ns match %s dev name %s dest %d", name, dev->name, dest);
    return !strcmp(name, dev->name);
}

static void rpmsg_controller_ns_bind(struct rpmsg_device *rdev,
                      void *priv,
                      const char *name, uint32_t dest)
{
    int ret;
    TRACE(0,"ns bind %s %d", name, dest);
    /* Create RPMsg endpoint */
    ret = rpmsg_create_ept(&lept_controller, rdev, rpmsg_service_name,
            RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
            rpmsg_endpoint_controller_cb, rpmsg_controller_unbind);

    if (ret) {
        TRACE(0,"Failed to create RPMsg endpoint.\r\n");
        return;
    }
}

static void rpmsg_controller(void *arg)
{
    static struct controller_dev controller_dev;
    controller_rpmsg_Queue = osMessageQueueNew(rpmsg_Queue_OBJ,sizeof(controller_receive_msg),&controller_rpmsg_Queue_Attr);

    controller_thread_tid = osThreadGetId();

    atomic_init(&controller_nokick, 1);

    strncpy(&controller_dev.name[0], rpmsg_service_name, sizeof(controller_dev.name));
    TRACE(0,"Starting rpmsg_controller");

    rpmsg_register_callback(&controller_dev,
                NULL,
                NULL,
                rpmsg_controller_ns_match,
                rpmsg_controller_ns_bind);

    app_controller(&controller_dev);

    TRACE(0,"Stopping rpmsg_controller\r\n");

    osThreadExit();
}

int rpmsg_controller_init(char *str)
{
    if(str == NULL)
        rpmsg_service_name = RPMSG_SERVICE_NAME;
    else
        rpmsg_service_name = str;

    osThreadAttr_t threadattr_rpmsg_controller;
    memset(&threadattr_rpmsg_controller, 0, sizeof(osThreadAttr_t));
    threadattr_rpmsg_controller.name = "rpmsg_controller";
    threadattr_rpmsg_controller.attr_bits = osThreadDetached;
    threadattr_rpmsg_controller.stack_size = 2048;
    threadattr_rpmsg_controller.priority = osPriorityLow;
    osThreadNew((osThreadFunc_t)rpmsg_controller, NULL, &threadattr_rpmsg_controller);

    return 0;
}

osStatus_t rpmsg_controller_put_rawdata(const void *data, uint32_t size)
{
    rpmsg_Queue_OBJ_t *msg;
    osStatus_t status = osErrorOS;

    if(size > 128)
        return status;

    msg = (rpmsg_Queue_OBJ_t *)data;
    msg->size = size;

    status = osMessageQueuePut(controller_rpmsg_Queue, msg, 0U, osWaitForever);

    osSignalSet(controller_thread_tid,0x01);

    return status;
}

void *rpmsg_get_controller_rawdata(void)
{
    return (void *)(&controller_data);
}
#endif /* OPENAMP_CONTROLLER */
#endif /* OPENAMP_ENABLE */

