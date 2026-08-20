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
#include <stdio.h>
#include "string.h"
#include "cmsis_os.h"
#include "bthost_logger.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "app_tws_ibrt.h"
#include "bts_core_if.h"
#include "app_tws_ibrt_cmd_handler.h"
#include "app_tws_ibrt_audio_analysis.h"
#include "app_tws_ibrt_audio_sync.h"
#include "audioflinger.h"
#include "a2dp_decoder.h"
#include "bluetooth_bt_api.h"
#include "app_bt.h"
#include "btapp.h"
#include "hal_dma.h"
#include "app_media_player.h"
#include "audio_trigger_checker.h"
#include "besux_cfg.h"
#include "app_bt_sync.h"
#include "bts_module_if.h"
#include "bts_tws_conn.h"
#include "bts_bt_conn.h"
#include "bts_ibrt_conn.h"
#include "a2dp_decoder_internal.h"

#define AUDIO_ANALYSIS_SAMPLEING_INTERFERE_THRESHOLD (800)
#define AUDIO_ANALYSIS_SAMPLEING_DIFF_US_THRESHOLD   (1500)

#define AUDIO_ANALYSIS_HANDLER_CNT_CHECKER_THRESHOLD (5)


static osMutexId ibrt_audio_analysis_mutex_id = NULL;
osMutexDef(ibrt_audio_analysis_mutex);

static APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T g_audio_analysis_result;
static APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T g_local_playback_info;
static APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T g_remote_playback_info;

static uint32_t g_audio_analysis_interval = AUDIO_ANALYSIS_INTERVAL;

static uint32_t g_tws_ibrt_audio_irq_tick_bak = 0;
static uint32_t g_audiohandler_cnt = 0;
static AUDIO_ANALYSIS_STATUS_E g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_STOP;

static bool g_tws_ibrt_audio_skip_next_frame = false;
static bool g_tws_ibrt_audio_send_info_busy  = false;
static uint32_t g_tws_ibrt_audio_send_info_busy_cnt  = 0;
static int8_t g_tws_ibrt_audio_refill_frames = 0;

static osTimerId g_ibrt_audio_analysis_check_timer_id = NULL;
static uint32_t g_ibrt_audio_analysis_check_timer_argument = 0;
static void app_tws_ibrt_audio_analysis_check_timer(void const *param);
osTimerDef(AUDIO_ANALYSIS_CHECK_TIMER, app_tws_ibrt_audio_analysis_check_timer);

static bool g_tick_interval_monitor_ready = false;


static void app_tws_ibrt_audio_analysis_check_timer(void const *param)
{
    uint32_t curr_tick = app_tws_ibrt_audio_analysis_tick_get();
    uint32_t offset_tick = (uint32_t)param;

    LOG_I("%s curr_tick:%u offset:%u", __func__, curr_tick, offset_tick);
    if (curr_tick == offset_tick){
        LOG_D("%s find error need restart", __func__);
        app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_SYNC_MISMATCH);
    }
}

APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T *app_tws_ibrt_audio_analysis_result_get(void)
{
    return &g_audio_analysis_result;
}

APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *app_tws_ibrt_audio_analysis_local_info_get(void)
{
    return &g_local_playback_info;
}

APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *app_tws_ibrt_audio_analysis_remote_info_get(void)
{
    return &g_remote_playback_info;
}

void app_ibrt_cmd_send_playback_info(uint8_t *p_buff, uint16_t length)
{
    if (app_tws_ibrt_audio_analysis_status_get() == AUDIO_ANALYSIS_STATUS_STOP){
        return;
    }

    APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *info = (APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *)p_buff;
    if(bts_ibrt_if_a2dp_profile_is_exchanged(&info->mobile_addr)){
        app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SEND_PLAYBACK_INFO, p_buff, length);
    }
}

void app_ibrt_cmd_send_playback_info_handler(uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    if (app_tws_ibrt_audio_analysis_status_get() == AUDIO_ANALYSIS_STATUS_STOP){
        return;
    }

    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *pReq = (APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *)ptrParam;
    APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *remote_info = app_tws_ibrt_audio_analysis_remote_info_get();
    memcpy((void *)remote_info, (void *)pReq, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    LOG_I("remote playback_info SEQ:%d/%d handler_cnt:%d", remote_info->playback_info.sequenceNumber, remote_info->playback_info.curSubSequenceNumber,remote_info->handler_cnt);
    osMutexRelease(ibrt_audio_analysis_mutex_id);
}

void app_ibrt_cmd_set_trigger(uint8_t *p_buff, uint16_t length)
{
    POSSIBLY_UNUSED uint8_t device_id = app_bt_get_connected_device_id_byaddr(&((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->mobile_addr);
    uint32_t curr_ticks = app_bt_get_curr_ticks(&((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->mobile_addr);

    LOG_I("(d%x) app_tws_cmd_set_trigger_handler trigger:%d, %d", device_id, ((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->trigger_time, curr_ticks);

    APP_TWS_IBRT_AUDIO_SYNC_CFG_T *sync_config_default = app_tws_ibrt_audio_sync_config_default_get();

    app_tws_ibrt_audio_sync_tune_skip_next_cnt(APP_TWS_IBRT_AUDIO_SYNC_TUNE_SKIP_NEXT_CNT);
    if (app_tws_ibrt_audio_sync_tune_onprocess()){
        app_tws_ibrt_audio_sync_tune_cancel();
    }
    a2dp_audio_sync_reset_data();
    sync_config_default = app_tws_ibrt_audio_sync_config_default_get();
    a2dp_audio_sync_init(sync_config_default->factor_reference);
    app_tws_ibrt_audio_sync_reconfig(sync_config_default);
    ((APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T*)p_buff)->factor_reference = sync_config_default->factor_reference;
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SET_TRIGGER_TIME, p_buff, length);
}

extern void app_bt_stream_ibrt_set_trigger_time(uint8_t device_id, APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *sync_trigger);
void app_ibrt_cmd_set_trigger_handler(uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *pReq = (APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T *)ptrParam;
    APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T sync_trigger;
    uint8_t device_id = app_bt_get_connected_device_id_byaddr(&pReq->mobile_addr);
    uint32_t curr_ticks = app_bt_get_curr_ticks(&pReq->mobile_addr);

    if(bts_ibrt_conn_is_ibrt_link_connected(&pReq->mobile_addr)){
        memcpy((void *)&sync_trigger, (void *)pReq, sizeof(APP_TWS_IBRT_AUDIO_SYNC_TRIGGER_T));
        LOG_I("(d%x) cmd_set_trigger_handler tick:%d trigger:%d skip:%d type:%d seq:%d ref:%d cnt:%d",
                                                                                         device_id, curr_ticks,
                                                                                         sync_trigger.trigger_time,
                                                                                         sync_trigger.trigger_skip_frame,
                                                                                         sync_trigger.trigger_type,
                                                                                         sync_trigger.sequenceNumberStart,
                                                                                         (int32_t)(sync_trigger.factor_reference * 10000000),
                                                                                         sync_trigger.handler_cnt);
        app_bt_stream_ibrt_set_trigger_time(device_id, &sync_trigger);
    }else{
        LOG_D("(d%x) [app_tws_cmd_set_trigger_result] Not Connected curr_ticks:%d", device_id, curr_ticks);
    }
}

void app_ibrt_cmd_audio_sync_tune(uint8_t *p_buff, uint16_t length)
{
    APP_TWS_IBRT_AUDIO_SYNC_TUNE_T *pReq = (APP_TWS_IBRT_AUDIO_SYNC_TUNE_T *)p_buff;
    uint32_t interval_tick = app_tws_ibrt_audio_analysis_interval_get();
    uint32_t curr_tick = app_tws_ibrt_audio_analysis_tick_get();
    APP_TWS_IBRT_AUDIO_SYNC_TUNE_REQ_T sync_tune;

    if(bts_ibrt_if_a2dp_profile_is_exchanged(&pReq->mobile_addr) && !app_tws_ibrt_audio_sync_tune_need_skip()){
        pReq->handler_cnt = curr_tick + interval_tick*2;
        sync_tune.new_reference_flag = true;
        sync_tune.sync_tune.factor_reference = pReq->factor_reference;
        sync_tune.sync_tune.handler_cnt = pReq->handler_cnt;
        sync_tune.mobile_addr = pReq->mobile_addr;
        app_tws_ibrt_audio_sync_tune_request(&sync_tune);
        LOG_I("app_ibrt_cmd_audio_sync_tune ref_ppb:%d %d-->%d", (int32_t)(pReq->factor_reference * 10000000),
                                                                  curr_tick,
                                                                  pReq->handler_cnt);
        app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SYNC_TUNE, p_buff, length);
    }else{
        app_tws_ibrt_audio_sync_tune_cancel();
    }
}

void app_ibrt_cmd_audio_sync_tune_handler(uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    APP_TWS_IBRT_AUDIO_SYNC_TUNE_T *pReq = (APP_TWS_IBRT_AUDIO_SYNC_TUNE_T *)ptrParam;
    APP_TWS_IBRT_AUDIO_SYNC_TUNE_T sync_tune;
    APP_TWS_IBRT_AUDIO_SYNC_TUNE_REQ_T sync_tune_req;

    if(bts_ibrt_conn_is_ibrt_link_connected(&pReq->mobile_addr)){
        memcpy((void *)&sync_tune, (void *)pReq, sizeof(APP_TWS_IBRT_AUDIO_SYNC_TUNE_T));
        sync_tune_req.new_reference_flag = true;
        sync_tune_req.sync_tune.factor_reference = sync_tune.factor_reference;
        sync_tune_req.sync_tune.handler_cnt = sync_tune.handler_cnt;
        sync_tune_req.mobile_addr = pReq->mobile_addr;

        LOG_I("app_ibrt_cmd_audio_sync_tune_handler ref_ppb:%d %d-->%d", (int32_t)(sync_tune_req.sync_tune.factor_reference * 10000000),
                                                                          app_tws_ibrt_audio_analysis_tick_get(),
                                                                          sync_tune_req.sync_tune.handler_cnt);
        app_tws_ibrt_audio_sync_tune_request(&sync_tune_req);
    }
}

void app_ibrt_cmd_audio_sync_set_latencyfactor(uint8_t *p_buff, uint16_t length)
{
    app_ibrt_send_cmd_without_rsp(APP_TWS_CMD_SET_LATENCYFACTOR, p_buff, length);
}

void app_ibrt_cmd_audio_sync_set_latencyfactor_handler(uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    float *factor_p = (float *)ptrParam;
    a2dp_audio_latency_factor_set(*factor_p);
}

#define APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_ARRAY_MAX (100)
#define APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_AVERAGE_NUM (3)

typedef struct {
    uint32_t btclk;
    uint16_t btcnt;
    bool ready;
    int32_t diff_us_array[APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_ARRAY_MAX];
    int32_t diff_us_cache[APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_ARRAY_MAX];
    uint32_t diff_us_idx;
    int32_t diff_us_average;
    int32_t compensate_cnt;
} APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_T;

APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_T app_tws_ibrt_audio_tick_interval_monitor;

int app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor(uint32_t btclk, uint16_t btcnt)
{
    int32_t diff_clk = 0;
    uint16_t diff_bit = 0;
    int32_t diff_us = 0;
    uint32_t diff_us_idx;
    uint32_t analysis_interval = app_tws_ibrt_audio_analysis_interval_get();

    if (analysis_interval){
        if (!app_tws_ibrt_audio_tick_interval_monitor.ready){
            app_tws_ibrt_audio_tick_interval_monitor.btclk = btclk;
            app_tws_ibrt_audio_tick_interval_monitor.btcnt = btcnt;
            app_tws_ibrt_audio_tick_interval_monitor.ready = true;
        }else{

            diff_us = btdrv_clkcnt_diff(btclk, btcnt,
                                        app_tws_ibrt_audio_tick_interval_monitor.btclk, app_tws_ibrt_audio_tick_interval_monitor.btcnt,
                                        &diff_clk, &diff_bit);
            app_tws_ibrt_audio_tick_interval_monitor.btclk = btclk;
            app_tws_ibrt_audio_tick_interval_monitor.btcnt = btcnt;
            diff_us_idx = app_tws_ibrt_audio_tick_interval_monitor.diff_us_idx++%analysis_interval;
            app_tws_ibrt_audio_tick_interval_monitor.diff_us_array[diff_us_idx] = diff_us;
        }
    }

    return 0;
}

int32_t app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_last_diff(int32_t *diff1, int32_t *diff2)
{
    uint32_t analysis_interval = app_tws_ibrt_audio_analysis_interval_get();
    uint32_t diff_us_idx;

    if (analysis_interval){
        diff_us_idx = (app_tws_ibrt_audio_tick_interval_monitor.diff_us_idx-1)%analysis_interval;

        if (diff1){
            *diff1 = app_tws_ibrt_audio_tick_interval_monitor.diff_us_array[diff_us_idx];
        }
        if (diff2){
            *diff2 = app_tws_ibrt_audio_tick_interval_monitor.diff_us_array[diff_us_idx-1];
        }
    }

    return 0;
}

int32_t app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_average(void)
{
    return app_tws_ibrt_audio_tick_interval_monitor.diff_us_average;
}

int32_t app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_compensate_cnt(void)
{
#if 1
    int32_t monitor_last_diff = 0, monitor_last_diff2 = 0;
    int32_t monitor_average = app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_average();
    int32_t compensate_cnt = 0;
    app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_last_diff(&monitor_last_diff, &monitor_last_diff2);
    if (monitor_last_diff  - monitor_average > 5 ||
        monitor_last_diff2 - monitor_average > 5){
        compensate_cnt = 1;
    }else{
        compensate_cnt = 0;
    }
    return compensate_cnt;
#else
    return app_tws_ibrt_audio_tick_interval_monitor.compensate_cnt;
#endif
}

int app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_calc(void)
{
    int32_t analysis_interval = app_tws_ibrt_audio_analysis_interval_get();
    int i, j;
    int32_t temp;
    int64_t sum = 0;
    int32_t *arr = NULL;
    int32_t compensate_cnt = 0;

    for (i=0; i<analysis_interval; i++) {
        app_tws_ibrt_audio_tick_interval_monitor.diff_us_cache[i] =
                                    app_tws_ibrt_audio_tick_interval_monitor.diff_us_array[i];
    }

    arr = app_tws_ibrt_audio_tick_interval_monitor.diff_us_cache;

    for (i=0; i<analysis_interval-1; i++) {
        for (j=0; j<analysis_interval-1-i; j++) {
            if (arr[j] > arr[j+1]) {
                temp = arr[j];
                arr[j] = arr[j+1];
                arr[j+1] = temp;
            }
        }
    }

    for (i=0; i<analysis_interval; i++) {
        if ((app_tws_ibrt_audio_tick_interval_monitor.diff_us_cache[i] -
             app_tws_ibrt_audio_tick_interval_monitor.diff_us_average) > 5){
            compensate_cnt++;
        }
        sum += app_tws_ibrt_audio_tick_interval_monitor.diff_us_cache[i];
    }
    app_tws_ibrt_audio_tick_interval_monitor.compensate_cnt = compensate_cnt;

    j = analysis_interval/2 - (APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_AVERAGE_NUM/2);
    sum = 0;
    for (i= 0; i<APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_AVERAGE_NUM; i++) {
        sum += app_tws_ibrt_audio_tick_interval_monitor.diff_us_cache[j+i];
    }
    app_tws_ibrt_audio_tick_interval_monitor.diff_us_average = sum /APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_AVERAGE_NUM;

#if 0
    LOG_I("audiohandler_tick_interval_monitor_calc diff_us_average:%d",
                                          app_tws_ibrt_audio_tick_interval_monitor.diff_us_average,
                                          app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_last_diff());
    DUMP32("%d ", app_tws_ibrt_audio_tick_interval_monitor.diff_us_array, AUDIO_ANALYSIS_INTERVAL);
    DUMP32("%d ", app_tws_ibrt_audio_tick_interval_monitor.diff_us_cache, AUDIO_ANALYSIS_INTERVAL);
#endif

    return 0;
}

int app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_start(void)
{
    memset(&app_tws_ibrt_audio_tick_interval_monitor, 0, sizeof(APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_T));

    return 0;
}

int app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_stop(void)
{
    memset(&app_tws_ibrt_audio_tick_interval_monitor, 0, sizeof(APP_TWS_IBRT_AUDIO_TICK_INTERVAL_MONITOR_T));

    return 0;
}

int app_tws_ibrt_audio_analysis_status_get(void)
{
    return g_audio_analysis_status;
}

void app_tws_ibrt_audio_analysis_send_info_done(uint16_t cmdcode, uint16_t rsp_seq, uint8_t *ptrParam, uint16_t paramLen)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    if (APP_TWS_CMD_SEND_PLAYBACK_INFO == cmdcode ||
        APP_TWS_CMD_SPECIAL_ALL_CANCEL == cmdcode){
        g_tws_ibrt_audio_send_info_busy = false;
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);
}

void app_tws_ibrt_audio_analysis_send_info(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *info)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    if (!g_tws_ibrt_audio_send_info_busy){
        g_tws_ibrt_audio_send_info_busy_cnt = 0;
        g_tws_ibrt_audio_send_info_busy = true;
        tws_ctrl_send_cmd(APP_TWS_CMD_SEND_PLAYBACK_INFO, (uint8_t *)info, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    }else{
        g_tws_ibrt_audio_send_info_busy_cnt++;
        LOG_I("%s busy:%d cnt:%u", __func__, g_tws_ibrt_audio_send_info_busy, g_tws_ibrt_audio_send_info_busy_cnt);
        if (g_tws_ibrt_audio_send_info_busy_cnt >= 5){
            g_tws_ibrt_audio_send_info_busy = false;
            g_tws_ibrt_audio_send_info_busy_cnt = 0;
            LOG_I("%s force resume", __func__);
        }
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);
}

int app_tws_ibrt_audio_analysis_init(void)
{
    if (!ibrt_audio_analysis_mutex_id){
        ibrt_audio_analysis_mutex_id = osMutexCreate((osMutex(ibrt_audio_analysis_mutex)));
    }

    if (!g_ibrt_audio_analysis_check_timer_id){
        g_ibrt_audio_analysis_check_timer_id = osTimerCreate(osTimer(AUDIO_ANALYSIS_CHECK_TIMER), osTimerOnce,
                                                                   &g_ibrt_audio_analysis_check_timer_argument);
    }

    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    memset(&g_audio_analysis_result, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T));
    memset(&g_local_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    memset(&g_remote_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_STOP;
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_analysis_start(uint32_t start_offset, uint32_t checker_intervel)
{
    LOG_I("%s start_offset:%d", __func__, start_offset);
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    memset(&g_audio_analysis_result, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T));
    memset(&g_local_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    memset(&g_remote_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    g_tws_ibrt_audio_irq_tick_bak = 0;
    g_tick_interval_monitor_ready = false;
    g_audiohandler_cnt = start_offset;
    g_tws_ibrt_audio_skip_next_frame = false;
    g_tws_ibrt_audio_send_info_busy = false;
    g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_START;
    if (checker_intervel != AUDIO_ANALYSIS_CHECKER_INTERVEL_INVALID){
        g_ibrt_audio_analysis_check_timer_argument = start_offset;
        osTimerStart(g_ibrt_audio_analysis_check_timer_id, checker_intervel);
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_analysis_stop(void)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_STOP;
    memset(&g_audio_analysis_result, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T));
    memset(&g_local_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    memset(&g_remote_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
    g_tws_ibrt_audio_irq_tick_bak = 0;
    g_tick_interval_monitor_ready = false;
    g_audiohandler_cnt = 0;
    g_tws_ibrt_audio_skip_next_frame = false;
    g_tws_ibrt_audio_send_info_busy = false;
    g_tws_ibrt_audio_refill_frames = 0;
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_analysis_skipnext(void)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    g_tws_ibrt_audio_skip_next_frame = true;
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_analysis_suspend(void)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    if (g_audio_analysis_status > AUDIO_ANALYSIS_STATUS_STOP){
        g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_SUSPEND;
        memset(&g_audio_analysis_result, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T));
        memset(&g_local_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
        memset(&g_remote_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
        g_tws_ibrt_audio_send_info_busy = false;
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

int app_tws_ibrt_audio_analysis_resume(void)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    if (g_audio_analysis_status == AUDIO_ANALYSIS_STATUS_SUSPEND){
        memset(&g_audio_analysis_result, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T));
        memset(&g_local_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
        memset(&g_remote_playback_info, 0, sizeof(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T));
        g_tws_ibrt_audio_send_info_busy = false;
        g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_START;
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

uint32_t app_tws_ibrt_audio_analysis_interval_get(void)
{
    return g_audio_analysis_interval;
}

int app_tws_ibrt_audio_analysis_interval_set(uint32_t analysis_interval)
{
    g_audio_analysis_interval = analysis_interval;
    return 0;
}

uint32_t app_tws_ibrt_audio_analysis_tick_get(void)
{
    return g_audiohandler_cnt;
}

#if 0
static int app_tws_ibrt_audio_clkbit_diff(int32_t clk1, int16_t bit1,
                                                 int32_t clk2, int16_t bit2,
                                                 int32_t *diff_clk, uint16_t *diff_bit)
{
    int32_t new_clk;
    int16_t new_bit;
    int diff_us;

    new_clk = clk1- clk2;
    if (clk1 < 0){
        bit1 = -bit1;
    }
    if (clk2 < 0){
        bit2 = -bit2;
    }
    new_bit = bit1 - bit2;
    if (new_bit < 0){
        new_bit += SLOT_SIZE;
        new_clk--;
    }
    *diff_clk = new_clk;
    *diff_bit = new_bit;

    diff_us = new_clk * SLOT_SIZE + new_bit;

    return diff_us;
}
#endif

void  app_tws_ibrt_audio_mobile_clkcnt_get(uint8_t device_id, uint32_t btclk, uint16_t btcnt,
                                                     uint32_t *mobile_master_clk, uint16_t *mobile_master_cnt)
{
    uint16_t conhdl = BT_INVALID_CONN_HANDLE;
    int32_t clock_offset;
    uint16_t bit_offset;
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    if (bts_bt_conn_dev_acl_link_connected(&curr_device->remote)){
        conhdl = app_ibrt_conn_get_dev_acl_handle(&curr_device->remote);
    }else if (bts_ibrt_conn_is_ibrt_link_connected(&curr_device->remote)){
        conhdl = bts_ibrt_conn_get_ibrt_handle(&curr_device->remote);
    }else{
        LOG_D("%s:no mobile link and ibrt link", __func__);
    }

    if (conhdl != BT_INVALID_CONN_HANDLE){
        bt_drv_reg_op_piconet_clk_offset_get(conhdl, &clock_offset, &bit_offset);
        btdrv_slave2master_clkcnt_convert(btclk, btcnt,
                                          clock_offset, bit_offset,
                                          mobile_master_clk, mobile_master_cnt);
        LOG_D("mobile piconet clk:%d bit:%d mobile clk:%d cnt:%d", clock_offset, bit_offset, *mobile_master_clk, *mobile_master_cnt);

    }else{
        LOG_D("%s warning conhdl NULL role:%d conhdl:%x", __func__, bts_bt_sink_conn_get_ibrt_role(&curr_device->remote), conhdl);
        *mobile_master_clk = 0;
        *mobile_master_cnt = 0;
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);
}

int8_t app_tws_ibrt_audio_analysis_get_refill_frames(void)
{
    return g_tws_ibrt_audio_refill_frames;
}

int8_t app_tws_ibrt_audio_analysis_update_refill_frames(int8_t delta)
{
    // LOG_I("refill frames from %d to %d", g_tws_ibrt_audio_refill_frames,
    //     g_tws_ibrt_audio_refill_frames+delta);
    g_tws_ibrt_audio_refill_frames += delta;
    return g_tws_ibrt_audio_refill_frames;
}

void app_tws_ibrt_audio_analysis_set_refill_frames(int8_t frames)
{
    g_tws_ibrt_audio_refill_frames = frames;
}

extern A2DP_AUDIO_CONTEXT_T a2dp_audio_context;
int app_tws_ibrt_audio_analysis(APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *local_info ,
                                        APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *remote_info)
{
    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);

    LOG_D("%s", __func__);
    LOG_D("seq:%d vs %d\n", local_info->playback_info.sequenceNumber, remote_info->playback_info.sequenceNumber);
    LOG_D("btclk:%d vs %d\n", local_info->bt_clk, remote_info->bt_clk);
    LOG_D("btcnt:%d vs %d\n", local_info->bt_cnt, remote_info->bt_cnt);
    //slave+offset = master
    if (bts_ibrt_conn_is_ibrt_link_connected(&local_info->mobile_addr)){
        bthost_cfg_t* bt_host_cfg = bt_host_get_cfg();
#if A2DP_DECODER_CHECKER
        LOG_I("%s crc:%08x/%08x", __func__, local_info->playback_info.check_sum, remote_info->playback_info.check_sum);
        if (local_info->playback_info.check_sum != remote_info->playback_info.check_sum){
            LOG_I("%s mismatch crc:%08x/%08x", __func__, local_info->playback_info.check_sum, remote_info->playback_info.check_sum);
        }
#endif
        if(app_tws_ibrt_audio_sync_playback_info_initdone() &&
          (g_tws_ibrt_audio_skip_next_frame /*|| local_info->compensate_cnt != remote_info->compensate_cnt*/)){
            if (g_tws_ibrt_audio_skip_next_frame){
                g_tws_ibrt_audio_skip_next_frame = false;
            }
            LOG_I("audio sync filter !!!!!!skip_frame:%d cnt:%d/%d",g_tws_ibrt_audio_skip_next_frame,
                                                                    local_info->compensate_cnt, remote_info->compensate_cnt);
        }else if (local_info->playback_info.sequenceNumber == UINT16_MAX ||
                  remote_info->playback_info.sequenceNumber == UINT16_MAX ){
            LOG_I("audio sync filter !!!!!!seq:%d/%d", local_info->playback_info.sequenceNumber,
                                                                       remote_info->playback_info.sequenceNumber);
        }else if ((bt_host_cfg->dont_play_mute_when_a2dp_stuck == false && local_info->playback_info.sequenceNumber != remote_info->playback_info.sequenceNumber) ||
                  (bt_host_cfg->dont_play_mute_when_a2dp_stuck == true  && (a2dp_audio_context.skip_frame_cnt_after_no_cache == 0) && (local_info->playback_info.sequenceNumber != remote_info->playback_info.sequenceNumber ||
                   local_info->playback_info.curSubSequenceNumber != remote_info->playback_info.curSubSequenceNumber))){
            LOG_I("frame mismatch");
            LOG_I("seq:%d vs %d\n", local_info->playback_info.sequenceNumber, remote_info->playback_info.sequenceNumber);
            LOG_I("timestamp:%d vs %d\n", local_info->playback_info.timestamp, remote_info->playback_info.timestamp);
            LOG_I("sub seq:%d vs %d\n", local_info->playback_info.curSubSequenceNumber, remote_info->playback_info.curSubSequenceNumber);
            LOG_I("total sub seq:%d vs %d\n", local_info->playback_info.totalSubSequenceNumber, remote_info->playback_info.totalSubSequenceNumber);
            LOG_I("frame_samples:%d vs %d\n", local_info->playback_info.frame_samples, remote_info->playback_info.frame_samples);
            if (bt_host_cfg->dont_play_mute_when_a2dp_stuck) // this file is in the lib, need use variable to do condition
            {
                if(a2dp_audio_refill_packet() == 0){
                    int8_t tws_ibrt_audio_frame_diff = (int8_t)((int)local_info->playback_info.sequenceNumber - (int)remote_info->playback_info.sequenceNumber);
                    if(local_info->playback_info.totalSubSequenceNumber == 0){
                        g_tws_ibrt_audio_refill_frames += tws_ibrt_audio_frame_diff;
                    }else{
                        g_tws_ibrt_audio_refill_frames = (int8_t)((int)local_info->playback_info.curSubSequenceNumber - (int)remote_info->playback_info.curSubSequenceNumber);
                        g_tws_ibrt_audio_refill_frames += tws_ibrt_audio_frame_diff * local_info->playback_info.totalSubSequenceNumber;
                    }
                    //app_tws_ibrt_audio_sync_mismatch_tick(true);
                    if((tws_ibrt_audio_frame_diff > 2)||(tws_ibrt_audio_frame_diff < -2))
                    {
                        app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_SEQ_MISMATCH);
                    }
                }
            }
            else
            {
                //app_tws_ibrt_audio_sync_mismatch_tick(true);
                app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_SEQ_MISMATCH);
            }
        }else{
            APP_TWS_IBRT_AUDIO_ANALYSIS_RESULT_T *audio_analysis_result = app_tws_ibrt_audio_analysis_result_get();
            int32_t diff_clk = 0;
            uint16_t diff_bit = 0;
            int32_t mobile_diff_us = 0;
            app_tws_ibrt_audio_sync_mismatch_tick(false);

            LOG_I("audio sync seq:%d/%d average_frames:%d/%d undecode:%d/%d min:%d/%d max:%d/%d",
                                                       local_info->playback_info.sequenceNumber, remote_info->playback_info.sequenceNumber,
                                                       local_info->playback_info.average_frames, remote_info->playback_info.average_frames,
                                                       local_info->playback_info.undecode_frames, remote_info->playback_info.undecode_frames,
                                                       local_info->playback_info.undecode_min_frames, remote_info->playback_info.undecode_min_frames,
                                                       local_info->playback_info.undecode_max_frames, remote_info->playback_info.undecode_max_frames);

            LOG_D("\nseq loc:%d vs rmt:%d", local_info->playback_info.sequenceNumber, remote_info->playback_info.sequenceNumber);
            LOG_D("timestamp loc:%d vs rmt:%d", local_info->playback_info.timestamp, remote_info->playback_info.timestamp);
            if (remote_info->playback_info.totalSubSequenceNumber){
                LOG_D("subSeq loc:%d vs rmt:%d", local_info->playback_info.curSubSequenceNumber, remote_info->playback_info.curSubSequenceNumber);
                LOG_D("subSeqTotal loc:%d vs rmt:%d", local_info->playback_info.totalSubSequenceNumber, remote_info->playback_info.totalSubSequenceNumber);
            }
            LOG_D("frame_samples loc:%d vs rmt:%d", local_info->playback_info.frame_samples, remote_info->playback_info.frame_samples);


            LOG_D("mobile rmt clk:%d/0x%x cnt:%d", remote_info->mobile_clk, remote_info->mobile_clk, remote_info->mobile_cnt);
            LOG_D("mobile loc clk:%d/0x%x cnt:%d", local_info->mobile_clk, local_info->mobile_clk, local_info->mobile_cnt);

            audio_analysis_result->tws_diff_us = btdrv_clkcnt_diff(local_info->bt_clk, local_info->bt_cnt,
                                                                   remote_info->bt_clk, remote_info->bt_cnt,
                                                                   &diff_clk, &diff_bit);

            LOG_D("audio sync tws master_clk:%d master_cnt:%d slave_clk:%d slave_cnt:%d", remote_info->bt_clk, remote_info->bt_cnt,
                                                                                          local_info->bt_clk, local_info->bt_cnt);

            LOG_D("audio sync tws diff:%dus",(remote_info->bt_clk*625+625-remote_info->bt_cnt) - (local_info->bt_clk*625+625-local_info->bt_cnt));

            LOG_D("audio sync tws diff_clk:%d diff_bit:%d diff:%dus", diff_clk, diff_bit, (diff_clk*625+diff_bit));

            audio_analysis_result->tws_diff_clk = diff_clk;
            audio_analysis_result->tws_diff_bit = diff_bit;
            LOG_D("seq:%d vs %d\n", local_info->playback_info.sequenceNumber, remote_info->playback_info.sequenceNumber);

            LOG_D("sampleRate:%d frames:%d frame_samples:%d", local_info->playback_info.sample_rate,
                                                              local_info->playback_info.decoded_frames,
                                                              local_info->playback_info.frame_samples);

            LOG_D("audio sync tws diff_clk:%d diff_bit:%d diff:%dus", audio_analysis_result->tws_diff_clk,
                                                                      audio_analysis_result->tws_diff_bit,
                                                                      audio_analysis_result->tws_diff_us);

            mobile_diff_us = btdrv_clkcnt_diff(local_info->mobile_clk, local_info->mobile_cnt,
                                               remote_info->mobile_clk, remote_info->mobile_cnt,
                                               &diff_clk, &diff_bit);
            if (ABS(mobile_diff_us - audio_analysis_result->mobile_diff_us) >= AUDIO_ANALYSIS_SAMPLEING_INTERFERE_THRESHOLD){
                LOG_I("audio sync mobile diff us %d->%d plase chk!!! ", audio_analysis_result->mobile_diff_us, mobile_diff_us);
            }

            LOG_D("audio sync !!!!!! tws_diff_us:%d mobile_diff_us:%d cnt:%d/%d", audio_analysis_result->tws_diff_us, mobile_diff_us,
                                                                                                              local_info->compensate_cnt, remote_info->compensate_cnt);
            audio_analysis_result->mobile_diff_us = mobile_diff_us;
            audio_analysis_result->mobile_diff_clk = diff_clk;
            audio_analysis_result->mobile_diff_cnt = diff_bit;

            LOG_D("audio sync mobile loc clk:%d cnt:%d rmt clk:%d cnt:%d", local_info->mobile_clk, local_info->mobile_cnt,
                                                                           remote_info->mobile_clk, remote_info->mobile_cnt);
            LOG_D("audio sync mobile diff_clk:%d diff_bit:%d diff:%dus", audio_analysis_result->mobile_diff_clk,
                                                                         audio_analysis_result->mobile_diff_cnt,
                                                                         audio_analysis_result->mobile_diff_us);

            if (ABS(audio_analysis_result->mobile_diff_us) > AUDIO_ANALYSIS_SAMPLEING_DIFF_US_THRESHOLD){
                LOG_I("audio sync mobile diff us:%d>%d need resume", audio_analysis_result->mobile_diff_us, AUDIO_ANALYSIS_SAMPLEING_DIFF_US_THRESHOLD);
                app_ibrt_if_force_audio_retrigger(RETRIGGER_BY_L_R_SYNC_DETECT);
            }else{
                app_tws_ibrt_audio_sync_sampleing_set_flag(APP_TWS_IBRT_AUDIO_SYNC_SAMPLEING_FLAG_DETECTER);
            }
        }
    }
    osMutexRelease(ibrt_audio_analysis_mutex_id);

    return 0;
}

void app_tws_ibrt_audio_analysis_interrupt_tick(void)
{
    uint32_t curr_time = 0;

    curr_time = btdrv_syn_get_curr_ticks();
    if (!g_tws_ibrt_audio_irq_tick_bak){
        g_tws_ibrt_audio_irq_tick_bak = curr_time;
    }else{
//        LOG_I("app_tws_ibrt_audio_irq_tick clk:%d INT:%d", curr_time, (uint32_t)BTCLKS_TO_US(curr_time-g_tws_ibrt_audio_irq_tick_bak));
        g_tws_ibrt_audio_irq_tick_bak = curr_time;
    }
}

void app_tws_ibrt_audio_analysis_audiohandler_tick(uint8_t device_id)
{
    static uint16_t handler_cnt_checker = 0;
    static uint32_t btclk_last = 0;
    static uint16_t btcnt_last = 0;
    uint32_t mobile_master_clk = 0;
    uint16_t mobile_master_cnt = 0;
    uint32_t btclk = 0;
    uint16_t btcnt = 0;
    uint32_t master_btclk = 0;
    uint16_t master_btcnt = 0;
    uint32_t tick = g_audiohandler_cnt;
    int32_t tc_diff_us = 0;
    int64_t  tws_bt_us = 0;
    int32_t   diff_clk = 0;
    uint16_t  diff_bit = 0;
    A2DP_AUDIO_LASTFRAME_INFO_T lastframe_info;
    static bool   delay_sync = false;
    APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *local_info_p = app_tws_ibrt_audio_analysis_local_info_get();
    APP_TWS_IBRT_AUDIO_ANALYSIS_INFO_T *remote_info = app_tws_ibrt_audio_analysis_remote_info_get();
    bts_tws_ctrl_t *p_tws_ctrl = bts_tws_get_ctrl();
    struct BT_DEVICE_T *curr_device = app_bt_get_device(device_id);

    if (app_tws_ibrt_audio_analysis_status_get() == AUDIO_ANALYSIS_STATUS_STOP){
        return;
    }
    // Fix deadlock: af thread holds ibrt_audio_analysis_mutex and needs bth_stack_mutex,
    // while bes_bt_main thread holds bth_stack_mutex and needs ibrt_audio_analysis_mutex.
    // Move these calls before acquiring ibrt_audio_analysis_mutex to break the circular wait.

    btif_connection_role_t acl_bt_role = bts_tws_conn_get_tws_acl_bt_role();
#if defined(BT_SVC_MODULE_TWS_ENABLED)
    bool tws_link_connected = bts_tws_if_is_tws_link_connected();
#endif

    osMutexWait(ibrt_audio_analysis_mutex_id, osWaitForever);
    app_tws_ibrt_audio_sync_tune_skip_next_cnt_proc();
#if defined(MULTI_DMA_TC)
    uint8_t adma_ch = af_stream_get_dma_chan(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    uint32_t dma_base = af_stream_get_dma_base_addr(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(&btclk, &btcnt,adma_ch&0xFF, dma_base);
    }
#else
    bt_drv_reg_op_dma_tc_clkcnt_get(&btclk, &btcnt);
#endif
    app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor(btclk, btcnt);

    uint32_t interval_tick = app_tws_ibrt_audio_analysis_interval_get();

    if(interval_tick == 0)
        interval_tick = AUDIO_ANALYSIS_INTERVAL;

    local_info_p->mobile_addr = curr_device->remote;
    if ((g_audiohandler_cnt++%interval_tick) == 0){
        app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_calc();

        app_tws_ibrt_audio_mobile_clkcnt_get(device_id, btclk, btcnt,
                                             &mobile_master_clk, &mobile_master_cnt);

#if defined(BT_SVC_MODULE_TWS_ENABLED)
        if (!tws_link_connected)
#else
        if (1)
#endif
        {
            master_btclk = btclk;
            master_btcnt = btcnt;
        }else if (acl_bt_role == BTIF_BCR_MASTER){
            master_btclk = btclk;
            master_btcnt = btcnt;
        }else if (acl_bt_role == BTIF_BCR_SLAVE){
            int32_t clock_offset;
            uint16_t bit_offset;
            if (p_tws_ctrl->tws_conhandle != BT_INVALID_CONN_HANDLE){
                bt_drv_reg_op_piconet_clk_offset_get(p_tws_ctrl->tws_conhandle, &clock_offset, &bit_offset);
                btdrv_slave2master_clkcnt_convert(btclk, btcnt,
                                                  clock_offset, bit_offset,
                                                  &master_btclk, &master_btcnt);
            }
        }
        tws_bt_us = btdrv_iso_clkcnt_to_us(mobile_master_clk, mobile_master_cnt);

        if (a2dp_audio_lastframe_info_get(&lastframe_info) < 0){
            goto exit;
        }
        a2dp_audio_lastframe_info_reset_undecodeframe();
        local_info_p->playback_info.sequenceNumber = lastframe_info.sequenceNumber;
        local_info_p->playback_info.timestamp = lastframe_info.timestamp;
        local_info_p->playback_info.curSubSequenceNumber = lastframe_info.curSubSequenceNumber;
        local_info_p->playback_info.totalSubSequenceNumber = lastframe_info.totalSubSequenceNumber;
        local_info_p->playback_info.frame_samples = lastframe_info.frame_samples;
        local_info_p->playback_info.decoded_frames = lastframe_info.decoded_frames;
        local_info_p->playback_info.undecode_frames = lastframe_info.undecode_frames;
        local_info_p->playback_info.undecode_min_frames = lastframe_info.undecode_min_frames;
        local_info_p->playback_info.undecode_max_frames = lastframe_info.undecode_max_frames;

        local_info_p->playback_info.average_frames = lastframe_info.average_frames;
        local_info_p->playback_info.sample_rate = lastframe_info.stream_info.sample_rate;
#if A2DP_DECODER_CHECKER
        local_info_p->playback_info.check_sum = lastframe_info.check_sum;
#endif
        local_info_p->bt_clk = master_btclk;
        local_info_p->bt_cnt = master_btcnt;
        local_info_p->mobile_clk = mobile_master_clk;
        local_info_p->mobile_cnt = mobile_master_cnt;
        local_info_p->handler_cnt = tick;
        local_info_p->compensate_cnt = app_tws_ibrt_audio_analysis_audiohandler_tick_interval_monitor_compensate_cnt();
        local_info_p->updated = true;
        bool a2dp_profile_is_exchanged = bts_ibrt_if_a2dp_profile_is_exchanged(&curr_device->remote);
        if (bts_bt_conn_dev_acl_link_connected(&curr_device->remote) && a2dp_profile_is_exchanged
            && g_audio_analysis_status == AUDIO_ANALYSIS_STATUS_DATA_VALID){
            if (app_tws_ibrt_audio_sync_mismatch_resume_handle(device_id, tick)){
                delay_sync = true;
                LOG_I("%s  resume peer ",__func__);
            }else{
                if (delay_sync == false){
                    app_tws_ibrt_audio_analysis_send_info(local_info_p);
                }else{
                    delay_sync = false;
                }
            }
        }

        if (g_tick_interval_monitor_ready == false){
            g_tick_interval_monitor_ready = true;
        }else{
            tc_diff_us = btdrv_clkcnt_diff(btclk, btcnt,
                                    btclk_last, btcnt_last,
                                    &diff_clk, &diff_bit);
        }
        btclk_last = btclk;
        btcnt_last = btcnt;
        LOG_I("TC SEQ:%d SUBSEQ:%d/%d tstmp:%d btclk:%d, btcnt:%d tick:%d cache:%d, itv:%d us, tc_btts:0x%08x",
                                                                            lastframe_info.sequenceNumber,
                                                                            lastframe_info.curSubSequenceNumber,
                                                                            lastframe_info.totalSubSequenceNumber,
                                                                            lastframe_info.timestamp,
                                                                            btclk, btcnt, tick, a2dp_audio_list_length_TWP(),
                                                                            tc_diff_us, (uint32_t)((uint64_t)tws_bt_us&0xffffffff));
        if (g_audio_analysis_status == AUDIO_ANALYSIS_STATUS_START){
            g_audio_analysis_status = AUDIO_ANALYSIS_STATUS_DATA_VALID;
            handler_cnt_checker = 0;
            if (bts_ibrt_conn_is_ibrt_link_connected(&curr_device->remote) && a2dp_profile_is_exchanged){
                if (local_info_p->updated && remote_info->updated){
                    if (local_info_p->playback_info.timestamp > remote_info->playback_info.timestamp){
                        remote_info->updated = false;
                    }
                }
            }
        }
    }else{
        if (local_info_p->updated && remote_info->updated){
            LOG_I("TC !!! handler_cnt %d/%d chk:%d",
                local_info_p->handler_cnt, remote_info->handler_cnt, handler_cnt_checker);
            if (local_info_p->handler_cnt == remote_info->handler_cnt){
                app_tws_ibrt_audio_analysis(local_info_p, remote_info);
                local_info_p->updated = false;
                remote_info->updated = false;
                handler_cnt_checker = 0;
            }else if (local_info_p->handler_cnt > remote_info->handler_cnt){
                LOG_D("TC !!! local_info_p->handler_cnt > remote_info->handler_cnt %d/%d chk:%d",
                      local_info_p->handler_cnt, remote_info->handler_cnt, handler_cnt_checker);
                remote_info->updated = false;
                if (handler_cnt_checker++ >= AUDIO_ANALYSIS_HANDLER_CNT_CHECKER_THRESHOLD){
                    LOG_D("TC !!! local_info_p->handler_cnt sync_mismatch_tic");
                    app_tws_ibrt_audio_sync_mismatch_tick(true);
                    handler_cnt_checker = 0;
                }
            }else if (local_info_p->handler_cnt < remote_info->handler_cnt){
                LOG_D("TC !!! local_info_p->handler_cnt < remote_info->handler_cnt %d/%d chk:%d",
                      local_info_p->handler_cnt, remote_info->handler_cnt, handler_cnt_checker);
                local_info_p->updated = false;
                if(bts_bt_conn_dev_acl_link_connected(&curr_device->remote))
                {
                    remote_info->updated = false;
                }
                if (handler_cnt_checker++ >= AUDIO_ANALYSIS_HANDLER_CNT_CHECKER_THRESHOLD){
                    LOG_D("TC !!! local_info_p->handler_cnt sync_mismatch_tic");
                    app_tws_ibrt_audio_sync_mismatch_tick(true);
                    handler_cnt_checker = 0;
                }
            }
        }
    }
    app_tws_ibrt_audio_sync_tick(tick);
exit:
    osMutexRelease(ibrt_audio_analysis_mutex_id);
}
