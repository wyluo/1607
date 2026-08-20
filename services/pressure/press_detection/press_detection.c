/***************************************************************************
 * Copyright 2024-2024 BES.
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
#include "hal_trace.h"
#include "press_detection.h"
#include "math.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "float.h"

#define SAMPLE_RATE_MS                  0.1
#define SAMPLE_LEN                      10
#define FIRST_ORDER_DIFF_THRESHOLD      70

static bool amplitude_symbol = true;  //0: -，1: +
static bool fixed_threshold = false;   //0: Adaptive thresholds，1: Fixed thresholds
static bool press_flag[PRESS_USED_TOUCH_NUM] = {0};
static bool power_threshold_initial_flag[PRESS_USED_TOUCH_NUM] = {0};
static uint8_t key_config_initial_flag[PRESS_USED_TOUCH_NUM] = {1};
static KEY_PROCESS_TypeDef key_press[PRESS_USED_TOUCH_NUM];
static uint16_t stable_time[PRESS_USED_TOUCH_NUM] = {10};
static float old_power[PRESS_USED_TOUCH_NUM] = {0};
static float old_diff[PRESS_USED_TOUCH_NUM] = {0};
static bool notlong_press_line[PRESS_USED_TOUCH_NUM] = {0};
static bool long_press_release[PRESS_USED_TOUCH_NUM] = {0};
static float mean_value[PRESS_USED_TOUCH_NUM] = {0};
static int8_t mean_cnt[PRESS_USED_TOUCH_NUM] = {0};
// static KEY_PROCESS_TypeDef *key;
void key_config(KEY_PROCESS_TypeDef* key, float pcm0, int16_t channel) {
    key->flag.check = 0;
    key->flag.key_state = KEY_STATE_IDLE;
    key->flag.once_event = 0;
    key->flag.press_time = 0;
    key->event_current_type = EVENT_NONE_CLICK;
    key->event_previous_type = EVENT_NONE_CLICK;
    key->press_cnt = 1;
    key->peak_cnt = 0;
    key->time_continus = 0;
    key->time_idle = KEY_TIME_OUT;
    key->power_zero = pcm0;
    key->time_disturbance = 0;
    key->flag.last_state = false;
    key->flag.current_state = false;

    if (!fixed_threshold) {
        key->power_threshold = pcm0; //ufixed:pcm0; fixed:fixed_value 23000
    } else {
        if (!amplitude_symbol) {
            key->power_threshold = pcm0 * 0.978 ;
        }
        else {
            key->power_threshold = pcm0 * 1.022 ;
        }
    }
    old_power[channel] = pcm0;
}

void key_scan(KEY_PROCESS_TypeDef* key, int16_t channel) {
    if (key->flag.once_event) {
        key->flag.once_event = 0;

        switch(key->event_current_type) {
            case EVENT_SHORT_CLICK :
                TRACE_IMM(0,"========================= !!! short click:[chan = %d] !!! ==========================\n", channel);
                break;
            case EVENT_DOUBLE_CLICK :
                key->press_cnt = 1;
                TRACE_IMM(0,"========================= !!! double click:[chan = %d] !!! ==========================\n", channel);
                break;
            case EVENT_TRIPLE_CLICK :
                TRACE_IMM(0,"========================= !!! triple click:[chan = %d]%d !!! ==========================\n", channel, key->press_cnt);
                key->press_cnt = 1;
                break;
            case EVENT_LONG_CLICK :
                TRACE_IMM(0,"========================= !!! long press:[chan = %d] !!! ==========================\n", channel);
                break;
            default :
                break;
        }

        key->event_previous_type = key->event_current_type;
        key->event_current_type = EVENT_NONE_CLICK;
        key->peak_cnt = 0;
        key->flag.last_state = false;
        key->flag.current_state = false;
    }
}

void key_state_detection(KEY_PROCESS_TypeDef* key, int32_t *pcm_buf, uint32_t pcm_len, int16_t channel) {
    float power = 0.f;
    float tmp_threshold = 0.f;
    for (uint32_t i = 0; i < pcm_len; i++) {
        float tmp = (pcm_buf[i]);
        power += tmp;
    }

    power /= pcm_len;
    press_flag[channel] = false;

    if (!amplitude_symbol) {
        if ((key->power_threshold - key->power_zero) <= -800) {
            key->power_threshold = key->power_zero * 0.978 ;
        }
    } else {
        if ((key->power_threshold - key->power_zero) >= 800) {
            key->power_threshold = key->power_zero * 1.022 ;
        }
    }

    if (!fixed_threshold) {
        if (!amplitude_symbol) {
            if (power < key->power_threshold) {
                if ((power - key->power_threshold) > -50 && key->power_zero == key->power_threshold) {
                    press_flag[channel] = false;
                } else if (power - old_power[channel] < 150){
                    press_flag[channel] = true;
                }
            } else if ((power - old_power[channel] < FIRST_ORDER_DIFF_THRESHOLD) && (power - key->power_zero < FIRST_ORDER_DIFF_THRESHOLD)) {
                press_flag[channel] = true;
            }
        } else {
            if (power > key->power_threshold) {
                if ((power - key->power_threshold) < 50 && key->power_zero == key->power_threshold) {
                    press_flag[channel] = false;
                } else if (power - old_power[channel] > -150){
                    press_flag[channel] = true;
                }
            } else if (power - old_power[channel] > FIRST_ORDER_DIFF_THRESHOLD && (power - key->power_zero > FIRST_ORDER_DIFF_THRESHOLD)) {
                press_flag[channel] = true;
            }
        }
    } else {
        if (!amplitude_symbol) {
            if (power < key->power_threshold) {
                press_flag[channel] = true;
            }
        } else {
            if (power > key->power_threshold) {
                press_flag[channel] = true;
            }
        }
    }

    if (!press_flag[channel]) {
        if (key->time_disturbance < KEY_TIME_OUT) {
            float disturbance_duration_ms = (float)(pcm_len / SAMPLE_RATE_MS);
            key->time_disturbance += (int)(disturbance_duration_ms);
        }
        if (key->flag.key_state == KEY_STATE_PRESS || key->flag.key_state == KEY_STATE_LONG_PRESS) {
            key->flag.check = 1;
            key->time_idle = 0;
        }
        key->flag.key_state = KEY_STATE_RELEASE;
        long_press_release[channel] = true;

        if (!fixed_threshold) {
            key->power_zero = 0.9 * key->power_zero + 0.1 * power;
            if (!power_threshold_initial_flag[channel]) {
                key->power_threshold = key->power_zero;
            }
        }
    } else {
        key->time_disturbance = 0;

        if (key->flag.key_state != KEY_STATE_PRESS && key->flag.key_state != KEY_STATE_LONG_PRESS) {
            key->flag.check = 1;
            key->time_continus = 0;
        }

        key->flag.key_state = KEY_STATE_PRESS;

        if (!fixed_threshold) {
            if (!power_threshold_initial_flag[channel]) {
                power_threshold_initial_flag[channel] = true;
            }

            tmp_threshold = 0.6* key->power_threshold + 0.4 * (0.2 * key->power_zero + 0.8 * power);

            if (!amplitude_symbol) {
                if ((tmp_threshold - key->power_zero) > -800) {
                    key->power_threshold = tmp_threshold;
                } else {
                    key->power_threshold = key->power_zero * 0.978 ;
                }
            } else {
                if ((tmp_threshold - key->power_zero) < 800) {
                    key->power_threshold = tmp_threshold;
                } else {
                    key->power_threshold = key->power_zero * 1.022 ;
                }
            }
        }
    }

    if (!amplitude_symbol) {
        if ((power - old_power[channel]) < old_diff[channel] && (power - old_power[channel]) < FIRST_ORDER_DIFF_THRESHOLD && (power - key->power_zero < FIRST_ORDER_DIFF_THRESHOLD)) {
            key->flag.current_state = true;
        } else if ((power - old_power[channel]) >= old_diff[channel]) {
            key->flag.current_state = false;
        }
    } else {
        if ((power - old_power[channel]) > old_diff[channel] && (power - old_power[channel]) > FIRST_ORDER_DIFF_THRESHOLD && (power - key->power_zero > FIRST_ORDER_DIFF_THRESHOLD)) {
            key->flag.current_state = true;
        } else if ((power - old_power[channel]) <= old_diff[channel]) {
            key->flag.current_state = false;
        }
    }

    if (key->flag.last_state && !key->flag.current_state && notlong_press_line[channel]) {
        key->peak_cnt ++;
        notlong_press_line[channel] = false;
    }

    if (!press_flag[channel] && !notlong_press_line[channel]) {
        notlong_press_line[channel] = true;
    }

    key->flag.last_state = key->flag.current_state;
    old_diff[channel] = power - old_power[channel];
    old_power[channel] = power;
}

void key_pressure_process(KEY_PROCESS_TypeDef* key, int32_t *pcm_buf, uint32_t pcm_len, int16_t channel) {
    key_state_detection(key, pcm_buf, pcm_len, channel);
    float data_duration_ms = (float)(pcm_len / SAMPLE_RATE_MS);

    switch (key->flag.key_state)
    {
        case KEY_STATE_PRESS:

            if (key->time_continus < KEY_TIME_OUT) {
                key->time_continus += (int)(data_duration_ms);
            }

            if (key->time_continus > KEY_TIME_CONTINUS && key->event_previous_type == EVENT_LONG_CLICK && !long_press_release[channel]) {
                return;
            }

            if (key->time_continus > KEY_TIME_CONTINUS) {
                // if (key->event_current_type != EVENT_NONE_CLICK) {
                // // //     // if (key->press_cnt > 1) {
                // // //     //     key->press_cnt -= 1;
                // // //     // }
                // } else {
                    long_press_release[channel] = false;
                    key->flag.press_time = 1;
                    key->flag.key_state = KEY_STATE_IDLE;
                    key->event_current_type = EVENT_LONG_CLICK;
                    key->flag.once_event = 1;
                    key->press_cnt = 1;
                    key->time_idle = KEY_TIME_OUT;
                // }
            }

            if (key->flag.check) {
                key->flag.check = 0;
                if (!key->flag.press_time) {
                    if (key->time_idle < KEY_TIME_IDLE) {
                        key->press_cnt ++;
                    } else {
                        key->press_cnt = 1;
                    }
                }
                key->flag.press_time = 0;
            }

            break;

        case KEY_STATE_RELEASE:

            if (key->time_idle < KEY_TIME_OUT) {
                key->time_idle += (int)(data_duration_ms);
            } else {
                key->time_idle = KEY_TIME_OUT;
            }

            if (key->flag.check) {
                key->flag.check = 0;
                if (!key->flag.press_time) {

                    if (key-> peak_cnt != key->press_cnt && key->event_previous_type != EVENT_LONG_CLICK) {
                        key->press_cnt = key->peak_cnt > key->press_cnt ? key->peak_cnt:key->press_cnt;
                    } else if (key->event_previous_type == EVENT_LONG_CLICK) {
                        key->press_cnt = key->peak_cnt;
                        key->event_previous_type = EVENT_NONE_CLICK;
                    }

                    if ((key->press_cnt  == 2)) {
                        key->event_current_type = EVENT_DOUBLE_CLICK;
                    }
                    else if (key->press_cnt > 2) {
                        key->event_current_type = EVENT_TRIPLE_CLICK;
                    }
                    else if (key->press_cnt == 1) {
                        key->event_current_type = EVENT_SHORT_CLICK;
                        key->press_cnt = 1;
                    }
                }
            }

            if (key->time_idle > KEY_TIME_IDLE) {
                if (!key->flag.press_time) {
                    if (key->event_current_type == EVENT_NONE_CLICK) {
                        key->flag.once_event = 0;
                    } else {
                        key->flag.once_event = 1;
                    }
                    key->flag.key_state = KEY_STATE_IDLE;
                }
            }

            break;

        default:
            break;
    }
}

void key_config_initial(int32_t *key_data, int16_t channel) {

    float value_sum[5] = {0};
    float value_sum_sum = 0;
    for (int index = 0; index < 5; index ++) {
        for (int kk = 0; kk < 2; kk ++) {
            value_sum[index] += (float)key_data[kk + index * 2];
        }
        value_sum_sum += value_sum[index] / 2.0;
    }
    key_config(&key_press[channel],(float)(value_sum_sum / 5.0), channel);
}

int find_nearest_neighbour_index(float value, float *x, int len)
{
    float dist = FLT_MAX;
    int idx = -1;

    for (int16_t i = 0; i < len; i++) {
        float newDist = value - x[i];
        if (newDist >= 0 && newDist < dist) {
            dist = newDist;
            idx = i;
        }
    }

    return idx;
}

void interp1(float *x, float *y, float *xx, float *yy, int xx_tam)
{
    float dx, dy, slope[2] = {0}, intercept[2] = {0}, max_x = 0;
    int indiceEnVector, x_tam = 2;

    for (int16_t i = 0; i < x_tam; i++) {
        if (max_x < x[i]) {
            max_x = x[i];
        }

        if (i < x_tam - 1) {
            dx = x[i + 1] - x[i];
            dy = y[i + 1] - y[i];
            slope[i] = dy/dx;
            intercept[i] = y[i] - x[i] * slope[i];
        } else {
            slope[i] = slope[i - 1];
            intercept[i] = intercept[i - 1];
        }
    }

    for (int16_t i = 0; i < xx_tam; i++) {
        indiceEnVector = find_nearest_neighbour_index(xx[i], x, x_tam);
        if (indiceEnVector != -1 && xx[i] <= max_x) {
            yy[i] = slope[indiceEnVector] * xx[i] + intercept[indiceEnVector];
        }
        else {
            yy[i] = FLT_MAX;
        }
    }
}

void remove_zero_value(int32_t *buf_data, int16_t channel) {
    int8_t cnt = 0;
    int16_t slope = 0;
    float xx[10] = {0}, yy[10] = {0}, yy_start = 0;
    for (int8_t i = 0; i < SAMPLE_LEN; i++) {
        if (cnt == 0 && buf_data[i] == 0) {
            if (i == 0) {
                cnt ++;
                xx[0] = 0;
                xx[cnt] = cnt;
                yy_start = mean_value[channel];
            } else if (i == SAMPLE_LEN - 1) {
                slope = buf_data[i - 1] - buf_data[i - 2];
                buf_data[i] = slope + buf_data[i - 1];
            } else {
                cnt ++;
                xx[0] = i - 1;
                xx[cnt] = cnt;
                yy_start = (float)buf_data[i - 1];
            }
        } else if (cnt != 0 && buf_data[i] == 0 && i < SAMPLE_LEN - 1) {
            cnt ++;
            xx[cnt] = cnt;
        } else if (cnt != 0 && buf_data[i] != 0) {
            float x[2] = {0, (float)cnt + 1};
            float y[2] = {yy_start, (float)buf_data[i]};
            xx[0] = 0;
            interp1(x, y, xx, yy, cnt + 1);
            int8_t j = i - 1;
            for (; cnt > 0; cnt--,j--) {
                buf_data[j] = (uint16_t)yy[cnt];
            }
        } else if (cnt != 0 && buf_data[i] == 0 && i == SAMPLE_LEN - 1) {
            cnt ++;
            slope = buf_data[(int)xx[0]] - buf_data[(int)xx[0] - 1];
            for (; cnt > 0; cnt --) {
                buf_data[i - cnt + 1] = slope + buf_data[i - cnt];
            }
        }
    }
    mean_value[channel] = buf_data[SAMPLE_LEN - 1];
}

void key_recognition_entrance(int32_t *buf_data, int16_t channel) {
    if (!stable_time[channel]) {
        if (key_config_initial_flag[channel]) {
            key_config_initial_flag[channel] = 0;
            remove_zero_value(buf_data, channel);
            key_config_initial(buf_data, channel);
        } else {
            remove_zero_value(buf_data, channel);
            key_pressure_process(&key_press[channel], buf_data, SAMPLE_LEN, channel);
            key_scan(&key_press[channel], channel);
        }
    } else if (stable_time[channel] > 0) {
        if (stable_time[channel] == 1) {
            for (int8_t i = (int)(SAMPLE_LEN / 2); i < SAMPLE_LEN; i++) {
                if (buf_data[i] != 0) {
                    mean_value[channel] += buf_data[i];
                    mean_cnt[channel] += 1;
                }
            }
            mean_value[channel] = (float)mean_value[channel] / mean_cnt[channel];
        }
        stable_time[channel] --;
    }
}
