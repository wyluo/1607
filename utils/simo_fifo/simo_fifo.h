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
#ifndef SIMO_FIFO_H
#define SIMO_FIFO_H 1
#include "plat_types.h"
#if defined(__cplusplus)
extern "C" {
#endif

#ifndef SIMO_FIFO_MAX_USER_NUMBER
#define SIMO_FIFO_MAX_USER_NUMBER  (10)
#endif
#define INVALIDE_VALUE          (-1)

struct simo_fifo {
    unsigned char *buffer;
    unsigned int size;
    unsigned int user_bit_map;
    unsigned int user_num;
    unsigned int in;
    unsigned int out[SIMO_FIFO_MAX_USER_NUMBER];
};

void simo_fifo_init(struct simo_fifo *k, unsigned char *buff, unsigned int len);
unsigned int simo_fifo_add_user(struct simo_fifo *fifo, uint16_t user_index);
void simo_fifo_delete_user(struct simo_fifo *fifo, unsigned int user_index);
unsigned int simo_fifo_put(struct simo_fifo *k, unsigned char *buff, unsigned int len);
unsigned int simo_fifo_get(struct simo_fifo *k, unsigned char *buff, unsigned int len, unsigned int user);
unsigned int simo_fifo_peek(struct simo_fifo *k, unsigned int len_want, unsigned char **buff1, unsigned char **buff2, unsigned int *len1, unsigned int *len2, unsigned int user);
unsigned int simo_fifo_peek_to_buf(struct simo_fifo *fifo, unsigned char *buff, unsigned int len, unsigned int user);
unsigned int simo_fifo_len(struct simo_fifo *fifo, unsigned int user);
unsigned int simo_fifo_get_free_space(struct simo_fifo *fifo);
void simo_fifo_check_in_out(struct simo_fifo *fifo, const char* prefix);
#if defined(__cplusplus)
}
#endif
#endif /* SIMO_FIFO_H */
