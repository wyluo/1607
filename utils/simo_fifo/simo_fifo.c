/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "simo_fifo.h"
#include "hal_trace.h"
#include "limits.h"

static unsigned int get_simo_fifo_min_out(struct simo_fifo *fifo)
{
    unsigned int number = UINT_MAX;
    for (int32_t user = 0; user < SIMO_FIFO_MAX_USER_NUMBER; user++) {
        if ((1 << user) & fifo->user_bit_map) {
            unsigned int out = fifo->out[user];
            if (number > out) {
                number = out;
            }
        }
    }
    return number;
}

static void check_simo_fifo_user(struct simo_fifo *fifo, unsigned int user)
{
    ASSERT(user < SIMO_FIFO_MAX_USER_NUMBER,
           "[%s] user index %d out of range (max=%d)", __func__, user, SIMO_FIFO_MAX_USER_NUMBER);
    ASSERT((1 << user) & fifo->user_bit_map,
           "[%s] user %d not active, bitmap=0x%x", __func__, user, fifo->user_bit_map);
}

unsigned int simo_fifo_add_user(struct simo_fifo *fifo, uint16_t user_index)
{
    ASSERT(user_index < SIMO_FIFO_MAX_USER_NUMBER,
           "[%s] user_index %d out of range (max=%d)", __func__, user_index, SIMO_FIFO_MAX_USER_NUMBER);

    if (((1 << user_index) & fifo->user_bit_map) == 0) {
        fifo->user_bit_map = fifo->user_bit_map | (1 << user_index);
        fifo->out[user_index] = fifo->in;
        fifo->user_num++;
        TRACE(0, "[%s] addr=%p, size=%d, index=%d, bitmap=0x%x, user_num=%d",
              __func__, fifo, fifo->size, user_index, fifo->user_bit_map, fifo->user_num);
        return user_index;
    }

    return INVALIDE_VALUE;
}

void simo_fifo_delete_user(struct simo_fifo *fifo, unsigned int user_index)
{
    ASSERT(user_index < SIMO_FIFO_MAX_USER_NUMBER,
           "[%s] user_index %d out of range (max=%d)", __func__, user_index, SIMO_FIFO_MAX_USER_NUMBER);

    fifo->user_bit_map = fifo->user_bit_map & (~(1 << user_index));
    if (fifo->user_num > 0){
        fifo->user_num--;
    } else {
        ASSERT(0, "[%s] user_num underflow", __func__);
    }
}

void simo_fifo_init(struct simo_fifo *fifo, unsigned char *buffer, unsigned int len)
{
    fifo->size = len;
    fifo->buffer = buffer;
    fifo->user_num = 0;
    fifo->user_bit_map = 0;
    fifo->in = 0;
    for (int user = 0; user < SIMO_FIFO_MAX_USER_NUMBER; user++) {
        fifo->out[user] = 0;
    }
}

unsigned int simo_fifo_put(struct simo_fifo *fifo, unsigned char *buffer, unsigned int len)
{
    unsigned int l;
    l = fifo->size - fifo->in + get_simo_fifo_min_out(fifo);
    len = MIN(len, l);
    __sync_synchronize();
    l = MIN(len, fifo->size - (fifo->in % fifo->size));
    memcpy(fifo->buffer + (fifo->in % fifo->size), buffer, l);
    memcpy(fifo->buffer, buffer + l, len - l);
    __sync_synchronize();
    fifo->in += len;
    return len;
}

unsigned int simo_fifo_get(struct simo_fifo *fifo, unsigned char *buffer, unsigned int len, unsigned int user)
{
    check_simo_fifo_user(fifo, user);
    unsigned int l;
    l = fifo->in - fifo->out[user];
    len = MIN(len, l);
    __sync_synchronize();
    l = MIN(len, fifo->size - (fifo->out[user] % fifo->size));
    memcpy(buffer, fifo->buffer + (fifo->out[user] % fifo->size), l);
    memcpy(buffer + l, fifo->buffer, len - l);
    __sync_synchronize();
    fifo->out[user] += len;
    return len;
}

unsigned int simo_fifo_peek(struct simo_fifo *fifo, unsigned int len_want, unsigned char **buff1, unsigned char **buff2, unsigned int *len1, unsigned int *len2, unsigned int user)
{
    unsigned int l,len,off;
    *buff1 = *buff2 = NULL;
    *len1 = *len2 = 0;
    l = fifo->in - fifo->out[user];
    len = MIN(len_want, l);
    if (len < len_want) {
        return 0;
    }
    __sync_synchronize();
    off = fifo->out[user] % fifo->size;
    l = MIN(len, fifo->size - off);
    *buff1 = fifo->buffer + off;
    *len1 = l;
    if (l < len) {
        *buff2 = fifo->buffer;
        *len2 = len-l;
    }
    return len_want;
}

unsigned int simo_fifo_peek_to_buf(struct simo_fifo *fifo, unsigned char *buff, unsigned int len, unsigned int user)
{
    check_simo_fifo_user(fifo, user);
    unsigned char *buf1 = NULL, *buf2 = NULL;
    unsigned int len1 = 0, len2 = 0;
    simo_fifo_peek(fifo, len, &buf1, &buf2, &len1, &len2, user);
    if (len == (len1 + len2)) {
        memcpy(buff, buf1, len1);
        memcpy(buff + len1, buf2, len2);
    } else {
        return 0;
    }
    return len;
}

unsigned int simo_fifo_len(struct simo_fifo *fifo, unsigned int user)
{
    if (user < SIMO_FIFO_MAX_USER_NUMBER && ((1 << user) & fifo->user_bit_map)) {
        return (fifo->in - fifo->out[user]);
    } else {
        return 0;
    }
}

unsigned int simo_fifo_get_free_space(struct simo_fifo *fifo)
{
    return (fifo->size - fifo->in + get_simo_fifo_min_out(fifo));
}

void simo_fifo_check_in_out(struct simo_fifo *fifo, const char* prefix)
{
    unsigned int min_out = get_simo_fifo_min_out(fifo);

    TRACE(0, "[%s] size:%u, in:%u, min:%u, bitmap:0x%x, user_num:%u",
          prefix, fifo->size, fifo->in, min_out, fifo->user_bit_map, fifo->user_num);

    for (int i = 0; i < SIMO_FIFO_MAX_USER_NUMBER; i++) {
        if (fifo->user_bit_map & (1 << i)) {
            TRACE(0, "[%s]   out[%d]:%d", prefix, i, (int)fifo->out[i]);
        }
    }
}
