/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#ifndef _NEWLIBC_ADAPT_MQUEUE_H
#define _NEWLIBC_ADAPT_MQUEUE_H

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

#include <sys/features.h>
#include <sys/types.h>

typedef int mqd_t;

struct mq_attr {
    long mq_flags, mq_maxmsg, mq_msgsize, mq_curmsgs, _unused[4];
};

struct sigevent;

int mq_close(mqd_t personal);
int mq_getattr(mqd_t personal, struct mq_attr *attr);
mqd_t mq_open(const char *mqName, int openFlag, ...);
ssize_t mq_receive(mqd_t personal, char *msg_ptr, size_t msg_len, unsigned *msg_prio);
int mq_send(mqd_t personal, const char *msg_ptr, size_t msg_len, unsigned msg_prio);
int mq_setattr(mqd_t personal, const struct mq_attr *__restrict new, struct mq_attr *__restrict old);
ssize_t mq_timedreceive(mqd_t personal, char *__restrict msg, size_t msg_len, \
                        unsigned *__restrict msg_prio, const struct timespec *__restrict absTimeout);
int mq_timedsend(mqd_t personal, const char *msg, size_t msg_len, unsigned msg_prio, const struct timespec *absTimeout);
int mq_unlink(const char *name);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* _NEWLIBC_ADAPT_MQUEUE_H */
