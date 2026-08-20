/**************************************[*************************************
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
#include <stdlib.h>
#include <string.h>

#include "eaudio_defines.h"
#include "eaudio_heap.h"

#include "heap_api.h"

heap_handle_t eaudio_heap_handle;

#define EAUDIO_HEAP_BUFF_SIZE (20*1024)

static unsigned char eaudio_heap_buff[EAUDIO_HEAP_BUFF_SIZE];

int eaudio_heap_init(void)
{
    eaudio_heap_handle = heap_register(eaudio_heap_buff, EAUDIO_HEAP_BUFF_SIZE);
    return 0;
}

void *eaudio_heap_alloc(unsigned int size)
{
    return heap_malloc(eaudio_heap_handle, size);
}

void eaudio_heap_free(void *ptr)
{
    heap_free(eaudio_heap_handle, ptr);
}