/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include <stdlib.h>
#include <string.h>
#include "alsa_os.h"
#include "alsa_config.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_pwm.h"
#include "hal_cmu.h"
#include "pmu.h"
#include "alsa_pa_envelope.h"
#include "envelope_detection.h"

#define ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(arg1, arg2)   \
do {                                                                \
    if (!arg1) {                                                    \
    TRACE(0, "%s input NULL return %d", __func__, arg2);            \
        return arg2;                                                \
    }                                                               \
} while (0)

#define ALSA_PA_ENVELOPE_MUTEX_WHILE_WAIT(arg1, arg2)               \
do {                                                                \
        if (alsa_os_mutex_wait(arg1, arg2) != 0) {                  \
            TRACE(0, "%s wait mutex failed, continue", __func__);   \
            continue;                                               \
        }                                                           \
        break;                                                      \
} while (1)

#define ALSA_PA_ENVELOPE_MUTEX_RELEASE(arg1)    \
do {                                            \
    alsa_os_mutex_release(arg1);                \
} while (0)

#define ALSA_PA_ENVELOPE_ENTER_DEBUG()          \
do {                                            \
    TRACE(0 , "%s ENTER", __func__);            \
} while (0)

#define ALSA_PA_ENVELOPE_LEAVE_DEBUG()          \
do {                                            \
    TRACE(0 , "%s LEAVE", __func__);            \
} while (0)

#define ALSA_PA_ENVELOPE_SET_CNT                (2)
#define ALSA_PA_MUTEX_WAIT_MS                   (100)

typedef enum
{
    ALSA_PA_ENVELOPE_STATE_ERROR = -1,
    ALSA_PA_ENVELOPE_STATE_OPEN,
    ALSA_PA_ENVELOPE_STATE_START,
    ALSA_PA_ENVELOPE_STATE_STOP,
    ALSA_PA_ENVELOPE_STATE_CLOSE,

    ALSA_PA_ENVELOPE_STATE_NUM,
} alsa_pa_envelope_state_t;

typedef struct
{
    alsa_pa_envelope_state_t state;
    int sample_rate;
    int channels;
    int bits;
    uint32_t half_dma_size; // ping or pong size
    uint32_t enve_samp_num;
    int32_t *duty_ratio[ALSA_PA_ENVELOPE_SET_CNT];
    uint32_t duty_ratio_cnt;
    uint32_t freq;
    uint32_t up_delay_time;
    uint32_t down_delay_time;
    envelopeConfig *envelope_cfg;
    envelopeState *envelope_h;
} alsa_pa_envelope_ctx_t;

static uint8_t alsa_pa_envelope_inited = 0;
static alsa_pa_envelope_ctx_t *pa_envelope_handle = NULL;
static alsa_os_mutex_t pa_envelope_mtx = NULL;
static struct HAL_PWM_CFG_T pwm_cfg = {
    .freq = 500000,
    .ratio = 0xFF,
    .inv = false,
    .sleep_on = false,
};

static enum HAL_PWM_ID_T pa_pwm_ctrl = HAL_PWM_ID_2;

static void alsa_pa_envelope_ctrl(void *arg);
static int pingpong = 0;

static alsa_os_timer_t pa_ctrl_timer_id[ALSA_PA_ENVELOPE_SET_CNT] = {0};

int alsa_pa_envelope_init(void)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    if (alsa_pa_envelope_inited) {
        TRACE(0, "%s alsa_pa_envelope_inited == 1", __func__);
        return 0;
    }

    pa_envelope_handle = (alsa_pa_envelope_ctx_t *)malloc(sizeof(alsa_pa_envelope_ctx_t));
    if (!pa_envelope_handle) {
        TRACE(0, "%s pa_envelope_handle create failed", __func__);
        goto error_exit;
    }
    memset(pa_envelope_handle, 0, sizeof(alsa_pa_envelope_ctx_t));

    pa_envelope_mtx = (alsa_os_mutex_t)alsa_os_mutex_create();
    if (!pa_envelope_mtx) {
        TRACE(0, "%s pa_envelope_mtx create failed", __func__);
        goto error_exit;
    }

    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        pa_ctrl_timer_id[i] =  alsa_os_timer_create(alsa_pa_envelope_ctrl, osTimerOnce, NULL, "pa control timer");
        if (!pa_ctrl_timer_id[i]) {
            TRACE(0, "%s pa_ctrl_timer_id[%d] create failed", __func__, i);
            goto error_exit;
        }
    }

    alsa_pa_envelope_inited = 1;

    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;

error_exit:
    if (pa_envelope_handle) {
        free(pa_envelope_handle);
        pa_envelope_handle = NULL;
    }

    if (pa_envelope_mtx) {
        alsa_os_mutex_delete(pa_envelope_mtx);
        pa_envelope_mtx = NULL;
    }

    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        if (pa_ctrl_timer_id[i]) {
            alsa_os_timer_delete(pa_ctrl_timer_id[i]);
            pa_ctrl_timer_id[i] = NULL;
        }
    }

    TRACE(0, "%s failed, please init again", __func__);

    return -1;
}

int alsa_pa_envelope_open(int sample_rate, int channels, int bits, uint32_t half_dma_size, uint32_t envelope_sample_num)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle, -1);
    envelopeConfig *envelope_cfg = NULL;
    envelopeState *envelope_h = NULL;

    pa_envelope_handle->bits          = bits;
    pa_envelope_handle->channels      = channels;
    pa_envelope_handle->sample_rate   = sample_rate;
    pa_envelope_handle->half_dma_size = half_dma_size;
    pa_envelope_handle->enve_samp_num = envelope_sample_num;
    pa_envelope_handle->freq          = pwm_cfg.freq;

    uint32_t sample_cnt = half_dma_size / sizeof(int32_t);
    pa_envelope_handle->duty_ratio_cnt = sample_cnt / envelope_sample_num + ((sample_cnt % envelope_sample_num) != 0 ? 1 : 0);

    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        pa_envelope_handle->duty_ratio[i] = (uint32_t *)malloc(pa_envelope_handle->duty_ratio_cnt * sizeof(int32_t));
        if (!pa_envelope_handle->duty_ratio[i]) {
            TRACE(0, "%s duty_ratio malloc failed", __func__);
            goto error_exit;
        }
        memset(pa_envelope_handle->duty_ratio[i], 0, pa_envelope_handle->duty_ratio_cnt * sizeof(int32_t));
    }

    envelope_cfg = (envelopeConfig  *)malloc(sizeof(envelopeConfig));
    if (!envelope_cfg) {
        TRACE(0, "%s envelope_cfg malloc failed", __func__);
        goto error_exit;
    }
    memset(envelope_cfg, 0, sizeof(envelopeConfig));
    envelope_cfg->bypass = 0;
    envelope_cfg->period = envelope_sample_num;
    pa_envelope_handle->envelope_cfg = envelope_cfg;

    envelope_h = envelope_create(sample_rate, half_dma_size / sizeof(int32_t), envelope_cfg);
    if (!envelope_h) {
        TRACE(0, "%s envelope_h create failed", __func__);
        goto error_exit;
    }
    pa_envelope_handle->envelope_h = envelope_h;

    hal_iomux_set_pwm2();

    pa_envelope_handle->state = ALSA_PA_ENVELOPE_STATE_OPEN;
    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;

error_exit:
    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        if (pa_envelope_handle->duty_ratio[i]) {
            free(pa_envelope_handle->duty_ratio[i]);
            pa_envelope_handle->duty_ratio[i] = NULL;
        }
    }
    if (envelope_cfg) {
        free(envelope_cfg);
    }
    if (envelope_h) {
        envelope_destroy(envelope_h);
    }

    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return -1;
}

int alsa_pa_envelope_start(void)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle, -1);

    if (pa_envelope_handle->state != ALSA_PA_ENVELOPE_STATE_OPEN &&
        pa_envelope_handle->state != ALSA_PA_ENVELOPE_STATE_STOP) {
        TRACE(0, "%s current state is %d error", __func__, pa_envelope_handle->state);
        return -1;
    }
    pa_envelope_handle->state = ALSA_PA_ENVELOPE_STATE_START;

    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;
}

int alsa_pa_envelope_process(const uint8_t *input, uint32_t len)
{
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle, -1);
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle->envelope_h, -1);
    ALSA_PA_ENVELOPE_MUTEX_WHILE_WAIT(pa_envelope_mtx, ALSA_PA_MUTEX_WAIT_MS);
    if (pingpong) {
        pingpong = 0;
    } else {
        pingpong = 1;
    }
    ALSA_PA_ENVELOPE_MUTEX_RELEASE(pa_envelope_mtx);

    uint32_t duty_ratio_cnt = pa_envelope_handle->duty_ratio_cnt;
    int32_t ret = envelope_process(pa_envelope_handle->envelope_h, (int32_t *)input, len / sizeof(int32_t));
    if (ret != 0) {
        TRACE(0, "%s envelope_process failed ret %d", __func__, ret);
        return -1;
    }

    int32_t *duty_ratio = pa_envelope_handle->duty_ratio[pingpong];
    int32_t *envelope_result = pa_envelope_handle->envelope_h->max_buf;
    int32_t result_cnt = pa_envelope_handle->envelope_h->max_buf_cnt;
    if (!duty_ratio || !envelope_result) {
        TRACE(0, "%s error", __func__);
        return -1;
    }
    memcpy(duty_ratio, envelope_result, result_cnt * sizeof(int32_t));

    return 0;
}

int alsa_pa_envelope_timer_start(int delay_time)
{
    if (pa_ctrl_timer_id[pingpong]) {
        alsa_os_timer_start(pa_ctrl_timer_id[pingpong], delay_time);
    }

    return 0;
}


int alsa_pa_envelope_stop(void)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle, -1);

    if (pa_envelope_handle->state != ALSA_PA_ENVELOPE_STATE_START) {
        TRACE(0, "%s current state is %d error", __func__, pa_envelope_handle->state);
        return -1;
    }
    
    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        if (alsa_os_timer_is_running(pa_ctrl_timer_id[i])) {
            alsa_os_timer_stop(pa_ctrl_timer_id[i]);
        }
    }

    hal_pwm_disable(pa_pwm_ctrl);

    pa_envelope_handle->state = ALSA_PA_ENVELOPE_STATE_STOP;

    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;
}

int alsa_pa_envelope_close(void)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle, 0);

    if (pa_envelope_handle->state != ALSA_PA_ENVELOPE_STATE_OPEN &&
        pa_envelope_handle->state != ALSA_PA_ENVELOPE_STATE_STOP) {
        TRACE(0, "%s current state is %d error", __func__, pa_envelope_handle->state);
        return -1;
    }

    if (pa_envelope_handle->envelope_h) {
        envelope_destroy(pa_envelope_handle->envelope_h);
        pa_envelope_handle->envelope_h = NULL;
    }

    if (pa_envelope_handle->envelope_cfg) {
        free(pa_envelope_handle->envelope_cfg);
        pa_envelope_handle->envelope_cfg = NULL;
    }

    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        if (pa_envelope_handle->duty_ratio[i]) {
            free(pa_envelope_handle->duty_ratio[i]);
            pa_envelope_handle->duty_ratio[i] = NULL;
        }
    }

    pa_envelope_handle->state = ALSA_PA_ENVELOPE_STATE_CLOSE;

    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;
}

int alsa_pa_envelope_deinit(void)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();

    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        if (pa_ctrl_timer_id[i]) {
            alsa_os_timer_delete(pa_ctrl_timer_id[i]);
            pa_ctrl_timer_id[i] = NULL;
        }
    }
    if (pa_envelope_mtx) {
        alsa_os_mutex_delete(pa_envelope_mtx);
        pa_envelope_mtx = NULL;
    }
    if (pa_envelope_handle) {
        free(pa_envelope_handle);
    }

    alsa_pa_envelope_inited = 0;

    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;
}

static uint8_t pwm_debug_flag = 0;
void pwm_debug_info_enable(uint8_t en)
{
    pwm_debug_flag = en;
}

bool pwm_debug_info_is_enable(void)
{
    if (pwm_debug_flag)
        return true;
    return false;
}

static void alsa_pa_envelope_ctrl(void *arg)
{
    if (!pa_envelope_handle) {
        TRACE(0, "%s pa_envelope_handle NULL error", __func__);
        return;
    }
    ALSA_PA_ENVELOPE_MUTEX_WHILE_WAIT(pa_envelope_mtx, ALSA_PA_MUTEX_WAIT_MS);
    int ping_pong = pingpong;
    ALSA_PA_ENVELOPE_MUTEX_RELEASE(pa_envelope_mtx);

    if (!pa_envelope_handle->duty_ratio[ping_pong] || !pa_envelope_handle->duty_ratio_cnt) {
        TRACE(0, "%s duty_ratio_cnt %d", __func__, pa_envelope_handle->duty_ratio_cnt);
        return;
    }

    uint32_t *pwm_ratio = (uint32_t *)pa_envelope_handle->duty_ratio[ping_pong];
    for (int i = 0; i < pa_envelope_handle->duty_ratio_cnt; i++) {
        if (pwm_debug_info_is_enable()) {
            TRACE(0, "%s pwm retio %d pwm_freq %d", __func__, pwm_cfg.ratio, pwm_cfg.freq);
        }
        if (pwm_cfg.ratio == pwm_ratio[i]) {
            osDelay(8);
            continue;
        } else {
            if (pwm_debug_info_is_enable()) {
                TRACE(0, "%s pwm signal enable ratio %d pwm_ratio[%d] %d", __func__, pwm_cfg.ratio, i, pwm_ratio[i]);
            }
            if (pwm_cfg.ratio > pwm_ratio[i]) {
                pwm_cfg.ratio = pwm_ratio[i];
                osDelay(1);
                hal_pwm_enable(pa_pwm_ctrl, &pwm_cfg);
                osDelay(pa_envelope_handle->down_delay_time);
            } else if (pwm_cfg.ratio < pwm_ratio[i]) {
                pwm_cfg.ratio = pwm_ratio[i];
                hal_pwm_enable(pa_pwm_ctrl, &pwm_cfg);
                osDelay(pa_envelope_handle->up_delay_time);
            }
        }
    }

    return;
}

int alsa_pa_envelope_set_ratio_cfg(audio_process_pa_envelope_cfg_t *in_cfg)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(pa_envelope_handle, 0);
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(in_cfg, -1);
    ALSA_PA_ENVELOPE_MUTEX_WHILE_WAIT(pa_envelope_mtx, ALSA_PA_MUTEX_WAIT_MS);
    pwm_cfg.freq = in_cfg->freq;
    pa_envelope_handle->up_delay_time = in_cfg->up_delay_time;
    pa_envelope_handle->down_delay_time = in_cfg->down_delay_time;
    ALSA_PA_ENVELOPE_MUTEX_RELEASE(pa_envelope_mtx);
    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;
}

int alsa_pa_envelope_get_ratio_cfg(audio_process_pa_envelope_cfg_t *out_cfg)
{
    ALSA_PA_ENVELOPE_ENTER_DEBUG();
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN(out_cfg, -1);
    ALSA_PA_ENVELOPE_INPUT_NULL_CHECK_WITH_RETURN((out_cfg->ratio_set || out_cfg->ratio_set[0]), -1);
    ALSA_PA_ENVELOPE_MUTEX_WHILE_WAIT(pa_envelope_mtx, ALSA_PA_MUTEX_WAIT_MS);
    out_cfg->freq = pwm_cfg.freq;
    out_cfg->ratio_cnt = pa_envelope_handle->duty_ratio_cnt;
    out_cfg->down_delay_time = pa_envelope_handle->down_delay_time;
    out_cfg->up_delay_time = pa_envelope_handle->up_delay_time;
    for (int i = 0; i < ALSA_PA_ENVELOPE_SET_CNT; i++) {
        for (int j = 0; j < out_cfg->ratio_cnt; j++) {
            memcpy(&out_cfg->ratio_set[i][j], &pa_envelope_handle->duty_ratio[i][j], sizeof(pa_envelope_handle->duty_ratio[i][j]));
        }
    }
    ALSA_PA_ENVELOPE_MUTEX_RELEASE(pa_envelope_mtx);
    ALSA_PA_ENVELOPE_LEAVE_DEBUG();

    return 0;
}