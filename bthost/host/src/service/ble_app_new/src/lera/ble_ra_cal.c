/***************************************************************************
 *
 * Copyright (c) 2015-2024 BES Technic
 *
 * Authored by BES CD team (Blueelf Prj).
 *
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
#include "bt_sys_config.h"

#if BLE_RAP_CLIENT_SUPPORT
#include "bluetooth.h"
#define LERA_LOG_MODULE     "RANGE"
#define LERA_LOG_LEVEL      LERA_LOG_LEVEL_DEBUG
#include "ranging_common.h"
#include "ble_rapc.h"
#include "ble_ra_cal.h"
#include "ble_cs_algo.h"
#include "ble_ranging_log.h"

#include "dsp/support_functions.h"
#include "dsp/complex_math_functions.h"
#include "dsp/statistics_functions.h"
#include "plat_types.h"

typedef struct
{
    int32_t pct_i : 12;
    int32_t pct_q : 12;
    int32_t pct_qty : 8;
} __attribute__((packed)) lera_pct_t;


// * unit: cm/ns, 299792.458 * 1e-4, about 30 cm/ns
#define LIGHT_VELOCITY  (30)
#define ABS_SUB(x, y)   ((x > y) ? (x - y) : (y - x))

/**
 * @brief distance calculated by rtt
 *
 * @param[in]  toa_tod_initiator unit: 0.5ns
 * @param[in]  tod_toa_reflector unit: 0.5ns
 * @param[in]  ffo unit: 0.01ppm
 */
static uint32_t lera_dist_cal_rtt(uint16_t toa_tod_initiator, uint16_t tod_toa_reflector, uint16_t ffo)
{
    // * unit: ns
    uint32_t rtt = ABS_SUB(toa_tod_initiator, tod_toa_reflector) / 2;
    uint32_t rtt_dist = rtt * LIGHT_VELOCITY / 2;
    return rtt_dist;
}

static void lera_tone_pct_dump(lera_pct_t *p_init_pct, lera_pct_t *p_refl_pct, uint8_t num_antenna_paths)
{
    int i = 0;

    if (p_init_pct == NULL || p_refl_pct == NULL)
    {
        LERA_LOG_E("%s: unexpected", __func__);
        return;
    }

    for ( ; i < num_antenna_paths; i++)
    {
        LERA_LOG_I("init-pct[%d]: I(%5d), Q(%5d), qty(%02x)", i, p_init_pct[i].pct_i, p_init_pct[i].pct_q, p_init_pct[i].pct_qty);
        LERA_LOG_I("refl-pct[%d]: I(%5d), Q(%5d), qty(%02x)", i, p_refl_pct[i].pct_i, p_refl_pct[i].pct_q, p_refl_pct[i].pct_qty);
    }

    // LERA_LOG_I("init-pct[ext]: I(%d), Q(%d), qty(%02x)", p_init_pct[i].pct_i, p_init_pct[i].pct_q, p_init_pct[i].pct_qty);
    // LERA_LOG_I("refl-pct[ext]: I(%d), Q(%d), qty(%02x)", p_refl_pct[i].pct_i, p_refl_pct[i].pct_q, p_refl_pct[i].pct_qty);
}

static bool lera_mode_counter_check(lera_local_fmt_sub_res_t *p_local_fmt_sub_res, lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res)
{
    bool status = true;
    uint8_t local_mode_counter = 0;
    uint8_t remote_mode_counter = 0;

    for (int mode = CS_STEP_MODE_0; mode <= CS_STEP_MODE_3; mode++)
    {
        local_mode_counter = p_local_fmt_sub_res->mode_counter[mode];
        remote_mode_counter = p_peer_fmt_sub_res->mode_counter[mode];
        if (local_mode_counter != remote_mode_counter)
        {
            status = false;
            LERA_LOG_W("%s: m%d counter, local %d, remote %d", __func__, mode, local_mode_counter, remote_mode_counter);
        }
    }

    return status;
}

#ifdef CS_ALGO_ENABLED
static void lera_dist_cal_pbr(uint8_t pkt_antenna, uint8_t used_freq_number, float *used_freq_list, float *p_init_pct, float *p_refl_pct, float *p_pbr_dist)
{
    le_cs_algo_cal_distance(pkt_antenna, used_freq_number, used_freq_list, p_init_pct, p_refl_pct, p_pbr_dist);
}

static void lera_dist_separate_pct(uint8_t num_antenna_paths, lera_pct_t *p_pct, int16_t *p_iq_pct)
{
    for (int i = 0; i < num_antenna_paths; i++)
    {
        p_iq_pct[2 * i] = p_pct[i].pct_i;
        p_iq_pct[2 * i + 1] = p_pct[i].pct_q;
    }
}

static void interpolate_array(float *x_known, float *y_known, int known_len, float *x_all, float *y_all, int all_len)
{
    for (int i = 0; i < all_len; i++) {
        float x_target = x_all[i];

        if (x_target <= x_known[0]) {
            y_all[2 * i] = y_known[2 * 0];
            y_all[2 * i + 1] = y_known[2 * 0 + 1];
            continue;
        }

        if (x_target >= x_known[known_len - 1]) {
            y_all[2 * i] = y_known[2 * (known_len - 1)];
            y_all[2 * i + 1] = y_known[2 * (known_len - 1) + 1];
            continue;
        }

        for (int j = 0; j < known_len - 1; j++) {
            if (x_target >= x_known[j] && x_target <= x_known[j + 1]) {
                float x0 = x_known[j], x1 = x_known[j + 1];
                float y0 = y_known[2 * j], y1 = y_known[2 * (j + 1)];
                float ratio = (x_target - x0) / (x1 - x0);
                y_all[2 * i] = y0 + ratio * (y1 - y0);

                y0 = y_known[2 * j + 1], y1 = y_known[2 * (j + 1) + 1];
                ratio = (x_target - x0) / (x1 - x0);
                y_all[2 * i + 1] = y0 + ratio * (y1 - y0);
                break;
            }
        }
    }
}
#endif

bool lera_dist_cal_func_common(lera_local_fmt_sub_res_t *p_local_fmt_sub_res, lera_peer_fmt_sub_res_t *p_peer_fmt_sub_res, lera_dist_info_t *p_dist_info)
{
    if (p_local_fmt_sub_res == NULL || p_peer_fmt_sub_res == NULL)
    {
        LERA_LOG_E("%s: unexpected, local %p, peer %p", __func__, p_local_fmt_sub_res, p_peer_fmt_sub_res);
        return false;
    }

    lera_local_fmt_step_t *p_local_fmt_step = NULL;
    lera_peer_fmt_step_t *p_peer_fmt_step = NULL;

    struct single_link_node_t *p_local_curr = colist_single_link_get_head(&p_local_fmt_sub_res->fmt_step_l);
    struct single_link_node_t *p_peer_curr = colist_single_link_get_head(&p_peer_fmt_sub_res->fmt_step_l);

    uint8_t m0_cnt = 0;
    uint8_t m1_cnt = 0;

    cs_role_t local_role = CS_ROLE_UNKNOWN;
    uint8_t num_antenna_paths = p_local_fmt_sub_res->p_header->num_antenna_paths;

    lera_pct_t *p_init_pct = NULL;
    lera_pct_t *p_refl_pct = NULL;
#ifdef CS_ALGO_ENABLED
    int16_t *p_init_iq_pct = NULL;
    int16_t *p_refl_iq_pct = NULL;
    float *p_init_iq_pct_sort = NULL;
    float *p_refl_iq_pct_sort = NULL;
    float *p_chan_list_float = NULL;
    float *p_chan_list_float_sort = NULL;
#endif
    uint8_t m2_counter = p_local_fmt_sub_res->mode_counter[CS_STEP_MODE_2];
    uint8_t pct_unit = num_antenna_paths + 1;
    uint16_t pct_num = (uint16_t)m2_counter * pct_unit;
    uint8_t pct_idx = 0;

    // LERA_LOG_I("num_antenna_paths=%d", num_antenna_paths);

    if (!lera_mode_counter_check(p_local_fmt_sub_res, p_peer_fmt_sub_res))
    {
        return false;
    }

    // mode 2 counter is equal
    if (m2_counter > 0)
    {
        p_init_pct = (lera_pct_t *)CS_MALLOC(sizeof(lera_pct_t) * pct_num);
        p_refl_pct = (lera_pct_t *)CS_MALLOC(sizeof(lera_pct_t) * pct_num);
        if (p_init_pct == NULL || p_refl_pct == NULL)
        {
            LERA_LOG_E("%s: alloc pct failed", __func__);
            CS_SAFE_FREE(p_init_pct);
            CS_SAFE_FREE(p_refl_pct);
            return false;
        }
#ifdef CS_ALGO_ENABLED
        p_init_iq_pct = (int16_t *)CS_MALLOC(sizeof(int16_t) * m2_counter * 2 *num_antenna_paths);
        p_refl_iq_pct = (int16_t *)CS_MALLOC(sizeof(int16_t) * m2_counter * 2 *num_antenna_paths);
        p_init_iq_pct_sort = (float *)CS_MALLOC(sizeof(float) * m2_counter * 2 *num_antenna_paths);
        p_refl_iq_pct_sort = (float *)CS_MALLOC(sizeof(float) * m2_counter * 2 *num_antenna_paths);
        p_chan_list_float = (float *)CS_MALLOC(sizeof(float) * m2_counter);
        p_chan_list_float_sort = (float *)CS_MALLOC(sizeof(float) * m2_counter);
        if (p_init_iq_pct == NULL || p_refl_iq_pct == NULL || p_init_iq_pct_sort == NULL
            || p_refl_iq_pct_sort == NULL || p_chan_list_float == NULL || p_chan_list_float_sort == NULL)
        {
            LERA_LOG_E("%s: alloc iq_pct failed", __func__);
            CS_SAFE_FREE(p_init_pct);
            CS_SAFE_FREE(p_refl_pct);
            CS_SAFE_FREE(p_init_iq_pct);
            CS_SAFE_FREE(p_refl_iq_pct);
            CS_SAFE_FREE(p_init_iq_pct_sort);
            CS_SAFE_FREE(p_refl_iq_pct_sort);
            CS_SAFE_FREE(p_chan_list_float);
            CS_SAFE_FREE(p_chan_list_float_sort);
            return false;
        }
#endif
    }

    // * every subevent result must have one or more mode 0 data, if more than one, get the average value

    for (int i = 0; i < p_peer_fmt_sub_res->fmt_step_l.size; i++)
    {
        p_local_fmt_step = colist_structure(p_local_curr, lera_local_fmt_step_t, node);
        p_peer_fmt_step = colist_structure(p_peer_curr, lera_peer_fmt_step_t, node);

        if (p_local_fmt_step->fmt_step_data.step_mode != p_peer_fmt_step->fmt_step_data.step_mode)
        {
            LERA_LOG_E("%s: unmatched step mode!", __func__);
            continue;
        }

        switch (p_peer_fmt_step->fmt_step_data.step_mode)
        {
            case CS_STEP_MODE_0:
            {
                local_role = cs_get_role_by_step_type(p_local_fmt_step->fmt_step_data.step_type);
                cs_mode_0_step_data_t init_m0 = {0};
                init_m0.role_i = (local_role == CS_ROLE_INITIATOR)
                                ? (cs_mode_0_role_i_t){p_local_fmt_step->fmt_step_data.p_step_data}
                                : (cs_mode_0_role_i_t){p_peer_fmt_step->fmt_step_data.p_step_data};
                p_dist_info->ffo = (p_dist_info->ffo * m0_cnt + init_m0.role_i.common->measured_freq_offset) / (m0_cnt + 1);
                m0_cnt += 1;
                // LERA_LOG_I("ffo=%d, avg=%d", init_m0.role_i.common->measured_freq_offset, p_dist_info->ffo);
            }
            break;
            case CS_STEP_MODE_1:
            {
                // * do not distinguish common and spbr_ss now
                cs_mode_1_step_data_t init_m1 = {0};
                cs_mode_1_step_data_t refl_m1 = {0};
                uint32_t rtt_dist = 0;

                init_m1.role_i = (local_role == CS_ROLE_INITIATOR)
                                ? (cs_mode_1_role_i_t){p_local_fmt_step->fmt_step_data.p_step_data}
                                : (cs_mode_1_role_i_t){p_peer_fmt_step->fmt_step_data.p_step_data};
                refl_m1.role_r = (local_role == CS_ROLE_REFLECTOR)
                                ? (cs_mode_1_role_r_t){p_local_fmt_step->fmt_step_data.p_step_data}
                                : (cs_mode_1_role_r_t){p_peer_fmt_step->fmt_step_data.p_step_data};

                // TODO adjust the unpack format according to the spec type
                // LERA_LOG_I("toa_tod_initiator=%d, tod_toa_reflector=%d", init_m1.role_i.common->toa_tod_initiator, refl_m1.role_r.common->tod_toa_reflector);
                rtt_dist = lera_dist_cal_rtt(init_m1.role_i.common->toa_tod_initiator, refl_m1.role_r.common->tod_toa_reflector, p_dist_info->ffo);
                p_dist_info->rtt_dist = (p_dist_info->rtt_dist * m1_cnt + rtt_dist) / (m1_cnt + 1);
                m1_cnt += 1;
                LERA_LOG_I("rtt_dist=%d, avg=%d", rtt_dist, p_dist_info->rtt_dist);
            }
            break;
            case CS_STEP_MODE_2:
            {
                cs_mode_2_step_data_t init_m2 = {0};
                cs_mode_2_step_data_t refl_m2 = {0};
                init_m2.role_e = (local_role == CS_ROLE_INITIATOR)
                                ? (cs_mode_2_role_e_t){p_local_fmt_step->fmt_step_data.p_step_data}
                                : (cs_mode_2_role_e_t){p_peer_fmt_step->fmt_step_data.p_step_data};
                refl_m2.role_e = (local_role == CS_ROLE_REFLECTOR)
                                ? (cs_mode_2_role_e_t){p_local_fmt_step->fmt_step_data.p_step_data}
                                : (cs_mode_2_role_e_t){p_peer_fmt_step->fmt_step_data.p_step_data};

                // LERA_LOG_D("pbr: antenna_permutation_idx(init/refl)=(%d/%d)",
                //             init_m2.role_e.common->antenna_permutation_idx,
                //             refl_m2.role_e.common->antenna_permutation_idx);

                LERA_LOG_I("pbr: step_channel=%d", p_local_fmt_step->step_channel);

                memcpy(&p_refl_pct[pct_idx * pct_unit], refl_m2.role_e.common->tone_params, pct_unit * sizeof(lera_pct_t));
                memcpy(&p_init_pct[pct_idx * pct_unit], init_m2.role_e.common->tone_params, pct_unit * sizeof(lera_pct_t));

#ifdef CS_ALGO_ENABLED
                p_chan_list_float[pct_idx] = p_local_fmt_step->step_channel;
                lera_dist_separate_pct(num_antenna_paths, &p_init_pct[pct_idx * pct_unit], &p_init_iq_pct[pct_idx * 2 * num_antenna_paths]);
                lera_dist_separate_pct(num_antenna_paths, &p_refl_pct[pct_idx * pct_unit], &p_refl_iq_pct[pct_idx * 2 * num_antenna_paths]);
#endif
                lera_tone_pct_dump(&p_init_pct[pct_idx * pct_unit], &p_refl_pct[pct_idx * pct_unit], num_antenna_paths);

                pct_idx += 1;
            }
            break;
            case CS_STEP_MODE_3:
            default:
                break;
        }

        p_local_curr = p_local_curr->next;
        p_peer_curr = p_peer_curr->next;
    }

    if (m2_counter > 0)
    {
#ifdef CS_ALGO_ENABLED
        // * here, use tone_pct directly to access pct `cause the tone_pct is a continuous array actually
        arm_sort_instance_f32 S;
        S.alg = 1, S.dir = 1;// bubble sort 0-9
        arm_sort_f32(&S, p_chan_list_float, p_chan_list_float_sort, m2_counter);
        float last_chan = 0;
        uint8_t ev_sort_cnt = 0;
        // 1、sort by repeat value and remove uneffective value
        for (uint8_t cnt_step_i = 0; cnt_step_i < m2_counter; cnt_step_i++) {

            for (uint8_t cnt_step_j = 0; cnt_step_j < m2_counter; cnt_step_j++) {
                uint16_t idx = 2 * num_antenna_paths * cnt_step_j;
                bool ev_condition_init_chan1 = (p_init_iq_pct[idx] != 2047 && p_init_iq_pct[idx] != -2048) && (p_init_iq_pct[idx + 1] != 2047 && p_init_iq_pct[idx + 1] != -2048) && (p_init_iq_pct[idx] != 0 || p_init_iq_pct[idx + 1] != 0);
                bool ev_condition_refl_chan1 = (p_refl_iq_pct[idx] != 2047 && p_refl_iq_pct[idx] != -2048) && (p_refl_iq_pct[idx + 1] != 2047 && p_refl_iq_pct[idx + 1] != -2048) && (p_refl_iq_pct[idx] != 0 || p_refl_iq_pct[idx + 1] != 0);
                // bool ev_condition_init_chan2 = (p_init_iq_pct[idx + 2] != 2047 && p_init_iq_pct[idx + 2] != -2048) && (p_init_iq_pct[idx + 3] != 2047 && p_init_iq_pct[idx + 3] != -2048);
                // bool ev_condition_refl_chan2 = (p_refl_iq_pct[idx + 2] != 2047 && p_refl_iq_pct[idx + 2] != -2048) && (p_refl_iq_pct[idx + 3] != 2047 && p_refl_iq_pct[idx + 3] != -2048);

                if((p_chan_list_float_sort[cnt_step_i] == p_chan_list_float[cnt_step_j]) && (ev_condition_init_chan1 && ev_condition_refl_chan1) && (p_chan_list_float_sort[cnt_step_i]!=last_chan)) {

                    p_init_iq_pct_sort[2*ev_sort_cnt] = (float)p_init_iq_pct[idx];
                    p_init_iq_pct_sort[2*ev_sort_cnt + 1] = (float)p_init_iq_pct[idx + 1];

                    p_refl_iq_pct_sort[2*ev_sort_cnt] = (float)p_refl_iq_pct[idx];
                    p_refl_iq_pct_sort[2*ev_sort_cnt + 1] = (float)p_refl_iq_pct[idx + 1];

                    // p_init_iq_pct_sort[4*ev_sort_cnt + 2] = (float)p_init_iq_pct[idx + 2];
                    // p_init_iq_pct_sort[4*ev_sort_cnt + 3] = (float)p_init_iq_pct[idx + 3];

                    // p_refl_iq_pct_sort[4*ev_sort_cnt + 2] = (float)p_refl_iq_pct[idx + 2];
                    // p_refl_iq_pct_sort[4*ev_sort_cnt + 3] = (float)p_refl_iq_pct[idx + 3];
                    p_chan_list_float_sort[ev_sort_cnt] = p_chan_list_float[cnt_step_j];
                    last_chan = p_chan_list_float_sort[cnt_step_i];
                    // LERA_LOG_I("after_chan:%d,%d,%d,%d,%d", (int)p_chan_list_float_sort[ev_sort_cnt], (int)p_init_iq_pct_sort[2*ev_sort_cnt], (int)p_init_iq_pct_sort[2*ev_sort_cnt + 1], (int)p_refl_iq_pct_sort[2*ev_sort_cnt], (int)p_refl_iq_pct_sort[2*ev_sort_cnt + 1]);
                    LERA_LOG_I("after_sort:%d,%d,%d,%d,%d", (int)p_chan_list_float_sort[ev_sort_cnt], (int)p_init_iq_pct_sort[2*ev_sort_cnt], (int)p_init_iq_pct_sort[2*ev_sort_cnt + 1],
                                (int)p_refl_iq_pct_sort[2*ev_sort_cnt], (int)p_refl_iq_pct_sort[2*ev_sort_cnt + 1]);
                    ev_sort_cnt ++;
                    break;
                }
            }
        }
        LERA_LOG_I("ev_sort_cnt:%d, %d, %d", ev_sort_cnt, num_antenna_paths, m2_counter);
        float interp_p_init_iq_pct[144] = {0};
        float interp_p_refl_iq_pct[144] = {0};

        if (ev_sort_cnt < 72) {
            float complete_chan[72] = {2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18, 19, 20, 21, 22, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44, 45, 46, 47, 48, 49, 50, 51, 52, 53, 54, 55, 56, 57, 58, 59, 60, 61, 62, 63, 64, 65, 66, 67, 68, 69, 70, 71, 72, 73, 74, 75, 76};
            interpolate_array(p_chan_list_float_sort, p_init_iq_pct_sort, ev_sort_cnt, complete_chan, interp_p_init_iq_pct, 72);
            interpolate_array(p_chan_list_float_sort, p_refl_iq_pct_sort, ev_sort_cnt, complete_chan, interp_p_refl_iq_pct, 72);

            // memcpy(p_init_iq_pct_sort, interp_p_init_iq_pct, sizeof(float) * 2 * 72);
            // memcpy(p_refl_iq_pct_sort, interp_p_refl_iq_pct, sizeof(float) * 2 * 72);

            ev_sort_cnt = 72;
        }
        else
        {
            memcpy(interp_p_init_iq_pct, p_init_iq_pct_sort, sizeof(float) * 2 * 72);
            memcpy(interp_p_refl_iq_pct, p_refl_iq_pct_sort, sizeof(float) * 2 * 72);
            ev_sort_cnt = 72;
        }
        lera_dist_cal_pbr(1, ev_sort_cnt, p_chan_list_float_sort, interp_p_init_iq_pct, interp_p_refl_iq_pct, &p_dist_info->pbr_dist);
#endif
    }

    CS_SAFE_FREE(p_init_pct);
    CS_SAFE_FREE(p_refl_pct);
#ifdef CS_ALGO_ENABLED
    CS_SAFE_FREE(p_init_iq_pct);
    CS_SAFE_FREE(p_refl_iq_pct);
    CS_SAFE_FREE(p_init_iq_pct_sort);
    CS_SAFE_FREE(p_refl_iq_pct_sort);
    CS_SAFE_FREE(p_chan_list_float);
    CS_SAFE_FREE(p_chan_list_float_sort);
#endif
    return true;
}

#endif  /* BLE_RAP_CLIENT_SUPPORT */
