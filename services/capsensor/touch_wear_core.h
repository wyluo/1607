/***************************************************************************
 * Copyright 2022-2023 BES.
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
 ***************************************************************************/
#ifndef __TOUCH_WEAR_CORE_H__
#define __TOUCH_WEAR_CORE_H__
#include "stdint.h"
#include "stdbool.h"
#include "tgt_hardware_capsensor.h"
#include "capsensor_driver.h"

#ifdef __cplusplus
extern "C" {
#endif

struct CAP_CHAN_THRESHOLD_T {
    uint32_t min;
    uint32_t max;
};

struct CAP_WORK_CHECK_CFG_T {
    uint32_t timeout_ms;
    struct CAP_CHAN_THRESHOLD_T threshold[CAP_CHNUM];
};

#define CAP_WORK_STATUS_OK                      0
#define CAP_WORK_STATUS_TIMEOUT                 (-1)
#define CAP_WORK_STATUS_DATA_ABNORMAL           (-2)

typedef void (*capsensor_click_event_func_type)(uint8_t key_event);

/* register_capsensor_click_event_callback */
int register_capsensor_click_event_callback(capsensor_click_event_func_type p);

/* sensor hub send data to mcu */
void app_sensor_hub_core_send_touch_req_no_rsp(uint8_t *ptr, uint16_t len);

/* cap_sensor_core_thread_init */
void cap_sensor_core_thread_init(void);

void capsensor_core_irq_notif_reset(void);

int capsensor_core_self_check(const struct CAP_WORK_CHECK_CFG_T *cfg);

void capsensor_core_get_sample_data_info(uint32_t *sample_bytes, uint32_t *entry_count, uint32_t *channel_num, uint32_t *repeat_num);

void capsensor_core_get_sample_data(struct capsensor_sample_data *sample_data, uint32_t sample_bytes);

struct capsensor_sample_data *capsensor_core_get_sample_data_ptr(void);

#ifdef __cplusplus
}
#endif

#endif /* __TOUCH_WEAR_CORE_H__ */
