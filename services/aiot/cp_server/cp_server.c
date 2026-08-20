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
#if defined(CP_IN_SAME_EE)
#include "string.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_location.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "cp_accel.h"
#include "cp_server.h"
#include "heap_api.h"

#define CP_HEAP_DEBUG_EN 0
#define CP_HEAP_SIZE (1024 * 128)
static CP_BSS_LOC uint32_t cp_heap_buf[CP_HEAP_SIZE / 4];
static CP_BSS_LOC heap_handle_t cp_heap;

CP_BSS_LOC static CP_TASK_T cp_task[CP_SRV_ID_MAX];

CP_BSS_LOC CP_MSG_T cp_msg;

SRAM_BSS_LOC osMutexId mcu_tx_mutex_id;
SRAM_DATA_LOC osMutexDef(mcu_tx_mutex);

SRAM_BSS_LOC osSemaphoreId mcu_tx_sema_id;
SRAM_DATA_LOC osSemaphoreDef(mcu_tx_sema);

static int cp_server_fill_result(CP_SRV_ID_T id, void *msg)
{
#ifdef MP3_DECODE_IN_CP
    if (id == CP_SRV_ID_MP3)
    {
        CP_MSG_MP3_DEC_T *result_msg = (CP_MSG_MP3_DEC_T *)msg;
        CP_MSG_MP3_DEC_T *mp3_msg = (CP_MSG_MP3_DEC_T *)cp_msg.buf;
        result_msg->result = mp3_msg->result;
    }
    else
#endif
#ifdef AAC_DECODE_IN_CP
    if (id == CP_SRV_ID_AAC_ADTS)
    {
        CP_MSG_AAC_DEC_T *result_msg = (CP_MSG_AAC_DEC_T *)msg;
        CP_MSG_AAC_DEC_T *aac_msg = (CP_MSG_AAC_DEC_T *)cp_msg.buf;
        result_msg->result = aac_msg->result;
    }
    else
#endif
#ifdef OPUS_DECODE_IN_CP
    if (id == CP_SRV_ID_OPUS_DEC)
    {
        CP_MSG_OPUS_DEC_T *result_msg = (CP_MSG_OPUS_DEC_T *)msg;
        CP_MSG_OPUS_DEC_T *opus_msg = (CP_MSG_OPUS_DEC_T *)cp_msg.buf;
        result_msg->result = opus_msg->result;
    }
    else
#endif
#ifdef VOIP_ALG_IN_CP
    if (id == CP_SRV_ID_VOIP_ALG)
    {
        CP_MSG_VOIP_ALG_T *result_msg = (CP_MSG_VOIP_ALG_T *)msg;
        CP_MSG_VOIP_ALG_T *alg_msg = (CP_MSG_VOIP_ALG_T *)cp_msg.buf;
        result_msg->result = alg_msg->result;
    }
    else
#endif
#ifdef AUDIO_PROCESS_IN_CP
    if (id == CP_SRV_ID_EQ_DRC)
    {
        CP_MSG_EQ_DRC_T *result_msg = (CP_MSG_EQ_DRC_T *)msg;
        CP_MSG_EQ_DRC_T *eq_msg = (CP_MSG_EQ_DRC_T *)cp_msg.buf;
        result_msg->result = eq_msg->result;
    }
    else
#endif
#ifdef OPUS_ENCODE_IN_CP
    if (id == CP_SRV_ID_OPUS_ENC)
    {
        CP_MSG_OPUS_ENC_T *result_msg = (CP_MSG_OPUS_ENC_T *)msg;
        CP_MSG_OPUS_ENC_T *opus_enc_msg = (CP_MSG_OPUS_ENC_T *)cp_msg.buf;
        result_msg->result = opus_enc_msg->result;
    }
    else
#endif
#ifdef ALSA_RESAMPLE_IN_CP
    if (id == CP_SRV_ID_RESAMP)
    {
        CP_MSG_RESAMP_T *result_msg = (CP_MSG_RESAMP_T *)msg;
        CP_MSG_RESAMP_T *resample_msg = (CP_MSG_RESAMP_T *)cp_msg.buf;
        result_msg->in_size = resample_msg->in_size;
        result_msg->out_size = resample_msg->out_size;
        result_msg->result = resample_msg->result;
    }
    else
#endif
    {
        TRACE(0,"unsupport msg id:%d", id);
        return -1;
    }
    return 0;
}

static int cp_server_fill_msg(CP_SRV_ID_T id, void *msg)
{
#ifdef MP3_DECODE_IN_CP
    if (id == CP_SRV_ID_MP3)
    {
        CP_MSG_MP3_DEC_T *mp3_msg = (CP_MSG_MP3_DEC_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_MP3;
        memcpy((void *)mp3_msg, msg, sizeof(CP_MSG_MP3_DEC_T));
        memcpy(&mp3_msg->buf_location, (void *)mp3_msg->in_buf_addr, mp3_msg->mp3_bytes);
    }
    else
#endif
#ifdef AAC_DECODE_IN_CP
    if (id == CP_SRV_ID_AAC_ADTS)
    {
        CP_MSG_AAC_DEC_T *aac_adts_msg = (CP_MSG_AAC_DEC_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_AAC_ADTS;
        memcpy((void *)aac_adts_msg, msg, sizeof(CP_MSG_AAC_DEC_T));
        memcpy(&aac_adts_msg->buf_location, (void *)aac_adts_msg->in_buf_addr, *(uint32_t *)aac_adts_msg->in_buf_size_addr);
    }
    else
#endif
#ifdef OPUS_DECODE_IN_CP
    if (id == CP_SRV_ID_OPUS_DEC)
    {
        CP_MSG_OPUS_DEC_T *opus_msg = (CP_MSG_OPUS_DEC_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_OPUS_DEC;
        memcpy((void *)opus_msg, msg, sizeof(CP_MSG_OPUS_DEC_T));
        memcpy(&opus_msg->buf_location, (void *)opus_msg->in_buf_addr, opus_msg->in_buf_size);
    }
    else
#endif
#ifdef VOIP_ALG_IN_CP
    if (id == CP_SRV_ID_VOIP_ALG)
    {
        CP_MSG_VOIP_ALG_T *alg_msg = (CP_MSG_VOIP_ALG_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_VOIP_ALG;
        memcpy((void *)alg_msg, msg, sizeof(CP_MSG_VOIP_ALG_T));
        memcpy(&alg_msg->buf_location, (void *)alg_msg->near_buf_addr, alg_msg->buf_size);
        memcpy(&alg_msg->buf_location + alg_msg->buf_size, (void *)alg_msg->far_buf_addr, alg_msg->buf_size);
    }
    else
#endif
#ifdef AUDIO_PROCESS_IN_CP
    if (id == CP_SRV_ID_EQ_DRC)
    {
        CP_MSG_EQ_DRC_T *eq_msg = (CP_MSG_EQ_DRC_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_EQ_DRC;
        memcpy((void *)eq_msg, msg, sizeof(CP_MSG_EQ_DRC_T));
    }
    else
#endif
#ifdef OPUS_ENCODE_IN_CP
    if (id == CP_SRV_ID_OPUS_ENC)
    {
        CP_MSG_OPUS_ENC_T *opus_enc_msg = (CP_MSG_OPUS_ENC_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_OPUS_ENC;
        memcpy((void *)opus_enc_msg, msg, sizeof(CP_MSG_OPUS_ENC_T));
        memcpy(&opus_enc_msg->buf_location, (void *)opus_enc_msg->in_buf_addr, opus_enc_msg->in_buf_size);
    }
    else
#endif
#ifdef ALSA_RESAMPLE_IN_CP
    if (id == CP_SRV_ID_RESAMP)
    {
        CP_MSG_RESAMP_T *resample_msg = (CP_MSG_RESAMP_T *)cp_msg.buf;
        cp_msg.id = CP_SRV_ID_RESAMP;
        memcpy((void *)resample_msg, msg, sizeof(CP_MSG_RESAMP_T));
    }
    else
#endif
    {
        TRACE(0,"unsupport msg id:%d", id);
        return -1;
    }
    return 0;
}

int cp_server_send_msg_to_cp(CP_SRV_ID_T id, void *msg)
{
    osStatus ret;
    ret = osMutexWait(mcu_tx_mutex_id, osWaitForever);
    if (ret)
    {
        TRACE(0,"%s wait mutex fail:%d", __func__, ret);
        return ret;
    }

    ASSERT(cp_msg.id == CP_SRV_ID_INVALID, "cp_msg is not valid:%d", cp_msg.id);

    if (cp_server_fill_msg(id, msg))
    {
        TRACE(0,"fill buf msg fail");
        goto out;
    }

    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_AIOT_SRV, CP_EVENT_AIOT_SRV_PROCESSING));

    ret = osSemaphoreWait(mcu_tx_sema_id, osWaitForever);
    if (ret < 0)
    {
        TRACE(0,"%s wait task done fail:%d", __func__, ret);
        goto out;
    }
    cp_server_fill_result(id, msg);
    ret = 0;
out:
    cp_msg.id = CP_SRV_ID_INVALID;
    ret = osMutexRelease(mcu_tx_mutex_id);
    if (ret)
    {
        TRACE(0,"%s release mutex fail:%d", __func__, ret);
    }
    return ret;
}

void cp_server_register_task(CP_SRV_ID_T id, CP_TASK_T task_handler)
{
    if (cp_accel_init_done() == 0)
        TRACE(0,"%s, warning CP is not init", __func__);
    while (cp_accel_init_done() == 0)
        ;
    if (cp_task[id] != NULL)
        TRACE(0,"%s, warning cp_task%d is not NULL. old hdr:%p", __func__, id, cp_task[id]);

    cp_task[id] = task_handler;

    TRACE(0,"cp_task[%d] is %p", id, cp_task[id]);
}

osStatus cp_server_proc(CP_SRV_ID_T id, void *msg, int len)
{
    osStatus ret;
    ret = osMutexWait(mcu_tx_mutex_id, osWaitForever);
    if (ret)
    {
        TRACE(0,"%s wait mutex fail:%d", __func__, ret);
        return ret;
    }

    ASSERT(cp_msg.id == CP_SRV_ID_INVALID, "cp_msg is not valid:%d", cp_msg.id);

    cp_msg.id = id;
    memcpy((char *)cp_msg.buf, msg, len);

    cp_accel_send_event_mcu2cp(CP_BUILD_ID(CP_TASK_AIOT_SRV, CP_EVENT_AIOT_SRV_PROCESSING));

    ret = osSemaphoreWait(mcu_tx_sema_id, osWaitForever);
    if (ret < 0)
    {
        TRACE(0,"%s wait task done fail:%d", __func__, ret);
        goto out;
    }

    memcpy(msg, (char *)cp_msg.buf, len);

    ret = 0;
out:
    cp_msg.id = CP_SRV_ID_INVALID;
    ret = osMutexRelease(mcu_tx_mutex_id);
    if (ret)
    {
        TRACE(0,"%s release mutex fail:%d", __func__, ret);
    }

    //TRACE("%s done", __func__);

    return ret;
}

static CP_SRV_ID_T _cp_server_alloc(void)
{
    CP_SRV_ID_T id = CP_SRV_ID_MAX;
    for (int i=CP_SRV_ID_NUM; i<CP_SRV_ID_MAX; i++) {
        if (cp_task[i] == NULL) {
            id = i;
            break;
        }
    }
    return id;
}

CP_SRV_ID_T cp_server_register(CP_TASK_T task_handler)
{
    CP_SRV_ID_T id = _cp_server_alloc();
    if (id == CP_SRV_ID_MAX) {
        TRACE(0,"%s, warning CP id alloc fail", __FUNCTION__);
    }
    cp_server_register_task(id, task_handler);
    TRACE(0,"%s, CP id=%d for handler %p", __FUNCTION__, id, task_handler);
    return id;
}

static CP_TEXT_SRAM_LOC uint32_t cp_server_main()
{
    CP_SRV_ID_T id = cp_msg.id;

    // TRACE(0,"cp get new msg:%d. task:%p", id, cp_task[id]);
    if (id < CP_SRV_ID_MAX)
    {
        if (cp_task[id])
        {
            cp_task[id]((void *)&cp_msg.buf);
            cp_accel_send_event_cp2mcu(CP_BUILD_ID(CP_TASK_AIOT_SRV, CP_EVENT_AIOT_SRV_PROCESSING));
        }
        else
        {
            TRACE(0,"%s, warning: cp_task%d is NULL", __func__, id);
        }
    }
    return 0;
}

uint32_t cp_server_msg_handler_mcu(uint32_t event)
{
    osStatus ret;
    ret = osSemaphoreRelease(mcu_tx_sema_id);
    if (ret)
    {
        TRACE(0,"release semaphore fail:%d", ret);
    }
    return ret;
}

static struct cp_task_desc TASK_DESC_AIOT = {CP_ACCEL_STATE_CLOSED, (CP_ACCEL_CP_MAIN)cp_server_main, NULL, (CP_ACCEL_EVT_HDLR)cp_server_msg_handler_mcu, NULL};
int cp_server_init(void)
{
    int ret;

    //doesn't print trace in this file before cp is ready, beacuse it's trace string is located in cp_data section
    //TRACE(0,"cp_server_init");

    ret = cp_accel_open(CP_TASK_AIOT_SRV, &TASK_DESC_AIOT);
    if (ret)
        TRACE(0,"open cp fail:%d", ret);

    //CP JTAG ENALE
    //*(volatile uint32_t *)0x4000005c |= (1<<25);

    while (cp_accel_init_done() == 0);

    mcu_tx_mutex_id = osMutexCreate((osMutex(mcu_tx_mutex)));
    ASSERT(mcu_tx_mutex_id, "fail to create mutex");

    mcu_tx_sema_id = osSemaphoreCreate((osSemaphore(mcu_tx_sema)), 0);
    ASSERT(mcu_tx_sema_id, "fail to create semaphore");

    cp_msg.id = CP_SRV_ID_INVALID;

    return 0;
}

CP_TEXT_SRAM_LOC void *cp_heap_malloc(uint32_t size)
{
    if (cp_heap == NULL)
    {
        if (cp_accel_init_done() == 0)
            TRACE(0,"CP is not init");
        while (cp_accel_init_done() == 0);
        ASSERT(cp_accel_init_done(), "cp is not init");
        cp_heap = heap_register(cp_heap_buf, sizeof(cp_heap_buf));
        ASSERT(cp_heap, "register heap fail");
        TRACE(0,"cp heap size: %d", heap_free_size(cp_heap));
    }

    void *ret;
    ret = heap_malloc(cp_heap, size);
#if CP_HEAP_DEBUG_EN
    TRACE(0,"[cp_heap_debug] alloc %p, size %d, free_size %d", ret, size, heap_free_size(cp_heap));
#endif
    return ret;
}

CP_TEXT_SRAM_LOC void *cp_heap_calloc(uint32_t count, uint32_t size)
{
    void *ret = NULL;
    ret = cp_heap_malloc(count * size);
    if (ret)
        memset(ret, 0, count * size);
    return ret;
}

CP_TEXT_SRAM_LOC void cp_heap_free(void *p)
{
    heap_free(cp_heap, p);
#if CP_HEAP_DEBUG_EN
    TRACE(0,"[cp_heap_debug] free %p, free_size %d", p, heap_free_size(cp_heap));
#endif
}

CP_TEXT_SRAM_LOC void *cp_heap_realloc(void *p, uint32_t size)
{
    return heap_realloc(cp_heap, p, size);
}

CP_TEXT_SRAM_LOC void cp_heap_memory_info(uint32_t *total, uint32_t *used, uint32_t *max_used)
{
    heap_memory_info(cp_heap, total, used, max_used);
}

#endif
