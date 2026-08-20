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
 * @version v1.0
 *
 ****************************************************************************/
#ifndef __SOUND_QUEUE_H__
#define __SOUND_QUEUE_H__

#include "CppObject.h"
#include "bthost_logger.h"

#define QueueMaxSize 10

template <class T>
class SoundQueue : public CppObject
{
private:
    T array[QueueMaxSize];
    int d_rear;
    int d_front;
    int d_size;

public:
    SoundQueue()
    {
        d_rear = -1;
        d_front = -1;
        d_size = 0;
    }

    ~SoundQueue() {}

    bool empty()
    {
        if (d_size == 0) {
            return true;
        } else {
            return false;
        }
    }

    bool full()
    {
        if (d_size == QueueMaxSize) {
            return true;
        } else {
            return false;
        }
    }

    int size()
    {
        return d_size;
    }

    void push(const T& item)
    {
        if (full()) {
            LOG_W("Queue is full, please check");
            return;
        }

        if (empty()) {
            d_rear = 0;
            d_front = 0;
            d_size = 1;
            array[d_rear] = item;
            return;
        }

        d_rear += 1;
        if (d_rear >= QueueMaxSize) {
            d_rear = d_rear % QueueMaxSize;
        }
        array[d_rear] = item;
        d_size += 1;
    }

    void pop()
    {
        if (empty()) {
            return;
        }

        d_front += 1;
        if (d_front >= QueueMaxSize) {
            d_front = d_front % QueueMaxSize;
        }
        d_size -= 1;

        if (d_size == 0) {
            d_rear = -1;
            d_front = -1;
        }
    }

    void clear()
    {
        d_rear = -1;
        d_front = -1;
        d_size = 0;
    }

    bool front(T& value)
    {
        if (empty()) {
            return false;
        }

        value = array[d_front];

        return true;
    }

    bool back(T& value)
    {
        if (empty()) {
            return false;
        }

        value = array[d_rear];

        return true;
    }

    void debug()
    {
        LOG_I("Front=%d, Rear=%d, Size=%d", d_front, d_rear, d_size);
    }
};

void queue_utest();

#endif /*__SOUND_QUEUE_H__ */
