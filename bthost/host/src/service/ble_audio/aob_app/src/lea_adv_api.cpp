/***************************************************************************
 *
 * Copyright (c) 2015-2025 BES Technic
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
#include "cmsis_os2.h"
#include "lea_adv_api.h"

#include "bluetooth_ble_api.h"
#include "bthost_logger.h"
#include "co_timer.h"

#include "app_ble.h"
#include "ble_adv_mgr.h"
#include "aob_csip_api.h"
#include "aob_conn_api.h"

#define LEA_ADV_INTERVAL_FAST_MS    (30)
#define LEA_ADV_INTERVAL_SLOW_MS    (200)
#define LEA_ADV_RECONN_DEV_MAX_NUM  (4)
#define LEA_ADV_MAX_BONDED_DEV      (8)
#define LEA_ADV_RECONN_LAST_DUR_MS  (0xFFFFFFFF)
#define LEA_ADV_RECONN_SWICTH_MS    (300)

typedef enum
{
    LEA_ADV_STATE_IDLE,
    LEA_ADV_STATE_PAIRING,
    LEA_ADV_STATE_ONLY_RECONNECT,
    LEA_ADV_STATE_MIXED_RECONNECT,
} lea_adv_state_e;

typedef enum
{
    LEA_ADV_EVENT_BONDED_UPDATE,
    LEA_ADV_EVENT_EN_CONNECTABLE,
    LEA_ADV_EVENT_DIS_CONNECTABLE,
    LEA_ADV_EVENT_ENTER_PAIRING,
    LEA_ADV_EVENT_EXIT_PAIRING,
    LEA_ADV_EVENT_ONLY_RECON_DEV,
    LEA_ADV_EVENT_MIXED_RECON_DEV,
    LEA_ADV_EVENT_CANCEL_RECONNECT,

    LEA_ADV_EVENT_MAX,
} lea_adv_evt_e;

typedef struct
{
    lea_adv_state_e     state;

    bool                shutdown;

    bool                enabled;
    bool                targeted;
    bool                filtered;
    bool                filter_list_dirty;
    bool                in_pairing;
    bool                lea_only_mode;
    bool                right_ear;
    bool                mixed_reconn;

    uint16_t            adv_interval_ms;

    bool                directed;
    bt_bdaddr_t         directed_addr;

    uint32_t            reconn_last_ms;
    uint16_t            reconn_intvl_ms;
    uint8_t             reconn_timer;
    uint8_t             reconn_index;
    uint8_t             reconn_dev_num;
    bt_bdaddr_t         reconn_dev[LEA_ADV_RECONN_DEV_MAX_NUM];

    uint8_t             bonded_dev_num;
    ble_bdaddr_t        bonded_dev[LEA_ADV_MAX_BONDED_DEV];
} lea_adv_api_env_t;

static lea_adv_api_env_t lea_adv_env;

typedef uint8_t (*adv_customer_data_prepare_cb_t)(uint8_t *p_data, uint8_t max_len);
static adv_customer_data_prepare_cb_t g_adv_customer_data_prepare_cb;

void lea_adv_customer_data_prepare_cb_register(uint8_t (*cb)(uint8_t *p_data, uint8_t max_len))
{
    LOG_I("lea_adv_api: {cb:%p}", cb);
    g_adv_customer_data_prepare_cb = cb;
}

#define LEA_ADV_IS_IDLE_STATE(state)        (state == LEA_ADV_STATE_IDLE)
#define LEA_ADV_IS_PAIRING_STATE(state )    (state == LEA_ADV_STATE_PAIRING)
#define LEA_ADV_IS_RECONNECT_STATE(state)   ((state == LEA_ADV_STATE_ONLY_RECONNECT) || (state == LEA_ADV_STATE_MIXED_RECONNECT))

#define LEA_ADV_IS_ENTRY_PAIRING(prev_state, curr_state)    (LEA_ADV_IS_IDLE_STATE(prev_state) && LEA_ADV_IS_PAIRING_STATE(curr_state))
#define LEA_ADV_IS_EXIT_PAIRING(prev_state, curr_state)     (LEA_ADV_IS_PAIRING_STATE(prev_state) && LEA_ADV_IS_IDLE_STATE(curr_state))
#define LEA_ADV_IS_ENTRY_RECONNECT(prev_state, curr_state)  (LEA_ADV_IS_IDLE_STATE(prev_state) && LEA_ADV_IS_RECONNECT_STATE(curr_state))
#define LEA_ADV_IS_EXIT_RECONNECT(prev_state, curr_state)   (LEA_ADV_IS_RECONNECT_STATE(prev_state) && LEA_ADV_IS_IDLE_STATE(curr_state))

#define LEA_ADV_STATE_CHANGED_CALLBACK(prev_state, curr_state) \
    do { \
        const BLE_AUD_CORE_EVT_CB_T *p_evt_cb = aob_conn_get_core_evt_cb(); \
        if (p_evt_cb->ble_audio_adv_state_changed) { \
            if (LEA_ADV_IS_ENTRY_PAIRING(prev_state, curr_state)) { \
                p_evt_cb->ble_audio_adv_state_changed(AOB_ADV_START, AOB_ADV_PAIRING, 0); \
            } else if (LEA_ADV_IS_EXIT_PAIRING(prev_state, curr_state)) { \
                p_evt_cb->ble_audio_adv_state_changed(AOB_ADV_STOP, AOB_ADV_PAIRING, 0); \
            } else if (LEA_ADV_IS_ENTRY_RECONNECT(prev_state, curr_state)) { \
                p_evt_cb->ble_audio_adv_state_changed(AOB_ADV_START, AOB_ADV_RECONNECT, 0); \
            } else if (LEA_ADV_IS_EXIT_RECONNECT(prev_state, curr_state)) { \
                p_evt_cb->ble_audio_adv_state_changed(AOB_ADV_STOP, AOB_ADV_RECONNECT, 0); \
            } \
        } \
    } while (0)

static void lea_adv_api_event_handler(lea_adv_evt_e evt, const bt_bdaddr_t *addr_list, uint8_t count);
static void lea_adv_stop_reconn_adv_timer(void);
static void lea_adv_start_reconn_adv_timer(void);

static uint8_t lea_adv_data_prepare(uint8_t *adv_data, bool br_edr_supp, bool discoverable, bool targeted)
{
    uint8_t adv_data_len = (discoverable == false && br_edr_supp == true) ? 0 : 3;

    adv_data[0] = BES_GAPM_ADV_AD_TYPE_FLAGS_INFO_LENGTH;
    adv_data[1] = BES_GAP_AD_TYPE_FLAGS;
    adv_data[2] = 0;

    if (br_edr_supp == true)
    {
        adv_data[2] |= BES_GAP_SIMUL_BR_EDR_LE_CONTROLLER_BIT;
    }
    else
    {
        adv_data[2] |= BES_GAP_BR_EDR_NOT_SUPPORTED_BIT;
    }

    if (discoverable == true)
    {
        adv_data[2] |= BES_GAP_LE_GEN_DISCOVERABLE_FLG_BIT;
    }

    // CSIP adv data
    struct ltv_rsi_advdata
    {
        uint8_t len;
        uint8_t type;
        uint8_t value[AOB_COMMON_ATC_CSIS_RSI_LEN];
    } rsi_advdata;

    if (aob_csip_if_get_rsi_data(rsi_advdata.value))
    {
        //AD type == 0x2E (CSIS--RSI)
        rsi_advdata.len = AOB_COMMON_ATC_CSIS_RSI_LEN + 1;
        rsi_advdata.type = BES_GAP_AD_TYPE_RSI;
        memcpy(&adv_data[adv_data_len], &rsi_advdata, sizeof(rsi_advdata));
        adv_data_len += sizeof(rsi_advdata);
    }
    else
    {
        LOG_E("%s RSI is empty!!!", __func__);
    }

    const uint16_t ble_audio_uuid_list[] =
    {
        GATT_SVC_AUDIO_STREAM_CTRL,
        GATT_SVC_BCAST_AUDIO_SCAN,
        GATT_SVC_PUBLISHED_AUDIO_CAPA,
        GATT_SVC_COORD_SET_IDENTIFICATION,
        GATT_SVC_MEDIA_CONTROL,
        GATT_SVC_GENERIC_MEDIA_CONTROL,
        GATT_SVC_TELEPHONE_BEARER,
        GATT_SVC_GENERIC_TELEPHONE_BEARER,
#if (BLE_RAP_CLIENT_SUPPORT || BLE_RAP_SERVER_SUPPORT)
        GATT_SVC_RANGING_SERVICE,
#endif
    };
    struct ltv
    {
        uint8_t len;
        uint8_t type;
        uint8_t value[sizeof(ble_audio_uuid_list)];
    } advData;
    advData.type = BES_GAP_AD_TYPE_COMPLETE_LIST_16_BIT_UUID;
    memcpy(advData.value, ble_audio_uuid_list, sizeof(ble_audio_uuid_list));
    advData.len = 1 + sizeof(ble_audio_uuid_list);
    memcpy(&adv_data[adv_data_len], &advData, sizeof(advData));
    adv_data_len += sizeof(advData);

    // Device apperance
    struct ltv_apperance_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: BES_GAP_AD_TYPE_APPEARANCE
        uint8_t type;
        // UUID: earbud
        uint16_t appearance_value;
    } apperance_advData;

    apperance_advData.type = BES_GAP_AD_TYPE_APPEARANCE;
    app_ble_get_appearance((uint16_t *)&apperance_advData.appearance_value);
    apperance_advData.len = sizeof(apperance_advData) - sizeof(apperance_advData.len);
    memcpy(&adv_data[adv_data_len], &apperance_advData, sizeof(apperance_advData));
    adv_data_len += sizeof(apperance_advData);

    // ASCS adv datad
    struct ltv_ascs_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        struct value
        {
            // Audio Stream Control Service UUID
            uint16_t ascs_uuid;
            // Announcement Type(0x00 = General Announcement, 0x01 = Targeted Announcement)
            uint8_t anno_type;
            // Available Audio Contexts
            uint16_t ava_snk_audio_context;
            uint16_t ava_src_audio_context;
            // Metadata_Length(0x00 means metadata does not exist)
            uint8_t metadata_length;
        } __attribute__((packed)) value_t;
    } ascs_advData;

    ascs_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    ascs_advData.value_t.ascs_uuid = GATT_SVC_AUDIO_STREAM_CTRL;
    ascs_advData.value_t.anno_type = targeted;
    ascs_advData.value_t.ava_snk_audio_context = 0x0FFF;
    ascs_advData.value_t.ava_src_audio_context = 0x0FFF;
    ascs_advData.value_t.metadata_length = 0x00;
    ascs_advData.len = sizeof(ascs_advData) - sizeof(ascs_advData.len);
    memcpy(&adv_data[adv_data_len], &ascs_advData, sizeof(ascs_advData));
    adv_data_len += sizeof(ascs_advData);

    // CAP adv datad
    struct ltv_cap_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        // Value
        struct service_data
        {
            /// CAS uuid
            uint16_t cas_uuid;
            // Announcement
            uint8_t anno_type;
        } __attribute__((packed))value;
    } cap_advData;

    cap_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    cap_advData.value.cas_uuid = GATT_SVC_COMMON_AUDIO;
    cap_advData.value.anno_type = targeted;
    cap_advData.len = sizeof(cap_advData) - sizeof(cap_advData.len);
    memcpy(&adv_data[adv_data_len], &cap_advData, sizeof(cap_advData));
    adv_data_len += sizeof(cap_advData);

    // Local Name
    const char *local_name = bt_get_ble_local_name();
    uint8_t local_name_len = strlen(local_name);
    adv_data[adv_data_len] = local_name_len + sizeof(uint8_t);
    adv_data_len++;
    adv_data[adv_data_len] = BES_GAP_AD_TYPE_COMPLETE_NAME;
    adv_data_len++;
    memcpy(&adv_data[adv_data_len], local_name, local_name_len);
    adv_data_len += local_name_len;

    // TMAP adv data
    struct ltv_tmas_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        struct value
        {
            // Telephony and Media Audio Service UUID
            uint16_t tmas_uuid;
            // TMAP Role Characteristic Value
            uint16_t tmas_role;
        } __attribute__((packed)) value_t;
    } tmas_advData;

    tmas_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    tmas_advData.value_t.tmas_uuid = GATT_SVC_TELEPHONY_MEDIA_AUDIO;
    tmas_advData.value_t.tmas_role = 0x002A;
    tmas_advData.len = sizeof(tmas_advData) - sizeof(tmas_advData.len);
    memcpy(&adv_data[adv_data_len], &tmas_advData, sizeof(tmas_advData));
    adv_data_len += sizeof(tmas_advData);

    // VCS adv data
    struct ltv_vcs_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        // Volume Control Service
        uint16_t vcs_uuid;
    } vcs_advData;

    vcs_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    vcs_advData.vcs_uuid = GATT_SVC_VOLUME_CONTROL;
    vcs_advData.len = sizeof(vcs_advData) - sizeof(vcs_advData.len);
    memcpy(&adv_data[adv_data_len], &vcs_advData, sizeof(vcs_advData));
    adv_data_len += sizeof(vcs_advData);

    // MICS adv data
    struct ltv_mics_advdata
    {
        // Length of Type and Value fields for AD data type
        uint8_t len;
        // Type: «Service Data - 16-bit UUID»
        uint8_t type;
        // Microphone Control Service
        uint16_t mics_uuid;
    } mics_advData;

    mics_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    mics_advData.mics_uuid = GATT_SVC_MICROPHONE_CONTROL;
    mics_advData.len = sizeof(mics_advData) - sizeof(mics_advData.len);
    memcpy(&adv_data[adv_data_len], &mics_advData, sizeof(mics_advData));
    adv_data_len += sizeof(mics_advData);

    // BASS adv data
    struct ltv_bass_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t bass_uuid;
    } bass_advData;

    bass_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    bass_advData.bass_uuid = GATT_SVC_BCAST_AUDIO_SCAN;
    bass_advData.len = sizeof(bass_advData) - sizeof(bass_advData.len);
    memcpy(&adv_data[adv_data_len], &bass_advData, sizeof(bass_advData));
    adv_data_len += sizeof(bass_advData);

    // PACS adv data
    struct ltv_pacs_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t pacs_uuid;
    } pacs_advData;

    pacs_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    pacs_advData.pacs_uuid = GATT_SVC_PUBLISHED_AUDIO_CAPA;
    pacs_advData.len = sizeof(pacs_advData) - sizeof(pacs_advData.len);
    memcpy(&adv_data[adv_data_len], &pacs_advData, sizeof(pacs_advData));
    adv_data_len += sizeof(pacs_advData);

#if (BLE_AHP_SERVER)
    struct ltv_ahps_advData
    {
        uint8_t len;
        uint8_t type;
        uint16_t ahps_uuid;
    } ahps_advData;

    ahps_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    ahps_advData.ahps_uuid = AHP_SERVICE_UUID_16BIT;
    ahps_advData.len = sizeof(ahps_advData) - sizeof(ahps_advData.len);
    memcpy(&adv_data[adv_data_len], &ahps_advData, sizeof(ahps_advData));
    adv_data_len += sizeof(ahps_advData);
#endif

#if (BLE_SAS_SERVER)
    struct ltv_sas_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t sas_uuid;
    } sas_advData;

    sas_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    sas_advData.sas_uuid = SAS_SERVICE_UUID_16BIT;
    sas_advData.len = sizeof(sas_advData) - sizeof(sas_advData.len);
    memcpy(&adv_data[adv_data_len], &sas_advData, sizeof(sas_advData));
    adv_data_len += sizeof(sas_advData);
#endif

    return adv_data_len;
}

static bool lea_adv_activity_prepare_callback(ble_adv_activity_t *adv)
{
    gap_adv_param_t *adv_param = &adv->adv_param;
    uint8_t adv_data[256] = {0};
    bool discoverable = lea_adv_env.in_pairing && lea_adv_env.right_ear;
    uint8_t adv_data_len = 0;
    bool dual_mode = (lea_adv_env.right_ear && (!lea_adv_env.lea_only_mode));
    bthost_cfg_t *bt_host_cfg = bt_host_get_cfg();

    if (lea_adv_env.shutdown == true || lea_adv_env.enabled == false ||
            bt_host_cfg->le_audio_enabled == false)
    {
        return false;
    }

    adv->user = USER_BLE_AUDIO;

    adv_param->connectable = true;
    adv_param->include_tx_power_data = true;
    adv->custom_adv_interval_ms = lea_adv_env.adv_interval_ms;

    if (lea_adv_env.directed == true)
    {
        adv_param->directed_adv = true;
        adv_param->peer_addr = lea_adv_env.directed_addr;
    }
    else if (lea_adv_env.filtered == true)
    {
        adv_param->policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS_IN_LIST;
    }
    else
    {
        adv_param->policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    }

    app_ble_set_adv_tx_power_level(adv, BLE_ADV_TX_POWER_LEVEL_0);

    adv_data_len = lea_adv_data_prepare(adv_data, dual_mode,
                                        discoverable, lea_adv_env.targeted);

    if (g_adv_customer_data_prepare_cb)
    {
        adv_data_len += g_adv_customer_data_prepare_cb(adv_data + adv_data_len, 256 - adv_data_len);
    }

    if (adv_data_len != 0)
    {
        gap_dt_add_raw_data(&adv_param->adv_data, adv_data, adv_data_len);
    }

    return true;
}

static void lea_adv_lea_adv_start(void)
{
    lea_adv_env.enabled = true;

    app_ble_refresh_adv_state_generic();
}

static void lea_adv_lea_adv_stop(void)
{
    lea_adv_env.enabled = false;

    app_ble_refresh_adv_state_generic();
}

static void lea_adv_lea_adv_set_intvl(uint16_t adv_interval_ms)
{
    lea_adv_env.adv_interval_ms = adv_interval_ms;
}

static void lea_adv_lea_adv_set_targeted(const bt_bdaddr_t *addr)
{
    lea_adv_env.directed = true;
    lea_adv_env.directed_addr = *addr;
    lea_adv_env.targeted = true;
}

static void lea_adv_lea_adv_set_general(void)
{
    lea_adv_env.directed = false;
    lea_adv_env.targeted = false;
}

static void lea_adv_lea_adv_set_unfiltered(void)
{
    lea_adv_env.filtered = false;
}

static void lea_adv_lea_adv_set_pairing(bool pairing)
{
    lea_adv_env.in_pairing = pairing;
}

static void lea_adv_lea_adv_set_filtered(const ble_bdaddr_t *addr, uint8_t cnt)
{
    if (lea_adv_env.filtered == false && (cnt == 0))
    {
        return;
    }

    if (!lea_adv_env.filtered)
    {
        lea_adv_env.filter_list_dirty = true;
    }

    lea_adv_env.filtered = true;

    if (lea_adv_env.filter_list_dirty)
    {
        lea_adv_env.filter_list_dirty = false;
        app_ble_set_white_list(BLE_WHITE_LIST_USER_MOBILE, addr, cnt);
    }
}

static void lea_adv_filter_list_apply(void)
{
    lea_adv_lea_adv_set_filtered(lea_adv_env.bonded_dev, lea_adv_env.bonded_dev_num);
}

static void lea_adv_bonded_device_update(const bt_bdaddr_t *addr, uint8_t count)
{
    uint8_t index = 0;

    if (addr == NULL || count == 0)
    {
        return;
    }

    lea_adv_env.bonded_dev_num = CO_MIN_VALUE(count, LEA_ADV_MAX_BONDED_DEV);

    for (index = 0; index < lea_adv_env.bonded_dev_num; index++)
    {
        lea_adv_env.bonded_dev[index].addr_type = 0;
        memcpy(lea_adv_env.bonded_dev[index].addr, &addr[index], sizeof(*addr));
    }

    lea_adv_env.filter_list_dirty = true;
}

static void lea_adv_api_reconn_timeout_handler(void)
{
    lea_adv_api_event_handler(LEA_ADV_EVENT_CANCEL_RECONNECT, NULL, 0);
}

static void lea_adv_api_reconn_loop_next(void)
{
    uint8_t reconn_index = lea_adv_env.reconn_index;
    bt_bdaddr_t *reconn_dev = NULL;

    if (reconn_index >= lea_adv_env.reconn_dev_num +
            (lea_adv_env.mixed_reconn ? 1 : 0))
    {
        lea_adv_env.reconn_index = 0;
    }
    else
    {
        lea_adv_env.reconn_index++;
    }

    if (reconn_index >= lea_adv_env.reconn_dev_num + 1)
    {
        lea_adv_filter_list_apply();
        lea_adv_lea_adv_set_general();
    }
    else
    {
        reconn_dev = &(lea_adv_env.reconn_dev[reconn_index]);
        lea_adv_lea_adv_set_targeted(reconn_dev);
    }

    lea_adv_lea_adv_start();
}

static void lea_adv_api_reconn_timer_cb(void *arg)
{
    uint16_t adv_timeout_ms = lea_adv_env.reconn_intvl_ms;

    lea_adv_stop_reconn_adv_timer();

    lea_adv_env.reconn_last_ms += adv_timeout_ms;

    if (lea_adv_env.reconn_last_ms >= LEA_ADV_RECONN_LAST_DUR_MS)
    {
        lea_adv_api_reconn_timeout_handler();
        return;
    }

    lea_adv_api_reconn_loop_next();
    lea_adv_start_reconn_adv_timer();
}

static void lea_adv_start_idle_adv(uint16_t adv_interval_ms)
{
    if (adv_interval_ms == 0)
    {
        adv_interval_ms = LEA_ADV_INTERVAL_SLOW_MS;
    }

    lea_adv_lea_adv_stop();
    lea_adv_lea_adv_set_pairing(false);
    lea_adv_lea_adv_set_intvl(adv_interval_ms);
    lea_adv_filter_list_apply();
    lea_adv_lea_adv_set_general();
    lea_adv_lea_adv_start();
}

static void lea_adv_stop_idle_adv(void)
{
    lea_adv_lea_adv_stop();
}

static void lea_adv_start_pairing_adv(void)
{
    lea_adv_lea_adv_stop();
    lea_adv_lea_adv_set_pairing(true);
    lea_adv_lea_adv_set_intvl(LEA_ADV_INTERVAL_FAST_MS);
    lea_adv_lea_adv_set_unfiltered();
    lea_adv_lea_adv_set_general();
    lea_adv_lea_adv_start();
}

static void lea_adv_start_reconn_adv_timer(void)
{
    uint16_t timeout_ms = 0;

    if (lea_adv_env.reconn_dev_num == 1 && lea_adv_env.mixed_reconn == false)
    {
        timeout_ms = LEA_ADV_RECONN_LAST_DUR_MS - lea_adv_env.reconn_last_ms;
    }
    else
    {
        timeout_ms = LEA_ADV_RECONN_SWICTH_MS;
    }

    lea_adv_env.reconn_intvl_ms = timeout_ms;

    co_timer_new(&(lea_adv_env.reconn_timer), timeout_ms,
                 lea_adv_api_reconn_timer_cb, NULL, 1);
    co_timer_start(&(lea_adv_env.reconn_timer));
}

static void lea_adv_stop_reconn_adv_timer(void)
{
    if (lea_adv_env.reconn_timer != 0)
    {
        co_timer_stop(&(lea_adv_env.reconn_timer));
        co_timer_del(&(lea_adv_env.reconn_timer));
        lea_adv_env.reconn_timer = 0;
    }
}

static void lea_adv_start_reconn_adv(const bt_bdaddr_t *addr_list, uint8_t count, bool mixed)
{
    uint8_t reconn_index = 0;
    bt_bdaddr_t *reconn_dev = NULL;

    for (reconn_index = 0; reconn_index < count; reconn_index++)
    {
        reconn_dev = &(lea_adv_env.reconn_dev[reconn_index]);

        if (app_ble_is_connection_on_by_addr(addr_list[reconn_index].address))
        {
            continue;
        }

        memcpy(reconn_dev, &addr_list[reconn_index], 6);
        lea_adv_env.reconn_dev_num++;
    }

    if (lea_adv_env.reconn_dev_num == 0)
    {
        return;
    }

    lea_adv_lea_adv_stop();
    lea_adv_env.mixed_reconn = mixed;
    lea_adv_env.reconn_index = 0;
    lea_adv_lea_adv_set_targeted(&addr_list[0]);

    lea_adv_lea_adv_set_intvl(LEA_ADV_INTERVAL_FAST_MS);
    lea_adv_lea_adv_start();

    lea_adv_stop_reconn_adv_timer();
    lea_adv_start_reconn_adv_timer();
}

static void lea_adv_stop_reconn_adv(void)
{
    lea_adv_env.reconn_last_ms = 0;
    lea_adv_env.reconn_dev_num = 0;
    lea_adv_stop_reconn_adv_timer();
}

static void lea_adv_state_set(lea_adv_state_e next_state)
{
    LOG_I("lea_adv_api from %d to %d", lea_adv_env.state, next_state);

    LEA_ADV_STATE_CHANGED_CALLBACK(lea_adv_env.state, next_state);

    lea_adv_env.state = next_state;
}

static bool lea_adv_state_idle_event_handler(lea_adv_evt_e evt, const bt_bdaddr_t *addr_list, uint8_t count)
{
    switch (evt)
    {
        case LEA_ADV_EVENT_EN_CONNECTABLE:
        {
            uint16_t adv_inteval_ms = (uint32_t)addr_list;
            lea_adv_start_idle_adv(adv_inteval_ms);
        }
        break;
        case LEA_ADV_EVENT_DIS_CONNECTABLE:
        {
            lea_adv_stop_idle_adv();
        }
        break;
        case LEA_ADV_EVENT_BONDED_UPDATE:
        {
            lea_adv_bonded_device_update(addr_list, count);
            lea_adv_start_idle_adv(LEA_ADV_INTERVAL_SLOW_MS);
        }
        break;
        case LEA_ADV_EVENT_ENTER_PAIRING:
        {
            lea_adv_start_pairing_adv();
            lea_adv_state_set(LEA_ADV_STATE_PAIRING);
        }
        break;
        case LEA_ADV_EVENT_ONLY_RECON_DEV:
        {
            lea_adv_start_reconn_adv(addr_list, count, false);
            lea_adv_state_set(LEA_ADV_STATE_ONLY_RECONNECT);
        }
        break;
        case LEA_ADV_EVENT_MIXED_RECON_DEV:
        {
            lea_adv_start_reconn_adv(addr_list, count, true);
            lea_adv_state_set(LEA_ADV_STATE_MIXED_RECONNECT);
        }
        break;
        default:
            return false;
    }

    return true;
}

static bool lea_adv_state_pairing_event_handler(lea_adv_evt_e evt)
{
    switch (evt)
    {
        case LEA_ADV_EVENT_EXIT_PAIRING:
        {
            lea_adv_start_idle_adv(LEA_ADV_INTERVAL_SLOW_MS);
            lea_adv_state_set(LEA_ADV_STATE_IDLE);
        }
        break;
        default:
            return false;
    }

    return true;
}

static bool lea_adv_state_only_reconn_event_handler(lea_adv_evt_e evt)
{
    switch (evt)
    {
        case LEA_ADV_EVENT_CANCEL_RECONNECT:
        {
            lea_adv_stop_reconn_adv();
            lea_adv_start_idle_adv(LEA_ADV_INTERVAL_SLOW_MS);
            lea_adv_state_set(LEA_ADV_STATE_IDLE);
        }
        break;
        default:
            return false;
    }

    return true;
}

static bool lea_adv_state_mixed_reconn_event_handler(lea_adv_evt_e evt)
{
    switch (evt)
    {
        case LEA_ADV_EVENT_CANCEL_RECONNECT:
        {
            lea_adv_stop_reconn_adv();
            lea_adv_start_idle_adv(LEA_ADV_INTERVAL_SLOW_MS);
            lea_adv_state_set(LEA_ADV_STATE_IDLE);
        }
        break;
        default:
            return false;
    }

    return true;
}

static void lea_adv_api_event_handler(lea_adv_evt_e evt, const bt_bdaddr_t *addr_list, uint8_t count)
{
    bool allowed = false;

    LOG_I("lea_adv_api state %d on evt %d", lea_adv_env.state, evt);

    if (lea_adv_env.state == LEA_ADV_STATE_IDLE)
    {
        allowed = lea_adv_state_idle_event_handler(evt, addr_list, count);
    }
    else if (lea_adv_env.state == LEA_ADV_STATE_PAIRING)
    {
        allowed = lea_adv_state_pairing_event_handler(evt);
    }
    else if (lea_adv_env.state == LEA_ADV_STATE_ONLY_RECONNECT)
    {
        allowed = lea_adv_state_only_reconn_event_handler(evt);
    }
    else if (lea_adv_env.state == LEA_ADV_STATE_MIXED_RECONNECT)
    {
        allowed = lea_adv_state_mixed_reconn_event_handler(evt);
    }

    if (allowed == false)
    {
        LOG_I("lea_adv_api evt %d is not allowed", evt);
    }
}

static void lea_adv_api_lea_only_mode_change(bool enter_lea_only)
{
    if (enter_lea_only && lea_adv_env.lea_only_mode == true)
    {
        return;
    }

    if (!enter_lea_only && lea_adv_env.lea_only_mode == false)
    {
        return;
    }

    LOG_I("lea_adv_api lea only %s", enter_lea_only ? "enter" : "exit");

    lea_adv_env.lea_only_mode = enter_lea_only;

    app_ble_refresh_adv_state_generic();
}

void lea_adv_api_init(void)
{
    memset(&lea_adv_env, 0, sizeof(lea_adv_env));

    app_ble_register_advertising(BLE_AUDIO_ADV_HANDLE, BLE_ADV_USAGE_LE_AUDIO, lea_adv_activity_prepare_callback);

    lea_adv_env.state = LEA_ADV_STATE_IDLE;
}

void lea_adv_api_on_bonded_dev_connected(const bt_bdaddr_t *device_addr)
{
    uint8_t i;
    uint8_t remove_index = 0xFF;

    /* Find the reconnect device entry that matches the connected address */
    for (i = 0; i < lea_adv_env.reconn_dev_num; i++)
    {
        if (memcmp(device_addr, &lea_adv_env.reconn_dev[i], sizeof(bt_bdaddr_t)) == 0)
        {
            remove_index = i;
            break;
        }
    }

    /* Not found in reconnect list, nothing to do */
    if (remove_index == 0xFF)
    {
        return;
    }

    /* Compact reconnect device list by moving remaining entries forward */
    if (remove_index < (lea_adv_env.reconn_dev_num - 1))
    {
        memmove(&lea_adv_env.reconn_dev[remove_index],
                &lea_adv_env.reconn_dev[remove_index + 1],
                sizeof(bt_bdaddr_t) *
                (lea_adv_env.reconn_dev_num - remove_index - 1));
    }

    /* Clear the last entry to avoid stale data */
    memset(&lea_adv_env.reconn_dev[lea_adv_env.reconn_dev_num - 1], 0,
           sizeof(bt_bdaddr_t));

    /* Update reconnect device count */
    lea_adv_env.reconn_dev_num--;

    /*
     * Handle reconnect advertising index
     *    - If the connected device is the current directed advertising target,
     *      trigger immediate switch to the next reconnect target.
     *    - If the removed entry is before the current index, adjust index backward.
     */
    if (remove_index == lea_adv_env.reconn_index)
    {
        /* Switch advertising target immediately to avoid using a removed entry */
        lea_adv_stop_reconn_adv_timer();
        lea_adv_api_reconn_loop_next();
        lea_adv_start_reconn_adv_timer();
    }
    else if (remove_index < lea_adv_env.reconn_index)
    {
        /* The current index shifts left after removal */
        lea_adv_env.reconn_index--;
    }

    /* No reconnect devices left, cancel reconnect advertising */
    if (lea_adv_env.reconn_dev_num == 0)
    {
        lea_adv_api_event_handler(LEA_ADV_EVENT_CANCEL_RECONNECT, NULL, 0);
    }
}

void lea_adv_api_enter_pairing(bool enter)
{
    bt_exec_async_3(false, lea_adv_api_event_handler,
                    bt_fixed_param(enter ? LEA_ADV_EVENT_ENTER_PAIRING : LEA_ADV_EVENT_EXIT_PAIRING),
                    bt_fixed_param(NULL), bt_fixed_param(0));
}

void lea_adv_api_start_reconnect(const bt_bdaddr_t *addr_list, uint8_t count)
{
    bt_exec_async_3(false, lea_adv_api_event_handler, bt_fixed_param(LEA_ADV_EVENT_ONLY_RECON_DEV),
                    bt_alloc_param_size(addr_list, sizeof(bt_bdaddr_t) * count), bt_fixed_param(count));
}

void lea_adv_api_start_mix_reconnect(const bt_bdaddr_t *addr_list, uint8_t count)
{
    bt_exec_async_3(false, lea_adv_api_event_handler, bt_fixed_param(LEA_ADV_EVENT_MIXED_RECON_DEV),
                    bt_alloc_param_size(addr_list, sizeof(bt_bdaddr_t) * count), bt_fixed_param(count));
}

void lea_adv_api_stop_reconnect(void)
{
    bt_exec_async_3(false, lea_adv_api_event_handler, bt_fixed_param(LEA_ADV_EVENT_CANCEL_RECONNECT),
                    bt_fixed_param(NULL), bt_fixed_param(0));
}

void lea_adv_api_bonded_update(const bt_bdaddr_t *addr_list, uint8_t count)
{
    bt_exec_async_3(false, lea_adv_api_event_handler, bt_fixed_param(LEA_ADV_EVENT_BONDED_UPDATE),
                    bt_alloc_param_size(addr_list, sizeof(bt_bdaddr_t) * count), bt_fixed_param(count));
}

void lea_adv_api_enter_conenctable(bool enter, uint16_t adv_interval_ms)
{
    bt_exec_async_3(false, lea_adv_api_event_handler,
                    bt_fixed_param(enter ? LEA_ADV_EVENT_EN_CONNECTABLE : LEA_ADV_EVENT_DIS_CONNECTABLE),
                    bt_fixed_param(adv_interval_ms), bt_fixed_param(0));
}

void lea_adv_api_enter_lea_only(bool enter_lea_only)
{
    bt_exec_async_1(false, lea_adv_api_lea_only_mode_change, bt_fixed_param(enter_lea_only));
}

extern "C" bool ble_audio_preapre_advertising(ble_adv_activity_t *adv, ble_adv_mgr_state_e state, app_ble_adv_activity_func func)
{
    if (state <= BLE_ADV_STATE_PRIMARY_TWS_CONNECTED)
    {
        lea_adv_env.right_ear = true;
    }
    else
    {
        lea_adv_env.right_ear = false;
    }

    bool adv_enable = func(adv);

    if (lea_adv_activity_prepare_callback != func)
    {
        LOG_I("lea_adv_api %d is external lea adv", adv->adv_handle);

        adv->user = USER_BLE_AUDIO;
        // Internal lea adv prepare is shutdown by external lea adv
        lea_adv_env.shutdown = true;
    }

    return adv_enable;
}
