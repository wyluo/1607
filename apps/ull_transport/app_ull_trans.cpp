/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 * @brief ULL Transport common utilities: PID controller, 32-bit clock
 *        arithmetic, and module initialization.
 *
 ****************************************************************************/
#include "app_ull_trans.h"


#define MAX_TOTAL_TUNE_RATIO    (0.000500f)

// Test-only sine-wave signal source. Used to feed a known tone into the audio
// path during bring-up. Number of built-in sine tables (sinwave0..sinwave6).
// A static assert in get_sinwave() keeps it in sync with the actual table count.
#define ULL_TRANS_SINWAVE_NUM     (7)
// freq: 100 200 500 1000 2000 3000 4000
static const int16_t sinwave0[] = {
    0, 392, 785, 1177, 1570, 1962, 2353, 2745, 3135, 3526, 3915, 4304,
    4693, 5080, 5467, 5852, 6237, 6620, 7003, 7384, 7764, 8143, 8520, 8896,
    9270, 9643, 10014, 10383, 10751, 11116, 11480, 11842, 12202, 12559, 12915, 13268,
    13619, 13968, 14314, 14658, 15000, 15338, 15674, 16008, 16339, 16667, 16992, 17314,
    17633, 17949, 18262, 18572, 18879, 19183, 19483, 19780, 20073, 20364, 20650, 20933,
    21213, 21489, 21761, 22029, 22294, 22555, 22812, 23065, 23314, 23559, 23800, 24037,
    24270, 24499, 24723, 24944, 25160, 25371, 25579, 25782, 25980, 26174, 26364, 26549,
    26730, 26906, 27077, 27244, 27406, 27563, 27716, 27864, 28007, 28145, 28279, 28407,
    28531, 28650, 28764, 28873, 28977, 29076, 29171, 29260, 29344, 29423, 29497, 29566,
    29630, 29689, 29743, 29792, 29835, 29874, 29907, 29935, 29958, 29976, 29989, 29997,
    30000, 29997, 29989, 29976, 29958, 29935, 29907, 29874, 29835, 29792, 29743, 29689,
    29630, 29566, 29497, 29423, 29344, 29260, 29171, 29076, 28977, 28873, 28764, 28650,
    28531, 28407, 28279, 28145, 28007, 27864, 27716, 27563, 27406, 27244, 27077, 26906,
    26730, 26549, 26364, 26174, 25980, 25782, 25579, 25371, 25160, 24944, 24723, 24499,
    24270, 24037, 23800, 23559, 23314, 23065, 22812, 22555, 22294, 22029, 21761, 21489,
    21213, 20933, 20650, 20364, 20073, 19780, 19483, 19183, 18879, 18572, 18262, 17949,
    17633, 17314, 16992, 16667, 16339, 16008, 15674, 15338, 15000, 14658, 14314, 13968,
    13619, 13268, 12915, 12559, 12202, 11842, 11480, 11116, 10751, 10383, 10014, 9643,
    9270, 8896, 8520, 8143, 7764, 7384, 7003, 6620, 6237, 5852, 5467, 5080,
    4693, 4304, 3915, 3526, 3135, 2745, 2353, 1962, 1570, 1177, 785, 392,
    0, -392, -785, -1177, -1570, -1962, -2353, -2745, -3135, -3526, -3915, -4304,
    -4693, -5080, -5467, -5852, -6237, -6620, -7003, -7384, -7764, -8143, -8520, -8896,
    -9270, -9643, -10014, -10383, -10751, -11116, -11480, -11842, -12202, -12559, -12915, -13268,
    -13619, -13968, -14314, -14658, -15000, -15338, -15674, -16008, -16339, -16667, -16992, -17314,
    -17633, -17949, -18262, -18572, -18879, -19183, -19483, -19780, -20073, -20364, -20650, -20933,
    -21213, -21489, -21761, -22029, -22294, -22555, -22812, -23065, -23314, -23559, -23800, -24037,
    -24270, -24499, -24723, -24944, -25160, -25371, -25579, -25782, -25980, -26174, -26364, -26549,
    -26730, -26906, -27077, -27244, -27406, -27563, -27716, -27864, -28007, -28145, -28279, -28407,
    -28531, -28650, -28764, -28873, -28977, -29076, -29171, -29260, -29344, -29423, -29497, -29566,
    -29630, -29689, -29743, -29792, -29835, -29874, -29907, -29935, -29958, -29976, -29989, -29997,
    -30000, -29997, -29989, -29976, -29958, -29935, -29907, -29874, -29835, -29792, -29743, -29689,
    -29630, -29566, -29497, -29423, -29344, -29260, -29171, -29076, -28977, -28873, -28764, -28650,
    -28531, -28407, -28279, -28145, -28007, -27864, -27716, -27563, -27406, -27244, -27077, -26906,
    -26730, -26549, -26364, -26174, -25980, -25782, -25579, -25371, -25160, -24944, -24723, -24499,
    -24270, -24037, -23800, -23559, -23314, -23065, -22812, -22555, -22294, -22029, -21761, -21489,
    -21213, -20933, -20650, -20364, -20073, -19780, -19483, -19183, -18879, -18572, -18262, -17949,
    -17633, -17314, -16992, -16667, -16339, -16008, -15674, -15338, -15000, -14658, -14314, -13968,
    -13619, -13268, -12915, -12559, -12202, -11842, -11480, -11116, -10751, -10383, -10014, -9643,
    -9270, -8896, -8520, -8143, -7764, -7384, -7003, -6620, -6237, -5852, -5467, -5080,
    -4693, -4304, -3915, -3526, -3135, -2745, -2353, -1962, -1570, -1177, -785, -392
};
static const int16_t sinwave1[] = {
    0, 785, 1570, 2353, 3135, 3915, 4693, 5467, 6237, 7003, 7764, 8520,
    9270, 10014, 10751, 11480, 12202, 12915, 13619, 14314, 15000, 15674, 16339, 16992,
    17633, 18262, 18879, 19483, 20073, 20650, 21213, 21761, 22294, 22812, 23314, 23800,
    24270, 24723, 25160, 25579, 25980, 26364, 26730, 27077, 27406, 27716, 28007, 28279,
    28531, 28764, 28977, 29171, 29344, 29497, 29630, 29743, 29835, 29907, 29958, 29989,
    30000, 29989, 29958, 29907, 29835, 29743, 29630, 29497, 29344, 29171, 28977, 28764,
    28531, 28279, 28007, 27716, 27406, 27077, 26730, 26364, 25980, 25579, 25160, 24723,
    24270, 23800, 23314, 22812, 22294, 21761, 21213, 20650, 20073, 19483, 18879, 18262,
    17633, 16992, 16339, 15674, 15000, 14314, 13619, 12915, 12202, 11480, 10751, 10014,
    9270, 8520, 7764, 7003, 6237, 5467, 4693, 3915, 3135, 2353, 1570, 785,
    0, -785, -1570, -2353, -3135, -3915, -4693, -5467, -6237, -7003, -7764, -8520,
    -9270, -10014, -10751, -11480, -12202, -12915, -13619, -14314, -15000, -15674, -16339, -16992,
    -17633, -18262, -18879, -19483, -20073, -20650, -21213, -21761, -22294, -22812, -23314, -23800,
    -24270, -24723, -25160, -25579, -25980, -26364, -26730, -27077, -27406, -27716, -28007, -28279,
    -28531, -28764, -28977, -29171, -29344, -29497, -29630, -29743, -29835, -29907, -29958, -29989,
    -30000, -29989, -29958, -29907, -29835, -29743, -29630, -29497, -29344, -29171, -28977, -28764,
    -28531, -28279, -28007, -27716, -27406, -27077, -26730, -26364, -25980, -25579, -25160, -24723,
    -24270, -23800, -23314, -22812, -22294, -21761, -21213, -20650, -20073, -19483, -18879, -18262,
    -17633, -16992, -16339, -15674, -15000, -14314, -13619, -12915, -12202, -11480, -10751, -10014,
    -9270, -8520, -7764, -7003, -6237, -5467, -4693, -3915, -3135, -2353, -1570, -785
};
static const int16_t sinwave2[] = {
    0, 1962, 3915, 5852, 7764, 9643, 11480, 13268, 15000, 16667, 18262, 19780,
    21213, 22555, 23800, 24944, 25980, 26906, 27716, 28407, 28977, 29423, 29743, 29935,
    30000, 29935, 29743, 29423, 28977, 28407, 27716, 26906, 25980, 24944, 23800, 22555,
    21213, 19780, 18262, 16667, 15000, 13268, 11480, 9643, 7764, 5852, 3915, 1962,
    0, -1962, -3915, -5852, -7764, -9643, -11480, -13268, -15000, -16667, -18262, -19780,
    -21213, -22555, -23800, -24944, -25980, -26906, -27716, -28407, -28977, -29423, -29743, -29935,
    -30000, -29935, -29743, -29423, -28977, -28407, -27716, -26906, -25980, -24944, -23800, -22555,
    -21213, -19780, -18262, -16667, -15000, -13268, -11480, -9643, -7764, -5852, -3915, -1962
};
static const int16_t sinwave3[] = {
    0, 3915, 7764, 11480, 15000, 18262, 21213, 23800, 25980, 27716, 28977, 29743,
    30000, 29743, 28977, 27716, 25980, 23800, 21213, 18262, 15000, 11480, 7764, 3915,
    0, -3915, -7764, -11480, -15000, -18262, -21213, -23800, -25980, -27716, -28977, -29743,
    -30000, -29743, -28977, -27716, -25980, -23800, -21213, -18262, -15000, -11480, -7764, -3915
};
static const int16_t sinwave4[] = {
    0, 7764, 15000, 21213, 25980, 28977, 30000, 28977, 25980, 21213, 15000, 7764,
    0, -7764, -15000, -21213, -25980, -28977, -30000, -28977, -25980, -21213, -15000, -7764
};
static const int16_t sinwave5[] = {
    0, 11480, 21213, 27716, 30000, 27716, 21213, 11480, 0, -11480, -21213, -27716,
    -30000, -27716, -21213, -11480
};
static const int16_t sinwave6[] = {
    0, 15000, 25980, 30000, 25980, 15000, 0, -15000, -25980, -30000, -25980, -15000
};

static void get_sinwave(uint32_t index, const int16_t **sinwave, uint32_t *sinwave_size)
{
    static const struct { const int16_t *p; uint32_t sz; } tbl[] = {
        {sinwave0, sizeof(sinwave0)},
        {sinwave1, sizeof(sinwave1)},
        {sinwave2, sizeof(sinwave2)},
        {sinwave3, sizeof(sinwave3)},
        {sinwave4, sizeof(sinwave4)},
        {sinwave5, sizeof(sinwave5)},
        {sinwave6, sizeof(sinwave6)},
    };

    STATIC_ASSERT(ARRAY_SIZE(tbl) == ULL_TRANS_SINWAVE_NUM, "sinwave table count mismatch");

    if (index < ARRAY_SIZE(tbl))
    {
        *sinwave = tbl[index].p;
        *sinwave_size = tbl[index].sz;
    }
    else
    {
        *sinwave = NULL;
        *sinwave_size = 0;
    }
}

uint32_t pcm_sin_more_data(uint32_t index, uint8_t *buf, uint32_t len)
{
    static uint32_t nextPbufIdx[ULL_TRANS_SINWAVE_NUM] = {0};
    uint32_t remain_size = len;
    uint32_t curr_size = 0;
    const int16_t *sinwave = NULL;
    uint32_t sinwave_size = 0;
    get_sinwave(index, &sinwave, &sinwave_size);
    if (sinwave == NULL || sinwave_size == 0)
    {
        memset(buf, 0, len);
        return 0;
    }
    while (remain_size > 0)
    {
        if (nextPbufIdx[index] > 0)
        {
            curr_size = sinwave_size - nextPbufIdx[index];
            if (remain_size < curr_size)
                curr_size = remain_size;

            memcpy(buf, &sinwave[nextPbufIdx[index] / 2], curr_size);
            remain_size -= curr_size;
            buf += curr_size;
            nextPbufIdx[index] += curr_size;
            if (nextPbufIdx[index] >= sinwave_size)
                nextPbufIdx[index] = 0;
        }
        else if (remain_size >= sinwave_size)
        {
            memcpy(buf, sinwave, sinwave_size);
            buf += sinwave_size;
            remain_size -= sinwave_size;
        }
        else
        {
            memcpy(buf, sinwave, remain_size);
            nextPbufIdx[index] = remain_size;
            remain_size = 0;
        }
    }
    return len;
}

uint32_t pcm_sin_more_data_stereo(uint32_t index_l, uint32_t index_r, uint8_t *buf, uint32_t len)
{
    static uint32_t nextPbufIdx_l[ULL_TRANS_SINWAVE_NUM] = {0};
    static uint32_t nextPbufIdx_r[ULL_TRANS_SINWAVE_NUM] = {0};

    const int16_t *sinwave_l = NULL;
    const int16_t *sinwave_r = NULL;
    uint32_t sinwave_size_l = 0;
    uint32_t sinwave_size_r = 0;

    get_sinwave(index_l, &sinwave_l, &sinwave_size_l);
    get_sinwave(index_r, &sinwave_r, &sinwave_size_r);

    if (sinwave_l == NULL || sinwave_r == NULL ||
        sinwave_size_l == 0 || sinwave_size_r == 0)
    {
        memset(buf, 0, len);
        return 0;
    }

    int16_t *out = (int16_t *)buf;
    uint32_t remain = len;

    // Each stereo frame = 4 bytes (2-byte L sample + 2-byte R sample)
    while (remain >= 4)
    {
        *out++ = sinwave_l[nextPbufIdx_l[index_l] / 2];
        nextPbufIdx_l[index_l] += 2;
        if (nextPbufIdx_l[index_l] >= sinwave_size_l)
            nextPbufIdx_l[index_l] = 0;

        *out++ = sinwave_r[nextPbufIdx_r[index_r] / 2];
        nextPbufIdx_r[index_r] += 2;
        if (nextPbufIdx_r[index_r] >= sinwave_size_r)
            nextPbufIdx_r[index_r] = 0;

        remain -= 4;
    }

    return len;
}

float ull_trans_pid_cal(ull_trans_pid_t *pid_env, int32_t diff_time)
{
    float result_P, result_I, result_D;

    pid_env->diff_time0 = diff_time;
    result_P = pid_env->kp * (float)(pid_env->diff_time0 - pid_env->diff_time1);
    result_I = pid_env->ki * (float)pid_env->diff_time0;
    result_D = pid_env->kd * (float)(pid_env->diff_time0 -
                                     2 * pid_env->diff_time1 +
                                     pid_env->diff_time2);
    pid_env->result += (result_P + result_I + result_D);
    if (pid_env->result > MAX_TOTAL_TUNE_RATIO)
    {
        pid_env->result = MAX_TOTAL_TUNE_RATIO;
    }
    else if (pid_env->result < -MAX_TOTAL_TUNE_RATIO)
    {
        pid_env->result = -MAX_TOTAL_TUNE_RATIO;
    }

    pid_env->diff_time2 = pid_env->diff_time1;
    pid_env->diff_time1 = pid_env->diff_time0;

    return pid_env->result;
}

/*
 * Enable / disable DMA transfer-complete IRQ capture and register/unregister
 * the DMA channel with the BT driver for timestamping.
 */
void ull_trans_dma_tc_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    af_stream_dma_tc_irq_enable(id, stream);
    uint8_t adma_ch = af_stream_get_dma_chan(id, stream);
    uint32_t dma_base = af_stream_get_dma_base_addr(id, stream);
    if (adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_enable_dma_tc(adma_ch & 0xFF, dma_base);
    }
}

void ull_trans_dma_tc_disable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    af_stream_dma_tc_irq_disable(id, stream);
    uint8_t adma_ch = af_stream_get_dma_chan(id, stream);
    uint32_t dma_base = af_stream_get_dma_base_addr(id, stream);
    if (adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_disable_dma_tc(adma_ch & 0xFF, dma_base);
    }
}

void ull_trans_pid_init(ull_trans_pid_t *pid)
{
    memset(pid, 0, sizeof(*pid));
    pid->kp = 0.000018f;
    pid->ki = 0.000005f;
    pid->kd = 0.000008f;
}

uint8_t ull_trans_build_adv_data(uint8_t *adv_data, uint16_t adv_data_buf_size, uint16_t service_uuid)
{
    uint8_t adv_data_len = 0;

    /* Flags */
    adv_data[0] = BES_GAPM_ADV_AD_TYPE_FLAGS_INFO_LENGTH;
    adv_data[1] = BES_GAP_AD_TYPE_FLAGS;
    adv_data[2] = BES_GAP_LE_GEN_DISCOVERABLE_FLG_BIT | BES_GAP_BR_EDR_NOT_SUPPORTED_BIT;
    adv_data_len = 3;

    /* Service 16-bit data (UUID) */
    struct ltv_advdata
    {
        uint8_t  len;
        uint8_t  type;
        uint16_t uuid;
    } adv_data_svc;

    adv_data_svc.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    adv_data_svc.uuid = service_uuid;
    adv_data_svc.len = sizeof(adv_data_svc) - sizeof(adv_data_svc.len);
    memcpy(&adv_data[adv_data_len], &adv_data_svc, sizeof(adv_data_svc));
    adv_data_len += sizeof(adv_data_svc);

    /* Local Name */
    const char *local_name = bt_get_ble_local_name();
    if (local_name != NULL)
    {
        uint32_t name_len = strlen(local_name);
        uint32_t avail = (adv_data_buf_size > (uint32_t)adv_data_len + 2) ?
                         (adv_data_buf_size - (uint32_t)adv_data_len - 2) : 0;
        if (name_len > avail)
        {
            name_len = avail;
        }
        if (name_len > 0)
        {
            adv_data[adv_data_len] = (uint8_t)(name_len + sizeof(uint8_t));
            adv_data_len++;
            adv_data[adv_data_len] = BES_GAP_AD_TYPE_COMPLETE_NAME;
            adv_data_len++;
            memcpy(&adv_data[adv_data_len], local_name, name_len);
            adv_data_len += name_len;
        }
    }

    return adv_data_len;
}

void ull_trans_set_dma_trigger(uint32_t current_time, uint32_t expect_time,
                               uint8_t trigger_route,
                               uint32_t frame_us, uint32_t iso_intvl_us)
{
    uint32_t trigger_time = expect_time - frame_us;
    uint32_t max_iter = 100;

    while (ull_trans_clk_32_bit_diff(current_time, trigger_time) < 5000 && max_iter-- > 0)
    {
        trigger_time += iso_intvl_us;
    }

    if (ull_trans_clk_32_bit_diff(current_time, trigger_time) < 5000)
    {
        TRACE(4, "[%s] max_iter exhausted, invalid trigger_time %u current_time %u route %d, skip",
              __func__, trigger_time, current_time, trigger_route);
        return;
    }

    TRACE(3, "current_time %u trigger_time %u trigger route %d",
        current_time, trigger_time, trigger_route);

    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
    bt_syn_ble_set_tg_ticks(trigger_time, trigger_route);
}

static inline void ull_trans_mutex_lock(ull_trans_buff_list_t *list_info)
{
    osMutexAcquire(list_info->mutex_id, osWaitForever);
}

static inline void ull_trans_mutex_unlock(ull_trans_buff_list_t *list_info)
{
    osMutexRelease(list_info->mutex_id);
}

list_node_t *ull_trans_list_begin(ull_trans_buff_list_t *list_info)
{
    ull_trans_mutex_lock(list_info);
    list_node_t *node = list_begin(list_info->list);
    ull_trans_mutex_unlock(list_info);
    return node;
}

void *ull_trans_list_node(ull_trans_buff_list_t *list_info)
{
    void *data = NULL;
    ull_trans_mutex_lock(list_info);
    list_node_t *node = list_info->node;
    if (node != NULL)
    {
        data = node->data;
    }
    ull_trans_mutex_unlock(list_info);
    return data;
}

bool ull_trans_list_append(ull_trans_buff_list_t *list_info, void *data)
{
    bool nRet = false;
    ull_trans_mutex_lock(list_info);
    nRet = list_append(list_info->list, data);
    ull_trans_mutex_unlock(list_info);
    return nRet;
}

bool ull_trans_list_remove(ull_trans_buff_list_t *list_info, void *data)
{
    bool nRet = false;
    ull_trans_mutex_lock(list_info);
    nRet = list_remove(list_info->list, data);
    ull_trans_mutex_unlock(list_info);
    return nRet;
}

ull_trans_data_t *ull_trans_data_malloc(uint32_t data_len)
{
    ull_trans_data_t *ull_data = NULL;

    ull_data = (ull_trans_data_t *)gaf_stream_heap_cmalloc(1, sizeof(ull_trans_data_t));
    ull_data->data_len = data_len;
    ull_data->data = NULL;
    if (data_len > 0)
    {
        ull_data->data = (uint8_t *)gaf_stream_heap_cmalloc(1, data_len);
    }

    return ull_data;
}

void ull_trans_data_free(void *data)
{
    ASSERT(data, "%s data = %p", __func__, data);

    ull_trans_data_t *ull_data = (ull_trans_data_t *)data;
    if (ull_data->data)
    {
        gaf_stream_heap_free(ull_data->data);
        ull_data->data = NULL;
    }
    gaf_stream_heap_free(ull_data);
}

void ull_trans_list_init(ull_trans_buff_list_t *list_info)
{
    list_info->mutex_id = osMutexNew(NULL);
    if (!list_info->mutex_id)
    {
        ASSERT(0, "[%s][%d] New mutex fail!", __func__,  __LINE__);
    }

    list_info->list = list_new(ull_trans_data_free,
                                    gaf_stream_heap_cmalloc,
                                    gaf_stream_heap_free);
    TRACE(2, "new LIST 0x%x -> 0x%x", (uint32_t)list_info, (uint32_t)list_info->list);
}

void ull_trans_list_deinit(ull_trans_buff_list_t *list_info)
{
    osMutexAcquire(list_info->mutex_id, osWaitForever);
    list_free(list_info->list);
    osMutexRelease(list_info->mutex_id);

    osMutexDelete(list_info->mutex_id);
}
