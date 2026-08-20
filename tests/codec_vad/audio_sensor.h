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
#ifndef __AUDIO_SENSOR_H__
#define __AUDIO_SENSOR_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "plat_types.h"

enum AUD_SENSOR_ID {
    AUD_SENSOR_ID_0,
    AUD_SENSOR_ID_1,
    AUD_SENSOR_ID_2,
    AUD_SENSOR_ID_3,
    AUD_SENSOR_QTY,
};

#define GS_ADXL345_ID   (AUD_SENSOR_ID_0)
#define GS_LIS25BA_ID   (AUD_SENSOR_ID_1)
#define VOICE_SENSOR_ID (AUD_SENSOR_ID_2)
#define TIM_SENSOR_ID   (AUD_SENSOR_ID_3)

enum AUD_SENSOR_CMD_ID {
    AUD_SENSOR_CMD_WHOAMI,
    AUD_SENSOR_CMD_TDM_ON,
    AUD_SENSOR_CMD_TDM_OFF,
    AUD_SENSOR_CMD_START_RUN,
    AUD_SENSOR_CMD_STOP_RUN,
    AUD_SENSOR_CMD_SLEEP_ON,
    AUD_SENSOR_CMD_SLEEP_OFF,
};

struct sensor_ctrl_t {
    uint8_t run      :1; //run=1: (*run(void)) will be invoked normally;
    uint8_t sleep_en :1; //sleep enable/disable
    uint8_t wakeup   :6; //wakeup counter increases while sensor timer timeout
};

typedef void (*sensor_data_cb_t)(uint8_t *buf, uint32_t len);

struct aud_sensor_t {
    int id;
    const char *name;
    void *data;
    void (*init)(bool init, sensor_data_cb_t recv_data_compl);
    int (*read)(uint8_t reg, uint8_t *val);
    int (*write)(uint8_t reg, uint8_t val);
    int (*cntl)(uint8_t cmd, uint32_t *arg);
    void (*run)(void);
};

struct aud_sensor_t *audio_sensor_get(enum AUD_SENSOR_ID id);

#ifdef __cplusplus
}
#endif

#endif
