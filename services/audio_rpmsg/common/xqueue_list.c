/*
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
* Date: 2024-01-19
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "xthread.h"
#include "xqueue_list.h"
#include "inner_debug.h"
#include "xmemory.h"

#define ElementType void *
#define BQ_NAME_MAX (32)

typedef struct QNode {
    ElementType Element;
    struct QNode *Next;
} QNode;

typedef struct Queue_t {
    QNode *Head;
    QNode *Tail;
} Queue_t;

typedef Queue_t *PtrToQueue;
typedef PtrToQueue Queue;

typedef struct {
    unsigned char *pkg_buffer;
    unsigned int pkg_length;
} xbuff_queue_pkg_t;

typedef struct {
    char name[BQ_NAME_MAX];
    void *mutex;
    Queue queue;
} xbuff_queue_t;

static int IsEmpty(Queue Q)
{
    if (Q == NULL) {
        return 1;
    }
    return Q->Head == Q->Tail;
}

static Queue CreateQueue(void)
{
    Queue Q;
    Q = (Queue_t *)xmemory_malloc(sizeof(Queue_t));
    if (!Q) {
        TRACE(0, "%s Q xmemory_malloc error", __func__);
        return NULL;
    }
    Q->Head = Q->Tail = (QNode *)xmemory_malloc(sizeof(struct QNode));
    if (!Q->Head) {
        TRACE(0, "%s %d alloc error. alloc_size = %d", __func__, __LINE__, sizeof(struct QNode));
        xmemory_free(Q);
        return NULL;
    }
    memset(Q->Head, 0, sizeof(struct QNode));
    memset(Q->Tail, 0, sizeof(struct QNode));
    Q->Head->Next = NULL;
    Q->Tail->Next = NULL;
    return Q;
}

#if 0
static void MakeEmpty(Queue Q) {
    if (Q == NULL) {
        Error("Must use CreateQueue first");
    } else {
        while (!IsEmpty(Q)) {
            Dequeue(Q);
        }
    }
}
#endif

static void DisposeQueue(Queue Q)
{
    if (Q == NULL) {
        return;
    }
    QNode *temp;
    while (Q->Head) {
        temp = Q->Head->Next;
        xmemory_free(Q->Head);
        Q->Head = temp;
    }
    xmemory_free(Q);
    // printf( "\nDispose queue completed!!!" );
}

static int Enqueue(ElementType X, Queue Q)
{
    QNode *p;
    p = (QNode *)xmemory_malloc(sizeof(QNode));
    if (!p) {
        TRACE(0, "%s %d alloc p error", __func__, __LINE__);
        return -1;
    }
    p->Element = X;
    p->Next = NULL;
    Q->Tail->Next = p;
    Q->Tail = p;
    return 0;
}
#if 0
static ElementType Front(Queue Q) {
    if (!IsEmpty(Q))
        return Q->Head->Next->Element;
    return 0; /* Return value used to avoid warning */
}

static void Dequeue(Queue Q) {
    if (!IsEmpty(Q)) {
        QNode* UserFirstNode = Q->Head->Next;
        Q->Head->Next = UserFirstNode->Next;
        if (Q->Tail == UserFirstNode) {
            Q->Tail = Q->Head;
        }
        xmemory_free(UserFirstNode);
    }
}
#endif
static ElementType FrontAndDequeue(Queue Q)
{
    if (!IsEmpty(Q)) {
        QNode *UserFirstNode = Q->Head->Next;
        ElementType temp = NULL;
        temp = UserFirstNode->Element;
        Q->Head->Next = UserFirstNode->Next;
        if (Q->Tail == UserFirstNode)
            Q->Tail = Q->Head;
        xmemory_free(UserFirstNode);
        return temp;
    }
    return 0; /* Return value used to avoid warning */
}

static int QueueLen(Queue Q)
{
    int len = 0;
    QNode *UserFirstNode = Q->Head->Next;
    while (UserFirstNode) {
        len++;
        UserFirstNode = UserFirstNode->Next;
    }
    return len;
}

#if 0
static void QueueShowAll(char* title, Queue Q) {
    int len = 0;
    QNode* UserFirstNode = Q->Head->Next;
    printf("%s ", title);
    while (UserFirstNode) {
        len++;
        if (UserFirstNode->Element) {
            printf("%p |", UserFirstNode->Element);
        }

        UserFirstNode = UserFirstNode->Next;
    }
    printf("\n");
}
#endif

static void xbuff_queue_lock(xbuff_queue_t *bq)
{
    CHECK_RET_RETURN_NULL(!bq, "!bp");
    CHECK_RET_RETURN_NULL(!bq->mutex, "!bq->mutex");

    PTHREAD_MUTEX_LOCK(&bq->mutex);
}

static void xbuff_queue_unlock(xbuff_queue_t *bq)
{
    CHECK_RET_RETURN_NULL(!bq, "!bp");
    CHECK_RET_RETURN_NULL(!bq->mutex, "!bq->mutex");

    PTHREAD_MUTEX_UNLOCK(&bq->mutex);
}

static void bq_add_name(xbuff_queue_t *bq, const char *name)
{
    if (bq && name) {
        strncpy((char *)bq->name, name, BQ_NAME_MAX - 1);
        bq->name[BQ_NAME_MAX - 1] = 0;
    } else {
        snprintf(bq->name, BQ_NAME_MAX - 1, "bq_%p", bq);
    }
}

void *xbuff_queue_open(const char *name)
{
    xbuff_queue_t *bq = NULL;
    Queue queue = NULL;
    PTHREAD_MUTEX_T mutex = NULL;

    do {
        bq = (xbuff_queue_t *)xmemory_malloc(sizeof(xbuff_queue_t));
        CHECK_RET_BREAK(!bq, "Err:xmemory_malloc");
        memset(bq, 0, sizeof(xbuff_queue_t));

        int ret = PTHREAD_MUTEX_INIT(&mutex, NULL);
        CHECK_RET_BREAK(ret != 0, "Err:PTHREAD_MUTEX_INIT");

        queue = CreateQueue();
        CHECK_RET_BREAK(!queue, "Err:CreateQueue");

        bq_add_name(bq, name);

        bq->mutex = mutex;
        bq->queue = queue;

        return bq;
    } while (0);

    xbuff_queue_close(bq);

    return NULL;
}

void xbuff_queue_close(void *q)
{
    if (!q) {
        return;
    }
    xbuff_queue_t *bq = (xbuff_queue_t *)q;
    if (!bq->mutex) {
        return;
    }

    xbuff_queue_lock(bq);
    if (bq->queue) {
        while (!IsEmpty(bq->queue)) {
            xbuff_queue_pkg_t *pkg = (xbuff_queue_pkg_t *)FrontAndDequeue(bq->queue);
            if (pkg) {
                xmemory_free(pkg->pkg_buffer);
                xmemory_free(pkg);
            }
        }
        DisposeQueue(bq->queue);
        bq->queue = NULL;
    }
    xbuff_queue_unlock(bq);
    if (bq->mutex) {
        PTHREAD_MUTEX_DESTROY(&bq->mutex);
        bq->mutex = NULL;
    }

    xmemory_free(bq);
}

int xbuff_queue_len(void *q)
{
    CHECK_RET_RETURN(!q, -1, "!q");
    xbuff_queue_t *bq = (xbuff_queue_t *)q;
    CHECK_RET_RETURN(!bq->queue, -1, "!bq->queue");

    xbuff_queue_lock(bq);
    int len = QueueLen(bq->queue);
    xbuff_queue_unlock(bq);
    return len;
}

int xbuff_queue_push(void *q, void *buffer, int len)
{
    CHECK_RET_RETURN(!q, -1, "!q");
    xbuff_queue_t *bq = (xbuff_queue_t *)q;
    CHECK_RET_RETURN(!bq->queue, -1, "!bq->queue");
    CHECK_RET_RETURN(!buffer, -1, "!buffer");
    CHECK_RET_RETURN(len <= 0, -1, "len invalid");

    xbuff_queue_lock(bq);
    xbuff_queue_pkg_t *pkg = NULL;
    do {
        pkg = (xbuff_queue_pkg_t *)xmemory_malloc(sizeof(xbuff_queue_pkg_t));
        CHECK_RET_BREAK(!pkg, "xmemory_malloc pkg error");
        memset(pkg, 0, sizeof(xbuff_queue_pkg_t));

        pkg->pkg_buffer = (unsigned char *)xmemory_malloc(len);
        CHECK_RET_BREAK(!pkg->pkg_buffer, "xmemory_malloc pkg_buffer error");
        memcpy(pkg->pkg_buffer, buffer, len);
        pkg->pkg_length = len;

        int ret = Enqueue(pkg, bq->queue);
        CHECK_RET_BREAK(ret != 0, "Enqueue error");

        xbuff_queue_unlock(bq);
        return 0;
    } while (0);
    if (pkg) {
        if (pkg->pkg_buffer) {
            xmemory_free(pkg->pkg_buffer);
        }
        xmemory_free(pkg);
    }
    xbuff_queue_unlock(bq);
    return -1;
}

int xbuff_queue_front_and_dequeue(void *q, uint8_t **buffer, uint32_t *length)
{
    CHECK_RET_RETURN(!q, -1, "!q");
    xbuff_queue_t *bq = (xbuff_queue_t *)q;
    CHECK_RET_RETURN(!bq->queue, -1, "!bq->queue");
    CHECK_RET_RETURN(!buffer, -1, "!buffer");
    CHECK_RET_RETURN(!length, -1, "!length");

    xbuff_queue_lock(bq);
    *buffer = NULL;
    *length = 0;
    xbuff_queue_pkg_t *pkg = (xbuff_queue_pkg_t *)FrontAndDequeue(bq->queue);
    if (pkg == NULL) {
        xbuff_queue_unlock(bq);
        return 0;
    }

    *buffer = pkg->pkg_buffer;
    *length = pkg->pkg_length;

    xmemory_free(pkg);
    xbuff_queue_unlock(bq);
    return 0;
}

int xbuff_queue_flush(void *q)
{
    CHECK_RET_RETURN(!q, -1, "!q");
    xbuff_queue_t *bq = (xbuff_queue_t *)q;
    CHECK_RET_RETURN(!bq->queue, -1, "!bq->queue");
    xbuff_queue_lock(bq);
    while (!IsEmpty(bq->queue)) {
        xbuff_queue_pkg_t *pkg = (xbuff_queue_pkg_t *)FrontAndDequeue(bq->queue);
        if (pkg) {
            xmemory_free(pkg->pkg_buffer);
            xmemory_free(pkg);
        }
    }
    xbuff_queue_unlock(bq);
    return 0;
}

void xbuff_queue_foreach(void *q, xlist_iter_cb callback, void *user_data)
{
    CHECK_RET_RETURN_NULL(!q, "!q");
    xbuff_queue_t *bq = (xbuff_queue_t *)q;
    CHECK_RET_RETURN_NULL(!bq->queue, "!bq->queue");
    CHECK_RET_RETURN_NULL(!callback, "!callback");
    xbuff_queue_lock(bq);
    xbuff_queue_pkg_t *pkg = NULL;
    QNode *UserFirstNode = bq->queue->Head->Next;
    while (UserFirstNode) {
        pkg = (xbuff_queue_pkg_t *)UserFirstNode->Element;
        callback(pkg->pkg_buffer, pkg->pkg_length, user_data);
        UserFirstNode = UserFirstNode->Next;
    }
    xbuff_queue_unlock(bq);
}

#ifdef QUEUE_LIST_UNIT_TEST
// int test_queue_list(int argc, char* argv[]) {
//     int n, num, m;
//     int i;
//     Queue Q = CreateQueue();
//     printf("Initialization complete.\n");
//     if (IsEmpty(Q))
//         printf("Queue is empty \n");
//     printf("Please input the number of elements in the queue:");
//     scanf("%d", &n);
//     printf("Please input %d elements put in queue:", n);
//     for (i = 0; i < n; i++) {
//         scanf("%d", &num);
//         Enqueue(num, Q);
//     }
//     printf("Front element: %d.\n", Front(Q));
//     printf("Elements in queue:");
//     while (!IsEmpty(Q)) {
//         printf("%3d", FrontAndDequeue(Q));
//     }
//     DisposeQueue(Q);
//     printf("\n");
//     return 0;
// }

static int test_queue_list_normal()
{
    int err = -1;
    Queue Q = NULL;
    do {
        Q = CreateQueue();
        CHECK_RET_BREAK(!Q, "CreateQueue error");

        int test_elem[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
        int i = 0;
        int count = sizeof(test_elem) / sizeof(test_elem[0]);
        int ret = -1;
        for (i = 0; i < count; i++) {
            ret = Enqueue(&test_elem[i], Q);
            CHECK_RET_BREAK(ret != 0, "Enqueue error");
        }
        CHECK_RET_BREAK(i != count, "Enqueue elem(%d) error", test_elem[i]);

        for (i = 0; i < count; i++) {
            int *out_elem = NULL;
            out_elem = FrontAndDequeue(Q);
            CHECK_RET_BREAK(!out_elem, "FrontAndDequeue error");
            CHECK_RET_BREAK(out_elem != &test_elem[i], "out_elem not equal");
        }
        CHECK_RET_BREAK(i != count, "FrontAndDequeue elem(%d) error", test_elem[i]);

        err = 0;
    } while (0);
    if (Q) {
        DisposeQueue(Q);
        Q = NULL;
    }
    return err;
}

static int test_IsEmpty()
{
    int err = -1;
    Queue Q = NULL;
    do {
        Q = CreateQueue();
        CHECK_RET_BREAK(!Q, "CreateQueue error");

        int test1 = 123;
        int ret = Enqueue(&test1, Q);
        CHECK_RET_BREAK(ret != 0, "Enqueue error");

        ret = IsEmpty(Q);
        CHECK_RET_BREAK(ret != 0, "IsEmpty error");

        Dequeue(Q);

        ret = IsEmpty(Q);
        CHECK_RET_BREAK(ret != 1, "IsEmpty error");

        err = 0;
    } while (0);
    if (Q) {
        DisposeQueue(Q);
        Q = NULL;
    }
    return err;
}

static int test_MakeEmpty()
{
    int err = -1;
    Queue Q = NULL;
    do {
        Q = CreateQueue();
        CHECK_RET_BREAK(!Q, "CreateQueue error");

        int test_elem[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
        int i = 0;
        int count = sizeof(test_elem) / sizeof(test_elem[0]);
        int ret = -1;
        for (i = 0; i < count; i++) {
            ret = Enqueue(&test_elem[i], Q);
            CHECK_RET_BREAK(ret != 0, "Enqueue error");
        }
        CHECK_RET_BREAK(i != count, "Enqueue elem(%d) error", test_elem[i]);

        MakeEmpty(Q);

        ret = IsEmpty(Q);
        CHECK_RET_BREAK(ret != 1, "MakeEmpty error");

        err = 0;
    } while (0);
    if (Q) {
        DisposeQueue(Q);
        Q = NULL;
    }
    return err;
}

static int test_Dequeue()
{
    int err = -1;
    Queue Q = NULL;
    do {
        Q = CreateQueue();
        CHECK_RET_BREAK(!Q, "CreateQueue error");

        Dequeue(Q);

        err = 0;
    } while (0);
    if (Q) {
        DisposeQueue(Q);
        Q = NULL;
    }
    return err;
}

static int test_QueueLen()
{
    int err = -1;
    Queue Q = NULL;
    do {
        Q = CreateQueue();
        CHECK_RET_BREAK(!Q, "CreateQueue error");

        int test_elem[] = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
        int i = 0;
        int count = sizeof(test_elem) / sizeof(test_elem[0]);
        int ret = -1;
        for (i = 0; i < count; i++) {
            ret = Enqueue(&test_elem[i], Q);
            CHECK_RET_BREAK(ret != 0, "Enqueue error");
        }
        CHECK_RET_BREAK(i != count, "Enqueue elem(%d) error", test_elem[i]);

        ret = QueueLen(Q);
        CHECK_RET_BREAK(ret != count, "QueueLen error");

        err = 0;
    } while (0);
    if (Q) {
        DisposeQueue(Q);
        Q = NULL;
    }
    return err;
}

static int test_xbuff_queue_normal()
{
    int err = -1;
    xbuff_queue_t *bq = NULL;
    uint8_t *out_buffer = NULL;
    uint32_t out_len = 0;
    do {
        uint8_t test1[] = {0x00, 0x01, 0x02, 0x03, 0x00, 0x01, 0x02, 0x03};
        uint8_t test2[] = {0x03, 0x02, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03};

        bq = xbuff_queue_open(NULL);
        CHECK_RET_BREAK(!bq, "xbuff_queue_open error");

        int ret = xbuff_queue_push(bq, test1, sizeof(test1));
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_push test1 error");
        ret = xbuff_queue_push(bq, test2, sizeof(test2));
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_push test2 error");

        ret = xbuff_queue_front_and_dequeue(bq, &out_buffer, &out_len);
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_front_and_dequeue error");
        CHECK_RET_BREAK(out_len != sizeof(test1), "out_len not equal");
        CHECK_RET_BREAK(memcmp(test1, out_buffer, sizeof(test1)) != 0, "out_buffer not equal");
        xmemory_free(out_buffer);
        out_buffer = NULL;
        out_len = 0;
        ret = xbuff_queue_front_and_dequeue(bq, &out_buffer, &out_len);
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_front_and_dequeue error");
        CHECK_RET_BREAK(out_len != sizeof(test2), "out_len not equal");
        CHECK_RET_BREAK(memcmp(test2, out_buffer, sizeof(test2)) != 0, "out_buffer not equal");
        xmemory_free(out_buffer);
        out_buffer = NULL;
        out_len = 0;

        err = 0;
    } while (0);
    xbuff_queue_close(bq);
    if (out_buffer) {
        xmemory_free(out_buffer);
    }
    return err;
}

static int test_xbuff_queue_len()
{
    int err = -1;
    xbuff_queue_t *bq = NULL;
    uint8_t *out_buffer = NULL;
    uint32_t out_len = 0;
    do {
        uint8_t test1[] = {0x00, 0x01, 0x02, 0x03, 0x00, 0x01, 0x02, 0x03};
        uint8_t test2[] = {0x03, 0x02, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03};

        bq = xbuff_queue_open(NULL);
        CHECK_RET_BREAK(!bq, "xbuff_queue_open error");

        int ret = xbuff_queue_push(bq, test1, sizeof(test1));
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_push test1 error");
        ret = xbuff_queue_push(bq, test2, sizeof(test2));
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_push test2 error");

        int len = xbuff_queue_len(bq);
        CHECK_RET_BREAK(len != 2, "xbuff_queue_len error");

        ret = xbuff_queue_front_and_dequeue(bq, &out_buffer, &out_len);
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_front_and_dequeue error");
        xmemory_free(out_buffer);
        out_buffer = NULL;
        out_len = 0;
        ret = xbuff_queue_front_and_dequeue(bq, &out_buffer, &out_len);
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_front_and_dequeue error");
        xmemory_free(out_buffer);
        out_buffer = NULL;
        out_len = 0;

        len = xbuff_queue_len(bq);
        CHECK_RET_BREAK(len != 0, "xbuff_queue_len error");

        err = 0;
    } while (0);
    xbuff_queue_close(bq);
    if (out_buffer) {
        xmemory_free(out_buffer);
    }
    return err;
}

static int test_xbuff_queue_front_and_dequeue()
{
    int err = -1;
    xbuff_queue_t *bq = NULL;
    uint8_t *out_buffer = NULL;
    uint32_t out_len = 0;
    do {
        uint8_t test1[] = {0x00, 0x01, 0x02, 0x03, 0x00, 0x01, 0x02, 0x03};

        bq = xbuff_queue_open(NULL);
        CHECK_RET_BREAK(!bq, "xbuff_queue_open error");

        int ret = xbuff_queue_front_and_dequeue(bq, &out_buffer, &out_len);
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_front_and_dequeue error");
        CHECK_RET_BREAK(out_buffer != NULL, "xbuff_queue_front_and_dequeue error");
        CHECK_RET_BREAK(out_len != 0, "xbuff_queue_front_and_dequeue error");

        err = 0;
    } while (0);
    xbuff_queue_close(bq);
    if (out_buffer) {
        xmemory_free(out_buffer);
    }
    return err;
}

static int test_xbuff_queue_flush()
{
    int err = -1;
    xbuff_queue_t *bq = NULL;
    do {
        uint8_t test1[] = {0x00, 0x01, 0x02, 0x03, 0x00, 0x01, 0x02, 0x03};
        uint8_t test2[] = {0x03, 0x02, 0x01, 0x00, 0x00, 0x01, 0x02, 0x03};

        bq = xbuff_queue_open(NULL);
        CHECK_RET_BREAK(!bq, "xbuff_queue_open error");

        int ret = xbuff_queue_push(bq, test1, sizeof(test1));
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_push test1 error");
        ret = xbuff_queue_push(bq, test2, sizeof(test2));
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_push test2 error");

        ret = xbuff_queue_flush(bq);
        CHECK_RET_BREAK(ret != 0, "xbuff_queue_flush error");
        CHECK_RET_BREAK(xbuff_queue_len(bq) != 0, "xbuff_queue_flush error");

        err = 0;
    } while (0);
    xbuff_queue_close(bq);
    return err;
}

int test_queue_list(int argc, char *argv[])
{
    int err = -1;
    do {
        int ret = -1;
        ret = test_queue_list_normal();
        CHECK_RET_BREAK(ret != 0, "test_queue_list_normal error");
        ret = test_IsEmpty();
        CHECK_RET_BREAK(ret != 0, "test_IsEmpty error");
        ret = test_MakeEmpty();
        CHECK_RET_BREAK(ret != 0, "test_MakeEmpty error");
        ret = test_Dequeue();
        CHECK_RET_BREAK(ret != 0, "test_Dequeue error");
        ret = test_QueueLen();
        CHECK_RET_BREAK(ret != 0, "test_QueueLen error");
        err = 0;
    } while (0);
    dprt("%s", !err ? "success" : "faild");
    return err;
}

int test_xbuff_queue(int argc, char *argv[])
{
    int err = -1;
    do {
        int ret = -1;
        ret = test_xbuff_queue_normal();
        CHECK_RET_BREAK(ret != 0, "test_xbuff_queue_normal error");
        ret = test_xbuff_queue_len();
        CHECK_RET_BREAK(ret != 0, "test_xbuff_queue_len error");
        ret = test_xbuff_queue_front_and_dequeue();
        CHECK_RET_BREAK(ret != 0, "test_xbuff_queue_front_and_dequeue error");
        ret = test_xbuff_queue_flush();
        CHECK_RET_BREAK(ret != 0, "test_xbuff_queue_flush error");
        err = 0;
    } while (0);
    dprt("%s", !err ? "success" : "faild");
    return err;
}

#endif
