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
 ****************************************************************************/
#if defined (BT_SVC_MODULE_TWS_ENABLED)
#include "ble_adv_mgr.h"
#include "bthost_logger.h"

#include "bts_tws_api.h"

#if (BLE_LEGACY_APP_ENABLED)
#include "ble_legacy_app.h"
#elif (BLE_SEEMLESS_ENABLED)
#include "ble_seemless.h"
#elif (BLE_ROLESWITCH_ENABLED)
#include "ble_rs_app.h"
#endif

#define BLE_ADV_MGR_ADV_HDL_INVALID     (0xFF)

typedef struct
{
    uint8_t adv_hdl;
    ble_adv_usage_e adv_usage;
} ble_adv_mgr_t;

typedef struct
{
    // ADV registered bf
    uint32_t adv_hdl_bf;
    // ADV MGR state
    ble_adv_mgr_state_e adv_state;
    // ADV and its usage
    ble_adv_mgr_t adv[BLE_ADV_ACTV_ENV_NUM_MAX];
} ble_adv_mgr_env_t;

static ble_adv_mgr_env_t ble_adv_mgr_env = {0};

static ble_adv_mgr_env_t *ble_adv_mgr_get_env(void);
static ble_adv_mgr_t *ble_adv_mgr_adv_get_adv_mgr(uint8_t adv_hdl);
extern void app_ble_adv_init(app_ble_adv_mgr_cb_func cb);
extern void app_ble_adv_deinit(void);
extern ble_adv_activity_t *app_ble_register_normal_adv(uint8_t adv_handle, app_ble_adv_activity_func adv_activity_func);
extern void app_ble_unregister_normal_adv(uint8_t adv_handle);

#if (BLE_LEGACY_APP_ENABLED)
extern bool ble_legacy_app_preapre_advertising(ble_adv_activity_t *adv, ble_adv_mgr_state_e state, app_ble_adv_activity_func func);
#elif (BLE_SEEMLESS_ENABLED)
extern bool ble_seemless_preapre_advertising(ble_adv_activity_t *adv, ble_adv_mgr_state_e state, app_ble_adv_activity_func func);
#elif (BLE_ROLESWITCH_ENABLED)
extern bool ble_rs_app_preapre_advertising(ble_adv_activity_t *adv, ble_adv_mgr_state_e state, app_ble_adv_activity_func func);
#endif /// BLE_ROLESWITCH_ENABLED
#if (BLE_AUDIO_ENABLED)
extern bool ble_audio_preapre_advertising(ble_adv_activity_t *adv, ble_adv_mgr_state_e state, app_ble_adv_activity_func func);
#endif

static bool app_ble_adv_mgr_prepare_func(ble_adv_activity_t *adv, app_ble_adv_activity_func func)
{
    bool adv_enable = false;
    ble_adv_mgr_state_e adv_state = BLE_GAP_ADV_STATE_MAX;
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();
    ble_adv_mgr_t *adv_mgr = ble_adv_mgr_adv_get_adv_mgr(adv->adv_handle);

    if (adv_mgr == NULL)
    {
        return func(adv);
    }

    adv_state = g->adv_state;

    if (adv_state == BLE_ADV_STATE_NOT_INITILIZED)
    {
        return false;
    }

    switch (adv_mgr->adv_usage)
    {
        case BLE_ADV_USAGE_LE_APP:
        {
#if (BLE_LEGACY_APP_ENABLED)
            adv_enable = ble_legacy_app_preapre_advertising(adv, adv_state, func);
#elif (BLE_SEEMLESS_ENABLED)
            adv_enable = ble_seemless_preapre_advertising(adv, adv_state, func);
#elif (BLE_ROLESWITCH_ENABLED)
            adv_enable = ble_rs_app_preapre_advertising(adv, adv_state, func);
#endif
        }
        break;
        case BLE_ADV_USAGE_LE_AUDIO:
        {
#if (BLE_AUDIO_ENABLED)
            adv_enable = ble_audio_preapre_advertising(adv, adv_state, func);
#endif
        }
        break;
        case BLE_ADV_USAGE_LE_TRANSPARENT:
        default:
        {
            adv_enable = func(adv);
        }
        break;
    }

    return adv_enable;
}

static ble_adv_mgr_env_t *ble_adv_mgr_get_env(void)
{
    return &ble_adv_mgr_env;
}

void ble_adv_mgr_init(void)
{
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();

    memset(g, 0, sizeof(ble_adv_mgr_env_t));

    memset(g->adv, BLE_ADV_MGR_ADV_HDL_INVALID, sizeof(g->adv));

    app_ble_adv_init(app_ble_adv_mgr_prepare_func);

    g->adv_state = BLE_ADV_STATE_NOT_INITILIZED;
}

void ble_adv_mgr_deinit(void)
{
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();

    g->adv_state = BLE_ADV_STATE_NOT_INITILIZED;

    app_ble_adv_deinit();
}

static ble_adv_mgr_t *ble_adv_mgr_adv_get_ava_mgr(void)
{
    uint8_t adv_set_index = 0;
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();

    for (adv_set_index = 0; adv_set_index < BLE_ADV_ACTV_ENV_NUM_MAX; adv_set_index++)
    {
        if (g->adv[adv_set_index].adv_hdl == BLE_ADV_MGR_ADV_HDL_INVALID)
        {
            return &(g->adv[adv_set_index]);
        }
    }

    return NULL;
}

static ble_adv_mgr_t *ble_adv_mgr_adv_get_adv_mgr(uint8_t adv_hdl)
{
    uint8_t adv_set_index = 0;
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();

    for (adv_set_index = 0; adv_set_index < BLE_ADV_ACTV_ENV_NUM_MAX; adv_set_index++)
    {
        if (g->adv[adv_set_index].adv_hdl == adv_hdl)
        {
            return &(g->adv[adv_set_index]);
        }
    }

    return NULL;
}

ble_adv_activity_t *app_ble_register_advertising(uint8_t adv_handle, ble_adv_usage_e usage,
                                                 app_ble_adv_activity_func adv_activity_func)
{
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();
    ble_adv_activity_t *adv = NULL;
    ble_adv_mgr_t *adv_mgr = NULL;

    if (adv_handle >= BLE_MAX_FIXED_ADV_HANDLE)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_ADV_HANDLE, adv_handle);
        return NULL;
    }

    adv = app_ble_register_normal_adv(adv_handle, adv_activity_func);

    if (adv == NULL)
    {
        return NULL;
    }

    adv_mgr = ble_adv_mgr_adv_get_adv_mgr(adv_handle);

    if (adv_mgr == NULL)
    {
        adv_mgr = ble_adv_mgr_adv_get_ava_mgr();
    }

    adv_mgr->adv_hdl = adv_handle;
    adv_mgr->adv_usage = usage;

    g->adv_hdl_bf |= CO_BIT_MASK(adv_handle);

    return adv;
}

void app_ble_unregister_advertising(uint8_t adv_handle)
{
    app_ble_unregister_normal_adv(adv_handle);

    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();
    ble_adv_mgr_t *adv_mgr = ble_adv_mgr_adv_get_adv_mgr(adv_handle);

    if (adv_mgr != NULL)
    {
        adv_mgr->adv_hdl = BLE_ADV_MGR_ADV_HDL_INVALID;
    }

    g->adv_hdl_bf &= ~CO_BIT_MASK(adv_handle);

    return;
}

bool app_ble_adv_mgr_is_any_adv_registed(void)
{
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();

    return (g->adv_hdl_bf != 0);
}

static void app_ble_adv_mgr_set_state(ble_adv_mgr_state_e state)
{
    ble_adv_mgr_env_t *g = ble_adv_mgr_get_env();

    if (g->adv_state != state)
    {
        DEBUG_INFO(0, "%s from %d to %d", __func__, g->adv_state, state);
        g->adv_state = state;
        app_ble_refresh_adv_state_generic();
    }
}

void app_ble_adv_mgr_recv_tws_state_changed(bool connected)
{
    DEBUG_INFO(0, "LE ADV MGR: curr tws state:%d", connected);

    ble_adv_mgr_state_e state = BLE_GAP_ADV_STATE_MAX;
    bool is_primary = bts_tws_if_is_nv_master();

    if (connected)
    {
        state = is_primary ? BLE_ADV_STATE_PRIMARY_TWS_CONNECTED :
                BLE_ADV_STATE_SECONDARY_TWS_CONNECTED;
    }
    else
    {
        state = is_primary ? BLE_ADV_STATE_PRIMARY_TWS_DISCONNECTED :
                BLE_ADV_STATE_SECONDARY_TWS_DISCONNECTED;
    }

    app_ble_adv_mgr_set_state(state);
}

void app_ble_adv_mgr_recv_enter_freeman_mode(bool enter)
{
    DEBUG_INFO(0, "LE ADV MGR: enter freeman:%d", enter);

    ble_adv_mgr_state_e state = BLE_GAP_ADV_STATE_MAX;

    if (enter == false)
    {
        state = bts_tws_if_is_nv_master() ? BLE_ADV_STATE_PRIMARY_TWS_DISCONNECTED :
                BLE_ADV_STATE_SECONDARY_TWS_DISCONNECTED;
    }
    else
    {
        state = BLE_ADV_STATE_FREEMAN_STEREO;
    }

    app_ble_adv_mgr_set_state(state);
}

#endif /// BT_SVC_MODULE_TWS_ENABLED