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
#include <stdio.h>
#include <string.h>
#include "cmsis_os.h"
#include "bluetooth_bt_api.h"
#include "besbt.h"
#include "cqueue.h"
#include "bts_tws_queue.h"
#include "bthost_logger.h"
int inline bts_tws_queue_mutex_lock(ibrt_queue* ptrQueue)
{
    if (ptrQueue->mutex)
    {
        osMutexWait((osMutexId)ptrQueue->mutex, osWaitForever);
    }
    return 0;
}

int inline bts_tws_queue_mutex_unlock(ibrt_queue* ptrQueue)
{
    if (ptrQueue->mutex)
    {
        osMutexRelease((osMutexId)ptrQueue->mutex);
    }
    return 0;
}


void bts_tws_queue_init(ibrt_queue* ptrQueue, uint8_t* ptrBuf, uint32_t bufLen)
{
    bts_tws_queue_mutex_lock(ptrQueue);
    memset(ptrBuf, 0, bufLen);
    InitCQueue(&ptrQueue->queue, bufLen, (CQItemType *)ptrBuf);    
    bts_tws_queue_mutex_unlock(ptrQueue);
}

int bts_tws_queue_push(ibrt_queue* ptrQueue, uint8_t* ptrData, uint32_t length)
{
    int nRet = -1;
    bts_tws_queue_mutex_lock(ptrQueue);
    if (length > 0)
    {
        uint16_t dataLen = (uint16_t)length;
        int queueAvailableLen = AvailableOfCQueue(&ptrQueue->queue);
        if (dataLen+2 <= queueAvailableLen)
        {
            EnCQueue(&ptrQueue->queue, (uint8_t *)&dataLen, 2);
            EnCQueue(&ptrQueue->queue, ptrData, length);
            nRet = 0;
            bes_bt_osapi_notify_evm();
        }
    }
    bts_tws_queue_mutex_unlock(ptrQueue);
    return nRet;
}

uint16_t bts_tws_queue_get_next_entry_length(ibrt_queue* ptrQueue)
{
    uint8_t *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    uint16_t length = 0;
    uint8_t* ptr;

    bts_tws_queue_mutex_lock(ptrQueue);

    ptr = (uint8_t *)&length;
    // get the length of the fake message
    PeekCQueue(&ptrQueue->queue, 2, &e1, &len1, &e2, &len2);

    memcpy(ptr,e1,len1);
    memcpy(ptr+len1,e2,len2);

    bts_tws_queue_mutex_unlock(ptrQueue);

    return length;
}

void bts_tws_queue_pop(ibrt_queue* ptrQueue, uint8_t *buff, uint32_t len)
{
    uint8_t *e1 = NULL, *e2 = NULL;
    unsigned int len1 = 0, len2 = 0;

    bts_tws_queue_mutex_lock(ptrQueue);
    // overcome the two bytes of msg length
    DeCQueue(&ptrQueue->queue, 0, 2);

    PeekCQueue(&ptrQueue->queue, len, &e1, &len1, &e2, &len2);
    if (len==(len1+len2))
    {
        memcpy(buff,e1,len1);
        memcpy(buff+len1,e2,len2);
        DeCQueue(&ptrQueue->queue, 0, len);

        // reset the poped data to ZERO
        memset(e1, 0, len1);
        memset(e2, 0, len2);
    }
    else
    {
        memset(buff, 0x00, len);
    }
    bts_tws_queue_mutex_unlock(ptrQueue);
}

int bts_tws_dequeue(ibrt_queue *ptrQueue, void *e, unsigned int len)
{
    int nRet = 0;

    bts_tws_queue_mutex_lock(ptrQueue);
    nRet = DeCQueue(&ptrQueue->queue, (CQItemType *)e, len);
    bts_tws_queue_mutex_unlock(ptrQueue);

    return nRet;
}

int bts_tws_length_queue(ibrt_queue *ptrQueue)
{
    int nRet = 0;

    bts_tws_queue_mutex_lock(ptrQueue);
    nRet = LengthOfCQueue(&ptrQueue->queue);
    bts_tws_queue_mutex_unlock(ptrQueue);

    return nRet;
}

