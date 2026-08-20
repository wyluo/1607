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

#ifndef __EAUDIO_DEVICE_H__
#define __EAUDIO_DEVICE_H__

#include "eaudio_defines.h"

#if defined(__cplusplus)
extern "C" {
#endif

struct eaudio_device;

typedef enum {
    EAUDIO_DEVICE_EVENT_PULL = 0,
} eaudio_device_event_t;

typedef struct {
    struct eaudio_device *device;
	void *device_data;
    union {
        struct {
            unsigned char *buff;
            unsigned int buff_len;
        } pull;
    } p;
} eaudio_device_event_param_t;

typedef void (*eaudio_device_callback_t)(eaudio_device_event_t event, eaudio_device_event_param_t *param);

typedef struct eaudio_device {
    void *device_data;
    int sample_size;
    int period_samples;
    eaudio_format_t *format;
    eaudio_device_callback_t cb;
    eaudio_device_type_t device_type;
    int (*open)(struct eaudio_device *device, eaudio_device_callback_t cb, void *device_data);
    int (*start)(struct eaudio_device *device);
    int (*stop)(struct eaudio_device *device);
    int (*close)(struct eaudio_device *device);
} eaudio_device_t;

int eaudio_device_init(void);
eaudio_device_t *eaudio_device_get(eaudio_device_type_t device_type);
int eaudio_device_register(eaudio_device_t *device);
int eaudio_device_unregister(eaudio_device_t *device);
const char *eaudio_device_event_2_str(eaudio_device_event_t event);
int eaudio_device_set_in(eaudio_device_event_t event);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_DEVICE_H__ */