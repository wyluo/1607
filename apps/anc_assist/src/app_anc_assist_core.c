/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#include "anc_assist_cmd.h"
#include "app_anc_assist_core.h"
#include "anc_assist_mic.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "string.h"
#include "app_anc_assist_cfg.h"

#ifdef ANC_ASSIST_ALGO_ON_DSP
#include "app_anc_assist_comm.h"
#endif
#ifdef RTOS
#include "cmsis_os.h"
#endif

// #define ANC_ASSIST_CORE_MUTEX
static uint32_t g_core_user_status = 0;
static int32_t core_usage_counts[APP_ANC_ASSIST_CORE_QTY] = {0};
static uint8_t g_adc_ch_num  = VOICE_ASSIST_ADC_CH_NUM;

#define APP_ANC_ASSIST_TIMEROUT_MS (2000)

static bool g_anc_assist_cmd_is_init = false;

#ifdef ANC_ASSIST_CORE_MUTEX
osMutexId _anc_assist_core_mutex_id = NULL;
osMutexDef(_anc_assist_core_mutex);
#endif

extern APP_ANC_ASSIST_CORE_T g_anc_assist_core;
extern voice_assist_user_info_t *get_user_info(anc_assist_user_t user);
extern anc_assist_client_cfg *app_anc_assist_get_cli_cfg(void);

static void _anc_assist_core_create_lock(void)
{
#ifdef ANC_ASSIST_CORE_MUTEX
    if (_anc_assist_core_mutex_id == NULL) {
        _anc_assist_core_mutex_id = osMutexCreate((osMutex(_anc_assist_core_mutex)));
    }
#endif
}

static void _anc_assist_core_lock(void)
{
#ifdef ANC_ASSIST_CORE_MUTEX
    osMutexWait(_anc_assist_core_mutex_id, osWaitForever);
#endif
}

static void _anc_assist_core_unlock(void)
{
#ifdef ANC_ASSIST_CORE_MUTEX
    osMutexRelease(_anc_assist_core_mutex_id);
#endif
}

#ifdef ANC_ASSIST_ALGO_ON_DSP
void app_anc_assist_send_cmd_to_dsp(anc_assist_user_t user, app_anc_assist_core_cmd_t cmd)
{
    ANC_ASSIST_RPC_T rpc_cfg;
    voice_assist_user_info_t *user_info = get_user_info(user);

    memset(&rpc_cfg, 0, sizeof(rpc_cfg));
    rpc_cfg.user = user;
    rpc_cfg.cmd = cmd;
    rpc_cfg.core_client = user_info->core_client;
    rpc_cfg.core_server = user_info->core_server;

    uint16_t send_len = sizeof(ANC_ASSIST_RPC_T) - RPC_DATA_LEN;

    anc_assist_send_rsp_cmd((uint8_t *)&rpc_cfg, send_len, user_info->core_server);

    TRACE(3, "[%s] user: %d, cmd: %d. OK", __func__, user, cmd);
}

static void app_anc_assist_send_cli_cfg_to_dsp(APP_ANC_ASSIST_CORE_T target_core)
{
    anc_assist_client_cfg *cli_cfg = ADDR_CPU_TO_DEV(app_anc_assist_get_cli_cfg());

    cli_cfg->fifo_num++;
    ANC_ASSIST_RPC_T rpc_cfg;

    memset(&rpc_cfg, 0, sizeof(rpc_cfg));
    rpc_cfg.cmd = APP_ANC_ASSIST_CORE_INDEX;
    TRACE(0,"[%s] cli_cfg ptr = %p,cli uIfo %p", __func__, cli_cfg, cli_cfg->user_info);
    rpc_cfg.core_server = target_core;
    rpc_cfg.ctrl_type = ANC_ASSIST_CTRL_TYPE_PTR;
    rpc_cfg.ctrl_buf[0] = (uint32_t)cli_cfg;
    rpc_cfg.ctrl_buf_len = sizeof(anc_assist_client_cfg);
    uint32_t actal_data_len = sizeof(anc_assist_client_cfg *);

    // NOTE: NOT USE DATA TO SEND CLI CFG NOW!
    // rpc_cfg.data_len = sizeof(anc_assist_client_cfg);
    // if (rpc_cfg.data_len > 0) {
    //     memcpy(rpc_cfg.data, (uint16_t *)cli_cfg, sizeof(anc_assist_client_cfg));
    // }

    uint16_t send_len = sizeof(ANC_ASSIST_RPC_T) - RPC_DATA_LEN + actal_data_len;

    anc_assist_send_rsp_cmd((uint8_t *)&rpc_cfg, send_len, target_core);

    TRACE(0,"[%s] send len%d!", __func__, send_len);
}

int app_anc_assist_send_ctrl_to_dsp(anc_assist_user_t user, app_anc_assist_core_cmd_t cmd, uint32_t ctrl,
                                    ANC_ASSIST_CTRL_TYPE_T ctrl_type, uint8_t *buf, uint32_t len)
{
    ANC_ASSIST_RPC_T rpc_cfg;
    uint32_t actal_data_len;
    voice_assist_user_info_t *user_info = get_user_info(user);

    if (user_info == NULL) {
        return -1;
    }

    memset(&rpc_cfg, 0, sizeof(rpc_cfg));
    rpc_cfg.user = user;
    rpc_cfg.cmd = cmd;
    rpc_cfg.ctrl = ctrl;
    rpc_cfg.ctrl_type = ctrl_type;
    rpc_cfg.core_client = user_info->core_client;
    rpc_cfg.core_server = user_info->core_server;

    switch(ctrl_type) {
        case ANC_ASSIST_CTRL_TYPE_PTR:
            rpc_cfg.ctrl_buf[0] = (uint32_t)ADDR_CPU_TO_DEV(buf);
            rpc_cfg.ctrl_buf_len = len;
            actal_data_len = sizeof(uint8_t *);
            break;
        case ANC_ASSIST_CTRL_TYPE_BUF:
            memcpy(rpc_cfg.ctrl_buf, buf, len);
            actal_data_len = rpc_cfg.ctrl_buf_len = len;
            break;
        default:
            TRACE(0, "[%s].. ERROR TYPE!", __func__);
            return -2;
    }

    if (user_info->core_server == g_anc_assist_core) {
        TRACE(0, "[%s].. user(%d) dont run on dsp", __func__, user);
        return -1;
    }

    uint16_t send_len = sizeof(ANC_ASSIST_RPC_T) - RPC_DATA_LEN + actal_data_len;
    anc_assist_send_rsp_cmd((uint8_t *)&rpc_cfg, send_len, user_info->core_server);

    TRACE(4, "[%s] user: %d, cmd: %d OK, send len = %d", __func__, user, cmd, send_len);
    return 0;
}

uint32_t app_anc_assist_core_get_status(void)
{
    return g_core_user_status;
}
#endif

static void anc_assist_simo_fifo_add_user(anc_assist_fifo_t *fifo, uint16_t fifo_index)
{
    for (uint8_t i = 0; i < g_adc_ch_num; i++) {
        simo_fifo_add_user(&fifo->voice_assist_adc_fifo[i], fifo_index);
    }

#if defined(ANC_ASSIST_VPU_TDM)
    simo_fifo_add_user(&fifo->voice_assist_vpu_fifo, fifo_index);
#endif
    ANC_ASSIST_LOG_D(0, "[%s] adc_fifo base=%p, g_adc_ch_num=%d", __func__, fifo->voice_assist_adc_fifo, g_adc_ch_num);
    ANC_ASSIST_LOG_D(0, "[%s] fifo bit_map : %x, user_num : %d", __func__, fifo->voice_assist_adc_fifo[g_adc_ch_num-1].user_bit_map, fifo->voice_assist_adc_fifo[g_adc_ch_num-1].user_num);
}

static void anc_assist_simo_fifo_delete_user(anc_assist_fifo_t *fifo, uint16_t fifo_index)
{
    for (uint8_t i = 0; i < g_adc_ch_num; i++) {
        simo_fifo_delete_user(&fifo->voice_assist_adc_fifo[i], fifo_index);
    }

#if defined(ANC_ASSIST_VPU_TDM)
    simo_fifo_delete_user(&fifo->voice_assist_vpu_fifo, fifo_index);
#endif

    ANC_ASSIST_LOG_D(3, "[%s] fifo bit_map : %x, user_num : %d", __func__, fifo->voice_assist_adc_fifo[g_adc_ch_num-1].user_bit_map, fifo->voice_assist_adc_fifo[g_adc_ch_num-1].user_num);
}

void app_anc_assist_core_open(anc_assist_user_t user)
{
    TRACE(4, "[%s] user: %d, status: 0x%x", __func__, user, g_core_user_status);

    _anc_assist_core_lock();
    voice_assist_user_info_t *user_index = app_anc_assist_get_user_index();
    APP_ANC_ASSIST_CORE_T target_core = user_index[user].core_server;

    if ((g_core_user_status & (0x1 << user)) != 0) {
        TRACE(2, "[%s] WARNING: user(%d) has been opend", __func__, user);
        _anc_assist_core_unlock();
        return;
    }

    if (target_core == g_anc_assist_core) {
        if (core_usage_counts[target_core] == 0) {
            core_usage_counts[target_core] = 1;
            anc_assist_client_cfg *cli_cfg = app_anc_assist_get_cli_cfg();
            TRACE(0, "[%s].. open cli..", __func__);
            cli_cfg->fifo_on = true;
            cli_cfg->fifo_index = target_core;
            cli_cfg->fifo_num++;
            anc_assist_simo_fifo_add_user(cli_cfg->fifo, cli_cfg->fifo_index);
        } else {
            core_usage_counts[target_core]++;
        }
        goto unlock;
    }

#ifdef ANC_ASSIST_ALGO_ON_DSP
    if (core_usage_counts[target_core] == 0) {
        int32_t ret = anc_assist_core_channel_open(target_core);
        ASSERT(ret == 0, "[%s] channel_open failed: core=%d", __func__, target_core);
        TRACE(0, "[%s].. DSP Core is %d", __func__, target_core);

        app_anc_assist_send_cli_cfg_to_dsp(target_core);

        anc_assist_client_cfg *cli_cfg = app_anc_assist_get_cli_cfg();
        anc_assist_simo_fifo_add_user(cli_cfg->fifo, target_core);
    }

    core_usage_counts[target_core]++;


    if (app_anc_assist_core_user_is_suspend(user)) {
        TRACE(2, "[%s] WARNING: user(%d) is suspending", __func__, user);
        _anc_assist_core_unlock();
        return;
    }

    // Check overlay case
    // if (user > ANC_ASSIST_USER_ALGO_DSP) {
        //   app_second_overlay_subsys_select(APP_OVERLAY_M55, APP_SECOND_OVERLAY_SUBSYS_NON_CALL);
    // }

    app_anc_assist_send_cmd_to_dsp(user, APP_ANC_ASSIST_CORE_OPEN);
#endif

unlock:
    g_core_user_status = g_core_user_status | (0x1 << user);

    _anc_assist_core_unlock();
}

void app_anc_assist_core_close(anc_assist_user_t user)
{
    TRACE(4, "[%s], user: %d, status: 0x%x", __func__, user, g_core_user_status);

    _anc_assist_core_lock();
    voice_assist_user_info_t *user_index = app_anc_assist_get_user_index();
    APP_ANC_ASSIST_CORE_T target_core = user_index[user].core_server;

    if ((g_core_user_status & (0x1 << user)) == 0) {
        TRACE(2, "[%s] WARNING: user(%d) has been closed", __func__, user);
        _anc_assist_core_unlock();
        return;
    }

    if (target_core == g_anc_assist_core) {
        if (core_usage_counts[target_core] == 1) {
            core_usage_counts[target_core] = 0;
            anc_assist_client_cfg *cli_cfg = app_anc_assist_get_cli_cfg();
            anc_assist_simo_fifo_delete_user(cli_cfg->fifo, cli_cfg->fifo_index);
            cli_cfg->fifo_on = false;
            cli_cfg->fifo_num--;
            cli_cfg->fifo_index = INVALIDE_VALUE;
        } else if (core_usage_counts[target_core] < 1){
            TRACE(0, "[%s].. core_usage_counts[%d] = 0", __func__, target_core);
        } else {
            core_usage_counts[target_core]--;
        }
        goto unlock;
    }

#ifdef ANC_ASSIST_ALGO_ON_DSP
    if (app_anc_assist_core_user_is_suspend(user)) {
        TRACE(2, "[%s] WARNING: user(%d) is suspending", __func__, user);
        _anc_assist_core_unlock();
        goto unlock;
    }

    if (core_usage_counts[target_core] == 0) {
        TRACE(0, "[%s].. warning: target_core = %d has been closed.", __func__, target_core);
        return;
    }

    app_anc_assist_send_cmd_to_dsp(user, APP_ANC_ASSIST_CORE_CLOSE);

    if (--core_usage_counts[target_core] == 0) {
        anc_assist_client_cfg *cli_cfg = app_anc_assist_get_cli_cfg();
        anc_assist_simo_fifo_delete_user(cli_cfg->fifo, target_core);

        ASSERT(cli_cfg->fifo_num > 0, "[%s].. fifo num <= 0!", __func__);
        cli_cfg->fifo_num--;

        anc_assist_core_channel_close(target_core);
    }
#endif
unlock:
    g_core_user_status = g_core_user_status & ~(0x1 << user);

    _anc_assist_core_unlock();
}

#ifdef ANC_ASSIST_ALGO_ON_DSP
void app_anc_assist_core_reset(anc_assist_user_t user)
{
    TRACE(4, "[%s] user: %d, status: 0x%x", __func__, user, g_core_user_status);

    _anc_assist_core_lock();
    if (app_anc_assist_core_user_is_suspend(user)) {
        TRACE(2, "[%s] WARNING: user(%d) is suspending", __func__, user);
        _anc_assist_core_unlock();
        return;
    }

    app_anc_assist_send_cmd_to_dsp(user, APP_ANC_ASSIST_CORE_RESET);

    _anc_assist_core_unlock();
}

void app_anc_assist_core_share_info(anc_assist_user_t user, uint8_t *buf, uint32_t len)
{
    if (g_core_user_status == 0) {
        return;
    }

    for (int i = 0; i < ANC_ASSIST_USER_MAX; i++) {
        if ((g_core_user_status & (0x1 << i)) != 0) {
            app_anc_assist_send_ctrl_to_dsp(i, APP_ANC_ASSIST_CORE_SHARE_INFO, 0, ANC_ASSIST_CTRL_TYPE_PTR, buf, len);
        }
    }

    return;
}

void app_anc_assist_core_ctrl(anc_assist_user_t user, uint16_t ctrl, uint32_t ctrl_type, uint8_t *buf, uint32_t len)
{
    TRACE(5, "[%s] user: %d g_core_user_status: %d", __func__, user, g_core_user_status);

    _anc_assist_core_lock();
    if (app_anc_assist_core_user_is_suspend(user)) {
        TRACE(2, "[%s] WARNING: user(%d) is suspending", __func__, user);
        _anc_assist_core_unlock();
        return;
    }

    app_anc_assist_send_ctrl_to_dsp(user, APP_ANC_ASSIST_CORE_CTRL, ctrl, ctrl_type, buf, len);

    _anc_assist_core_unlock();
}

static uint32_t g_suspend_users = 0;

static bool g_core_suspend_users_flag = false;
static uint32_t g_core_suspend_users_cache_status = 0;

bool app_anc_assist_core_user_is_suspend(anc_assist_user_t user)
{
    return (g_core_suspend_users_flag && (g_suspend_users & (0x1 << user)));
}

void app_anc_assist_core_suspend_users(bool en, uint32_t users)
{
    uint32_t user = 0;
    uint32_t suspend_users_tab = 0;
    TRACE(3, "[%s] en: %d, status: 0x%x", __func__, en, g_core_user_status);

    if (g_core_suspend_users_flag == en) {
        TRACE(2, "[%s] WARNING: Invalid suspend: %d", __func__, en);
        return;
    }

    if (en) {
        g_core_suspend_users_cache_status = 0;

        user = 0;
        suspend_users_tab = users;
        while (suspend_users_tab) {
            if (users & g_core_user_status & (0x1 << user)) {
                app_anc_assist_core_close(user);
                g_core_suspend_users_cache_status |= (0x1 << user);
            }
            suspend_users_tab &= ~(0x1 << user);
            user++;
        }

        g_core_suspend_users_flag = true;
    } else {
        g_core_suspend_users_flag = false;

        user = 0;
        suspend_users_tab = g_suspend_users;
        while (suspend_users_tab) {
            if (g_core_suspend_users_cache_status & (0x1 << user)) {
                if (g_core_user_status & (0x1 << user)) {
                    TRACE(2, "[%s] WARNING: Invalid user(%d) anti-suspend", __func__, user);
                } else {
                    app_anc_assist_core_open(user);
                }
            }
            suspend_users_tab &= ~(0x1 << user);
            user++;
        }

        g_core_suspend_users_cache_status = 0;
    }
    g_suspend_users = users;
}
#endif

void app_anc_assist_core_init(void)
{
    if (!g_anc_assist_cmd_is_init) {
        anc_assist_cmd_init();
        g_anc_assist_cmd_is_init = true;
    }
    _anc_assist_core_create_lock();
}

void app_anc_assist_core_deinit(void)
{
    g_core_user_status = 0;
    memset(core_usage_counts, 0, sizeof(core_usage_counts));
    anc_assist_cmd_deinit();
    g_anc_assist_cmd_is_init = false;
}
