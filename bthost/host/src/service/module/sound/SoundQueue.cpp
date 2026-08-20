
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
 * @version 1.0
 *
 ****************************************************************************/
#include "SoundQueue.h"
#include "bthost_logger.h"
#define QUEUE_UTEST
void queue_utest()
{
#ifdef QUEUE_UTEST
    SoundQueue<int>* iq = new SoundQueue<int>;
    int i, value = 0;
    LOG_I("----------QUEUE UTEST START----------");
    for (i = 0; i < QueueMaxSize; i++) {
        LOG_I("PUSH %d to queue", i);
        iq->push(i);
        iq->debug();
        value = 0;
        iq->back(value);
        LOG_I("back item=%d", value);
    }
    for (i = 0; i < QueueMaxSize / 2; i++) {
        value = 0;
        iq->front(value);
        iq->pop();
        LOG_I("POP %d from queue", value);
        iq->debug();
    }
    for (i = 0; i < QueueMaxSize / 2; i++) {
        LOG_I("PUSH %d to queue", i);
        iq->push(i + 10);
        iq->debug();
        value = 0;
        iq->back(value);
        LOG_I("back item=%d", value);
    }
    for (i = 0; i < QueueMaxSize / 2; i++) {
        value = 0;
        iq->front(value);
        iq->pop();
        LOG_I("POP %d from queue", value);
        iq->debug();
    }
    for (i = 0; i < QueueMaxSize / 2; i++) {
        value = 0;
        iq->front(value);
        iq->pop();
        LOG_I("POP %d from queue", value);
        iq->debug();
    }
    value = 0;
    if (iq->front(value)) {
        RUNTIME_ASSERT(0, "Get Front Failed");
    } else {
        LOG_I("Queue empty %d", iq->empty());
    }
    LOG_I("----------QUEUE UTEST END----------");
    delete iq;
#endif
}
