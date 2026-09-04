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
#include "bthost_logger.h"

#ifdef BLE_HOST_SUPPORT
#include "bluetooth_ble_api.h"
#include "apps.h"
#include "app_ble.h"
#include "app_a2dp.h"
#include "app_hfp.h"
#include "app_bt.h"
#include "nvrecord_ble.h"
#include "nvrecord_bt.h"
#include "bluetooth_nv_mgr.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_interface.h"
#include "factory_section.h"
#include "gap_i.h"
#include "l2cap_api.h"
#include "co_math.h"
#include "ecc_p256.h"
#ifndef BLE_ONLY_ENABLED
#include "sdp_api.h"
#endif

#if BLE_AUDIO_ENABLED
#include "gaf_service.h"
#include "aob_gaf_api.h"
#include "lea_adv_api.h"
#endif

#ifdef ISO_BEARER_SUPPORT
#include "bap_service.h"
#endif /* ISO_BEARER_SUPPORT */

#ifdef BT_SERVICE_ENABLE
#ifdef IBRT
#include "app_tws_ibrt.h"
#include "bts_tws_api.h"
#include "bts_bt_conn.h"
#endif
#include "bts_core_if.h"
#endif

#ifdef GFPS_ENABLED
#include "gfps_ble.h"
#endif

#include "bes_gap_api.h"

#include "app_utils.h"

#ifdef BLE_WIRELESS_TRANS_SRV_ENABLED
#include "ble_wireless_trans_srv.h"
#endif

#ifdef BLE_WIRELESS_TRANS_CLI_ENABLED
#include "ble_wireless_trans_cli.h"
#endif

#ifdef BLE_WIFI_SRV_ENABLED
#include "ble_wifi_srv.h"
#endif

#ifdef BLE_MESH_ENABLE
#include "bt_mesh_ble_export.h"
#endif

#ifdef BLE_LEGACY_APP_ENABLED
#include "ble_legacy_app.h"
#endif

#ifdef BLE_ROLESWITCH_ENABLED
#include "ble_rs_app.h"
#endif

#if (BLE_SEEMLESS_ENABLED)
#include "ble_seemless.h"
#endif /*BLE_SEEMLESS_ENABLED*/

#if defined(__GATT_OVER_BR_EDR__)
#include "app_btgatt.h"
#endif

#ifdef BLE_THROUGHPUT_TEST
#include "ble_throughput.h"
#endif

#ifndef PREVIEW_LERA
    #if (BLE_RAP_CLIENT_SUPPORT || BLE_RAP_SERVER_SUPPORT)
    #include "ble_ranging.h"
    #endif
#else
extern int rrsp_init(void);
#endif

#if (CFG_APP_MCUC || CFG_APP_MCUS)
#include "ble_multi_chip_updata.h"
#endif

#if defined(BLE_BATT_ENABLE)
#include "ble_batt.h"
#endif

static const gatt_attribute_t g_gatt_service_attr_list[];
static const gatt_attribute_t g_gatt_service_attr_list_without_db_hash[];

#if defined (__HOST_GEN_FULL_ECDH_KEY__)
static bool host_ecdh_keys_generated = false;
static uint8_t host_priv_key_256[ECC_SEC_KEY_256_LEN];
static uint8_t host_pub_key_256[ECC_PUB_KEY_256_LEN];
static const uint8_t *secure_debug_sec_key = NULL;
static uint8_t peer_pub_key_x_256[GAP_PUB_KEY_LEN];
static uint8_t peer_pub_key_y_256[GAP_PUB_KEY_LEN];
#endif

// GATT and GAP service and tbs and mcs
#define BLE_CACHE_CHAR_NUM_MAX          (22)
// GATT and GAP service and tbs and mcs
#define BLE_CACHE_DESC_NUM_MAX          (10)

#ifdef CFG_APP_DATAPATH_SERVER
extern uint32_t ble_datapath_save_ctx(uint8_t conidx, uint8_t *buf, uint32_t buf_len);
extern uint32_t ble_datapath_restore_ctx(uint8_t conidx, uint8_t *buf, uint32_t buf_len);
#endif /* CFG_APP_DATAPATH_SERVER */

extern void app_ble_adv_on_state_changed(uint8_t adv_hdl, bool started, uint8_t err_code);
extern bool app_ble_is_adv_registered(uint8_t adv_hdl);
extern void app_ble_adv_force_switch_by_upper(bool enable);
extern bool app_ble_adv_mgr_is_any_adv_registed(void);
extern ble_adv_activity_t *app_ble_register_normal_adv(uint8_t adv_handle, app_ble_adv_activity_func adv_activity_func);
extern void ble_adv_mgr_init(void);
extern void ble_adv_mgr_deinit(void);

static void app_ble_check_load_server_cache(const gap_conn_item_t *conn);
static void app_ble_check_load_client_cache(const gap_conn_item_t *conn, const uint8_t *hash);
static void app_ble_add_nv_ble_device(const gap_conn_item_t *conn, const gap_bond_data_t *bond);
static void app_ble_update_nv_ble_bredr_ctkd_ltk(const gap_conn_item_t *conn, const uint8_t *ltk);
static void app_ble_add_nv_ble_from_bredr_key_dist(const gap_conn_item_t *conn, const uint8_t *irk);
static void app_ble_parse_record_to_bond_device(const BleDevicePairingInfo *pair_info, gap_bond_data_t *out);
static void app_ble_gatt_server_cache(const gap_conn_item_t *conn, const gatt_server_cache_t *cache);
static void app_ble_gatt_client_cache(const gap_conn_item_t *conn, const gatt_client_cache_t *cache);
void app_ble_global_handle(ble_event_t *event, void *output);

/* DECLARATIONS */

static ble_global_t g_ble_global;

ble_global_t *ble_get_global(void)
{
    return &g_ble_global;
}

void app_ble_set_device_config(const ble_dev_cfg_t *p_cfg)
{
    char *name_val = NULL;

    if (p_cfg == NULL)
    {
        return;
    }

    ble_global_t *g = ble_get_global();
    // Name modify
    if (p_cfg->p_dev_name != NULL && p_cfg->dev_name_len != 0)
    {
        // Dynamic alloc name
        name_val = (char *)bes_bt_buf_malloc(p_cfg->dev_name_len + 1);
        // Check buf valid
        if (name_val != NULL)
        {
            memcpy(name_val, p_cfg->p_dev_name, p_cfg->dev_name_len);
            // Terminate character
            name_val[p_cfg->dev_name_len] = '\0';
            // Free previous name value
            if (g->ble_dev_name != NULL)
            {
                bes_bt_buf_free(g->ble_dev_name);
            }
            // Record in app layer
            g->ble_dev_name = name_val;
            // Record and set ptr to btdrv
            bt_set_ble_local_name(name_val);
            // Record in factory
            // factory_section_set_ble_name(name_val);
        }
    }

    // Appearance
    if (p_cfg->dev_appearance_uuid_le != 0)
    {
        app_ble_set_appearance(p_cfg->dev_appearance_uuid_le);
    }

    // Adv force switch by upper layer
    if (p_cfg->adv_force_switch_by_upper == true)
    {
        app_ble_adv_force_switch_by_upper(true);
    }

    // Upper updated BLE public address
    if (p_cfg->ble_public_addr != NULL)
    {
        gap_set_le_public_address((bt_bdaddr_t *)p_cfg->ble_public_addr);
    }

    // Upper want to disable IOS ID Key to avoid CTKD over BREDR in ios device
    if (p_cfg->disable_ios_bredr_smp_id_key == true)
    {
        g->disable_ios_bredr_smp_id_key = true;
    }
}

void app_ble_core_evt_cb_register(APP_BLE_CORE_EVENT_CALLBACK cb)
{
    ble_global_t *g = ble_get_global();
    g->ble_core_evt_cb = cb; // app_ble_core_evt_cb_p
}

void app_ble_core_register_global_handler_ind(APP_BLE_CORE_GLOBAL_HANDLER_FUNC handler)
{
    ble_global_t *g = ble_get_global();

    for (int i=0; i<BLE_MAX_CORE_EVT_CB; i++)
    {
        if (!g->ble_global_handler[i])
        {
            g->ble_global_handler[i] = handler; // app_ble_core_evt_cb_p
            return;
        }
    }

    CO_LOG_ERR_1(BT_STS_FAILED, handler);
}

void app_ble_core_unregister_global_handler_ind(APP_BLE_CORE_GLOBAL_HANDLER_FUNC handler)
{
    ble_global_t *g = ble_get_global();
    for (int i=0; i<BLE_MAX_CORE_EVT_CB; i++)
    {
        if (g->ble_global_handler[i] == handler)
        {
            g->ble_global_handler[i] = NULL; // app_ble_core_evt_cb_p
            return;
        }
    }
}

void app_ble_resolving_list_fill_callback_register(uint8_t (*resolving_list_fill_cb)(void))
{
    ble_global_t *g = ble_get_global();
    g->ble_resolving_list_fill_cb = resolving_list_fill_cb;
}

void app_ble_smp_require_modify_callback_register(void (*ble_smp_require_modify)(uint16_t, ble_smp_require_t *))
{
    ble_global_t *g = ble_get_global();
    g->ble_smp_require_modify = ble_smp_require_modify;
}

void app_ble_smp_pairing_request_callback_register(bool (*ble_smp_pairing_request)(uint16_t, const ble_bdaddr_t *, bool *))
{
    ble_global_t *g = ble_get_global();
    g->ble_smp_pairing_request = ble_smp_pairing_request;
}

void app_ble_smp_get_specifc_irk_ia_callback_register(void (*ble_get_specific_irk_ia)(uint16_t, uint8_t **, bt_bdaddr_t **))
{
    ble_global_t *g = ble_get_global();
    g->ble_get_specific_irk_ia = ble_get_specific_irk_ia;
}

void app_ble_gap_add_record_modify_callback_register(void (*ble_add_record_modify)(uint16_t, BleDevicePairingInfo *))
{
    ble_global_t *g = ble_get_global();
    g->ble_add_record_modify = ble_add_record_modify;
}

void app_ble_gap_get_specifc_record_callback_register(bool (*ble_get_specific_record)(uint16_t, const ble_bdaddr_t *, BleDevicePairingInfo *))
{
    ble_global_t *g = ble_get_global();
    g->ble_get_specific_record = ble_get_specific_record;
}

void app_ble_gen_static_random_address(const bt_bdaddr_t *in, bt_bdaddr_t *out, uint8_t seed)
{
    if (out == NULL)
    {
        return;
    }

    /**
     * A static address is a 48-bit randomly generated address and shall meet the
     * following requirements:
     *      - at least one bit of the random part of the address shall be 0
     *      - at least one bit of the random part of the address shall be 1
     *      - the two most significant bits shall be 0b11
     *
     * MSB                                              LSB
     * [1|1|---- 46-bit random part of static address ----]
     *
     * A device may choose to initialize its static address to a new value after each
     * power cycle. A device shall not change its static address value once initialized
     * until the device is power cycled. Note: If the static address of a device is
     * changed, then the address stored in peer devices will not be valid and the ability
     * to reconnect using the old address will be lost.
     *
     * The 46-bit random part is derived deterministically from the factory LE address
     * using two FNV-1a hash chains (forward and reverse byte order) so the result is
     * stable across power cycles yet differs visibly from the factory address.
     */

    const uint8_t *factory = in ? in->address : bt_get_ble_local_address();
    uint32_t h0 = 2166136261u ^ seed;
    uint32_t h1 = (2166136261u ^ 0xA5A5A5A5u) ^ ((uint32_t)seed << 8);
    int i;

    for (i = 0; i < 6; i += 1)
    {
        h0 ^= factory[i];
        h0 *= 16777619u;
        h1 ^= factory[5 - i];
        h1 *= 16777619u;
    }

    out->address[0] = (uint8_t)(h0);
    out->address[1] = (uint8_t)(h0 >> 8);
    out->address[2] = (uint8_t)(h0 >> 16);
    out->address[3] = (uint8_t)(h0 >> 24);
    out->address[4] = (uint8_t)(h1);
    out->address[5] = (uint8_t)(h1 >> 8);

    out->address[5] |= 0xC0u;

    if ((out->address[5] & 0x3Fu) == 0x00u
        && out->address[4] == 0x00u && out->address[3] == 0x00u
        && out->address[2] == 0x00u && out->address[1] == 0x00u
        && out->address[0] == 0x00u)
    {
        out->address[0] = 0x01u;
    }
    else if ((out->address[5] & 0x3Fu) == 0x3Fu
             && out->address[4] == 0xFFu && out->address[3] == 0xFFu
             && out->address[2] == 0xFFu && out->address[1] == 0xFFu
             && out->address[0] == 0xFFu)
    {
        out->address[0] = 0xFEu;
    }
}

uint8_t app_ble_own_addr_type(void)
{
    gap_config_t cfg = gap_get_config();
    bt_addr_type_t own_addr_type = BT_ADDR_TYPE_PUBLIC;

    // Check whether local use random identity address
    if (cfg.use_random_identity_address)
    {
        own_addr_type = BT_ADDR_TYPE_RANDOM;
    }

    return own_addr_type;
}

bt_addr_type_t app_ble_get_own_addr_type(bool use_rpa_gen)
{
    gap_config_t cfg = gap_get_config();
    bt_addr_type_t own_addr_type = app_ble_own_addr_type();

    CO_LOG_VBS_S_3(BT_STS_OWN_ADDRESS_TYPE, OWNT, cfg.use_random_identity_address, cfg.address_reso_support, use_rpa_gen);

    if (use_rpa_gen == true && cfg.address_reso_support)
    {
        own_addr_type = (bt_addr_type_t)(own_addr_type + 2);
    }

    return own_addr_type;
}

bool app_ble_get_peer_solved_addr(uint8_t conidx, ble_bdaddr_t* p_addr)
{
    ble_bdaddr_t peer_bdaddr;
    bt_bdaddr_t zero_bdaddr = {{0}};
    peer_bdaddr = gap_get_peer_solved_address(gap_zero_based_ble_conidx_as_hdl(conidx));
    if (memcmp(peer_bdaddr.addr, &zero_bdaddr, sizeof(bt_bdaddr_t)) == 0)
    {
        return false;
    }

    if (p_addr)
    {
        *p_addr = peer_bdaddr;
    }

    return true;
}

const char *app_ble_get_peer_device_name(uint8_t conidx)
{
    ble_global_t *g = ble_get_global();

    if (conidx < BLE_CONNECTION_MAX && g != NULL)
    {
        return g->peer_dev_name[conidx];
    }

    return NULL;
}

void app_ble_set_phy_mode(uint8_t conidx, uint8_t tx_phy_bits, uint8_t rx_phy_bits, uint8_t phy_opt)
{
    gap_phy_opt_prefer_t coded_prefer = GAP_CODED_PHY_NO_PREFER_CODING;
    if (tx_phy_bits == GAP_PHY_BIT_LE_CODED || rx_phy_bits == GAP_PHY_BIT_LE_CODED)
    {
        coded_prefer = (gap_phy_opt_prefer_t)phy_opt;
    }

    gap_set_le_conn_phy(app_ble_get_conhdl_from_conidx(conidx), tx_phy_bits, rx_phy_bits, coded_prefer);
}

ble_bdaddr_t app_get_current_ble_addr(void)
{
    return gap_local_identity_address(app_ble_own_addr_type());
}

ble_bdaddr_t app_ble_get_local_identity_addr(uint8_t conidx)
{
    ble_bdaddr_t ble_ia_addr;
    gap_conn_item_t *conn = NULL;

    conn = gap_get_conn_item(app_ble_get_conhdl_from_conidx(conidx));
    if (conn)
    {
        ble_ia_addr = gap_conn_get_current_own_address(conn);
    }
    else
    {
        ble_ia_addr = gap_local_identity_address(app_ble_own_addr_type());
    }

    return ble_ia_addr;
}

const uint8_t *app_ble_get_local_rpa_addr(uint8_t conidx)
{
    gap_conn_item_t *conn = gap_get_conn_item(app_ble_get_conhdl_from_conidx(conidx));

    if (conn)
    {
        if (conn->own_addr_type == BT_ADDR_TYPE_PUB_IA || conn->own_addr_type == BT_ADDR_TYPE_RND_IA)
        {
            return conn->own_rpa.address;
        }
        else
        {
            CO_LOG_ERR_1(BT_STS_NOT_RANDOM_STATIC_ADDRESS, conidx);
        }
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_NO_LINK, conidx);
    }

    return NULL;
}

bt_status_t app_ble_set_public_address(const bt_bdaddr_t *public_addr)
{
    return gap_set_le_public_address(public_addr);
}

bt_status_t app_ble_set_le_tx_pwr(uint16_t connhdl, int8_t tx_pwr)
{
    return gap_set_le_tx_pwr(connhdl, tx_pwr);
}

void app_ble_set_appearance(uint16_t appearance)
{
    ble_global_t *g = ble_get_global();

    g->appearance_uuid_le = appearance;
}

void app_ble_get_appearance(uint16_t* appearance)
{
    ble_global_t *g = ble_get_global();

    if (!appearance)
    {
        return;
    }

    *appearance = g->appearance_uuid_le;
}

uint16_t app_ble_get_peer_appearance(uint8_t addr_type, uint8_t* addr)
{
    uint8_t conidx = 0;
    gap_conn_item_t *conn_dev = NULL;
    ble_global_t *g = ble_get_global();

    conn_dev = gap_get_conn_by_le_address(addr_type, (bt_bdaddr_t *)addr);
    if (!conn_dev)
    {
        return 0;
    }
    conidx = gap_zero_based_conidx(conn_dev->con_idx);

    return g->peer_app_type[conidx];
}

uint16_t app_ble_get_peer_lmp_version(uint8_t conidx)
{
    ble_global_t *g = ble_get_global();

    conidx = gap_zero_based_conidx(conidx);

    if (conidx < BLE_CONNECTION_MAX && g != NULL)
    {
        return g->lmp_subversion[conidx];
    }

    return 0;
}

uint16_t app_ble_get_peer_company_id(uint8_t conidx)
{
    ble_global_t *g = ble_get_global();

    conidx = gap_zero_based_conidx(conidx);

    if (conidx < BLE_CONNECTION_MAX && g != NULL)
    {
        return g->lmp_company_id[conidx];
    }

    return 0;
}

static inline void app_ble_fake_resolving_list_item_using_self_info(void)
{
    CO_LOG_INFO_S_0(BT_STS_SET_FILTER_LIST, FRLS);
    // Always add local address into RPA list
    gap_resolving_list_add(BT_ADDR_TYPE_PUBLIC,
                           (bt_bdaddr_t *)bt_get_ble_local_address(),
                           gap_get_local_irk(), false, false);
}

bool app_ble_is_remote_dev_connected(const ble_bdaddr_t *p_addr)
{
    uint8_t conidx = 0;
    ble_bdaddr_t peer_addr = {0};
    gap_conn_item_t *conn = NULL;

    if (p_addr == NULL)
    {
        return false;
    }

    // First check acl address that use estb evt
    if (p_addr->addr_type != BT_ADDR_TYPE_PUBLIC)
    {
        conn = gap_get_conn_by_le_address((bt_addr_type_t)p_addr->addr_type,
                                          (bt_bdaddr_t *)p_addr->addr);

        return (conn != NULL);
    }
    // Second check solved addr
    for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
    {
        if (app_ble_get_peer_solved_addr(conidx, &peer_addr) &&
                (memcmp(&peer_addr, p_addr, sizeof(peer_addr)) == 0))
        {
            return true;
        }
    }

    return false;
}

uint8_t app_ble_connection_count(void)
{
    return gap_count_ble_connections();
}

bool app_is_arrive_at_max_ble_connections(void)
{
    return app_ble_connection_count() >= BLE_CONNECTION_MAX;
}

bool app_ble_is_any_connection_exist(void)
{
    return app_ble_connection_count() > 0;
}

bool app_ble_is_connection_on(uint8_t conidx)
{
    return app_ble_get_conhdl_from_conidx(conidx) != GAP_INVALID_CONN_HANDLE;
}

bool app_ble_is_any_connection_in_pairing(void)
{
    ble_global_t *g = ble_get_global();

    CO_LOG_INFO_S_0(g->smp_pairing_ongoing_bf, IPAR);

    return (g->smp_pairing_ongoing_bf != 0);
}

bool app_ble_is_dongle_connected(uint8_t *p_conidx_ret)
{
    ble_global_t *g = ble_get_global();

    if (g->dongle_connected_bf == 0)
    {
        return false;
    }

    if (p_conidx_ret != NULL)
    {
        *p_conidx_ret = co_ctz(g->dongle_connected_bf);
    }

    return true;
}

uint16_t app_ble_get_conhdl_from_conidx(uint8_t conidx)
{
    return gap_get_conn_hdl(gap_zero_based_conidx_to_ble_conidx(conidx));
}

static bool app_ble_check_device_conhdl(gap_conn_item_t *conn, void *priv)
{
    uint32_t *p_connhdl_conidx = (uint32_t *)priv;

    if (((*p_connhdl_conidx >> 16) == conn->connhdl) &&
            conn->conn_type == HCI_CONN_TYPE_LE_ACL)
    {
        *p_connhdl_conidx = gap_zero_based_conidx(conn->con_idx);
        return gap_end_loop;
    }

    return gap_continue_loop;
}

uint8_t app_ble_get_conidx_from_conhdl(uint16_t connhdl)
{
    uint32_t connhdl_conidx = (connhdl << 16) | GAP_INVALID_CONIDX;

    gap_conn_foreach(app_ble_check_device_conhdl, &connhdl_conidx);

    return (gap_zero_based_conidx(connhdl_conidx) >= BLE_CONNECTION_MAX)
           ? GAP_INVALID_CONIDX : connhdl_conidx;
}

uint8_t app_ble_get_conidx_from_addr(const ble_bdaddr_t *p_addr)
{
    uint8_t conidx = GAP_INVALID_CONIDX;
    const gap_conn_item_t *conn = NULL;
    ble_bdaddr_t ble_addr = {0};

    if (p_addr == NULL)
    {
        return GAP_INVALID_CONIDX;
    }

    // First check acl address that use estb evt
    if (p_addr->addr_type != BT_ADDR_TYPE_PUBLIC)
    {
        conn = gap_get_conn_by_le_address((bt_addr_type_t)p_addr->addr_type,
                                          (bt_bdaddr_t *)p_addr->addr);

        return (conn != NULL) ? gap_zero_based_conidx(conn->con_idx) : GAP_INVALID_CONIDX;
    }

    // Second check solved addr
    for (conidx = 0; conidx < BLE_CONNECTION_MAX; conidx++)
    {
        if (app_ble_get_peer_solved_addr(conidx, &ble_addr) &&
                (memcmp(&ble_addr, p_addr, sizeof(ble_addr)) == 0))
        {
            return conidx;
        }
    }

    return GAP_INVALID_CONIDX;
}

void app_ble_set_white_list(BLE_WHITE_LIST_USER_E user, const ble_bdaddr_t *bdaddr, uint8_t size)
{
    if (bt_defer_curr_func_3(app_ble_set_white_list, bt_fixed_param(user),
                             bt_alloc_param_size(bdaddr, size * sizeof(ble_bdaddr_t)),
                             bt_fixed_param(size)))
    {
        return;
    }

    gap_filter_list_clear();

    if (bdaddr == NULL || size == 0)
    {
        CO_LOG_INFO_S_0(BT_STS_SET_FILTER_LIST, CLFL);
        return;
    }

    CO_LOG_INFO_S_3(BT_STS_SET_FILTER_LIST, STFL, (user<<16)|size, bdaddr->addr_type,
        (bdaddr->addr[0]<<24)|(bdaddr->addr[1]<<16)|(bdaddr->addr[2]<<8)|bdaddr->addr[5]);
    gap_filter_list_add_user_item(user, bdaddr, size);
}

void app_ble_clear_white_list(BLE_WHITE_LIST_USER_E user)
{
    if (bt_defer_curr_func_1(app_ble_clear_white_list, bt_fixed_param(user)))
    {
        return;
    }

    gap_filter_list_remove_user_item(user);
}

void app_ble_clear_all_white_list(void)
{
    if (bt_defer_curr_func_0(app_ble_clear_all_white_list))
    {
        return;
    }

    gap_filter_list_clear();
}

void app_ble_add_dev_to_rpa_list_in_controller(const ble_bdaddr_t *ble_addr, const uint8_t *irk)
{
    if (bt_defer_curr_func_2(app_ble_add_dev_to_rpa_list_in_controller, bt_alloc_param(ble_addr),
                             bt_alloc_param_size(irk, 16)))
    {
        return;
    }

    gap_resolving_list_add((bt_addr_type_t)ble_addr->addr_type, (bt_bdaddr_t *)ble_addr->addr, irk, true, false);

    app_ble_refresh_adv_state_generic();
}

void app_ble_add_devices_info_to_resolving(void)
{
    if (bt_defer_curr_func_0(app_ble_add_devices_info_to_resolving))
    {
        return;
    }

    ble_global_t *g = ble_get_global();
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *dev_info = NULL;
    BleDeviceinfo *record = NULL;
    uint8_t list_limit_num = gap_resolving_list_max_size();
    ble_bdaddr_t irk_ble_addr[GAP_MAX_RESOLV_LIST_SIZE];
    uint32_t total_ble_records = 0;
    uint32_t added_irk_records = 0;
    uint32_t i = 0;

    // Clear resolving list first to trigger AdvA regenerated
    gap_resolving_list_clear(false);
    // Other app want to add resolving list
    if (g->ble_resolving_list_fill_cb != NULL)
    {
        list_limit_num -= g->ble_resolving_list_fill_cb();
    }
    // Add an fake item that peer addr is device itself, seems like bonded with itself before,
    // it makes chance to start adv with local addr filled in peer addr field, then controller
    // can search resolving list and get this fake item to generate rpa with local irk filled.
    app_ble_fake_resolving_list_item_using_self_info();
    // No enough resolving list entry for devices
    list_limit_num -= 1;

    dev_info = nv_record_blerec_get_ptr();
    // To avoid invalid nv paired dev num
    total_ble_records = CO_MIN_VALUE(dev_info->saved_list_num, BLE_RECORD_NUM);

    CO_LOG_INFO_1(total_ble_records, list_limit_num);

    for (i = 0; i < total_ble_records; i++)
    {
        record = dev_info->ble_nv + i;
        if (record->pairingInfo.bond_info_bf & CO_BIT_MASK(BONDED_WITH_IRK_DISTRIBUTED))
        {
            if (added_irk_records < list_limit_num)
            {
                irk_ble_addr[added_irk_records].addr_type = record->pairingInfo.peer_addr.addr_type;
                memcpy(irk_ble_addr[added_irk_records].addr, record->pairingInfo.peer_addr.addr, GAP_ADDR_LEN);
#if (BLE_LEGACY_APP_ENABLED)
                gap_resolving_list_add_item((bt_addr_type_t)record->pairingInfo.peer_addr.addr_type,
                                            (bt_bdaddr_t *)record->pairingInfo.peer_addr.addr, record->pairingInfo.IRK, record->pairingInfo.LOCAL_IRK, false, false);
#else
                gap_resolving_list_add((bt_addr_type_t)record->pairingInfo.peer_addr.addr_type,
                                       (bt_bdaddr_t *)record->pairingInfo.peer_addr.addr, record->pairingInfo.IRK, false, false);
#endif
                added_irk_records += 1;
            }
            else
            {
                CO_LOG_ERR_2(BT_STS_REACH_UPPER_LIMIT, total_ble_records, added_irk_records);
            }
        }
    }

    CO_LOG_INFO_3(BT_STS_RESO_LIST_ADD_ALL, total_ble_records, added_irk_records, gap_address_reso_is_enabled());

    for (i = 0; i < added_irk_records; i += 1)
    {
        gap_set_device_privacy_mode((bt_addr_type_t)irk_ble_addr[i].addr_type,
                                    (bt_bdaddr_t *)irk_ble_addr[i].addr, false, false);
    }

    app_ble_refresh_adv_state_generic();
}

void app_ble_send_security_req(uint8_t conidx)
{
    app_ble_start_authentication(conidx, NULL);
}

bt_status_t app_ble_start_authentication(uint8_t conidx, const ble_smp_require_t *p_smp_req)
{
    bt_status_t status = BT_STS_SUCCESS;
    uint16_t connhdl = 0;
    gap_conn_item_t *conn = NULL;
    ble_smp_require_t requirements = {0};
    bool is_central = false;
    BleDevicePairingInfo pair_info = {0};
    ble_global_t *g = ble_get_global();

    if (conidx >= BLE_CONNECTION_MAX)
    {
        return BT_STS_INVALID_PARM;
    }

    connhdl = app_ble_get_conhdl_from_conidx(conidx);
    conn = gap_get_conn_item(connhdl);

    if (conn == NULL)
    {
        return BT_STS_NO_LINK;
    }

    is_central = conn->conn_flag.is_central;

    // First fetch solved addr and nv record first
    if (is_central == true &&
            app_ble_get_peer_solved_addr(conidx, (ble_bdaddr_t *)&(pair_info.peer_addr)) &&
            nv_record_blerec_get_paired_dev_from_addr(&pair_info, &pair_info.peer_addr) == true)
    {
        return app_ble_enable_link_encryption(conidx, (uint8_t *)&pair_info.EDIV,
                                              pair_info.RANDOM, pair_info.LTK);
    }

    if (p_smp_req == NULL)
    {
        app_ble_get_local_smp_requirements(connhdl, &requirements);
        p_smp_req = &requirements;
    }

    if (is_central)
    {
        status = gap_send_pairing_request(connhdl, (smp_requirements_t *)p_smp_req);
    }
    else
    {
        status = gap_send_security_request(connhdl, p_smp_req->auth_req);

        if (status == BT_STS_SUCCESS)
        {
            g->smp_sec_req_ongoing_bf |= CO_BIT_MASK(conidx);
        }
    }

    return status;
}

bt_status_t app_ble_enable_link_encryption(uint8_t conidx, const uint8_t *ediv, const uint8_t *rand, const uint8_t *ltk)
{
    gap_ltk_enc_info_t enc_data = {0};
    uint16_t connhdl = app_ble_get_conhdl_from_conidx(conidx);

    if (ltk == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    if (connhdl == GAP_INVALID_CONN_HANDLE)
    {
        return BT_STS_NOT_FOUND;
    }

    if (ediv && rand)
    {
        memcpy(enc_data.ediv, ediv, sizeof(enc_data.ediv));
        memcpy(enc_data.rand, rand, sizeof(enc_data.rand));
    }

    return gap_start_enable_encryption(connhdl, &enc_data, ltk);
}

bt_status_t app_ble_send_smp_pairing_response(uint8_t conidx, const ble_smp_require_t *p_smp_req, uint8_t err_code)
{
    ble_global_t *g = ble_get_global();
    ble_smp_require_t requirements = {0};

    if (conidx >= BLE_CONNECTION_MAX)
    {
        return BT_STS_INVALID_PARM;
    }

    uint16_t connhdl = app_ble_get_conhdl_from_conidx(conidx);

    if (connhdl == GAP_INVALID_CONN_HANDLE)
    {
        return BT_STS_NOT_FOUND;
    }

    if ((g->smp_req_cfm_pending_bf & CO_BIT_MASK(conidx)) == 0)
    {
        CO_LOG_ERR_2(BT_STS_SMP_PAIRING, conidx, g->smp_req_cfm_pending_bf);
        return BT_STS_NOT_ALLOW;
    }

    if (p_smp_req == NULL)
    {
        app_ble_get_local_smp_requirements(connhdl, &requirements);
        p_smp_req = &requirements;
    }

    if (err_code)
    {
        // Clear pairing ongoing bit
        g->smp_pairing_ongoing_bf &= ~CO_BIT_MASK(conidx);
    }

    g->smp_req_cfm_pending_bf &= ~CO_BIT_MASK(conidx);

    return gap_reply_peer_pairing_request(connhdl, (smp_requirements_t *)p_smp_req, err_code);
}

bt_status_t app_ble_smp_pairing_confirm(uint16_t connhdl, bool accept)
{
    uint8_t conidx = app_ble_get_conidx_from_conhdl(connhdl);

    if (accept == false)
    {
        app_ble_send_smp_pairing_response(conidx, NULL, SMP_ERROR_PAIRING_NOT_SUPPORT);
        gap_terminate_connection(connhdl, BT_LL_ERR_PAIRING_NOT_ALLOWED);
    }
    else
    {
        return app_ble_send_smp_pairing_response(conidx, NULL, 0);
    }

    return BT_STS_SUCCESS;
}

bt_status_t app_ble_send_user_input_data_confirm(uint8_t conidx, ble_smp_input_type_e type,
                                                 const ble_smp_user_input_t *p_input)
{
    uint16_t status = BT_STS_NOT_SUPPORT;

    if (conidx >= BLE_CONNECTION_MAX || type >= BLE_SMP_USER_INPUT_TYPE_MAX || p_input == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    uint16_t connhdl = app_ble_get_conhdl_from_conidx(conidx);

    if (connhdl == GAP_INVALID_CONN_HANDLE)
    {
        return BT_STS_NOT_FOUND;
    }

    switch (type)
    {
        case BLE_SMP_USER_NC_CMP_CONFIRM:
        {
            status = gap_input_numeric_confirm(connhdl, NULL, p_input->user_confirmed);
        }
        break;
        case BLE_SMP_USER_PASSKEY_ENTRY:
        {
            status = gap_input_6_digit_passkey(connhdl, NULL, p_input->passkey_6_digit);
        }
        break;
        case BLE_SMP_USER_OOB_TERM_KEY:
        {
            status = gap_input_oob_legacy_tk(connhdl, NULL, p_input->oob_term_key);
        }
        break;
        case BLE_SMP_USER_OOB_DATA_LOCAL:
        {
            status = gap_input_local_oob_auth_data(connhdl, NULL,
                                                   (gap_smp_oob_auth_data_t *)&(p_input->oob_auth_data));
        }
        break;
        case BLE_SMP_USER_OOB_DATA_PEER:
        {
            status = gap_input_peer_oob_auth_data(connhdl, NULL,
                                                  (gap_smp_oob_auth_data_t *)&(p_input->oob_auth_data));
        }
        break;
        case BLE_SMP_USER_LONG_TERM_KEY:
        {
            status = gap_reply_peer_ltk_request(connhdl, p_input->ltk_cfm_value.ltk_exist == false,
                                                p_input->ltk_cfm_value.ltk, GAP_KEY_TYPE_LTK);
        }
        break;
        case BLE_SMP_USER_IA_IRK_INFO:
        {
            status = gap_reply_pairing_keys_request(connhdl, &(p_input->ia_irk_cfm.identity_addr),
                                                    p_input->ia_irk_cfm.irk, gap_get_local_csrk());
        }
        break;
        default:
            break;
    }

    return status;
}

void app_ble_set_local_irk(const uint8_t *p_irk)
{
    if (p_irk != NULL)
    {
        gap_set_local_irk(p_irk);
    }
}

void app_ble_get_local_irk(uint8_t *p_irk)
{
    if (p_irk != NULL)
    {
        memcpy(p_irk, gap_get_local_irk(), GAP_KEY_LEN);
    }
}

void app_ble_get_peer_irk_by_addr(const ble_bdaddr_t *addr, uint8_t *p_irk)
{
    if (addr && p_irk)
    {
        nv_record_blerec_get_irk_from_addr((uint8_t *)addr, p_irk);
    }
}

bool app_ble_check_device_master_role(void)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
#if defined(FREEMAN_ENABLED_STERO)
    return true;
#else
    if (bts_core_is_freeman_mode())
    {
        return true;
    }
    return (!bts_ui_role_is_slave());
#endif
#else
    return true;
#endif
}

bool app_ble_check_ibrt_allow_adv(BLE_ADV_USER_E user)
{
#if defined(BT_SVC_MODULE_IBRT_ENABLED)
    if (!bts_tws_if_get_init_done_state())
    {
        return false;
    }

#if defined(APP_SOUND_ENABLE)
    return true;
#endif

#if defined(FREEMAN_ENABLED_STERO)
    return true;
#else

    if (bts_core_is_freeman_mode())
    {
        return true;
    }
    return (!bts_ui_role_is_slave());
#endif

#endif

    return true;
}

static bool app_ble_update_timing_if_needed(const ble_conn_timing_t *timing, uint32_t min_intvl_ms,
                                            uint32_t max_intvl_ms, uint32_t supv_timeout_ms,
                                            uint8_t  peripheral_latency)
{
    bool need_update = true;

    uint16_t min_intvl_1_25 = (uint16_t)(min_intvl_ms * 4 / 5);
    uint16_t max_intvl_1_25 = (uint16_t)(max_intvl_ms * 4 / 5);

    uint16_t current = timing->conn_interval_1_25ms;

    do
    {
        if (current < min_intvl_1_25)
        {
            break;
        }
        else if (current > max_intvl_1_25)
        {
            break;
        }

        if (timing->peripheral_latency != peripheral_latency)
        {
            break;
        }

        if (timing->superv_timeout_ms != supv_timeout_ms)
        {
            break;
        }

        need_update = false;
    } while (0);

    return need_update;
}

uint16_t app_ble_update_conn_param(uint8_t conidx, uint32_t min_intvl_ms, uint32_t max_intvl_ms,
                                   uint32_t supv_timeout_ms, uint8_t peripheral_latency)
{
    gap_update_params_t param = {0};
    ble_conn_timing_t timing = app_ble_get_connection_curr_timing(conidx);

    if (app_ble_update_timing_if_needed(&timing, max_intvl_ms, max_intvl_ms,
                                        supv_timeout_ms, peripheral_latency) == false)
    {
        return BT_STS_ALREADY_DONE_OR_ERROR;
    }

    param.conn_interval_min_1_25ms = (min_intvl_ms * 100) / 125; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    param.conn_interval_max_1_25ms = (min_intvl_ms * 100) / 125; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    param.max_peripheral_latency = peripheral_latency;
    param.superv_timeout_10ms = supv_timeout_ms / 10;

    return gap_update_le_conn_parameters(gap_zero_based_ble_conidx_as_hdl(conidx), &param);
}

static void app_ble_conn_param_update_req(gap_conn_update_req_t *update_req)
{
    bool accept = true;
    gap_accept_params_t accept_rsp = update_req->params_req;

    /// the phone Sony x1 may update very large rang connection interval, eg.250ms-1.2s
    /// cause controller send ATT write req rsp late 1s, the mobile ATT proc block
    /// bug:6160826104
    if (BLE_CONN_MAX_INTERVAL < accept_rsp.conn_interval_min_1_25ms)
    {
        accept_rsp.conn_interval_min_1_25ms = BLE_CONN_MAX_INTERVAL;
    }

    if (BLE_CONN_MAX_INTERVAL < accept_rsp.conn_interval_max_1_25ms)
    {
        accept_rsp.conn_interval_max_1_25ms = BLE_CONN_MAX_INTERVAL;
    }

    ble_event_t cb_event = {0};

    cb_event.evt_type = BLE_CONN_PARAM_UPDATE_REQ_EVENT;
    cb_event.p.conn_param_update_req_handled.conidx = gap_zero_based_conidx(update_req->con_idx);
    cb_event.p.conn_param_update_req_handled.intv_min = accept_rsp.conn_interval_min_1_25ms;
    cb_event.p.conn_param_update_req_handled.intv_max = accept_rsp.conn_interval_max_1_25ms;
    cb_event.p.conn_param_update_req_handled.latency = accept_rsp.max_peripheral_latency;
    cb_event.p.conn_param_update_req_handled.time_out = accept_rsp.superv_timeout_10ms;

    app_ble_global_handle(&cb_event, &accept);

    CO_LOG_INFO_0(accept);

    accept = accept && ble_con_param_mgr_on_peer_upd_req(update_req->connhdl, update_req->con_idx,
                                                         accept_rsp.conn_interval_min_1_25ms,
                                                         accept_rsp.conn_interval_max_1_25ms);

    gap_accept_le_conn_parameters(update_req->connhdl, &accept_rsp, accept);
}

static void app_ble_conn_param_update_cmpl(gap_conn_item_t *conn, uint16_t err_code)
{
    ble_event_t cb_event;

    if (err_code == BT_STS_SUCCESS)
    {
        cb_event.evt_type = BLE_CONN_PARAM_UPDATE_SUCCESSFUL_EVENT;
        cb_event.p.conn_param_update_successful_handled.conidx = gap_zero_based_conidx(conn->con_idx);
        cb_event.p.conn_param_update_successful_handled.con_interval = conn->timing.conn_interval_1_25ms;
        cb_event.p.conn_param_update_successful_handled.con_latency = conn->timing.peripheral_latency;
        cb_event.p.conn_param_update_successful_handled.sup_to = conn->timing.superv_timeout_10ms;
        app_ble_global_handle(&cb_event, NULL);
    }
    else
    {
        cb_event.evt_type = BLE_CONN_PARAM_UPDATE_FAILED_EVENT;
        cb_event.p.conn_param_update_failed_handled.conidx = gap_zero_based_conidx(conn->con_idx);
        cb_event.p.conn_param_update_failed_handled.err_code = err_code;
        app_ble_global_handle(&cb_event, NULL);
    }

    ble_con_param_mgr_on_upd_complete(conn->connhdl, err_code);
}

void app_ble_global_handle(ble_event_t *event, void *output)
{
    ble_global_t *g = ble_get_global();

    if (g->ble_core_evt_cb)
    {
        g->ble_core_evt_cb(event);
    }

    for (int i=0; i<BLE_MAX_CORE_EVT_CB; i++)
    {
        if (g->ble_global_handler[i])
        {
            g->ble_global_handler[i](event, output);
        }
    }
}

static void app_ble_stack_ready(void)
{
    CO_LOG_INFO_S_0(BT_STS_GLOBAL_STATUS, STKR);

    gap_set_send_sec_error_rsp_directly(true);

    gap_set_report_sec_error_directly(true);

    bt_host_ready(STACK_READY_BLE);

    app_ble_custom_init();

#ifdef BLE_MESH_ENABLE
    app_ble_mesh_init();
#endif

#if BLE_AUDIO_ENABLED
    bthost_cfg_t *bt_host_cfg = bt_host_get_cfg();

    if (bt_host_cfg->le_audio_enabled == true)
#elif defined (ISO_BEARER_SUPPORT)
    if (true)
#else
    if (false)
#endif
    {
        gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_CIS_HOST_SUPPORT, true);
#if (DSA_LE_SUPPORT)
        gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_ISO_PARAM_UPD_HOST_SUPP, true);
        gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_IPU_TL_CHANGE_HOST_SUPP, true);
#endif /* DSA_LE_SUPPORT */
    }

#if (SCI_LE_SUPPORT)
    gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_SCI_HOST_SUPP, true);
#endif /* SCI_LE_SUPPORT */

#if BLE_GAP_CS_SUPPORT
    gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_CS_HOST_SUPPORT, true);
#endif

#ifdef AOB_LOW_LATENCY_MODE
    gap_write_le_suggested_default_data_length(0x28, HCI_LE_LL_DATA_PDU_TX_MAX_TIME_US_MAX, 0);
#else
    // Default Max TX time us set to a value that not support coded phy
    gap_write_le_suggested_default_data_length(HCI_LE_LL_DATA_PDU_TX_MAX_OCTETS_MAX,
                                               HCI_LE_LL_DATA_PDU_NO_CODED_TX_MAX_TIME_US_MAX, 0);
#endif

#if !defined (SASS_ENABLED)
    gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_CONN_SUBRAT_HOST_SUPP, true);
#endif

#if (HDT_LE_SUPPORT)
    gap_set_le_host_feature_support(GAP_HOST_FEAT_BIT_OP_ENC_HOST_SUPP, true);
#endif

    app_ble_ready_and_init_done();
}

static void app_ble_reply_peer_ltk_request(gap_conn_item_t *conn, uint16_t ediv)
{
    ble_bdaddr_t ble_addr = {0};
    uint8_t ltk[GAP_KEY_LEN] = {0};
    bool positive_reply = false;
    // First fetch solved addr
    positive_reply = app_ble_get_peer_solved_addr(gap_zero_based_conidx(conn->con_idx), &ble_addr);
#ifdef FINDMY_ENABLED
    positive_reply &= nv_record_ble_record_find_ltk_with_adv_handle(ble_addr.addr, ltk, ediv, conn->adv_handle);
#else
    positive_reply &= nv_record_ble_record_find_ltk(ble_addr.addr, ltk, ediv);
#endif
    // Just thread call to validate async call works well
    bt_exec_async_4(true, gap_reply_peer_ltk_request, bt_fixed_param(conn->connhdl),
                    bt_fixed_param(positive_reply == false),
                    bt_alloc_param_size(ltk, GAP_KEY_LEN),
                    bt_fixed_param(GAP_KEY_TYPE_LTK));
}

static bool app_ble_get_nv_ble_bond_by_addr(uint16_t connhdl, const ble_bdaddr_t *peer_ia, gap_bond_data_t *out)
{
    ble_global_t *g = ble_get_global();
    BleDevicePairingInfo pair_info = {0};
    bool found = false;
    BLE_ADDR_INFO_T *peer_le_addr = (BLE_ADDR_INFO_T *)peer_ia;

    if (g->ble_get_specific_record != NULL)
    {
        found = g->ble_get_specific_record(connhdl, peer_ia, &pair_info);
    }
    else
    {
        found = nv_record_blerec_get_paired_dev_from_addr(&pair_info, peer_le_addr);
    }

    if (found == true && out)
    {
        app_ble_parse_record_to_bond_device(&pair_info, out);
    }

    return found;
}

static void app_ble_continue_recv_peer_ltk_req(void *priv, const gap_resolving_item_t *resolved)
{
    uint16_t connhdl = (uint16_t)((uint32_t)priv & 0xFFFF);
    uint16_t ediv = (uint16_t)(((uint32_t)priv & 0xFFFF0000) >> 16);
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);
    const ble_bdaddr_t *pa = NULL;
    gap_bond_data_t sec_info;

    /// TODO:connection may changed during resolving proc
    if (conn == NULL || resolved == NULL)
    {
        CO_LOG_ERR_2(BT_STS_RESOLVE_RPA_FAILED, connhdl, resolved);
        gap_reply_peer_ltk_request(connhdl, true, NULL, 0);
        return;
    }

    pa = &resolved->peer_ia;

    CO_LOG_INFO_0((pa->addr[0]<<24)|(pa->addr[2]<<16)|(pa->addr[3]<<8)|pa->addr[5]);

    if (app_ble_get_nv_ble_bond_by_addr(connhdl, pa, &sec_info) == true)
    {
        // Update to new record
        gap_ble_security_info_update(conn->connhdl, &sec_info);
    }

    app_ble_reply_peer_ltk_request(conn, ediv);
}

static void app_ble_ltk_request_recv_handler(struct gap_conn_item_t *conn, const uint8_t *p_ediv)
{
    uint16_t ediv = CO_COMBINE_UINT16_LE(p_ediv);
    uint32_t ediv_connhdl = (conn->connhdl | (ediv << 16));
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *dev_info = nv_record_blerec_get_ptr();
    BleDeviceinfo *record = NULL;
    uint32_t total_ble_records = CO_MIN_VALUE(dev_info->saved_list_num, BLE_RECORD_NUM);
    uint32_t added_irk_records = 0;
    uint32_t i = 0;
    gap_resolving_item_t *resolving_list = NULL;

    // RPA need resolve using irk
    if (conn->peer_type != BT_ADDR_TYPE_RANDOM || total_ble_records == 0)
    {
        app_ble_reply_peer_ltk_request(conn, ediv);
        return;
    }

    resolving_list = (gap_resolving_item_t *)bes_bt_buf_malloc(total_ble_records * sizeof(gap_resolving_item_t));

    if (resolving_list == NULL)
    {
        gap_reply_peer_ltk_request(conn->connhdl, true, NULL, 0);
        return;
    }

    for (i = 0; i < total_ble_records; i++)
    {
        record = dev_info->ble_nv + i;
        // Check whether irk is ditributed
        if (record->pairingInfo.bond_info_bf & CO_BIT_MASK(BONDED_WITH_IRK_DISTRIBUTED))
        {
            memcpy(resolving_list[added_irk_records].peer_irk,
                   record->pairingInfo.IRK, GAP_KEY_LEN);
            memcpy(&(resolving_list[added_irk_records].peer_ia),
                   &(record->pairingInfo.peer_addr), sizeof(ble_bdaddr_t));
            added_irk_records += 1;
        }
    }

    if (gap_resolve_rpa(&conn->peer_addr, added_irk_records, resolving_list,
                        app_ble_continue_recv_peer_ltk_req, (void *)ediv_connhdl) != BT_STS_PENDING)
    {
        gap_reply_peer_ltk_request(conn->connhdl, true, NULL, 0);
    }

    bes_bt_buf_free(resolving_list);
    return;
}

#if defined (__HOST_GEN_FULL_ECDH_KEY__)
static void app_ble_pubkey_request_recv_handler(struct gap_conn_item_t *conn)
{
    const uint8_t *p_pub_key_256 = host_pub_key_256;

    if (host_ecdh_keys_generated == false)
    {
        p_pub_key_256 = NULL;
    }

    gap_input_host_generated_pubkey(conn->connhdl, NULL, p_pub_key_256, ECC_PUB_KEY_256_LEN);
}

static void app_ble_gap_local_ecdh_gen_dhkey_req(uint16_t connhdl)
{
    if (app_bt_is_besbt_thread())
    {
        ASSERT(0, "DHkey Generatation is not supported in BT thread");
    }

    const uint8_t *p_dh_key_256 = NULL;
    uint8_t dh_key_256[ECC_DH_KEY_LEN] = {0};
    const uint8_t *p_host_priv_key_256 = NULL;

    if (host_ecdh_keys_generated == true)
    {
        ecc_p256_gen_dh_key(host_priv_key_256, host_pub_key_256,
                            (host_pub_key_256 + ECC_PUB_KEY_256_LEN / 2), dh_key_256);

        p_dh_key_256 = dh_key_256;

        if (secure_debug_sec_key != NULL)
        {
            p_host_priv_key_256 = secure_debug_sec_key;
        }
        else
        {
            p_host_priv_key_256 = host_priv_key_256;
        }

        ecc_p256_gen_dh_key(p_host_priv_key_256, peer_pub_key_x_256,
                            peer_pub_key_y_256, dh_key_256);
        secure_debug_sec_key = NULL;
    }

    gap_input_host_generated_dhkey(connhdl, NULL, p_dh_key_256, ECC_DH_KEY_LEN);
}

static void app_ble_dhkey_request_recv_handler(struct gap_conn_item_t *conn, const gap_ecdh_gen_dhkey_t *p_dhkey_req)
{
    secure_debug_sec_key = p_dhkey_req->local_dbg_sec_key;
    memcpy(peer_pub_key_x_256, p_dhkey_req->peer_pub_key_x, GAP_PUB_KEY_LEN);
    memcpy(peer_pub_key_y_256, p_dhkey_req->peer_pub_key_y, GAP_PUB_KEY_LEN);

    app_bt_call_func_in_app_thread(conn->connhdl, 0, 0, 0, (uint32_t)app_ble_gap_local_ecdh_gen_dhkey_req);
}
#endif

bt_status_t app_ble_gap_local_ecdh_public_key_set(const uint8_t *p_sec_key_256, const uint8_t *p_pub_key_256)
{
#if defined (__HOST_GEN_FULL_ECDH_KEY__)
    if (p_pub_key_256 == NULL && host_ecdh_keys_generated == false)
    {
        ecc_gen_new_public_key_256(host_priv_key_256, host_pub_key_256);
    }

    if (p_sec_key_256 != NULL && p_pub_key_256 != NULL)
    {
        host_ecdh_keys_generated = true;
        memcpy(host_priv_key_256, p_sec_key_256, sizeof(host_priv_key_256));
        memcpy(host_pub_key_256, p_pub_key_256, sizeof(host_pub_key_256));
    }

    if (p_pub_key_256 == NULL)
    {
        p_pub_key_256 = host_pub_key_256;
    }

    return BT_STS_SUCCESS;
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

static void app_ble_smp_pairing_user_data_handler(gap_user_confirm_t *confirm)
{
    ble_event_t cb_event;
    bool need_auto_cfm = true;
    uint8_t conidx = gap_zero_based_conidx(confirm->con_idx);

    if (confirm->type == GAP_USER_NUMERIC_CONFIRM)
    {
        cb_event.evt_type = BLE_CONNECT_NC_EXCH_EVENT;
        cb_event.p.connect_nc_exch_handled.conidx = conidx;
        cb_event.p.connect_nc_exch_handled.connhdl = confirm->connhdl;
        cb_event.p.connect_nc_exch_handled.confirm_value = confirm->data.numeric_confirm_value;
        cb_event.p.connect_nc_exch_handled.peer_addr.addr_type = confirm->peer_type;
        memcpy(cb_event.p.connect_nc_exch_handled.peer_addr.addr,
                confirm->peer_addr.address, sizeof(confirm->peer_addr));
        app_ble_global_handle(&cb_event, &need_auto_cfm);

        if (need_auto_cfm == true)
        {
            gap_input_numeric_confirm(confirm->connhdl, NULL, true);
        }
    }
    else if (confirm->type == GAP_USER_INPUT_6_DIGIT_PASSKEY ||
                confirm->type == GAP_USER_DISPLAY_6_DIGIT_PASSKEY)
    {
        cb_event.evt_type = confirm->type == GAP_USER_INPUT_6_DIGIT_PASSKEY ?
                            BLE_PASSKEY_REQUEST_EVENT : BLE_PASSKEY_DISPLAY_EVENT;
        cb_event.p.smp_passkey_request.conidx = conidx;
        cb_event.p.smp_passkey_request.connhdl = confirm->connhdl;
        cb_event.p.smp_passkey_request.peer_addr.addr_type = confirm->peer_type;
        memcpy(cb_event.p.connect_nc_exch_handled.peer_addr.addr,
                confirm->peer_addr.address, sizeof(confirm->peer_addr));
        cb_event.p.smp_passkey_request.passkey_display = confirm->data.display_passkey;
        app_ble_global_handle(&cb_event, NULL);
    }
}

void app_ble_enable_and_start_adv(void)
{
    ble_core_enable_stub_adv();
}

void app_ble_ready_and_init_done()
{
    uint8_t zero_irk[GAP_KEY_LEN] = {0};
    uint8_t zero_csrk[GAP_KEY_LEN] = {0};
    bt_bdaddr_t le_static_addr = {0};
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *dev_info = nv_record_blerec_get_ptr();
    gap_config_t cfg = gap_get_config();
    const uint8_t *p_local_irk = gap_get_local_irk();

    CO_LOG_INFO_S_1(BT_STS_GLOBAL_STATUS, INTD, (sizeof(gatt_client_cache_t)<<16) |
#if BLE_AUDIO_ENABLED || defined(KEEP_BLE_AUDIO_IN_NV_RECORD)
                    sizeof(GATTC_SRV_ATTR_t)
#else
                    0x0000
#endif
                   );

    // If local irk specifc by upper set is zero, use default
    if (memcmp(p_local_irk, zero_irk, sizeof(zero_irk)) == 0)
    {
        if (dev_info != NULL)
        {
            gap_set_local_irk(dev_info->self_info.ble_irk);
        }
    }

    // If local csrk specifc by upper set is zero, use default
    if (memcmp(gap_get_local_csrk(), zero_csrk, sizeof(zero_csrk)) == 0)
    {
        if (dev_info != NULL)
        {
            gap_set_local_csrk(dev_info->self_info.ble_csrk);
        }
    }

    app_ble_add_devices_info_to_resolving();

    gap_address_resolution_enable(true);

    gap_use_aes_encrypt_by_host_enable(false);

    // If random indentity address, rpa is not need to be generated
    if (cfg.use_random_identity_address == false)
    {
        gap_generate_local_host_rpa(p_local_irk, NULL);
    }
    else
    {
        app_ble_gen_static_random_address(NULL, &le_static_addr, 0);
        gap_set_le_random_address(&le_static_addr);
    }

#if (BLE_SEEMLESS_ENABLED)
    bt_bdaddr_t test_addr = *gap_hci_bt_address();
    uint8_t test_irk[GAP_KEY_LEN] = {0};
    test_addr.address[5] = 0xFF;
    memcpy(test_irk, test_addr.address, sizeof(test_addr.address));
    /// Shall not using irk or ia that is same as nv section write for LEA using
    ble_seemless_init(&test_addr, test_irk);
#endif
}

#if !defined(BLE_ONLY_ENABLED)
static void app_ble_bt_sec_info_update_request(uint16_t connhdl, const bt_bdaddr_t *bd_addr)
{
    nvrec_btdevicerecord *record = NULL;

    if (!nv_record_btdevicerecord_find(bd_addr, &record))
    {
        gap_bredr_security_info_update(connhdl, record->record.linkKey,
                                       record->record.keyType);
    }
}
#endif

static void app_ble_get_local_specific_irk_ia(const gap_conn_item_t *conn, uint8_t *irk, ble_bdaddr_t *ia)
{
    ble_global_t *g = ble_get_global();
    uint8_t *p_irk_specific = NULL;
    const bt_bdaddr_t *p_ia_specific = NULL;
    gap_config_t cfg = gap_get_config();
    uint8_t addr_type = BT_ADDR_TYPE_PUBLIC;

    if (irk)
    {
        if (conn != NULL && g->ble_get_specific_irk_ia != NULL)
        {
            g->ble_get_specific_irk_ia(conn->connhdl, &p_irk_specific, NULL);
        }

        memcpy(irk, p_irk_specific != NULL ? p_irk_specific : gap_get_local_irk(), GAP_KEY_LEN);
    }

    if (ia && conn)
    {
        if (cfg.use_random_identity_address)
        {
            addr_type = BT_ADDR_TYPE_RANDOM;
            p_ia_specific = gap_random_identity_address();
        }
#if !defined(CTKD_ENABLE)
        else if (conn->conn_type == HCI_CONN_TYPE_LE_ACL)
        {
            p_ia_specific = gap_hci_le_address();
        }
#endif
        else
        {
            p_ia_specific = gap_hci_bt_address();
        }

        if (g->ble_get_specific_irk_ia != NULL)
        {
            g->ble_get_specific_irk_ia(conn->connhdl, NULL, (bt_bdaddr_t **)&p_ia_specific);
        }

        if (p_ia_specific != NULL)
        {
            ia->addr_type = addr_type;
            memcpy(ia->addr, p_ia_specific, sizeof(ia->addr));
        }
    }
}

static void app_ble_smp_keys_distribute_request(const gap_conn_item_t *conn)
{
    uint8_t irk[GAP_KEY_LEN] = {0};
    ble_bdaddr_t ia = {0};
    ble_event_t cb_event;
    bool need_auto_cfm = true;

    cb_event.evt_type = BLE_SMP_IA_IRK_INFO_REQ_EVENT;
    cb_event.p.smp_ia_irk_request.conidx = gap_zero_based_conidx(conn->con_idx);
    cb_event.p.smp_ia_irk_request.connhdl = conn->connhdl;
    cb_event.p.smp_ia_irk_request.peer_addr.addr_type = (conn->peer_type & 0x01);
    memcpy(cb_event.p.smp_ia_irk_request.peer_addr.addr, conn->peer_addr.address, sizeof(bt_bdaddr_t));

    app_ble_global_handle(&cb_event, &need_auto_cfm);

    if (need_auto_cfm == false)
    {
        return;
    }

    app_ble_get_local_specific_irk_ia(conn, irk, &ia);

    gap_reply_pairing_keys_request(conn->connhdl, &ia, irk, gap_get_local_csrk());
}

#if !defined(BLE_ONLY_ENABLED)
static void app_ble_recv_bredr_smp_pairing_request(gap_recv_bredr_smp_req_t *p)
{
    ble_global_t *g = ble_get_global();

    if (p->pdu_type != GAP_PAIRING_PDU_REQUEST)
    {
        return;
    }

    smp_requirements_t rsp_requirements = gap_get_local_smp_requirements(p->conn, NULL);

    if (g->disable_ios_bredr_smp_id_key == true && app_bt_check_is_ios_device(&(p->peer_addr)))
    {
        CO_LOG_INFO_S_1(BT_STS_PEER_IDENTITY, NOID, p->connhdl);

        rsp_requirements.init_key_dist &= ~GAP_KDIST_IDKEY;
        rsp_requirements.resp_key_dist &= ~GAP_KDIST_IDKEY;
    }

    gap_reply_peer_pairing_request(p->connhdl, &rsp_requirements, 0);
}
#endif /* BLE_ONLY_ENABLED */

static void app_ble_recv_local_all_features(const gap_le_all_feat_pages_t *p_all_feat)
{
    uint32_t le_feat_page_1_0 = *(uint32_t *)&(p_all_feat->le_features[8]);

    if (le_feat_page_1_0 & GAP_LL_EXT_FEAT_HDT_SUPP)
    {
#ifdef AOB_LOW_LATENCY_MODE
        gap_write_le_suggested_default_data_length(0x28, HCI_LE_LL_DATA_PDU_TX_MAX_TIME_US_MAX, 1);
#else
        // Default Max TX time us set to a value that not support coded phy
        gap_write_le_suggested_default_data_length(HCI_LE_LL_HDT_DATA_PDU_TX_MAX_OCTETS_MAX,
                                                   HCI_LE_LL_DATA_PDU_NO_CODED_TX_MAX_TIME_US_MAX, 1);
#endif
    }
}

static int app_ble_recv_stack_global_event(uintptr_t priv, gap_global_event_t event, gap_global_event_param_t param)
{
    ble_event_t cb_event;

    switch (event)
    {
        case GAP_EVENT_RECV_STACK_READY:
        {
            app_ble_stack_ready();
            break;
        }
        case GAP_EVENT_REFRESH_ADVERTISING:
        {
            CO_LOG_INFO_S_1(BT_STS_REFRESH_ADV, RFSH, event);
            app_ble_refresh_adv_state_generic();
            break;
        }
        case GAP_EVENT_RECV_TX_POWER_LEVEL:
        {
            gap_le_tx_power_param_t *tx_power = param.tx_power;
            if (tx_power->type == GAP_LE_ADV_TX_POWER_LEVEL)
            {
                CO_LOG_INFO_S_2(BT_STS_GLOBAL_STATUS, ADPW,
                                tx_power->u.adv.adv_handle, tx_power->u.adv.curr_tx_power);
            }
            else
            {
                CO_LOG_INFO_S_2(BT_STS_GLOBAL_STATUS, PWRG,
                                tx_power->u.range.min_tx_power, tx_power->u.range.max_tx_power);
            }
            break;
        }
        case GAP_EVENT_RECV_DERIVED_BLE_LTK:
        {
            gap_recv_derived_ltk_t *p = param.recv_derived_ltk;

            CO_LOG_INFO_S_1(BT_STS_GLOBAL_STATUS, RLTK, p->ltk_generated_but_still_wait_peer_kdist);

            if (p->ltk_generated_but_still_wait_peer_kdist)
            {
                break;
            }

            app_sysfreq_req(APP_SYSFREQ_USER_SMP_PAIRING, APP_SYSFREQ_32K);

            app_ble_update_nv_ble_bredr_ctkd_ltk(p->bredr_conn, p->ltk);

            cb_event.evt_type = BLE_SMP_CTKD_KEY_DERIVED_EVENT;
            cb_event.p.ctkd_key_derived.is_linkkey = false;
            cb_event.p.ctkd_key_derived.peer_type = p->peer_type;
            cb_event.p.ctkd_key_derived.peer_addr = p->peer_addr;
            cb_event.p.ctkd_key_derived.enc_key_size = GAP_KEY_LEN;
            memcpy(cb_event.p.ctkd_key_derived.enc_key, p->ltk, GAP_KEY_LEN);
            app_ble_global_handle(&cb_event, NULL);

#if (BLE_AUDIO_ENABLED == 0)
            app_ble_enable_and_start_adv();
#endif

            break;
        }
        case GAP_EVENT_GATT_OVER_BREDR_STATE:
        {
#if !defined(BLE_ONLY_ENABLED) && defined(__GATT_OVER_BR_EDR__)
            gap_btgatt_prf_state_t *p = param.btgatt_prf_state;
            app_btgatt_report_prf_state(p->con_idx, &p->peer_addr, p->prf_is_connected, p->reason);
#endif
            break;
        }
        case GAP_EVENT_BREDR_SEC_INFO_REQ:
        {
#if !defined(BLE_ONLY_ENABLED)
            gap_bt_sec_info_req_t *p = param.bt_sec_info_req;
            app_ble_bt_sec_info_update_request(p->connhdl, &(p->peer_addr));
#endif
            break;
        }
        case GAP_EVENT_SMP_KEY_DISTRIBUTE_REQ:
        {
            gap_smp_key_dist_req_t *p = param.smp_key_dist_req;
            app_ble_smp_keys_distribute_request(p->conn);
            break;
        }
        case GAP_EVENT_LOC_CONTROLER_FEATURES:
        {
            gap_controller_feats_t *p = param.controller_feats;

            if (p->err_code)
            {
                break;
            }

            if (p->type == GAP_FEAT_TYPE_LOCAL_FEAT_PAGE_0)
            {
                CO_LOG_INFO_S_2(BT_STS_READ_LE_FEATURE, LFET, p->feats->le_feat_page_0.le_features[0],
                                p->feats->le_feat_page_0.le_features[1]);
            }
            else if (p->type == GAP_FEAT_TYPE_LOCAL_ALL_FEAT_PAGES)
            {
                CO_LOG_INFO_S_2(BT_STS_READ_LE_FEATURE, ALSF, p->feats->le_all_feat_pages.max_valid_pages,
                                *(uint32_t *)&(p->feats->le_all_feat_pages.le_features[8]));
                app_ble_recv_local_all_features(&(p->feats->le_all_feat_pages));
            }
            break;
        }
        case GAP_EVENT_HOST_RPA_GENERATED:
        {
            gap_host_rpa_generated_t *p = param.rpa_generated;
            gap_set_le_random_address(p->p_host_rpa);
            break;
        }
        case GAP_EVENT_RECV_BREDR_KEY_DIST:
        {
            gap_recv_bredr_key_dist_t *p = param.recv_bredr_key_dist;

            CO_LOG_INFO_S_1(BT_STS_GLOBAL_STATUS, KEYD, p->key_type);

            if (p->key_type == GAP_RECV_PEER_IRK_IDENTITY)
            {
                app_ble_add_nv_ble_from_bredr_key_dist(p->bredr_conn, p->recv_key);
                app_ble_add_devices_info_to_resolving();
            }

            break;
        }
        case GAP_EVENT_RECV_BREDR_SMP_REQUEST:
        {
#if !defined(BLE_ONLY_ENABLED)
            gap_recv_bredr_smp_req_t *p = param.recv_bredr_smp_req;

            CO_LOG_INFO_S_1(BT_STS_SMP_AUTHENCIATION, PARQ, (p->connhdl << 8 | p->pdu_type));

            app_ble_recv_bredr_smp_pairing_request(p);
#endif
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

static void app_ble_connection_opened(gap_conn_item_t *p_conn)
{
    ble_global_t *g = ble_get_global();
    uint8_t conidx = gap_zero_based_conidx(p_conn->con_idx);
    gap_bond_data_t sec_info = {0};
    ble_bdaddr_t peer_addr = {.addr_type = (p_conn->peer_type & 0x01)};
    uint16_t connhdl = p_conn->connhdl;

    memcpy(peer_addr.addr, p_conn->peer_addr.address, sizeof(p_conn->peer_addr));

    // Get nv info to update security info
    if (app_ble_get_nv_ble_bond_by_addr(connhdl, &peer_addr, &sec_info) == true)
    {
        // Update to new record
        gap_ble_security_info_update(connhdl, &sec_info);
    }

    // Load gatt server cache
    app_ble_check_load_server_cache(p_conn);

    // Reset MTU size
    g->curr_mtu_size[conidx] = L2CAP_LE_MIN_MTU;

    gap_read_remote_version_info(connhdl);

#if (BLE_AUDIO_ENABLED)
    if (app_ble_connection_count() + 1 >= BLE_CONNECTION_MAX)
    {
        bt_drv_reg_op_set_le_con_allow_use_same_addr(false);
    }
#endif

#if BLE_GAP_CENTRAL_ROLE
    // Cancel all pending initiating in list
    if (app_ble_connection_count() + 1 >= BLE_CONNECTION_MAX)
    {
        gap_cancel_all_pend_initiating(app_is_arrive_at_max_ble_connections());
    }
#endif

    if (p_conn->timing.superv_timeout_10ms == BLE_SUPERV_TO_FROM_DONGLE_10MS)
    {
        g->dongle_connected_bf |= CO_BIT_MASK(conidx);
        CO_LOG_INFO_S_0(conidx, DLGC);
    }

    gatts_control_service(g_gatt_service_attr_list_without_db_hash, 0, false, connhdl);

#if (HDT_LE_SUPPORT)
    if (p_conn->conn_flag.is_central == true)
    {
        gap_set_hdt_security_level(connhdl, GAP_MIC_LEN_64BITS, GAP_ENC_TYPE_PROVIDED_LTK);
    }
    else
    {
        gap_set_hdt_security_level(connhdl, GAP_MIC_LEN_32BITS, GAP_ENC_TYPE_PROVIDED_LTK);
    }
#endif

    if (p_conn->conn_flag.is_central == true)
    {
        gatt_start_att_mtu_exchange(connhdl, 0);
    }
    // Bonded device do not start service discovery
    // Cause service cache for feature is nv cached
    else if (p_conn->sec.device_bonded == false)
    {
        app_ble_gatt_read_peer_character_value(connhdl, GATT_CHAR_UUID_DATABASE_HASH);
    }
}

static void app_ble_conn_opened_delay_report(uint16_t connhdl)
{
    ble_event_t cb_event;
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);

    if (conn == NULL)
    {
        return;
    }

    cb_event.evt_type = BLE_LINK_CONNECTED_EVENT;
    cb_event.p.connect_handled.role = conn->conn_flag.is_central ?
                                        GAP_ROLE_CENTRAL: GAP_ROLE_PERIPHERAL;
    cb_event.p.connect_handled.conidx = gap_zero_based_conidx(conn->con_idx);
    cb_event.p.connect_handled.connhdl = connhdl;
    cb_event.p.connect_handled.peer_bdaddr.addr_type = (conn->peer_type & 0x01);
    memcpy(cb_event.p.connect_handled.peer_bdaddr.addr, conn->peer_addr.address, sizeof(bt_bdaddr_t));
    cb_event.p.connect_handled.local_adv_hdl = conn->adv_handle;
    app_ble_global_handle(&cb_event, NULL);

    if (BT_ADDR_TYPE_PUB_IA == conn->peer_type)
    {
        cb_event.evt_type = BLE_RPA_ADDR_PARSED_EVENT;
        cb_event.p.random_addr_resolved_handled.conidx = gap_zero_based_conidx(conn->con_idx);
        cb_event.p.random_addr_resolved_handled.random_addr = conn->peer_rpa;
        cb_event.p.random_addr_resolved_handled.resolved_addr = conn->peer_addr;
        app_ble_global_handle(&cb_event, NULL);
    }

    app_ble_refresh_adv_state_generic();
}

static void app_ble_connection_encrypted(gap_conn_encrypted_t *encrypted, uint8_t conidx)
{
    struct gap_conn_item_t *conn = encrypted->conn;
    const uint8_t empty_hash[GAP_KEY_LEN] = {0};

    if (app_ble_check_device_master_role())
    {
#if defined(BLE_HID_HOST)
        ble_hid_host_start_discover(encrypted->connhdl);
#endif

#if defined (BLE_IAS_ENABLED)
        ble_iac_start_discover(encrypted->connhdl);
#endif
    }

    // Check there never start hash read before
    if (memcmp(empty_hash, conn->peer.service_database_hash, GAP_KEY_LEN) == 0)
    {
        app_ble_gatt_read_peer_character_value(encrypted->connhdl,
                                               GATT_CHAR_UUID_DATABASE_HASH);
    }
}

static void app_ble_connection_paring_requirement(const gap_recv_smp_requirements_t *require)
{
    ble_global_t *g = ble_get_global();
    uint8_t conidx = gap_zero_based_conidx(require->con_idx);
    bool need_auto_cfm = true;
    bool is_pairing_request = require->pdu_type == GAP_PAIRING_PDU_REQUEST;
    ble_event_t cb_event;
    bool pending_cfm = false;
    bool accept_pairing = false;

    g->smp_req_cfm_pending_bf |= CO_BIT_MASK(conidx);

    // Record pairing ongoing bit
    g->smp_pairing_ongoing_bf |= CO_BIT_MASK(conidx);

    cb_event.evt_type = is_pairing_request ? BLE_SMP_PAIRING_REQ_EVENT : BLE_SMP_PAIRING_RSP_EVENT;
    cb_event.p.smp_pairing_request.conidx = conidx;
    cb_event.p.smp_pairing_request.connhdl = require->connhdl;
    cb_event.p.smp_pairing_request.peer_addr.addr_type = require->peer_type;
    memcpy(cb_event.p.smp_pairing_request.peer_addr.addr, require->peer_addr.address, sizeof(require->peer_addr));
    cb_event.p.smp_pairing_request.require = *(pair_requirments_t *) & (require->requirements);
    app_ble_global_handle(&cb_event, &need_auto_cfm);

    if (is_pairing_request == false || need_auto_cfm == false)
    {
        return;
    }

    // Recv pairing request only when local as peripheral
    // If not triggered by local security request, check if pairing allowed
    ble_bdaddr_t peer_addr = { .addr_type = require->peer_type };
    memcpy(peer_addr.addr, require->peer_addr.address, sizeof(bt_bdaddr_t));

    if (is_pairing_request == true && ((g->smp_sec_req_ongoing_bf & CO_BIT_MASK(conidx)) == 0) &&
            (g->ble_smp_pairing_request != NULL))
    {
        accept_pairing = g->ble_smp_pairing_request(require->connhdl, &peer_addr, &pending_cfm);

        if (pending_cfm == true)
        {
            CO_LOG_INFO_S_1(BT_STS_SMP_PAIRING, SMPD, conidx);
            return;
        }

        if (accept_pairing == false)
        {
            CO_LOG_INFO_S_1(BT_STS_SMP_PAIRING, SMRJ, conidx);
            app_ble_send_smp_pairing_response(conidx, NULL, SMP_ERROR_PAIRING_NOT_SUPPORT);
            gap_terminate_connection(require->connhdl, BT_LL_ERR_PAIRING_NOT_ALLOWED);
            return;
        }
    }

    // Clear security request bit
    if (is_pairing_request == true)
    {
        g->smp_sec_req_ongoing_bf &= ~CO_BIT_MASK(conidx);
    }

    // Just thread call to validate async call works well
    bt_exec_async_3(true, app_ble_send_smp_pairing_response,
                    bt_fixed_param(conidx), bt_fixed_param(NULL), bt_fixed_param(0));
}

static void app_ble_connection_disconnected(uint8_t conidx, uint16_t connhdl)
{
    ble_global_t *g = ble_get_global();
    uint8_t con_idx = gap_zero_based_conidx(conidx);

    g->lmp_subversion[con_idx] = 0;
    g->lmp_company_id[con_idx] = 0;
    g->smp_sec_req_ongoing_bf &= ~(CO_BIT_MASK(con_idx));
    g->dongle_connected_bf    &= ~(CO_BIT_MASK(con_idx));
    g->smp_pairing_ongoing_bf &= ~(CO_BIT_MASK(con_idx));
    g->smp_req_cfm_pending_bf &= ~(CO_BIT_MASK(con_idx));

#if (BLE_AUDIO_ENABLED)
    if (app_ble_connection_count() + 1 < BLE_CONNECTION_MAX)
    {
        bt_drv_reg_op_set_le_con_allow_use_same_addr(true);
    }
#endif

    ble_con_param_mgr_on_disconnected(connhdl, conidx);
}

#ifndef BLE_ONLY_ENABLED
static bool app_ble_link_key_shall_be_replaced(bt_bdaddr_t *p_btaddr, btif_link_key_type_t saved_key_type, btif_link_key_type_t new_key_type)
{
    uint16_t connhdl = btif_me_get_acl_conn_handle(p_btaddr);
    bt_remver_t remver = bes_bt_me_acl_get_remote_version(connhdl);

    DEBUG_INFO(0, "%s: connhdl=0x%04x, rmt_version=0x%02x, saved_key_type=0x%02x, new_key_type=0x%02x",
               __func__, connhdl, remver.vers, saved_key_type, new_key_type);

    if (remver.vers > LMP_VERSION_5_0
            && saved_key_type == BTIF_AUTH_COMBINATION_KEY && new_key_type == BTIF_UNAUTH_SC_COMBINATION_KEY)
    {
        return false;
    }
    return true;
}
#endif

static void app_ble_conn_recv_remote_version_info(gap_le_remote_version_t *version)
{
    ble_global_t *g = ble_get_global();
    uint8_t conidx = gap_zero_based_conidx(version->con_idx);
    ble_event_t cb_event = {0};

    // * Refer to pixel 5 (android 13) which uses LMP (LLCP) Version to judge
    // *    whether to ignore database hash read or not.
    // * Here for the compatibility problem with pixel 5 (android 13).
    if (version->version_info->lmp_version < LMP_VERSION_5_1)
    {
        gatts_control_service(g_gatt_service_attr_list, 0, false, version->connhdl);
        gatts_control_service(g_gatt_service_attr_list_without_db_hash, 0, true, version->connhdl);
    }
    else
    {
        gatts_control_service(g_gatt_service_attr_list, 0, true, version->connhdl);
        gatts_control_service(g_gatt_service_attr_list_without_db_hash, 0, false, version->connhdl);
    }

    g->lmp_subversion[conidx] = version->version_info->lmp_version;
    g->lmp_company_id[conidx] = version->version_info->company_id;

    cb_event.evt_type = BLE_CONN_REMOTE_VERSION_EVENT;
    cb_event.p.remote_version.conidx = conidx;
    cb_event.p.remote_version.connhdl = version->connhdl;
    cb_event.p.remote_version.version = *(le_remote_version_t *)version->version_info;
    app_ble_global_handle(&cb_event, NULL);
}

static int app_ble_conn_event_handle(uintptr_t connhdl, gap_conn_event_t event, gap_conn_callback_param_t param)
{
    ble_global_t *g = ble_get_global();
    ble_event_t cb_event;

    memset(&cb_event, 0, sizeof(ble_event_t));

    switch (event)
    {
        case GAP_CONN_EVENT_OPENED:
        {
            gap_conn_param_t *opened = param.conn_opened;
            POSSIBLY_UNUSED const bt_bdaddr_t *la = &opened->conn->own_addr;
            POSSIBLY_UNUSED const bt_bdaddr_t *pa = &opened->peer_addr;

            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, CNNS,
                            ((opened->con_idx) << 24) |
                            ((opened->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((opened->connhdl)),
                            (la->address[0]<<24)|(la->address[1]<<16)|(la->address[5]<<8)|opened->own_addr_type,
                            (pa->address[0]<<24)|(pa->address[1]<<16)|(pa->address[5]<<8)|opened->peer_type);

            // Connections exceeds max capa
            if (app_ble_connection_count() > BLE_CONNECTION_MAX)
            {
                gap_terminate_connection(opened->connhdl, BT_LL_ERR_CON_REJ_LIMITED_RES);
                break;
            }

            app_ble_connection_opened(opened->conn);

            bt_exec_async_1(true, app_ble_conn_opened_delay_report, bt_fixed_param(opened->connhdl));

            break;
        }
        case GAP_CONN_EVENT_FAILED:
        {
            gap_conn_failed_t *failed = param.conn_failed;

            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, CNNF,
                (failed->error_code<<24) |
                            (failed->role << 16) | /* 0 central, 1 perpherial */
                            (failed->peer_type),
                            CO_COMBINE_UINT32_BE(failed->peer_addr.address),
                            CO_COMBINE_UINT16_BE(failed->peer_addr.address+4));

            if (failed->role == 0) // central
            {
                cb_event.evt_type = BLE_CONNECTING_STOPPED_EVENT;
                cb_event.p.stopped_connecting_handled.err_code = failed->error_code;
                cb_event.p.stopped_connecting_handled.peer_type = (failed->peer_type & 0x01);
                memcpy(cb_event.p.stopped_connecting_handled.peer_bdaddr, failed->peer_addr.address, sizeof(bt_bdaddr_t));
                app_ble_global_handle(&cb_event, NULL);
            }
            break;
        }
        case GAP_CONN_EVENT_CLOSED:
        {
            gap_conn_param_t *closed = param.conn_opened;

            CO_LOG_INFO_S_2(BT_STS_CONN_STATUS, CNNE,
                            ((closed->con_idx) << 24) |
                            ((closed->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((closed->connhdl)),
                            ((closed->peer_type << 24) |
                            ((closed->conn->sec.device_paired << 16)) |
                            ((closed->error_code))));

            app_ble_connection_disconnected(closed->con_idx, closed->connhdl);

            cb_event.evt_type = BLE_DISCONNECT_EVENT;
            cb_event.p.disconnect_handled.errCode = closed->error_code;
            cb_event.p.disconnect_handled.conidx = gap_zero_based_conidx(closed->con_idx);
            cb_event.p.disconnect_handled.connhdl = closed->connhdl;
            // * address reported by controller is random address, but already paired (ia recv)
            if ((closed->peer_type & 0x01) && closed->conn->sec.device_paired)
            {
                cb_event.p.disconnect_handled.peer_bdaddr.addr_type = closed->conn->sec.peer_type;
                memcpy(cb_event.p.disconnect_handled.peer_bdaddr.addr, closed->conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));
            }
            else
            {
                cb_event.p.disconnect_handled.peer_bdaddr.addr_type = (closed->peer_type & 0x01);
                memcpy(cb_event.p.disconnect_handled.peer_bdaddr.addr, closed->peer_addr.address, sizeof(bt_bdaddr_t));
            }

            bt_exec_async_2(true, app_ble_global_handle, bt_alloc_param(&cb_event), bt_fixed_param(NULL));
            break;
        }
        case GAP_CONN_EVENT_CACHE:
        {
            gap_conn_cache_ind_t *p = param.conn_cache;

            CO_LOG_INFO_S_3(BT_STS_SUCCESS, CACH,
                            ((p->con_idx) << 24) |
                            ((p->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((p->connhdl)),
                            p->cli_cache, p->srv_cache);

            if (p->cli_cache)
            {
                app_ble_gatt_client_cache(p->conn, p->cli_cache);
            }

            if (p->srv_cache)
            {
                app_ble_gatt_server_cache(p->conn, p->srv_cache);
            }
            break;
        }
        case GAP_CONN_EVENT_MTU_EXCHANGED:
        {
            gap_conn_mtu_exchanged_t *p = param.mtu_exchanged;

            CO_LOG_INFO_S_2(BT_STS_CONN_STATUS, MTUE,
                            ((p->con_idx) << 24) |
                            ((p->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((p->connhdl)),
                            p->mtu);
            // Update mtu size
            g->curr_mtu_size[gap_zero_based_conidx(p->con_idx)] = p->mtu;

            cb_event.evt_type = BLE_MTU_EXECHANGE_EVENT;
            cb_event.p.mtu_exec_handled.conidx = gap_zero_based_conidx(p->con_idx);
            cb_event.p.mtu_exec_handled.mtu = p->mtu;
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_RECV_MTU_EXC_REQ:
        {
            gap_conn_mtu_exc_req_t *req = param.mtu_exchange_req;

            CO_LOG_INFO_S_2(BT_STS_CONN_STATUS, MTUQ,
                            ((req->con_idx) << 24) |
                            ((req->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((req->connhdl)),
                            req->mtu);

            cb_event.evt_type = BLE_MTU_EXCHANGE_REQ_EVENT;
            cb_event.p.mtu_exchange_req.conidx = gap_zero_based_conidx(req->con_idx);
            cb_event.p.mtu_exchange_req.connhdl = req->connhdl;
            cb_event.p.mtu_exchange_req.peer_mtu = req->mtu;
            app_ble_global_handle(&cb_event, NULL);
            // Left pref mtu to zero means get pref mtu in l2cap
            gap_send_mtu_exchange_rsp(req->connhdl, 0);
            break;
        }
        case GAP_CONN_EVENT_USER_CONFIRM:
        {
            gap_user_confirm_t *confirm = param.user_confirm;

            CO_LOG_INFO_S_2(BT_STS_CONN_STATUS, USRC,
                            ((confirm->con_idx) << 24) |
                            ((confirm->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((confirm->connhdl)),
                            confirm->type);

            if (confirm->type == GAP_USER_LTK_REQUEST_CONFIRM)
            {
                app_ble_ltk_request_recv_handler(confirm->conn, confirm->data.ltk_req.ediv);
            }
#if defined (__HOST_GEN_FULL_ECDH_KEY__)
            else if (confirm->type == GAP_USER_GET_ECDH_PUBLIC_KEY)
            {
                app_ble_pubkey_request_recv_handler(confirm->conn);
            }
            else if (confirm->type == GAP_USER_GET_ECDH_GEN_DHKEY)
            {
                app_ble_dhkey_request_recv_handler(confirm->conn, &confirm->data.dhkey_req);
            }
#endif /// __HOST_GEN_FULL_ECDH_KEY__
            else
            {
                app_ble_smp_pairing_user_data_handler(confirm);
            }
            break;
        }
        case GAP_CONN_EVENT_ENCRYPTED:
        {
            gap_conn_encrypted_t *encrpt = param.encrypted;
            gap_conn_item_t *conn = encrpt->conn;
            uint8_t pairing_lvl = 0;
            uint8_t conidx = gap_zero_based_conidx(encrpt->con_idx);

            CO_LOG_INFO_S_2(BT_STS_CONN_STATUS, ENCT,
                            ((encrpt->con_idx) << 24) |
                            ((encrpt->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((encrpt->connhdl)),
                            encrpt->error_code);

            if (encrpt->error_code)
            {
                if (encrpt->error_code == BES_ERROR_TERMINATED_MIC_FAILURE)
                {
                    bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_LE_MIC_FAILURE, (uint8_t *)&conn->sec.peer_addr);
                }

                // If pairing failed due to key missing
                if (BES_ERROR_PIN_MISSING == encrpt->error_code && conn->conn_flag.is_central == true)
                {
                    bluetooth_nv_mgr_ble_record_del(BLE_NV_REC_DEL_LE_ENC_FAILURE, (uint8_t *)&conn->sec.peer_addr);
                    // Start Authentication again to trigger SMP
                    bt_exec_async_2(true, app_ble_start_authentication, bt_fixed_param(conidx), bt_fixed_param(NULL));
                }

                cb_event.evt_type = BLE_CONNECT_BOND_FAIL_EVENT;
                cb_event.p.connect_bond_handled.conidx = conidx;
                cb_event.p.connect_bond_handled.success = false;
                cb_event.p.connect_bond_handled.reason = encrpt->error_code;
                app_ble_global_handle(&cb_event, NULL);
            }
            else
            {
                app_ble_connection_encrypted(encrpt, conidx);

                cb_event.evt_type = BLE_CONNECT_BOND_EVENT;
                cb_event.p.connect_bond_handled.conidx = conidx;
                cb_event.p.connect_bond_handled.success = true;
                cb_event.p.connect_bond_handled.reason = 0;
                // Only report bond event when in pairing
                if (conn->conn_flag.smp_pairing_ongoing != 0)
                {
                    app_ble_global_handle(&cb_event, NULL);
                }

                cb_event.evt_type = BLE_CONNECT_ENCRYPT_EVENT;
                cb_event.p.connect_encrypt_handled.conidx = conidx;
                cb_event.p.connect_encrypt_handled.addr_type = (encrpt->peer_type & 0x01);
                memcpy(cb_event.p.connect_encrypt_handled.addr, encrpt->peer_addr.address, sizeof(bt_bdaddr_t));
                cb_event.p.connect_encrypt_handled.enc_key_size = GAP_KEY_LEN;
                memcpy(cb_event.p.connect_encrypt_handled.enc_key, encrpt->ltk, GAP_KEY_LEN);
                if (conn->sec.device_bonded)
                {
                    if (conn->sec.secure_pairing)
                    {
                        pairing_lvl = GAP_PAIRING_BOND_SECURE_CON;
                    }
                    else
                    {
                        pairing_lvl = conn->conn_flag.auth_mitm_protection ?
                                      GAP_PAIRING_BOND_AUTH : GAP_PAIRING_BOND_UNAUTH;
                    }
                }
                else
                {
                    if (conn->sec.secure_pairing)
                    {
                        pairing_lvl = GAP_PAIRING_SECURE_CON;
                    }
                    else
                    {
                        pairing_lvl = conn->conn_flag.auth_mitm_protection ?
                                      GAP_PAIRING_AUTH : GAP_PAIRING_UNAUTH;
                    }
                }
                cb_event.p.connect_encrypt_handled.pairing_lvl = pairing_lvl;
                app_ble_global_handle(&cb_event, NULL);
            }

            app_sysfreq_req(APP_SYSFREQ_USER_SMP_PAIRING, APP_SYSFREQ_32K);
            break;
        }
        case GAP_CONN_EVENT_RECV_KEY_DIST:
        {
            gap_recv_key_dist_t *key_dist = param.recv_key_dist;

            CO_LOG_INFO_S_2(BT_STS_CONN_STATUS, KEYD,
                            ((key_dist->con_idx) << 24) |
                            ((key_dist->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((key_dist->connhdl)),
                            key_dist->key_type);

            if (key_dist->key_type == GAP_RECV_PEER_IRK_IDENTITY)
            {
                app_ble_add_devices_info_to_resolving();
            }
#ifndef BLE_ONLY_ENABLED
            else if (key_dist->key_type == GAP_RECV_DERIVED_BT_LINK_KEY)
            {
                gap_conn_item_t *conn = key_dist->conn;
                btif_device_record_t record = {{{0}},0};
                btif_link_key_type_t saved_key_type = 0;

                if (key_dist->link_key_generated_but_still_wait_peer_ia)
                {
                    break;
                }

                nv_record_ddbrec_find((const bt_bdaddr_t *)&key_dist->recv_ia_addr, &record);

                saved_key_type = record.keyType;

                if (conn->sec.bonded_with_num_compare ||
                        conn->sec.bonded_with_passkey_entry ||
                        conn->sec.bonded_with_oob_method)
                {
                    record.keyType = BTIF_AUTH_SC_COMBINATION_KEY;
                }
                else
                {
                    record.keyType = BTIF_UNAUTH_SC_COMBINATION_KEY;
                }

                if (!app_ble_link_key_shall_be_replaced(&key_dist->recv_ia_addr, saved_key_type, record.keyType))
                {
                    break;
                }

                record.trusted = true;
                record.pinLen = key_dist->enc_key_size;
                record.bdAddr = key_dist->recv_ia_addr;
                memcpy(record.linkKey, key_dist->recv_key, GAP_KEY_LEN);

                bluetooth_nv_mgr_bt_record_add(BT_NV_REC_ADD_CTKD_OVER_LE, &record);

                cb_event.evt_type = BLE_SMP_CTKD_KEY_DERIVED_EVENT;
                cb_event.p.ctkd_key_derived.is_linkkey = true;
                cb_event.p.ctkd_key_derived.peer_type = key_dist->recv_ia_type;
                cb_event.p.ctkd_key_derived.peer_addr = key_dist->recv_ia_addr;
                cb_event.p.ctkd_key_derived.enc_key_size = key_dist->enc_key_size;
                memcpy(cb_event.p.ctkd_key_derived.enc_key, key_dist->recv_key, GAP_KEY_LEN);
                app_ble_global_handle(&cb_event, NULL);
            }
#endif
            break;
        }
        case GAP_CONN_EVENT_UPDATE_REQ:
        {
            gap_conn_update_req_t *update_req = param.update_req;

            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, UPRQ,
                            ((update_req->con_idx) << 24) |
                            ((update_req->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((update_req->connhdl)),
                            (update_req->params_req.conn_interval_min_1_25ms << 16) |
                            (update_req->params_req.conn_interval_max_1_25ms),
                            (update_req->params_req.max_peripheral_latency << 16) |
                            (update_req->params_req.superv_timeout_10ms));

            app_ble_conn_param_update_req(update_req);
            break;
        }
        case GAP_CONN_EVENT_PARAMS_UPDATE:
        {
            gap_conn_param_t *update = param.params_update;
            gap_conn_item_t *conn = update->conn;

            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, UPED,
                            ((update->con_idx) << 24) |
                            ((update->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((update->connhdl)),
                            (conn->timing.subrate_factor << 16) |
                            (conn->timing.conn_interval_1_25ms),
                            (conn->timing.peripheral_latency << 16) |
                            (conn->timing.superv_timeout_10ms));

            app_ble_conn_param_update_cmpl(conn, update->error_code);
            break;
        }
        case GAP_CONN_EVENT_SUBRATE_CHANGE:
        {
            gap_conn_param_t *change = param.subrate_change;
            gap_conn_item_t *conn = change->conn;

            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, SBRC,
                            ((change->con_idx) << 24) |
                            ((change->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((change->connhdl)),
                            (conn->timing.subrate_factor << 16) |
                            (conn->timing.conn_continuation_number),
                            (conn->timing.peripheral_latency << 16) |
                            (conn->timing.superv_timeout_10ms));

            cb_event.evt_type = BLE_SUBRATE_CHANGE_EVENT;
            cb_event.p.subrate_change_handled.conidx = gap_zero_based_conidx(change->con_idx);
            cb_event.p.subrate_change_handled.sub_factor = conn->timing.subrate_factor;
            cb_event.p.subrate_change_handled.per_latency = conn->timing.peripheral_latency;
            cb_event.p.subrate_change_handled.cont_num = conn->timing.conn_continuation_number;
            cb_event.p.subrate_change_handled.timeout = conn->timing.superv_timeout_10ms;
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_PHY_UPDATE:
        {
            gap_conn_phy_update_t *phy_update = param.phy_update;
            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, PHYU,
                            ((phy_update->con_idx) << 24) |
                            ((phy_update->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((phy_update->connhdl)),
                            phy_update->tx_phy,
                            phy_update->rx_phy);

            if (phy_update->phy_update == false)
            {
                break;
            }

            cb_event.evt_type = BLE_PHY_UPDATE_COMPLETE_EVENT;
            cb_event.p.conn_phy_updated.conidx = gap_zero_based_conidx(phy_update->con_idx);
            cb_event.p.conn_phy_updated.connhdl = phy_update->connhdl;
            cb_event.p.conn_phy_updated.status = phy_update->error_code;
            cb_event.p.conn_phy_updated.tx_phy = phy_update->tx_phy;
            cb_event.p.conn_phy_updated.rx_phy = phy_update->rx_phy;
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_TX_POWER_REPORT:
        {
            gap_le_tx_power_report_t *tx_power = param.tx_power;
            POSSIBLY_UNUSED gap_le_tx_power_param_t *temp_param = &tx_power->param;
            CO_LOG_INFO_S_3(BT_STS_CONN_STATUS, TXPW,
                            ((tx_power->con_idx) << 24) |
                            ((tx_power->conn->conn_flag.is_central ? 0 : 1) << 16) | /* 0 central, 1 perpherial */
                            ((tx_power->connhdl)),
                            (temp_param->type << 24) | (temp_param->u.remote.phy << 16) |
                            (temp_param->u.remote.is_at_min_level << 12) | (temp_param->u.remote.is_at_max_level << 8) |
                            (temp_param->u.remote.delta),
                            temp_param->u.remote.curr_tx_power);
            break;
        }
        case GAP_CONN_EVENT_RECV_SEC_REQUEST:
        {
            gap_recv_sec_request_t *sec_req = param.recv_security_req;

            CO_LOG_INFO_S_1(BT_STS_SMP_AUTHENCIATION, SECR,
                            (sec_req->connhdl << 16 | sec_req->auth_req << 8 | sec_req->local_request));

            bt_exec_async_2(true, app_ble_start_authentication,
                            bt_fixed_param(gap_zero_based_conidx(sec_req->con_idx)), bt_fixed_param(NULL));
            break;
        }
        case GAP_CONN_EVENT_RECV_SMP_REQUIRE:
        {
            gap_recv_smp_requirements_t *smp_req = param.smp_requirements;

            CO_LOG_INFO_S_1(BT_STS_SMP_AUTHENCIATION, PARQ, (smp_req->connhdl << 8 | smp_req->pdu_type));

            app_ble_connection_paring_requirement(smp_req);
            break;
        }
        case GAP_CONN_EVENT_PAIRING_COMPLETE:
        {
            gap_smp_pairing_cmp_t *pairing_cmp = param.smp_pairing_cmp;
            uint8_t conidx = gap_zero_based_conidx(pairing_cmp->con_idx);

            CO_LOG_INFO_S_1(pairing_cmp->err_code, PACM, pairing_cmp->connhdl);

            g->smp_pairing_ongoing_bf &= ~(CO_BIT_MASK(conidx));

            cb_event.evt_type = BLE_SMP_PAIRING_CMP_EVENT;
            cb_event.p.pair_cmp_handled.err_code = pairing_cmp->err_code;
            cb_event.p.pair_cmp_handled.conidx = conidx;
            memcpy(cb_event.p.pair_cmp_handled.initiator.identity_address.addr,
                   (pairing_cmp->conn->sec.peer_addr.address), BTIF_BD_ADDR_SIZE);
            app_ble_global_handle(&cb_event, NULL);
            break;
        }
        case GAP_CONN_EVENT_FRAME_SPACE_UPDATE:
        {
            POSSIBLY_UNUSED gap_frame_space_update_t *fs_update = param.frame_space_update;

            CO_LOG_INFO_S_3(fs_update->error_code, FSUP, fs_update->connhdl,
                            (fs_update->initiator << 24 |
                             fs_update->spacing_types_bit << 8 |
                             fs_update->phy_bit),
                            fs_update->frame_space_us);
            break;
        }
        case GAP_CONN_EVENT_RECV_BOND_DATA:
        {
            gap_conn_le_bond_data_t *bond_data = param.recv_bond_data;
            CO_LOG_INFO_S_0(bond_data->con_idx, BOND);
            app_ble_add_nv_ble_device(bond_data->conn, bond_data->data);
            break;
        }
        case GAP_CONN_EVENT_REMOTE_VERSION:
        {
            gap_le_remote_version_t *version = param.le_remote_version;

            if (version->error_code != 0)
            {
                break;
            }

            CO_LOG_INFO_S_2(version->con_idx, PVER, version->version_info->company_id,
                            version->version_info->lmp_subversion);

            app_ble_conn_recv_remote_version_info(version);
            break;
        }
        case GAP_CONN_EVENT_REMOTE_FEATURES:
        {
            gap_le_remote_features_t *feats = param.le_remote_features;

            CO_LOG_INFO_S_3(feats->error_code, PFET, connhdl,
                            feats->feat_page_0->le_features[0], feats->feat_page_0->le_features[1]);

            // Only coded phy support such long tx time us, only set when read first page
            if (feats->error_code == 0 && feats->feat_page_all_received == false &&
                    ((feats->feat_page_0->le_features[0] & GAP_FEAT_LE_CODED_PHY) != 0))
            {
#ifndef AOB_LOW_LATENCY_MODE
                gap_set_le_data_length(connhdl, HCI_LE_LL_DATA_PDU_TX_MAX_OCTETS_MAX,
                                       HCI_LE_LL_DATA_PDU_TX_MAX_TIME_US_MAX, 0);
#endif /* AOB_LOW_LATENCY_MODE */
            }
            break;
        }
        case GAP_CONN_EVENT_DATA_LEN_UPDATE:
        {
            const gap_le_data_length_t *info = (param.le_data_len_update->info);

            if (param.le_data_len_update->error_code)
            {
                break;
            }

            CO_LOG_INFO_S_3(BT_STS_DATA_LENGTH_UPDATE, DLUP, connhdl, (info->max_tx_octets<<16)|info->max_tx_time,
                            (info->max_rx_octets<<16)|info->max_rx_time);
            break;
        }
        default:
        {
            break;
        }
    }

    return 0;
}

#if BLE_GAP_CENTRAL_ROLE
static int app_ble_client_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
    if (event < GAP_CONN_EVENT_OPENED)
    {
        ble_event_t cb_event;

        memset(&cb_event, 0, sizeof(ble_event_t));

        if (event == GAP_INIT_EVENT_SCAN_STARTED)
        {
            CO_LOG_INFO_S_0(BT_STS_SCAN_STATUS, SCNS);
            cb_event.evt_type = BLE_SCAN_STARTED_EVENT;
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_INIT_EVENT_SCAN_STOPPED)
        {
            CO_LOG_INFO_S_0(BT_STS_SCAN_STATUS, SCNE);
            cb_event.evt_type = BLE_SCAN_STOPPED_EVENT;
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_INIT_EVENT_SCAN_ADV_REPORT)
        {
            const gap_adv_report_t *adv_report = param.init_adv_report;
            uint16_t data_len = adv_report->data_length;
            cb_event.evt_type = BLE_SCAN_DATA_REPORT_EVENT;
            cb_event.p.scan_data_report_handled.trans_addr.addr_type = adv_report->peer_type;
            memcpy(cb_event.p.scan_data_report_handled.trans_addr.addr, &adv_report->peer_addr, sizeof(bt_bdaddr_t));
            cb_event.p.scan_data_report_handled.rssi = adv_report->rssi;
            if (data_len > EXT_ADV_DATA_LEN)
            {
                data_len = EXT_ADV_DATA_LEN;
            }
            cb_event.p.scan_data_report_handled.length = data_len;
            cb_event.p.scan_data_report_handled.adv = adv_report;
            cb_event.p.scan_data_report_handled.data = adv_report->data;
            if (adv_report->adv.scan_rsp)
            {
                cb_event.p.scan_data_report_handled.info = adv_report->adv.extended_adv ?
                                                           GAPM_REPORT_TYPE_SCAN_RSP_EXT : GAPM_REPORT_TYPE_SCAN_RSP_LEG;
            }
            else
            {
                cb_event.p.scan_data_report_handled.info = adv_report->adv.extended_adv ?
                                                           GAPM_REPORT_TYPE_ADV_EXT : GAPM_REPORT_TYPE_ADV_LEG;
            }
            if (adv_report->adv.cmpl_adv_data)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_COMPLETE_BIT;
            }
            if (adv_report->adv.connectable)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_CONN_ADV_BIT;
            }
            if (adv_report->adv.scannable)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_SCAN_ADV_BIT;
            }
            if (adv_report->adv.directed)
            {
                cb_event.p.scan_data_report_handled.info |= GAPM_REPORT_INFO_DIR_ADV_BIT;
            }
            app_ble_global_handle(&cb_event, NULL);
        }
        else if (event == GAP_INIT_EVENT_INIT_STARTED)
        {
            CO_LOG_INFO_S_0(BT_STS_INIT_STATUS, INTS);
        }
        else if (event == GAP_INIT_EVENT_INIT_STOPPED)
        {
            CO_LOG_INFO_S_0(BT_STS_INIT_STATUS, INTE);
            gap_filter_list_remove_user_item(BLE_WHITE_LIST_USER_CENTRAL);
        }
    }
    else
    {
        app_ble_conn_event_handle(connhdl, (gap_conn_event_t)event, (gap_conn_callback_param_t){param.param_ptr});
    }

    return 0;
}
#endif /* BLE_GAP_CENTRAL_ROLE */

static uint16_t app_ble_impl_start_connection(const ble_bdaddr_t *peer_addr_or_list, uint32_t ListSize_UseRpa,
                                              uint32_t connect_to_ms, uint32_t dongle_phys_is_ble_audio)
{
#if BLE_GAP_CENTRAL_ROLE
    uint16_t status = BT_STS_SUCCESS;
    uint16_t list_size = (uint16_t)(ListSize_UseRpa >> 16);
    uint8_t connect_use_rpa = (uint8_t)(ListSize_UseRpa & 0xff);
    bool is_ble_audio = (bool)(dongle_phys_is_ble_audio & 0xFF);
    uint8_t phys = (uint8_t)((dongle_phys_is_ble_audio >> 8) & 0xFF);
    bool dongle = (bool)((dongle_phys_is_ble_audio >> 16) & 0xFF);
    bt_addr_type_t own_addr_type = app_ble_get_own_addr_type(connect_use_rpa);
    const ble_bdaddr_t *peer_addr = peer_addr_or_list;

    if (app_is_arrive_at_max_ble_connections() ||
            (list_size + app_ble_connection_count() > BLE_CONNECTION_MAX))
    {
        CO_LOG_ERR_2(BT_STS_REACH_MAX_NUMBER, list_size, app_ble_connection_count());
        return BT_STS_NOT_ALLOW;
    }

    gap_init_param_t init_param =
    {
        .own_addr_type = own_addr_type,
        // Default using 1M for scan and estb, 2M for estb
        .initiating_phys = phys ? phys : (GAP_PHY_BIT_LE_1M | GAP_PHY_BIT_LE_2M),
        .has_custom_scan_timing = true,
        .has_custom_init_timing = true,
        .scan_timing = gap_default_scan_timing(),
        .init_timing = gap_default_init_timing(),
    };

    init_param.init_timing.init_proc_timeout_ms = connect_to_ms;

    if (dongle == true)
    {
        init_param.init_timing.initial_superv_timeout_10ms = BLE_SUPERV_TO_FROM_DONGLE_10MS;
    }

    if (list_size)
    {
        init_param.filter_policy = GAP_INIT_FILTER_POLICY_USE_FILTER_TO_ALL_PDUS;
        status = gap_filter_list_add_user_item(BLE_WHITE_LIST_USER_CENTRAL, peer_addr, list_size);
    }
    else
    {
        init_param.peer_type = (bt_addr_type_t)peer_addr->addr_type;
        init_param.peer_addr = *(bt_bdaddr_t *)peer_addr->addr;
    }

    if (status == BT_STS_SUCCESS)
    {
        status = gap_start_ext_initiating(&init_param, is_ble_audio, app_ble_client_callback);
    }

    return status;
#else
    return BT_STS_NOT_SUPPORTED;
#endif /*BLE_GAP_CENTRAL_ROLE*/
}

bt_status_t app_ble_start_auto_connect(const ble_bdaddr_t *addr_list, uint16_t list_size, uint8_t ia_rpa_npa, uint32_t conn_to_ms)
{
    return app_ble_impl_start_connection(addr_list, ((list_size)<<16)|((ia_rpa_npa)&0xff), conn_to_ms, false);
}

bt_status_t app_ble_start_connect(const ble_bdaddr_t *peer_addr, uint8_t ia_rpa_npa)
{
    return app_ble_impl_start_connection(peer_addr, ia_rpa_npa, 0, false);
}

bt_status_t app_ble_connect_ble_audio_device(const ble_bdaddr_t *peer_addr, uint8_t ia_rpa_npa, uint32_t conn_to_ms, uint8_t phys)
{
    uint32_t dongle_phys_is_ble_audio = (true << 16) | (phys << 8) | (true);
    return app_ble_impl_start_connection(peer_addr, ia_rpa_npa, conn_to_ms, dongle_phys_is_ble_audio);
}

void app_ble_cancel_connecting(void)
{
    gap_cancel_initiating();
}

void app_ble_disconnect(uint16_t connhdl)
{
    gap_terminate_connection(connhdl, 0);
}

void app_ble_disconnect_all(void)
{
    gap_terminate_all_ble_connection();
}

void app_ble_start_disconnect(uint8_t conidx)
{
    app_ble_disconnect(app_ble_get_conhdl_from_conidx(conidx));
}

static void app_ble_impl_start_scanning(BLE_SCAN_PARAM_T *scan_param)
{
#if BLE_GAP_CENTRAL_ROLE
    bt_addr_type_t own_addr_type = scan_param->ownAddrType;
    gap_scan_param_t param = {0};

    bool scan_use_rpa = (scan_param->scanFolicyType) >= 2;
    bool use_filter_list = (scan_param->scanFolicyType)&0x1;

    own_addr_type = app_ble_get_own_addr_type(scan_use_rpa);

    param.filter_policy = use_filter_list ? GAP_SCAN_FILTER_POLICY_EXT_FILTERED : GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED;
    param.active_scan = (scan_param->scanType&0x01 || scan_param->scanType_coded&0x01);
    param.filter_duplicated = scan_param->filter_duplicates;
    param.own_addr_type = own_addr_type;
    // Use scan timing from custom
    param.has_custom_scan_timing = true;
    // Use custom adv scan timing in fg scan
    param.scan_timing.fg_scan_window_slot = scan_param->scanWindowMs * 8 / 5;
    param.scan_timing.fg_scan_window_coded_slot = scan_param->scanWindowMs_coded * 8 / 5;
    param.scan_timing.fg_scan_interval_slot = scan_param->scanIntervalMs * 8 / 5;
    param.scan_timing.fg_scan_interval_coded_slot = scan_param->scanIntervalMs_coded * 8 / 5;
    param.scan_timing.fg_scan_proc_timeout_ms = scan_param->scanDurationMs;
    // This api use FG scan by default

    param.phys = scan_param->phys;
    param.legacy = scan_param->legacy;
    // Scan callback upper provided
    if (scan_param->scan_callback)
    {
        gap_start_scanning(&param, scan_param->scan_callback);
    }
    else
    {
        gap_start_scanning(&param, (app_ble_scan_callback_t)app_ble_client_callback);
    }
#endif /*BLE_GAP_CENTRAL_ROLE*/
}

void app_ble_start_scan(BLE_SCAN_PARAM_T *param)
{
    app_ble_impl_start_scanning(param);
}

void app_ble_stop_scan(void)
{
#if BLE_GAP_CENTRAL_ROLE
    gap_disable_scanning();
#endif
}

int app_ble_server_callback(uintptr_t connhdl, gap_adv_event_t event, gap_adv_callback_param_t param)
{
    if (event < GAP_CONN_EVENT_OPENED)
    {
        uint8_t adv_handle = (uint8_t)connhdl;

        if (app_ble_is_adv_registered(adv_handle) == false)
        {
            CO_LOG_ERR_2(BT_STS_INVALID_ADV_HANDLE, adv_handle, event);
            return 0;
        }

        if (event == GAP_ADV_EVENT_STARTED)
        {
            app_ble_adv_on_state_changed(adv_handle, true, param.adv_started->error_code);

#if defined(BLE_MESH_ENABLE)
            bt_mesh_adv_callback(MESH_ADV_STARTED_EVT, adv_handle);
#endif
        }
        else if (event == GAP_ADV_EVENT_STOPPED)
        {
            app_ble_adv_on_state_changed(adv_handle, false, 0);

#if defined(BLE_MESH_ENABLE)
            bt_mesh_adv_callback(MESH_ADV_STOPPED_EVT, adv_handle);
#endif
        }
    }
    else
    {
        if (event == GAP_CONN_EVENT_OPENED)
        {
            app_stop_fast_connectable_ble_adv_timer();
        }
        else if (event == GAP_CONN_EVENT_FAILED || event == GAP_CONN_EVENT_CLOSED)
        {
            CO_LOG_INFO_S_1(BT_STS_ADV_STATUS, RFSH, event);
            app_ble_refresh_adv_state_generic();
        }

        app_ble_conn_event_handle(connhdl, (gap_conn_event_t)event, (gap_conn_callback_param_t){param.param_ptr});
    }

    return 0;
}

POSSIBLY_UNUSED static bool app_ble_get_find_any_irk_distributed_record(ble_bdaddr_t *p_record_addr)
{
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *dev_info = nv_record_blerec_get_ptr();
    BleDeviceinfo *record = NULL;
    uint32_t count = dev_info->saved_list_num;
    int i = 0;

    for (; i < count; i++)
    {
        record = dev_info->ble_nv + i;
        if (record->pairingInfo.bond_info_bf & CO_BIT_MASK(BONDED_WITH_IRK_DISTRIBUTED))
        {
            if (p_record_addr)
            {
                *p_record_addr = *(ble_bdaddr_t *)&record->pairingInfo.peer_addr;
            }

            return true;
        }
    }

    return false;
}

typedef struct {
    const uint8_t *peer_addr;
    bool connected;
} app_ble_foreach_param_t;

static bool app_ble_check_device_address(gap_conn_item_t *conn, void *priv)
{
    app_ble_foreach_param_t *param = (app_ble_foreach_param_t *)priv;

    if (conn->conn_type == HCI_CONN_TYPE_LE_ACL &&
            (memcmp(&conn->peer_addr, param->peer_addr, sizeof(bt_bdaddr_t)) == 0 ||
             memcmp(&conn->sec.peer_addr, param->peer_addr, sizeof(bt_bdaddr_t)) == 0))
    {
        param->connected = true;
        return gap_end_loop;
    }

    return gap_continue_loop;
}

bool app_ble_is_connection_on_by_addr(const uint8_t *addr)
{
    app_ble_foreach_param_t param = {addr, false};
    gap_conn_foreach(app_ble_check_device_address, &param);
    return param.connected;
}

int8_t app_ble_get_rssi(uint8_t con_idx)
{
    int8_t rssi = 127;
    rx_agc_t tws_agc = {0};
    uint16_t connHandle = app_ble_get_conhdl_from_conidx(con_idx);

    if (connHandle != GAP_INVALID_CONN_HANDLE)
    {
        if(bt_drv_reg_op_read_ble_rssi_in_dbm(connHandle, &tws_agc))
        {
            return tws_agc.rssi;
        }
    }

    return rssi;
}

uint16_t app_ble_get_connection_interval_1_25_ms(uint8_t conidx)
{
    gap_conn_item_t *conn = gap_get_conn_item(app_ble_get_conhdl_from_conidx(conidx));

    if (conn)
    {
        return conn->timing.conn_interval_1_25ms;
    }
    else
    {
        return 0;
    }
}

ble_conn_timing_t app_ble_get_connection_curr_timing(uint8_t conidx)
{
    ble_conn_timing_t timing = {0};
    gap_conn_item_t *conn = gap_get_conn_item(app_ble_get_conhdl_from_conidx(conidx));

    if (conn)
    {
        timing = *(ble_conn_timing_t *)&conn->timing;

        // Internal superv to is in step 10ms
        timing.superv_timeout_ms = timing.superv_timeout_ms * 10;
    }

    return timing;
}

uint16_t app_ble_get_connection_current_mtu_size(uint8_t conidx)
{
    ble_global_t *g = ble_get_global();

    if (conidx >= BLE_CONNECTION_MAX ||
            app_ble_is_connection_on(conidx) == false)
    {
        return 0;
    }

    return g->curr_mtu_size[conidx];
}

const char *app_ble_get_local_name()
{
    return bt_get_ble_local_name();
}

static void app_ble_parse_nv_server_cache(const gattc_server_cache_t *p_input, gatt_server_cache_t *p_out)
{
    uint32_t min_size = sizeof(gattc_server_cache_t) > sizeof(gatt_server_cache_t) ?
                        sizeof(gatt_server_cache_t) : sizeof(gattc_server_cache_t);
    memcpy(p_out, p_input, min_size);
}

static void app_ble_build_nv_server_cache(const gatt_server_cache_t *p_input, gattc_server_cache_t *p_out)
{
    uint32_t min_size = sizeof(gattc_server_cache_t) > sizeof(gatt_server_cache_t) ?
                        sizeof(gatt_server_cache_t) : sizeof(gattc_server_cache_t);
    memcpy(p_out, p_input, min_size);
}

static void app_ble_parse_record_to_bond_device(const BleDevicePairingInfo *pair_info, gap_bond_data_t *out)
{
    uint8_t peer_ediv_le[2] = {CO_SPLIT_UINT16_LE(pair_info->EDIV)};
    uint8_t local_ediv_le[2] = {CO_SPLIT_UINT16_LE(pair_info->LOCAL_EDIV)};
    out->device_paired = 1;
    out->device_bonded = (pair_info->bond_info_bf & CO_BIT_MASK(BONDED_STATUS_POS)) ? 1 : 0;
    out->secure_pairing = (pair_info->bond_info_bf & CO_BIT_MASK(BONDED_SECURE_CONNECTION)) ? 1 : 0;
    out->bonded_with_num_compare = (pair_info->bond_info_bf & CO_BIT_MASK(BONDED_WITH_NUM_COMPARE)) ? 1 : 0;
    out->bonded_with_passkey_entry = (pair_info->bond_info_bf & CO_BIT_MASK(BONDED_WITH_PASSKEY_ENTRY)) ? 1 : 0;
    out->bonded_with_oob_method = (pair_info->bond_info_bf & CO_BIT_MASK(BONDED_WITH_OOB_METHOD)) ? 1 : 0;
    out->peer_irk_distributed = (pair_info->bond_info_bf & CO_BIT_MASK(BONDED_WITH_IRK_DISTRIBUTED)) ? 1 : 0;
    out->peer_type = (bt_addr_type_t)(pair_info->peer_addr.addr_type & 0x01);
    out->peer_addr = *((bt_bdaddr_t *)pair_info->peer_addr.addr);
    out->enc_key_size = pair_info->enc_key_size;
    memcpy(out->ltk, pair_info->LTK, GAP_KEY_LEN);
    memcpy(out->peer_irk, pair_info->IRK, GAP_KEY_LEN);
    memcpy(out->local_ltk, pair_info->LOCAL_LTK, GAP_KEY_LEN);
    memcpy(out->rand, pair_info->RANDOM, sizeof(out->rand));
    memcpy(out->local_rand, pair_info->LOCAL_RANDOM, sizeof(out->local_rand));
    memcpy(out->ediv, peer_ediv_le, 2);
    memcpy(out->local_ediv, local_ediv_le, 2);
}

bool app_ble_get_nv_ble_device_by_index(uint32_t i, gap_bond_data_t *out)
{
    NV_RECORD_PAIRED_BLE_DEV_INFO_T *dev_info = nv_record_blerec_get_ptr();
    BleDeviceinfo *record = NULL;
    uint32_t count = dev_info->saved_list_num;
    if (count && count <= BLE_RECORD_NUM && i < count)
    {
        record = dev_info->ble_nv + i;
        if (out != NULL)
        {
            app_ble_parse_record_to_bond_device(&record->pairingInfo, out);
        }
    }
    return record != NULL;
}

#ifdef BLE_GATT_CLIENT_CACHE
static void app_ble_cache_parse_service_char(gattc_cache_svc_t *p_svc, gattc_cache_char_t *p_chars, gattc_cache_desc_t *p_desc,
                                             const gattc_char_t *p_char_cache, const gattc_128_char_t *p_char_128_cache)
{
    uint8_t i = 0;
    uint8_t size = 0;
    const uint8_t uuid_cccd_16_le[sizeof(uint16_t)] = {CO_SPLIT_UINT16_LE(GATT_DESC_UUID_CHAR_CLIENT_CONFIG)};

    // Parse characters
    for (i = 0; i < BLE_MAX_CACHE_16_CHAR_NUM; p_char_cache++, i++)
    {
        if (p_char_cache->char_value_handle <= p_svc->shdl ||
                p_char_cache->char_value_handle > p_svc->ehdl)
        {
            continue;
        }

        // char prop indicate that cccd is present
        if (p_char_cache->char_prop & (GATT_NTF_PROP | GATT_IND_PROP))
        {
            p_chars->desc_count = 1;
            p_chars->p_desc = p_desc;
            p_chars->end_hdl = p_char_cache->char_value_handle + 1;
            p_desc->desc_hdl = p_char_cache->char_value_handle + 1;
            p_desc->uuid_len = 2;
            memcpy(p_desc->uuid, uuid_cccd_16_le, sizeof(uuid_cccd_16_le));
            p_desc++;
        }
        else
        {
            p_chars->desc_count = 0;
            p_chars->p_desc = NULL;
            p_chars->end_hdl = p_char_cache->char_value_handle;
        }
        // Other params
        p_chars->handle = p_char_cache->char_value_handle - 1;
        p_chars->val_hdl = p_char_cache->char_value_handle;
        p_chars->reliable_write = p_char_cache->reliable_write;
        p_chars->writable_aux = p_char_cache->writable_aux;
        p_chars->prop = p_char_cache->char_prop;
        p_chars->uuid_len = 2;
        // Split uuid
        uint8_t uuid_16_le[sizeof(uint16_t)] = {CO_SPLIT_UINT16_LE(p_char_cache->char_uuid)};
        // UUID
        memcpy(p_chars->uuid, uuid_16_le, sizeof(uuid_16_le));

        p_chars++;
        size++;

        if (size >= BLE_CACHE_CHAR_NUM_MAX)
        {
            break;
        }
    }

    // Parse 128 characters
    for (i = 0; i < BLE_MAX_CACHE_128_CHAR_NUM; p_char_128_cache++, i++)
    {
        if (size >= BLE_CACHE_CHAR_NUM_MAX)
        {
            break;
        }

        if (p_char_128_cache->char_value_handle <= p_svc->shdl ||
                p_char_128_cache->char_value_handle > p_svc->ehdl)
        {
            continue;
        }

        // char prop indicate that cccd is present
        if (p_char_128_cache->char_prop & (GATT_NTF_PROP | GATT_IND_PROP))
        {
            p_chars->desc_count = 1;
            p_chars->p_desc = p_desc;
            p_chars->end_hdl = p_char_128_cache->char_value_handle + 1;
            p_desc->desc_hdl = p_char_128_cache->char_value_handle + 1;
            p_desc->uuid_len = 2;
            memcpy(p_desc->uuid, uuid_cccd_16_le, sizeof(uuid_cccd_16_le));
            p_desc++;
        }
        else
        {
            p_chars->desc_count = 0;
            p_chars->p_desc = NULL;
            p_chars->end_hdl = p_char_128_cache->char_value_handle;
        }
        // Other params
        p_chars->handle = p_char_128_cache->char_value_handle - 1;
        p_chars->val_hdl = p_char_128_cache->char_value_handle;
        p_chars->reliable_write = p_char_128_cache->reliable_write;
        p_chars->writable_aux = p_char_128_cache->writable_aux;
        p_chars->prop = p_char_128_cache->char_prop;
        p_chars->uuid_len = 16;
        memcpy(p_chars->uuid, p_char_128_cache->uuid_128_le, 16);

        p_chars++;
        size++;
    }

    p_svc->char_count = size;
}

static bool app_ble_cache_service_needed(uint16_t uuid_16_le, const uint8_t *uuid_128_le)
{
    if (uuid_16_le != 0)
    {
        if (uuid_16_le == GATT_UUID_GAP_SERVICE ||  uuid_16_le == GATT_UUID_GATT_SERVICE)
        {
            return true;
        }

#if (BLE_AUDIO_ENABLED)
        if (uuid_16_le == GATT_UUID_TBP_SERVICE || uuid_16_le == GATT_UUID_GTP_SERVICE)
        {
            return true;
        }

        if (uuid_16_le == GATT_UUID_MCP_SERVICE || uuid_16_le == GATT_UUID_GMC_SERVICE)
        {
            return true;
        }
#endif

        return false;
    }

    if (uuid_128_le != NULL)
    {
        return true;
    }

    return  false;
}

static void app_ble_cache_restore_service(uint16_t connhdl, const gattc_client_cache_t *p_input)
{
    uint8_t i = 0;
    uint16_t size = 0;
    POSSIBLY_UNUSED uint16_t status = BT_STS_SUCCESS;

    gattc_cache_desc_t *p_descs = NULL;
    gattc_cache_char_t *p_chars = NULL;
    gattc_cache_svc_t *p_svcs = NULL;

    const gattc_service_t *p_svc_16 = NULL;
    const gattc_128_service_t *p_svc_128 = NULL;

    size = sizeof(*p_svcs) + sizeof(*p_chars) * (BLE_CACHE_CHAR_NUM_MAX) +
           sizeof(*p_descs) * (BLE_CACHE_DESC_NUM_MAX);

    p_svcs = (gattc_cache_svc_t *)bes_bt_buf_malloc(size);

    if (p_svcs == NULL)
    {
        return;
    }

    p_chars = (gattc_cache_char_t *)(p_svcs + 1);
    p_descs = (gattc_cache_desc_t *)(p_chars + BLE_CACHE_CHAR_NUM_MAX);

    size = 0;
    memset(p_svcs, 0, sizeof(*p_svcs));
    // Assign character list
    p_svcs->p_char = p_chars;

    p_svc_16 = p_input->peer_service;
    p_svc_128 = p_input->peer_128_service;

    // Parse services
    for (i = 0; i < BLE_MAX_CACHE_16_SVC_NUM; i++)
    {
        if (app_ble_cache_service_needed(p_svc_16[i].service_uuid, NULL) == false)
        {
            continue;
        }
        // Validate service param
        if (p_svc_16[i].start_handle == 0 || p_svc_16[i].end_handle == 0 ||
                (p_svc_16[i].start_handle > p_svc_16[i].end_handle))
        {
            continue;
        }
        // start handle
        p_svcs->shdl = p_svc_16[i].start_handle;
        // end handle
        p_svcs->ehdl = p_svc_16[i].end_handle;
        // UUID length
        p_svcs->uuid_len = sizeof(uint16_t);
        // Split uuid
        uint8_t uuid_16_le[sizeof(uint16_t)] = {CO_SPLIT_UINT16_LE(p_svc_16[i].service_uuid)};
        // UUID
        memcpy(p_svcs->uuid, uuid_16_le, sizeof(uuid_16_le));
        // Start restore this service
        app_ble_cache_parse_service_char(p_svcs, p_chars, p_descs, p_input->peer_character,
                                         p_input->peer_128_character);
        // Check status about restore
        if (gatts_client_restore_service(connhdl, 1, p_svcs) != BT_STS_SUCCESS)
        {
            CO_LOG_ERR_1(status, CO_COMBINE_UINT16_LE(p_svcs->uuid));
        }
    }

    // Parse 128 services
    for (i = 0; i < BLE_MAX_CACHE_128_SVC_NUM; i++)
    {
        if (app_ble_cache_service_needed(0, p_svc_128[i].uuid_128_le) == false)
        {
            continue;
        }
        // Validate service param
        if (p_svc_128[i].start_handle == 0 || p_svc_128[i].end_handle == 0 ||
                (p_svc_128[i].start_handle > p_svc_128[i].end_handle))
        {
            continue;
        }
        // start handle
        p_svcs->shdl = p_svc_128[i].start_handle;
        // end handle
        p_svcs->ehdl = p_svc_128[i].end_handle;
        // UUID length
        p_svcs->uuid_len = 16;
        // UUID
        memcpy(p_svcs->uuid, p_svc_128[i].uuid_128_le, 16);
        // Start restore this service
        app_ble_cache_parse_service_char(p_svcs, p_chars, p_descs, p_input->peer_character,
                                         p_input->peer_128_character);
        // Check status about restore
        if (gatts_client_restore_service(connhdl, 1, p_svcs) != BT_STS_SUCCESS)
        {
            CO_LOG_ERR_1(status, CO_COMBINE_UINT16_LE(p_svcs->uuid));
        }
    }

    bes_bt_buf_free(p_svcs);
}
#endif /* BLE_GATT_CLIENT_CACHE */

static void app_ble_check_load_client_cache(const gap_conn_item_t *conn, const uint8_t *peer_hash)
{
#ifdef BLE_GATT_CLIENT_CACHE
    BLE_ADDR_INFO_T addr = {.addr_type = (conn->sec.peer_type & 0x01)};
    memcpy(addr.addr, conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));
    const gattc_nv_cache_t *p_nv_cache = nv_record_ble_gatt_cache_get(&addr);
    const uint8_t *local_hash = NULL;
    const uint8_t empty_hash[GAP_KEY_LEN] = {0};

    if (p_nv_cache == NULL)
    {
        CO_LOG_ERR_0(BT_STS_NOT_FOUND);
        DUMP8_E(conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));
        return;
    }

    // Check nv cache database hash first
    local_hash = p_nv_cache->client_cache.peer_database_hash;

    if (peer_hash == NULL || memcmp(peer_hash, local_hash, GAP_KEY_LEN) != 0)
    {
        CO_LOG_INFO_4(BT_STS_SERVICE_CHANGED, (peer_hash ? CO_COMBINE_UINT32_BE(peer_hash) : 0),
                      (peer_hash ? CO_COMBINE_UINT32_BE(peer_hash+12) : 0),
                      CO_COMBINE_UINT32_BE(local_hash), CO_COMBINE_UINT32_BE(local_hash+12));
        return;
    }

    // Check gatt connection database hash second
    local_hash = conn->peer.service_database_hash;

    if (memcmp(empty_hash, local_hash, GAP_KEY_LEN) != 0)
    {
        CO_LOG_INFO_2(BT_STS_ALREADY_DONE_OR_ERROR,
                      CO_COMBINE_UINT32_BE(local_hash), CO_COMBINE_UINT32_BE(local_hash+12));
        return;
    }

    app_ble_cache_restore_service(conn->connhdl, &p_nv_cache->client_cache);
#endif
}

static void app_ble_check_load_server_cache(const gap_conn_item_t *conn)
{
    ble_global_t *g = ble_get_global();
    BleDevicePairingInfo pair_info = {0};
    gatt_server_cache_t *server_cache = NULL;
    bool found = false;

    if(!conn)
    {
        DEBUG_VERBOSE(1, "%s:conn is null", __func__);
        return;
    }

    BLE_ADDR_INFO_T peer_le_addr = {.addr_type = (conn->sec.peer_type & 0x01)};
    memcpy(peer_le_addr.addr, conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));

    if (g->ble_get_specific_record != NULL)
    {
        found = g->ble_get_specific_record(conn->connhdl, (ble_bdaddr_t *)&peer_le_addr, &pair_info);
    }
    else
    {
        found = nv_record_blerec_get_paired_dev_from_addr(&pair_info, &peer_le_addr);
    }

    if (found == true)
    {
        server_cache = (gatt_server_cache_t *)bes_bt_buf_malloc(sizeof(gatt_server_cache_t));

        if (server_cache != NULL)
        {
            app_ble_parse_nv_server_cache(&pair_info.server_cache, server_cache);
            gatts_server_cache_restore(conn->connhdl, server_cache);
            bes_bt_buf_free(server_cache);
        }
    }
}

void app_ble_get_local_smp_requirements(uint16_t connhdl, ble_smp_require_t *p_require_get)
{
    smp_requirements_t *p_requirements = (smp_requirements_t *)p_require_get;
    ble_global_t *g = ble_get_global();
    const gap_conn_item_t *conn = gap_get_conn_item(connhdl);

    if (conn == NULL || p_requirements == NULL)
    {
        return;
    }

    *p_requirements = gap_get_local_smp_requirements(conn, NULL);

    // Only adjust LE SMP requirements
    if (conn->conn_type != HCI_CONN_TYPE_LE_ACL)
    {
        return;
    }

#if BLE_AUDIO_ENABLED
    bthost_cfg_t *bt_host_cfg = bt_host_get_cfg();

    if (bt_host_cfg->le_audio_enabled == true)
    {
        p_requirements->auth_req |= SMP_AUTH_SC_SUPPORT;
    }
#endif

#if defined(GFPS_ENABLED) || defined(FINDMY_ENABLED) || defined(CTKD_ENABLE)
    p_requirements->auth_req |= SMP_AUTH_SC_SUPPORT;
#endif

#ifdef GFPS_ENABLED
    uint8_t conidx = gap_zero_based_conidx(conn->con_idx);
    // Only in SMP paring start with peer request, we can set gfps flag
    if ((gfps_ble_is_connected(conidx) && gfps_ble_get_if_keybase_isDecryptedSuccessful(conidx)) || (conn->smp_conn != NULL && gfps_get_flag()))
    {
        p_requirements->auth_req |= SMP_AUTH_MITM_PROTECT;
        p_requirements->io_cap = SMP_IO_DISPLAY_YES_NO;
        gfps_set_flag(false);
    }
    else
#endif
    {
        p_requirements->auth_req &= ~SMP_AUTH_MITM_PROTECT;
        p_requirements->io_cap = SMP_IO_NO_INPUT_NO_OUTPUT;
    }

#if defined(CTKD_ENABLE)
    p_requirements->init_key_dist |= GAP_KDIST_LINKKEY;
    p_requirements->resp_key_dist |= GAP_KDIST_LINKKEY;
#endif

    if (g->ble_smp_require_modify != NULL)
    {
        g->ble_smp_require_modify(conn->connhdl, (ble_smp_require_t *)p_requirements);
    }

    if (conn->conn_flag.smp_pairing_ongoing != 0)
    {
        app_sysfreq_req(APP_SYSFREQ_USER_SMP_PAIRING, APP_SYSFREQ_208M);
    }
}

#ifdef BLE_GATT_CLIENT_CACHE
static void app_ble_build_nv_client_cache(const gatt_client_cache_t *p_input, gattc_client_cache_t *p_out)
{
    uint8_t i = 0;
    const gatt_char_cache_t *p_char_in = NULL;
    const gatt_128_char_cache_t *p_char_128_in = NULL;
    gattc_char_t *p_char_out = NULL;
    gattc_128_char_t *p_char_128_out = NULL;

    memset(p_out->peer_service, 0, sizeof(p_out->peer_service));
    memset(p_out->peer_128_service, 0, sizeof(p_out->peer_128_service));
    // Store databse hash
    memcpy(p_out->peer_database_hash, p_input->peer_database_hash, sizeof(p_input->peer_database_hash));
    // Store services
    for (i = 0; i < CO_MIN_VALUE(p_input->peer_16_service_count, BLE_MAX_CACHE_16_SVC_NUM); i++)
    {
        p_out->peer_service[i] = *(gattc_service_t *)&p_input->peer_service[i];
    }
    // Store 128 services
    for (i = 0; i < CO_MIN_VALUE(p_input->peer_128_service_count, BLE_MAX_CACHE_128_SVC_NUM); i++)
    {
        p_out->peer_128_service[i] = *(gattc_128_service_t *)&p_input->peer_128_service[i];
    }
    // Store characters
    for (i = 0; i < CO_MIN_VALUE(p_input->peer_16_character_count, BLE_MAX_CACHE_16_CHAR_NUM); i++)
    {
        p_char_in = &p_input->peer_character[i];
        p_char_out = &p_out->peer_character[i];
        p_char_out->char_value_handle = p_char_in->char_value_handle;
        p_char_out->reliable_write = p_char_in->reliable_write;
        p_char_out->writable_aux = p_char_in->writable_aux;
        p_char_out->char_prop = p_char_in->char_prop;
        p_char_out->char_uuid = p_char_in->char_uuid;
    }
    // Store 128 characters
    for (i = 0; i < CO_MIN_VALUE(p_input->peer_128_character_count, BLE_MAX_CACHE_128_CHAR_NUM); i++)
    {
        p_char_128_in = &p_input->peer_128_character[i];
        p_char_128_out = &p_out->peer_128_character[i];
        p_char_128_out->char_value_handle = p_char_128_in->char_value_handle;
        p_char_128_out->reliable_write = p_char_128_in->reliable_write;
        p_char_128_out->writable_aux = p_char_128_in->writable_aux;
        p_char_128_out->char_prop = p_char_128_in->char_prop;
        memcpy(p_char_128_out->uuid_128_le, p_char_128_in->uuid_128_le, sizeof(p_char_128_out->uuid_128_le));
    }
}
#endif /* BLE_GATT_CLIENT_CACHE */

static void app_ble_add_nv_ble_device(const gap_conn_item_t *conn, const gap_bond_data_t *bond)
{
    ble_global_t *g = ble_get_global();
    BleDevicePairingInfo *p_record = NULL;

    // No public addr or irk distributed, random addr store in nv makes no sense
    if ((bond->peer_irk_distributed == false) &&
            ((conn != NULL && conn->peer_type == BT_ADDR_TYPE_PUB_IA) ||
             ((bond->peer_type & 0x01) != BT_ADDR_TYPE_PUBLIC)))
    {
        return;
    }

    p_record = (BleDevicePairingInfo *)bes_bt_buf_malloc(sizeof(BleDevicePairingInfo));

    if (p_record == NULL)
    {
        CO_LOG_ERR_0(BT_STS_NO_RESOURCES);
        return;
    }

    memset(p_record, 0, sizeof(*p_record));
    p_record->peer_addr.addr_type = (bond->peer_type & 0x01);
    memcpy(p_record->peer_addr.addr, bond->peer_addr.address, sizeof(bt_bdaddr_t));

    p_record->EDIV = CO_COMBINE_UINT16_LE(bond->ediv);
    p_record->LOCAL_EDIV = CO_COMBINE_UINT16_LE(bond->local_ediv);
    p_record->enc_key_size = bond->enc_key_size;
    p_record->bond_info_bf |= bond->device_bonded ? CO_BIT_MASK(BONDED_STATUS_POS) : 0;
    p_record->bond_info_bf |= bond->peer_irk_distributed ? CO_BIT_MASK(BONDED_WITH_IRK_DISTRIBUTED) : 0;
    p_record->bond_info_bf |= bond->secure_pairing ? CO_BIT_MASK(BONDED_SECURE_CONNECTION) : 0;
    p_record->bond_info_bf |= bond->bonded_with_num_compare ? CO_BIT_MASK(BONDED_WITH_NUM_COMPARE) : 0;
    p_record->bond_info_bf |= bond->bonded_with_passkey_entry ? CO_BIT_MASK(BONDED_WITH_PASSKEY_ENTRY) : 0;
    memcpy(p_record->IRK, bond->peer_irk, GAP_KEY_LEN);
    memcpy(p_record->LTK, bond->ltk, GAP_KEY_LEN);
    memcpy(p_record->LOCAL_LTK, bond->local_ltk, GAP_KEY_LEN);
    memcpy(p_record->RANDOM, bond->rand, sizeof(bond->rand));
    memcpy(p_record->LOCAL_RANDOM, bond->local_rand, sizeof(bond->local_rand));
#ifdef FINDMY_ENABLED
    if (conn->adv_handle == BLE_FINDMY_ADV_HANDLE)
    {
        p_record->isFindMy = true;
    }
#endif

    if (conn && conn->conn_type == HCI_CONN_TYPE_LE_ACL)
    {
        uint8_t con_lid = gap_zero_based_conidx(conn->con_idx);

        if (g->peer_dev_name[con_lid])
        {
            memcpy(p_record->name, g->peer_dev_name[con_lid],
                   MIN(strlen(g->peer_dev_name[con_lid]), GAP_BONDED_DEVICE_NAME_LEN - 1));
        }
    }

    if (g->ble_add_record_modify != NULL)
    {
        g->ble_add_record_modify(conn ? conn->connhdl : 0xFFFF, p_record);
    }

    if (conn != NULL)
    {
        bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_SMP_NEW_PAIRED, p_record);
    }
    else
    {
        bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_CTKD_OVER_BREDR, p_record);
    }

    bes_bt_buf_free(p_record);
}

static void app_ble_update_nv_ble_bredr_ctkd_ltk(const gap_conn_item_t *conn, const uint8_t *ltk)
{
    gap_bond_data_t sec_info;
    ble_bdaddr_t ia = {{0}, conn->sec.peer_type};
    memcpy(ia.addr, &(conn->sec.peer_addr), sizeof(bt_bdaddr_t));

    if (app_ble_get_nv_ble_bond_by_addr(conn->connhdl, &ia, &sec_info) == false)
    {
        CO_LOG_ERR_0(BT_STS_NOT_FOUND);
        return;
    }

    memcpy(sec_info.ltk, ltk, GAP_KEY_LEN);
    sec_info.enc_key_size = GAP_KEY_LEN;
    app_ble_add_nv_ble_device(conn, &sec_info);
}

static void app_ble_add_nv_ble_from_bredr_key_dist(const gap_conn_item_t *conn, const uint8_t *irk)
{
    gap_bond_data_t sec_info = {0};

    sec_info.peer_type = (conn->sec.peer_type & 0x01);
    sec_info.peer_addr = conn->sec.peer_addr;
    sec_info.device_paired = true;
    sec_info.device_bonded = true;
    sec_info.secure_pairing = true;
    sec_info.peer_irk_distributed = true;
    sec_info.bonded_with_num_compare = conn->conn_flag.auth_mitm_protection;
    memcpy(sec_info.peer_irk, irk, GAP_KEY_LEN);

    app_ble_add_nv_ble_device(conn, &sec_info);
}

static void app_ble_gatt_server_cache(const gap_conn_item_t *conn, const gatt_server_cache_t *cache)
{
    if (conn == NULL || cache == NULL)
    {
        return;
    }

    ble_global_t *g = ble_get_global();
    BleDevicePairingInfo *p_record = (BleDevicePairingInfo *)bes_bt_buf_malloc(sizeof(BleDevicePairingInfo));
    bool found = false;

    if (p_record == NULL)
    {
        return;
    }

    p_record->peer_addr.addr_type = (conn->sec.peer_type & 0x01);
    memcpy(p_record->peer_addr.addr, conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));

    if (g->ble_get_specific_record != NULL)
    {
        found = g->ble_get_specific_record(conn->connhdl, (ble_bdaddr_t *)&p_record->peer_addr, p_record);
    }
    else
    {
        found = true;
    }

    if (found == true)
    {
        app_ble_build_nv_server_cache(cache, &p_record->server_cache);
        nv_record_ble_server_cache_add(&p_record->peer_addr, &p_record->server_cache);
    }

    bes_bt_buf_free(p_record);
}

static void app_ble_gatt_client_cache(const gap_conn_item_t *conn, const gatt_client_cache_t *cache)
{
#ifdef BLE_GATT_CLIENT_CACHE
    BLE_ADDR_INFO_T peer_addr = {0};
    peer_addr.addr_type = (conn->sec.peer_type & 0x01);
    memcpy(peer_addr.addr, conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));

    gattc_client_cache_t *p_client_cache = NULL;

    if (cache != NULL)
    {
        p_client_cache = (gattc_client_cache_t *)bes_bt_buf_malloc(sizeof(*p_client_cache));

        if (p_client_cache == NULL)
        {
            CO_LOG_ERR_0(BT_STS_NO_RESOURCES);
        }
        else
        {
            app_ble_build_nv_client_cache(cache, p_client_cache);
            // Write to nv
            nv_record_ble_gatt_cache_add(&peer_addr, 0, p_client_cache);
        }

        if (p_client_cache)
        {
            bes_bt_buf_free(p_client_cache);
        }
    }
#endif
}

/**
 * GAP Service
 * ===========
 *
 * The GATT Server shall contain the GAP Service. A device shall have only one instance
 * of the GAP Service in the GATT Server. The GAP Service is a GATT based service with
 * the service UUID as <<GAP Service>>.
 *
 * GAP Service shall be Mandatory support by LE Peripheral, LE Central, and BR/EDR/LE type
 * devices. It is optional for non BR/EDR/LE type devices. The suport for LE Broadcaster and
 * LE Observer devices is exclueded.
 *
 * The charactersitics requirements for the GAP Service in each of the GAP roles:
 *      Characteristics                         BR/EDR GAP Role     LE Peripheral       LE Central
 *      1) Device Name                          C1                  M                   M
 *      2) Appearance                           C1                  M                   M
 *      3) Peripheral Prefer Conn Prams         O                   O                   E
 *      4) Central Address Resolution           O                   C3                  C2
 *      5) Resolvable Private Address Only      O                   C3                  C2
 *      6) Encrypted Data Key Material          O                   O                   E
 *      7) LE GATT Security Levels              E                   O                   O
 *  C1 - Mandatory for BR/EDR/LE type devices, otherwise O
 *  C2 - Mandatory if LL privacy is supported, otherwise E
 *  C3 - Opitonal if LL privacy is supported, otherwise E
 *
 * A device that supports multiple GAP roles contains all the characteristics to meet the requirements
 * for the supported roles. The device must continue to expose the characteristics when the device
 * is operating in the role in which the characteristics are not valid.
 *
 * ## Device Name Characteristic (M)
 *
 * The Device Name shall contain the name of the device as an UTF-8 string. When the device is discoverable,
 * the Device Name shall be readable without authentication or authorization. When the device is not
 * discoverable, the Device Name should not be readable. The Device Name value may be writable. If writable,
 * authentication and authorization may be defined by a higher layer specification or be implementation
 * specific.
 *
 * The Device Name value shall be 0 to 248 octets in length. A device shall have only one instance of the
 * Device Name Charactersitic.
 *
 * Device Name Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value     Attribute Permission
 * 0xMMMM               0x2A00              Device Name         Readable W/O authen or author when discoverable
 *                                                              Optionally writable, authen and author may be defined
 */

GATT_DECL_CHAR(g_gap_service_device_name,
               GATT_CHAR_UUID_DEVICE_NAME,
               GATT_RD_REQ|GATT_WR_REQ, // Readable only when discoverable, Optional writable
               ATT_SEC_NONE);

/**
 * ## Appearance Characteristic (M)
 *
 * The Apperance defines the representation of the external appearance of the device. This
 * enable the discovering device to represent the device to the user using an icon, or a
 * string, or similar. The Appearance value shall be readable without authentication or
 * authorization. The value may be writable, if writable, authen and author may be defined
 * by a higher layer specification or be implementation specific. A device shall have only
 * one instance of the Appearance characteristic.
 *
 * Appearance Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value                 Attribute Permission
 * 0xMMMM               0x2A01              appearance enum value (2-byte)  Readable W/O authen or author
 *                                                                          Optionally writable, authen and author may be defined
 */

GATT_DECL_CHAR(g_gap_service_appearance,
               GATT_CHAR_UUID_APPEARANCE,
               GATT_RD_REQ|GATT_WR_REQ,
               ATT_SEC_NONE);

/**
 * ## Central Address Resolution Chacteristic (M)
 *
 * The Peripheral should check if the peer device supports address resolution by reading
 * this characteristic before using directed advertising where the target address is set
 * to RPA. This characterisitc defines whether the device supports privacy with address
 * resolution.
 *
 * The value shall be 1 octet in length. A device shall have only one instance of the
 * characteristic. If the characteristic is not present, then it shall be assumed that
 * the Central Address Resolution is not supported.
 *
 * Central Address Resolution Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value     Attribute Permission
 * 0xMMMM               0x2AA6              Support (1-byte)    Read Only W/O authen and author
 *
 */

GATT_DECL_CHAR(g_gap_service_central_addr_reso_supp,
               GATT_CHAR_UUID_CENTRAL_ADDRESS_RESOLUTION,
               GATT_RD_REQ,
               ATT_SEC_NONE);

/**
 * ## Resolvable Private Address Only Characteristic (O)
 *
 * The device should check if the peer will only use RPA after bonding by reading this
 * characteristic, in order to determine if it will satisfy its privacy mode as defined
 * in Section GAP 10.7.
 *
 * This characteristic defines whether the device will only use RPAs as local addresses.
 * The value shall be 1 octet in length: 0x00 only RPAs will be used as local addresses
 * after bonding; 0x01 ~ 0xFF reserved for future use.
 *
 * A device shall have only one instance of this characteristic. If the characteristic
 * is not present, then it cannot be assumed that only RPAs will be used over the air.
 *
 * Resolvable Private Address Only Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value         Attribute Permission
 * 0xMMMM               0x2AC9              RPA Only (1-byte)       Read Only W/O authen and author
 *
 */

GATT_DECL_OPTIONAL_CHAR_WITH_CONST_VALUE(g_gap_service_use_only_rpa_after_bonding,
                                         GATT_CHAR_UUID_RPA_ONLY,
                                         GATT_RD_REQ,
                                         ATT_SEC_NONE,
                                         0x00 /* 0 - only RPAs will be used as local addresses after bonding */ );

/**
 * ## Peripheral Preferred Connection Parameters (PPCP) Chacteristic (O)
 *
 * The PPCP characteristic contains the preferred connection parameters of the Peripheral.
 * The PPCP value shall be readable, authen or author may be defined by a higher layer
 * specification or be implementation specific. The PPCP value shall not be writable.
 *
 * The PPCP value shall be 8 octets in length. A device shall have oly one instance of the
 * PPCP characteristic. Each field of the value shall have the same meaning and requirements
 * as the field of LL_CONNECTION_PARAM_REQ PDU with the same name, or shall contain the
 * value 0xFFFF which indicates that no specific value is requested.
 *
 * PPCP Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xMMMM               0x2A04              Parameters (8-byte)         Read Only, authen or author may be defined
 *
 */

GATT_DECL_OPTIONAL_CHAR(g_gap_service_periph_prefer_conn_params,
                        GATT_CHAR_UUID_PERIPH_PREFER_CONN_PARAMS,
                        GATT_RD_REQ,
                        ATT_SEC_NONE);

/**
 * ## LE GATT Security Levels Characterisitc (O)
 *
 * This Char shall contian the highest security requirements of the GATT server when
 * operating on a LE connection. The value of the LE GATT Security Levels Char shall be
 * static during a connection. A device shall have at most one instance of a LE GATT
 * Security Levels Char.
 *
 * The Attribute Value is a sequence of Security Level Requirements, each with the type uint8[2].
 * Each security Level Requirement consits of a Security Mode field followed by a Secuirty Level
 * field. The Security Mode and Security Level shall be expressed as the same number as used in
 * ther definitions; e.g., mode 1 is represented as 0x01 and level 4 is represended as 0x04.
 *
 * Meeting any one of the security requirements provided for a given mode shall be sufficient for
 * the GATT server to allow the GATT client to use all the GATT procedures permitted by the
 * characteristic properties for all characteristics on the server operating in that mode.
 *
 * If any one of the security requirements specified in the LE GATT Security Levels is met, no GATT
 * procedure will fail for a secuirity-related reason. For example, the attribute value 0x01 0x04
 * for the LE GATT Security Levels characteristic means that the GATT server requires level 4
 * when operating in security mode 1 on a LE connection.
 *
 * LE GATT Security Levels Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value         Attribute Permission
 * 0xMMMM               0x2BF5              one or more sec levels  Read Only No enc No Authen No Author
 *
 * LE security mode 1 levels:
 *      Level 1 - No security (no authentication and no encryption)
 *      Level 2 - Unauthenticated pairing with encryption
 *      Level 3 - Authenticated pairing with encryption
 *      Level 4 - Authenticated LE Secure Connections pairing with encryption using a 128-bit enc key
 * LE security mode 2 levels:
 *      shall not be used when a connection is operating in mode 1 level 2/3/4
 *      Level 1 - Unauthenticated pairing with data signing
 *      Level 2 - Authenticated pairing with data signing
 * LE security mode 3 levels:
 *      shall be used to broadcast a BIG in an ISO Broadcaster or receive a BIS in a Synced Receiver
 *      Level 1 - No security (no authentication and no encryption)
 *      Level 2 - Use of unauthenticated Broadcast_Code
 *      Level 3 - Use of authenticated Broadcast_Code
 *
 */

typedef struct {
    uint8_t mode;
    uint8_t level;
} gatt_security_level_t;

GATT_DECL_OPTIONAL_CHAR(g_gap_service_le_gatt_security_levels,
                        GATT_CHAR_UUID_LE_GATT_SECURITY_LEVELS,
                        GATT_RD_REQ,
                        ATT_SEC_NONE);

/**
 * ## Encrypted Data Key Material (O)
 *
 * The Encrypted Data Key Material chanaracterisc allows advertising data associated with
 * the GAP service to be decrypted and authenticated using the key material. The character
 * shall not be writtable. It shall only be readable when authenticated and authorized.
 * When read, the key material is stored on the local device. The key material may be
 * discarded at any time on a local device.
 *
 * The Encrypted Data Key Material characteristic may support indications. When authenticated
 * and authorized, if the Encrypted Data Key characteristic value changes and the client
 * has configured the characteristic for indications, thne the characteristic shall be
 * indicated by the server to the client.
 *
 * This characteristic can be used by other services to allow those services to expose
 * separate key material for encrypted advertising data used by those services.
 *
 * Encrypted Data Key Material Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value         Attribute Permission
 * 0xMMMM               0x2B88              Key Material            Read/Indicate when auth and author, Not writable
 *
 * The Key Material is composed of a 128-bit value that is used as the session key, and
 * a 64-bit vlaue that is used as the IV for encrypting and authenticating the Encrypted
 * Data. The server should update the Key Material periodically.
 *
 */

GATT_DECL_OPTIONAL_CHAR_WITH_FLAG(g_gap_service_enc_data_key_material,
                                  GATT_CHAR_UUID_ENCRYPTED_DATA_KEY_MATERIAL,
                                  GATT_RD_REQ|GATT_IND_PROP,
                                  ATT_RD_MITM_AUTH|ATT_RD_AUTHOR,
                                  ATT_FLAG_IND_AUTH);

// GAP Service Declaration

GATT_DECL_PRI_SERVICE(g_gap_service, GATT_UUID_GAP_SERVICE);

static const gatt_attribute_t g_gap_service_attr_list[] = {
    /* Service */
    gatt_attribute(g_gap_service),
    /* Characteristics */
    gatt_attribute(g_gap_service_device_name),
    gatt_attribute(g_gap_service_appearance),
    gatt_attribute(g_gap_service_central_addr_reso_supp),
    gatt_attribute(g_gap_service_le_gatt_security_levels),
#if (BLE_USE_ENC_DATA_KEY_MATERIAL_CHAR == 1)
    gatt_attribute(g_gap_service_enc_data_key_material),
#endif
#if (BLE_LOCAL_USE_RPA_ONLY_AFTER_BONDING == 1)
    gatt_attribute(g_gap_service_use_only_rpa_after_bonding),
#endif
    gatt_attribute(g_gap_service_periph_prefer_conn_params), // keep this as last characteristic
};

/**
 * Gatt Service
 * ============
 *
 * Only one instance of the Gatt Service shall be exposed on a Gatt Server. Below are
 * the characteristics may be present in the server and may be supported be the client.
 *      1) Service Changed
 *         - M if server can add/change/remove service, otherwise O
 *         - M for client
 *      2) Client Supported Features
 *         - M if server support Database Hash and Service Changed or
 *             if server support EATT or Multiple Variable Length Notification, otherwise excluded
 *         - O for client
 *      3) Database Hash
 *         - O for server
 *         - O for client
 *      4) Server Supported Features
 *         - M if server support any of the features in <server supported fetures>, otherwise O
 *         - O for client
 *
 * ## Service Changed Characteristic (M)
 *
 * The Service Changed characteristic is a control-point attribute that shall be used to indicate
 * to connected device that services have changed. It shall be used to indicate to clients that
 * have a trusted relationship (i.e. bond) with the server when GATT based services have changed
 * when they re-connect to the server.
 *
 * This Char Value shall be configured to be indicated using the CCCD by a client. Indications
 * caused by changes to this Char Value shall be considered lost if the client has erroneously
 * not enabled indications in the CCCD.
 *
 * The Char Value is two 16-bit Attribute Handles concatenated together indicating the beginning
 * and ending Attribute Handles affected by an addition, removeal, or modification to a service
 * on the server. A change to a characteristic value is not considered a modification of the
 * service. If a change has been made to any of the <<Gatt Service>> characteristic values other than
 * the Service Changed Char Value and the Client Supported Features Char Value, i.e., the Database Hash
 * Char Value or Server Supported Features Char Value is changed, the range shall also include the
 * beginning and ending Attribute Handle for the <<Gatt Service>>.
 *
 * A GATT based service is considered modified if the binding of the Attribute Handles to the
 * associated Attributes grouped within a server definition are changed. Any change to the <<Gatt
 * Service>> definition characteristic values other than the Service Changed Char Value and
 * the Client Supported Features Char Value themselves shall also be considered a modification.
 *
 * The Service Changed characteristic Attribute Handle on the server shall not change if the
 * server has a trusted relationship with any client.
 *
 * The Attribute information that shall be cached by a client is the Attribute Handles of all server
 * attributes and the <<GATT Service>> characteristics values.
 *
 * There shall be only one instance of the Service Changed within the Gatt Service definition.
 * A Service Changed Char Value shall exist for each client with a trusted relationship.
 *
 * If GATT based services on the server cannot be changed during the usable lifetime of the device,
 * the Service Changed characteristic shall not exist on the server and the client does not need
 * to need to ever perform service discovery after the initial service discovery for that server.
 *
 * If the Service Changed Char exists on the server, the Characteristic Value Indication support
 * on the server is mandatory. The client shall support Characteristic Value Indication of the
 * Service Changed Char.
 *
 * Service Changed Characteristic Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xNNNN               0x2803              Char Prop = 0x20            Read Only
 *                                          0xMMMM Char Value Handle
 *                                          0x2A05 - <Service Changed>
 * Service Changed Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xMMMM               0x2A05              0xSSSS Start Affected Range Not Readable, Not Writable
 *                                          0xTTTT End Affected Range
 */

GATT_DECL_CHAR(g_gatt_service_changed,
               GATT_CHAR_UUID_SERVICE_CHANGED,
               GATT_IND_PROP,
               ATT_SEC_NONE);

GATT_DECL_CCCD_DESCRIPTOR(g_gatt_service_changed_cccd,
                          ATT_SEC_NONE);

typedef struct {
    uint16_t start_affected_handle;
    uint16_t end_affected_handle;
} gatt_service_changed_t;

/**
 * ## Client Supported Features Characteristic (M)
 *
 * The Client Support Features characteristic is used by the client to inform the server which
 * features are supported by the client. If the char exists on the server, the client may update
 * the Client Support Features bit field. If a client feature bit is set by a client and the
 * server supports that feature, the server shall fulfill all requirements associated with
 * this feature when communicating with this client. If a client feature bit is not set by the
 * client, then the server shall not use any of the features associated with that bit when
 * communicating with this client.
 *
 * Client Support Features Characteristic Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xNNNN               0x2803              Char Prop = 0x0A            Read Only
 *                                          0xMMMM Char Value Handle
 *                                          0x2B29
 * Client Support Features Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xMMMM               0x2B29              0xXX...XX -                 Readable, Writable
 *                                          Variable Length Client Features
 *
 * The Client Supported Features Char Value is an array of octets, each of which is a bit field.
 * Below is the allocation of these bits, all bits not listed are reserved for future use. The
 * array should not have any trailing zero octets. If any octet does not appear in the attrubte
 * value because it is too short, the server shall behave as if that octet were present with a
 * value of zero. The default value shall be all bits set to zero.
 *
 * There shall be only one instance of the Client Supported Features characteristic within the
 * Gatt Service definition. A Client Supported Features Char Value shall exist for each connected
 * client. For clients with a trusted relationship, the Char Value shall be persistent across
 * connections. For clients without a trusted relationship the Char Value shall be set to the
 * default value at each connection.
 *
 * The Attribute Handle of the Client Supported Features characteristic on the server shall
 * not change during a connection or if the server has a trusted relationship with any client.
 *
 * A client shall not clear any bits it has set. The server shall respond to any such request
 * with the Error Code of Value Not Allowed (0x13).
 *
 */

GATT_DECL_CHAR(g_gatt_client_supp_features,
               GATT_CHAR_UUID_CLIENT_SUPP_FEATURES,
               GATT_RD_REQ | GATT_WR_REQ,
               ATT_SEC_NONE);

/**
 * ## Server Supported Features Characteristic (M)
 *
 * The Server Supported features characteristic is a read-only characteristic that shall be used
 * to indicate support for server features. The server shall set a bit only if the corresponding
 * feature is supported. There shall be only one instance of the Server Supported Features
 * characteristic within the Gatt Service definition.
 *
 * Server Support Features Characteristic Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xNNNN               0x2803              Char Prop = 0x02            Read Only
 *                                          0xMMMM Char Value Handle
 *                                          0x2B3A
 * Server Support Features Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xMMMM               0x2B3A              0xUU - Features             Read Only
 *
 * The Server Supported Features Char Value is an array of octets, each of which is a bit field.
 * Below is the allocation of these bits, all bits not listed are reserved for future use. The
 * array should not have any trailing zero octets.
 *
 * If any octet does not appear in the attribute value because it is too short, the client shall
 * behave as if that octet were presnet with the value of zero.
 *
 */

GATT_DECL_CHAR(g_gatt_server_supp_features,
               GATT_CHAR_UUID_SERVER_SUPP_FEATURES,
               GATT_RD_REQ,
               ATT_SEC_NONE);

/**
 * Database Hash Characteristic (O)
 *
 * The Database Hash characteristic contains the result of a hash function applied to the service
 * definitions in the GATT database. The client may read the characteristic at any time to
 * determine if services have been added, removed, or modified. If any of the input fields to the
 * hash function have changed, the server shall calculate a new Database Hash and update the
 * characteristic value. The Database Hash characteristic is a read-only attribute.
 *
 * There is only one instance of the Database Hash characteristic within the Gatt Service
 * definition. The same Database Hash value is used for all clients, whether a trusted
 * relationship exists or not.
 *
 * In order to read the value of this characterisitc the client shall always use the
 * Gatt Read Using Char UUID. The Starting Handle should be set to 0x0001 and the Ending
 * Handle should be set to 0xFFFF. If a client reads the value of this characteristic
 * while the server is re-calculating the hash following a change to the database, the
 * server shall return the new hash, delaying its response until it is available.
 *
 * Database Hash Characteristic Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xNNNN               0x2803              Char Prop = 0x02            Read Only
 *                                          0xMMMM Char Value Handle
 *                                          0x2B2A
 * Database Hash Char Value Declaration
 * Attribute Handle     Attribute Type      Attribute Value             Attribute Permission
 * 0xMMMM               0x2B2A              uint128 database hash       Read Only
 *
 * Database Hash Calaculation
 *
 * The Database Hash shall be cacluated according to RFC-4493. This RFC defines
 * the Cipher-based Message Authentication Code (CMAC) using AES-128 as the
 * block cipher function, also known as AES-CMAC.
 *
 * The inputs to AES-CMAC are:
 *      - m is the variable length data to be hashed
 *      - k is the 128-bit key, which shall be all zero
 *
 * The 128-bit databash hash is generated as AES-CMACk(m), where m is calculated as:
 *
 * In ascending order of attribute handles, starting with the first handle,
 * concatenate the fields Attribute Handle, Attribute Type, and Attribute Value
 * if the attribute has one of the following types: <<Primary Service>>, <<Secondary
 * Service>>, <<Included Service>>, <<Characteristic>>, or <<Characteristic Extended
 * Properties>>; concatenate the fields Attribute Handle and Attribute Type if the
 * attribute has one of the following types: <<Characteristic User Description>>,
 * <<Client Characteristic Configuration>>, <<Server Characteristic Configuration>>,
 * <<Characteristic Format>>, or <<Charactersitic Aggregate Format>>; and ignore the
 * attribute if it has any other type, such attributes are not parot of the concatenation.
 *
 * For each Attribute Handle, the fields shall be concatenated in the order given above.
 * The byte order used for each field or sub-field value shall be little-endian. If a
 * field contains sub-fields, the subfields shall be concatenated in the order they
 * appear. For instance, a characteristic declaration value of {0x02, 0x0005, 0x2A00}
 * is represented after contenation as 02 05 00 00 2A.
 *
 * If the length of m is not a multiple of the AES-CMAC block length of 128 bits,
 * padding shall be applied as specified in RFC-4493 Section 2.4.
 *
 */

GATT_DECL_OPTIONAL_CHAR(g_gatt_server_database_hash,
                        GATT_CHAR_UUID_DATABASE_HASH,
                        GATT_RD_REQ,
                        ATT_SEC_NONE);

// Gatt Service Declaration

GATT_DECL_PRI_SERVICE(g_gatt_service, GATT_UUID_GATT_SERVICE);

static const gatt_attribute_t g_gatt_service_attr_list[] = {
    /* Service */
    gatt_attribute(g_gatt_service),
    /* Characteristics */
    gatt_attribute(g_gatt_service_changed),
    /* Descriptor */
    gatt_attribute(g_gatt_service_changed_cccd),
    gatt_attribute(g_gatt_client_supp_features),
    gatt_attribute(g_gatt_server_supp_features),
    gatt_attribute(g_gatt_server_database_hash), // keep this as last characteristic
};

static const gatt_attribute_t g_gatt_service_attr_list_without_db_hash[] = {
    /* Service */
    gatt_attribute(g_gatt_service),
    /* Characteristics */
    gatt_attribute(g_gatt_service_changed),
        /* Descriptor */
        gatt_attribute(g_gatt_service_changed_cccd),
    gatt_attribute(g_gatt_client_supp_features),
    gatt_attribute(g_gatt_server_supp_features),
};

#ifndef BLE_ONLY_ENABLED

/**
 * SDP Requirements - GAP Service
 *
 * A BR/EDR or BR/EDR/LE device that supports a GATT Server accessible over the
 * BR/EDR physical and that supports only one of ATT or EATT shall public the
 * SDP record shown below first table; if both ATT and EATT are supported, the
 * device shall publish the SDP record shown below second table.
 *
 * The GAP Service Start Handle shall be set to the attribute handle of the
 * <<GAP Service>> service declaration. The GAP Service End Handle shall be set
 * to the attribute handle of the last attribute within the <<GAP Service>>
 * service definition group.
 *
 * If a BR/EDR or BR/EDR/LE device supports a GATT-based service on the BR/EDR
 * transport, the service shall exist in the SDP Server and the GATT Server.
 *
 */

const uint8_t _gap_service_browse_group[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(3),
    SDP_DE_UUID_H1_D2,
    0x10, 0x02,
};

const uint8_t _gap_service_class_id_list[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(3),
    SDP_DE_UUID_H1_D2,
    SDP_SPLIT_16BITS_BE(GATT_UUID_GAP_SERVICE),
};

const uint8_t _gap_service_protocol_descriptor_list[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(19),
    SDP_DE_DESEQ_8BITSIZE_H2_D(6),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_L2CAP,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(PSM_ATT),
    SDP_DE_DESEQ_8BITSIZE_H2_D(9),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_ATT,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GAP_SERVICE_START_HANDLE), // GAP Service Start Handle
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GAP_SERVICE_END_HANDLE), // GAP Service End Handle
};

const uint8_t _gap_service_additional_protocol_descriptor_list[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(21),
    SDP_DE_DESEQ_8BITSIZE_H2_D(19),
    SDP_DE_DESEQ_8BITSIZE_H2_D(6),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_L2CAP,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(PSM_EATT),
    SDP_DE_DESEQ_8BITSIZE_H2_D(9),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_ATT,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GAP_SERVICE_START_HANDLE), // GAP Service Start Handle
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GAP_SERVICE_END_HANDLE), // GAP Service End Handle
};

static const bt_sdp_record_attr_t _gap_service_sdp_attrs[] = { // list attr id in ascending order
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_SERVICE_CLASS_ID_LIST, _gap_service_class_id_list),
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_PROTOCOL_DESC_LIST, _gap_service_protocol_descriptor_list),
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_BROWSE_GROUP_LIST, _gap_service_browse_group),
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_ADDITIONAL_PROT_DESC_LISTS, _gap_service_additional_protocol_descriptor_list),
};

/**
 * SDP Requirements - Gatt Service
 *
 * A device that supports Gatt Over BR/EDER and only one of ATT or EATT shall publish
 * the SDP record shown below frist table; if both ATT and EATT are supported, the device
 * shall publish the SDP record shown below the second table.
 *
 * The Gatt Service Start Handle shall be set to the attribute handle of the <<Gatt Service>>
 * service declaration. The Gatt Service End Handle shall be set to the attribute handle of
 * the last attribute within the <<Gatt Service>> service definition group.
 *
 */

const uint8_t _gatt_service_browse_group[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(3),
    SDP_DE_UUID_H1_D2,
    0x10, 0x02,
};

const uint8_t _gatt_service_class_id_list[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(3),
    SDP_DE_UUID_H1_D2,
    SDP_SPLIT_16BITS_BE(GATT_UUID_GATT_SERVICE),
};

const uint8_t _gatt_service_protocol_descriptor_list[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(19),
    SDP_DE_DESEQ_8BITSIZE_H2_D(6),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_L2CAP,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(PSM_ATT),
    SDP_DE_DESEQ_8BITSIZE_H2_D(9),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_ATT,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GATT_SERVICE_START_HANDLE), // GATT Service Start Handle
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GATT_SERVICE_END_HANDLE), // GATT Service End Handle
};

const uint8_t _gatt_service_additional_protocol_descriptor_list[] = {
    SDP_DE_DESEQ_8BITSIZE_H2_D(21),
    SDP_DE_DESEQ_8BITSIZE_H2_D(19),
    SDP_DE_DESEQ_8BITSIZE_H2_D(6),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_L2CAP,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(PSM_EATT),
    SDP_DE_DESEQ_8BITSIZE_H2_D(9),
    SDP_DE_UUID_H1_D2,
    SERV_UUID_ATT,
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GATT_SERVICE_START_HANDLE), // GATT Service Start Handle
    SDP_DE_UINT_H1_D2,
    SDP_SPLIT_16BITS_BE(GATT_SERVICE_END_HANDLE), // GATT Service End Handle
};

static const bt_sdp_record_attr_t _gatt_service_sdp_attrs[] = { // list attr id in ascending order
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_SERVICE_CLASS_ID_LIST, _gatt_service_class_id_list),
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_PROTOCOL_DESC_LIST, _gatt_service_protocol_descriptor_list),
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_BROWSE_GROUP_LIST, _gatt_service_browse_group),
    SDP_DEF_ATTRIBUTE(SERV_ATTRID_ADDITIONAL_PROT_DESC_LISTS, _gatt_service_additional_protocol_descriptor_list),
};

#endif /* BLE_ONLY_ENABLED */

bt_status_t app_ble_gatt_server_send_service_change(uint32_t con_bfs)
{
    gatt_service_changed_t change;
    gatt_char_notify_t indicate = {NULL};

    change.start_affected_handle = co_host_to_uint16_le(0x0001);
    change.end_affected_handle = co_host_to_uint16_le(0xFFFF);

    indicate.character = g_gatt_service_changed;
    return gatts_send_value_indication(con_bfs, &indicate, (uint8_t *)&change, sizeof(change));
}

#if BLE_GATT_CLIENT_SUPPORT
static bt_status_t app_ble_gatt_send_local_client_supp_features(gatt_prf_t *prf, gatt_peer_character_t *c)
{
    if (prf == NULL)
    {
        return BT_STS_INVALID_PARM;
    }

    ble_global_t *g = ble_get_global();
    gap_conn_item_t *conn = gap_get_conn_item(prf->connhdl);

    /**
     * The Client Support Features characteristic is used by the client to inform the server which
     * features are supported by the client. If the char exists on the server, the client may update
     * the Client Support Features bit field.
     *
     */
    if (conn)
    {
        uint8_t local_client_supp_features = 0;
        local_client_supp_features |= g->gattc_supp_eatt_bearer ? GATT_CLIENT_FEAT_EATT_BEARER : 0;
        local_client_supp_features |= g->gattc_supp_robust_caching ? GATT_CLIENT_FEAT_ROBUST_CACHING : 0;
        local_client_supp_features |= g->gattc_supp_recv_multi_notify ? GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY : 0;
        return gattc_write_character_value(prf, c, &local_client_supp_features, sizeof(uint8_t));
    }
    else
    {
        CO_LOG_ERR_1(BT_STS_INVALID_CONN_HANDLE, prf->connhdl);
        return BT_STS_FAILED;
    }
}
#endif

static void app_ble_gatt_cache_peer_client_aware_the_change(uint16_t connhdl)
{
    ble_global_t *g = ble_get_global();
    BleDevicePairingInfo pair_info = {0};
    bool found = false;
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);
    if (conn == NULL)
    {
        return;
    }

    BLE_ADDR_INFO_T peer_le_addr = {.addr_type = (conn->sec.peer_type & 0x01)};
    memcpy(peer_le_addr.addr, conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));

    if (g->ble_get_specific_record != NULL)
    {
        found = g->ble_get_specific_record(conn == NULL ? 0xFFFF : conn->connhdl, (ble_bdaddr_t *)&peer_le_addr, &pair_info);
    }
    else
    {
        found = nv_record_blerec_get_paired_dev_from_addr(&pair_info, &peer_le_addr);
    }

    if (found == true && conn->peer.gatt_service_change_unaware == true)
    {
        conn->peer.gatt_service_change_unaware = false;
        pair_info.server_cache.service_change_unaware = false;
        nv_record_ble_server_cache_add(&pair_info.peer_addr, &pair_info.server_cache);
    }
}

static void app_ble_gatt_cache_recv_service_changed_confirm(uint16_t connhdl)
{
    app_ble_gatt_cache_peer_client_aware_the_change(connhdl);
}

static void app_ble_gatt_eatt_created_handler(uint8_t conidx, uint16_t mtu)
{
    ble_event_t cb_event = {0};

    cb_event.evt_type = BLE_CREDIT_BASED_CONN_REQ_EVENT;
    cb_event.p.credit_based_conn_req_handled.conidx = gap_zero_based_conidx(conidx);
    cb_event.p.credit_based_conn_req_handled.mtu = mtu;

    app_ble_global_handle(&cb_event, NULL);
}

static void app_ble_gatt_gen_local_hash_complete(uint16_t connhdl, int error_code, const uint8_t *hash)
{
    ble_global_t *g = ble_get_global();
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);
    uint32_t token = 0;

    if (conn == NULL)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_CONN_HANDLE, connhdl);
        return;
    }

    token = g->gatt_hash_read_token[gap_zero_based_conidx(conn->con_idx)];

    if (error_code || hash == NULL)
    {
        CO_LOG_ERR_1(BT_STS_GEN_DATABASE_HASH_FAILED, error_code);
        gatts_send_read_rsp(connhdl, token, ATT_ERROR_DATABASE_OUT_OF_SYNC, NULL, 0);
        return;
    }

    CO_LOG_INFO_S_3(BT_STS_GATT_DATABASE_HASH_VALUE, LDHS, CO_COMBINE_UINT32_BE(hash),
        CO_COMBINE_UINT32_BE(hash+4), CO_COMBINE_UINT32_BE(hash+12));

    gatts_send_read_rsp(connhdl, token, 0, hash, GAP_KEY_LEN);
}

static void app_ble_gap_generate_local_database_hash(uint16_t connhdl)
{
    gatts_gen_visible_svc_database_hash(connhdl, app_ble_gatt_gen_local_hash_complete);
}

static void app_ble_gatt_recv_databash_hash_request(uint8_t conidx, uint16_t connhdl, uint32_t token)
{
    ble_global_t *g = ble_get_global();

    app_ble_gatt_cache_peer_client_aware_the_change(connhdl);

    g->gatt_hash_read_token[gap_zero_based_conidx(conidx)] = token;

    app_ble_gap_generate_local_database_hash(connhdl);
}

static void app_ble_gatt_recv_peer_sec_levels(uint16_t connhdl, gap_security_levels_t sec_level)
{
    if (sec_level.link_sec_level)
    {
        gap_set_security_level(connhdl, sec_level.link_sec_level);
    }

    if (sec_level.data_sign_sec_exist)
    {
        gap_set_data_sign_security(connhdl, sec_level.data_sign_sec_level);
    }
}

static bool app_ble_gatt_server_callback(gatt_svc_t *svc, gatt_server_event_t event, gatt_server_callback_param_t param)
{
    gap_config_t cfg = gap_get_config();
    ble_global_t *g = ble_get_global();

    switch (event)
    {
        case GATT_SERV_EVENT_REG_SRVC_CMP:
        {
            CO_LOG_INFO_S_1(BT_STS_SVC_REGISTER, REGC, param.reg_svc_cmp->status);
            break;
        }
        case GATT_SERV_EVENT_CONN_OPENED:
        {
            CO_LOG_INFO_S_3(BT_STS_GATT_SERVICE, GOPN, param.opened->service, g_gatt_service, g_gap_service);
            gap_conn_item_t *conn = param.opened->conn;
            if (param.opened->service == g_gatt_service)
            {
                if (g->gatts_supp_database_hash && conn->peer.gatt_service_change_unaware)
                {
                    app_ble_gatt_server_send_service_change(gap_conn_bf(conn->con_idx)); // server shall not send other ntf before recv cfm
                }
            }
            break;
        }
        case GATT_SERV_EVENT_CHAR_READ:
        {
            gatt_server_char_read_t *p = param.char_read;
            const uint8_t *c = p->character;
            if (c == g_gap_service_device_name)
            {
                uint8_t name_length = 0;
                const char *device_name = NULL;
                device_name = gap_local_le_name(&name_length);
                if (name_length == 0 || device_name == NULL || p->value_offset > name_length)
                {
                    return false; // return empty name;
                }
                /* when the device is not discoverable, the device name characteristic
                 * should not be readable. */
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0,
                                    (uint8_t *)device_name + p->value_offset, name_length - p->value_offset);
                return true;
            }
            else if (c == g_gap_service_appearance)
            {
                uint8_t appearance[2] = {CO_SPLIT_UINT16_LE(g->appearance_uuid_le)};
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, appearance, sizeof(uint16_t));
                return true;
            }
            else if (c == g_gap_service_central_addr_reso_supp)
            {
                uint8_t central_addr_reso_support = cfg.address_reso_support;
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, (uint8_t *)&central_addr_reso_support, sizeof(uint8_t));
                return true;
            }
            else if (c == g_gap_service_use_only_rpa_after_bonding)
            {
                if (g->gap_only_use_rpa_after_bonding)
                {
                    uint8_t only_use_rpa_after_bonding = 0; /* 0 - only RPAs will be used as local addresses after bonding */
                    gatts_send_read_rsp(p->conn->connhdl, p->token, 0, &only_use_rpa_after_bonding, sizeof(uint8_t));
                    return true;
                }
            }
            else if (c == g_gap_service_periph_prefer_conn_params)
            {
                gap_conn_prefer_params_t param_le = {0};
                // Some spec value or contain the value 0xFFFF which indicates that no specific value is requested.
                memset(&param_le, 0xFF, sizeof(param_le));
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, (uint8_t *)&param_le, sizeof(gap_conn_prefer_params_t));
                return true;
            }
            else if (c == g_gap_service_le_gatt_security_levels)
            {
                gatt_security_level_t sec[3];
                gap_security_levels_t sec_levels =
                {
#if (BLE_AUDIO_ENABLED)
                    .link_sec_level = GAP_SEC_UNAUTHENTICATED,
#endif
                };
                int count = 0;
                if (sec_levels.link_sec_level)
                {
                    sec[count].mode = 1;
                    sec[count].level = sec_levels.link_sec_level;
                    count += 1;
                }
                if (sec_levels.data_sign_sec_exist)
                {
                    sec[count].mode = 2;
                    sec[count].level = sec_levels.data_sign_sec_level;
                    count += 1;
                }
                if (sec_levels.big_sec_level)
                {
                    sec[count].mode = 3;
                    sec[count].level = sec_levels.big_sec_level;
                    count += 1;
                }
                if (count)
                {
                    gatts_send_read_rsp(p->conn->connhdl, p->token, 0, (uint8_t *)&sec, sizeof(gatt_security_level_t) * count);
                    return true;
                }
            }
            else if (c == g_gap_service_enc_data_key_material)
            {
                const gap_encrypted_data_key_material_t key = {.is_exist = false};
                if (key.is_exist)
                {
                    gatts_send_read_rsp(p->conn->connhdl, p->token, 0, (uint8_t *)&key.data, sizeof(gap_key_material_t));
                    return true;
                }
            }
            else if (c == g_gatt_client_supp_features)
            {
                /**
                 * The Client Support Features characteristic is used by the client to inform the server which
                 * features are supported by the client. If the char exists on the server, the client may update
                 * the Client Support Features bit field.
                 *
                 * A Client Supported Features Char Value shall exist for each connected
                 * client. For clients with a trusted relationship, the Char Value shall be persistent across
                 * connections. For clients without a trusted relationship the Char Value shall be set to the
                 * default value at each connection.
                 *
                 */
                gap_conn_item_t *conn = p->conn;
                if (conn)
                {
                    uint8_t peer_client_supp_features = 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_eatt_bearer ? GATT_CLIENT_FEAT_EATT_BEARER : 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_robust_caching ? GATT_CLIENT_FEAT_ROBUST_CACHING : 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_recv_multi_notify ? GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY : 0;
                    gatts_send_read_rsp(p->conn->connhdl, p->token, 0, &peer_client_supp_features, sizeof(uint8_t));
                    return true;
                }
            }
            else if (c == g_gatt_server_supp_features)
            {
                uint8_t features = g->gatts_supp_eatt_bearer ? GATT_SERVER_FEAT_EATT_BEARER : 0;
                gatts_send_read_rsp(p->conn->connhdl, p->token, 0, &features, sizeof(uint8_t));
                return true;
            }
            else if (c == g_gatt_server_database_hash)
            {
                if (g->gatts_supp_database_hash)
                {
                    app_ble_gatt_recv_databash_hash_request(svc->con_idx, svc->connhdl, p->token);
                    return true;
                }
            }

            return false;
        }
        case GATT_SERV_EVENT_CHAR_WRITE:
        {
            gatt_server_char_write_t *p = param.char_write;
            const uint8_t *c = p->character;
            if (c == g_gap_service_device_name)
            {
                // Device max name present is control by app layer
                uint8_t name_len_min = CO_MIN_VALUE(APP_DEVICE_NAME_MAX_LEN, p->value_len + 1);
                char *name_val = NULL;
                // Only valid to modify when value exist
                if (p->value_offset == 0 && p->value_len && p->value)
                {
                    CO_LOG_INFO_WITH_STR_1(BT_STS_GATT_DEVICE_NAME, (char *)p->value, p->value_len);
                    // Dynamic alloc name
                    name_val = (char *)bes_bt_buf_malloc(name_len_min);
                    if (name_val == NULL)
                    {
                        p->rsp_error_code = ATT_ERROR_INSUFF_RESOURCES;
                        return false;
                    }
                    memcpy(name_val, p->value, name_len_min - 1);
                    // Terminate character
                    name_val[name_len_min - 1] = '\0';
                    // Free previous name value
                    if (g->ble_dev_name != NULL)
                    {
                        bes_bt_buf_free(g->ble_dev_name);
                    }
                    // Record in app layer
                    g->ble_dev_name = name_val;
                    // Record and set ptr to btdrv
                    bt_set_ble_local_name(name_val);
                    // Record in factory
                    // factory_section_set_ble_name(name_val);
                }
                else
                {
                    p->rsp_error_code = ATT_ERROR_VALUE_NOT_ALLOWED;
                    return false;
                }
            }
            else if (c == g_gap_service_appearance)
            {
                if (p->value_offset == 0 && p->value_len == sizeof(uint16_t))
                {
                    CO_LOG_INFO_S_1(BT_STS_GATT_APPEARANCE, WRAP, CO_COMBINE_UINT16_LE(p->value));
                }
                else
                {
                    p->rsp_error_code = (p->value_offset > sizeof(uint16_t )) ? ATT_ERROR_INVALID_OFFSET : ATT_ERROR_VALUE_NOT_ALLOWED;
                    return false;
                }
            }
            else if (c == g_gatt_client_supp_features)
            {
                gap_conn_item_t *conn = p->conn;
                if (conn && p->value_offset == 0 && p->value_len)
                {
                    /* A client shall not clear any bits it has set. The server shall respond to any such request
                     * with the Error Code of Value Not Allowed (0x13). */
                    uint8_t peer_client_supp_features = 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_eatt_bearer ? GATT_CLIENT_FEAT_EATT_BEARER : 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_robust_caching ? GATT_CLIENT_FEAT_ROBUST_CACHING : 0;
                    peer_client_supp_features |= conn->peer.gatt_client_supp_recv_multi_notify ? GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY : 0;
                    if ((p->value[0] & peer_client_supp_features) == peer_client_supp_features)
                    {
                        peer_client_supp_features = p->value[0];
                        conn->peer.gatt_client_supp_eatt_bearer = (peer_client_supp_features & GATT_CLIENT_FEAT_EATT_BEARER) ? 1 : 0;
                        conn->peer.gatt_client_supp_robust_caching = (peer_client_supp_features & GATT_CLIENT_FEAT_ROBUST_CACHING) ? 1 : 0;
                        conn->peer.gatt_client_supp_recv_multi_notify = (peer_client_supp_features & GATT_CLIENT_FEAT_MULT_VALUE_NOTIFY) ? 1 : 0;
                        CO_LOG_INFO_S_2(BT_STS_GATT_CLIENT_SUPP_FEATURE, CFET, conn->connhdl, peer_client_supp_features);
                    }
                    else
                    {
                        p->rsp_error_code = ATT_ERROR_VALUE_NOT_ALLOWED;
                        return false;
                    }
                }
            }

            gatts_send_write_rsp(p->conn->connhdl, p->token, p->rsp_error_code);
            break;
        }
        case GATT_SERV_EVENT_INDICATE_CFM:
        {
            gatt_server_indicate_cfm_t *confirm = param.confirm;
            if (confirm->character == g_gatt_service_changed)
            {
                app_ble_gatt_cache_recv_service_changed_confirm(svc->connhdl);
            }
            break;
        }
        case GATT_SERV_EVENT_DESC_READ:
        {
            gatt_server_desc_read_t *p = param.desc_read;
            uint16_t cccd_config = 0x0002;
            cccd_config = co_host_to_uint16_le(cccd_config);
            gatts_send_read_rsp(p->conn->connhdl, p->token, 0, (uint8_t *)&cccd_config, sizeof(uint16_t));
            break;
        }
        case GATT_SERV_EVENT_EATT_CREATED:
        {
            gatt_server_eatt_created_t *p = param.eatt_created;
            app_ble_gatt_eatt_created_handler(p->con_idx, p->mtu);
            break;
        }
        case GATT_SERV_EVENT_DESC_WRITE:
        default:
        {
            break;
        }
    }

    return true;
}

#if BLE_GATT_CLIENT_SUPPORT
static void app_ble_client_discover_basic_service(uint16_t connhdl)
{
    ble_global_t *g = ble_get_global();
    gatt_prf_t *prf = gattc_get_profile(g->gattc_profile_id, connhdl);

    app_ble_gatt_read_peer_character_value(connhdl, GATT_CHAR_UUID_APPEARANCE);
    app_ble_gatt_read_peer_character_value(connhdl, GATT_CHAR_UUID_DEVICE_NAME);
    // Check start mtu exec and basic service discovery,if gfps enable, do not mtu exchange
#if !defined(GFPS_ENABLED)
    gatt_start_att_mtu_exchange(connhdl, 0);
#endif
    gattc_discover_service(prf, GATT_UUID_GAP_SERVICE, NULL);
    gattc_discover_service(prf, GATT_UUID_GATT_SERVICE, NULL);
}

static void app_ble_client_recv_peer_service_changed(gatt_prf_t *prf)
{
    ble_event_t cb_event;

    app_ble_clr_gatt_cli_cache_by_connhdl(prf->connhdl);

    gattc_discover_service(prf, GATT_UUID_GAP_SERVICE, NULL);
    gattc_discover_service(prf, GATT_UUID_GATT_SERVICE, NULL);

    memset(&cb_event, 0, sizeof(ble_event_t));

    cb_event.evt_type = BLE_GATT_SVC_CHANGED_EVENT;
    cb_event.p.gatt_svc_changed.conidx = gap_zero_based_conidx(prf->con_idx);
    cb_event.p.gatt_svc_changed.connhdl = prf->connhdl;
    app_ble_global_handle(&cb_event, NULL);
}

static void app_ble_client_recv_peer_device_name(gatt_prf_t *prf, const uint8_t *val, uint8_t len)
{
    ble_global_t *g = ble_get_global();
    uint8_t conidx = gap_zero_based_conidx(prf->con_idx);
    uint8_t value_len = 0;
    ble_event_t cb_event;

    if (val && len)
    {
        if (g->peer_dev_name[conidx])
        {
            bes_bt_buf_free(g->peer_dev_name[conidx]);
            g->peer_dev_name[conidx] = NULL;
        }
        // Max len up to GAP_MAX_DEVICE_NAME_LEN
        value_len = (len <= GAP_MAX_DEVICE_NAME_LEN) ?
                    len : GAP_MAX_DEVICE_NAME_LEN;
        g->peer_dev_name[conidx] = (char *)bes_bt_buf_malloc(value_len + 1);
        // Tail with 0
        if (g->peer_dev_name[conidx])
        {
            memcpy((void *)g->peer_dev_name[conidx], val, value_len);
            *(char *)&(g->peer_dev_name[conidx][value_len]) = 0;
        }

        BleDevicePairingInfo pair_info = {0};
        ble_bdaddr_t bleAddr = { 0 };
        app_ble_get_peer_solved_addr(conidx, &bleAddr);
        if (nv_record_blerec_get_paired_dev_from_addr(&pair_info, (BLE_ADDR_INFO_T *)&bleAddr)
            && memcmp(pair_info.name, g->peer_dev_name[conidx], MIN(GAP_BONDED_DEVICE_NAME_LEN, value_len + 1)))
        {
            memcpy(pair_info.name, g->peer_dev_name[conidx], MIN(GAP_BONDED_DEVICE_NAME_LEN, value_len + 1));
            bluetooth_nv_mgr_ble_record_add(BLE_NV_REC_ADD_REFRESH_INFO, &pair_info);
        }

        CO_LOG_INFO_WITH_STR_2(BT_STS_GATT_DEVICE_NAME, (char *)g->peer_dev_name[conidx],
                                len, prf->connhdl);
    }

    memset(&cb_event, 0, sizeof(ble_event_t));

    cb_event.evt_type = BLE_PEER_DEVICE_NAME_EVENT;
    cb_event.p.peer_device_name.conidx = conidx;
    cb_event.p.peer_device_name.connhdl = prf->connhdl;
    cb_event.p.peer_device_name.dev_name = g->peer_dev_name[conidx];
    app_ble_global_handle(&cb_event, NULL);
}

static void app_ble_client_recv_peer_appearance(gatt_prf_t *prf, uint16_t appearance)
{
    ble_global_t *g = ble_get_global();
    uint8_t conidx = gap_zero_based_conidx(prf->con_idx);
    ble_event_t cb_event;

    g->peer_app_type[conidx] = appearance;
    CO_LOG_INFO_S_2(BT_STS_GATT_APPEARANCE, APRA, prf->connhdl, appearance);

    memset(&cb_event, 0, sizeof(ble_event_t));

    cb_event.evt_type = BLE_PEER_APPEARANCE_EVENT;
    cb_event.p.peer_appearance_uuid.conidx = conidx;
    cb_event.p.peer_appearance_uuid.connhdl = prf->connhdl;
    cb_event.p.peer_appearance_uuid.uuid_16_le = appearance;
    app_ble_global_handle(&cb_event, NULL);
}

static bool app_ble_gatt_client_callback(gatt_prf_t *prf, gatt_profile_event_t event, gatt_profile_callback_param_t param)
{
    switch (event)
    {
        case GATT_PROF_EVENT_OPENED:
        case GATT_PROF_EVENT_CONN_ENCRYPTED:
        case GATT_PROF_EVENT_CLOSED:
        {
            break;
        }
        case GATT_PROF_EVENT_SERVICE_CHANGED:
        {
            CO_LOG_INFO_S_0(BT_STS_PEER_SERVICE_CHANGED, PSHG);
            bt_exec_async_1(true, app_ble_client_recv_peer_service_changed, bt_alloc_param(prf));
            break;
        }
        case GATT_PROF_EVENT_SERVICE:
        {
            gatt_profile_service_t *p = param.service;
            gatt_peer_service_t *s = p->service;
            if (p->error_code != ATT_ERROR_NO_ERROR)
            {
                CO_LOG_ERR_2(BT_STS_SERVICE_NOT_FOUND, p->service_uuid, p->error_code);
                break;
            }
            // Discover all service characters
            gattc_discover_all_characters(prf, s);
            break;
        }
        case GATT_PROF_EVENT_CHARACTER:
        {
            gatt_profile_character_t *p = param.character;
            gatt_peer_service_t *s = p->service;
            gatt_peer_character_t *c = p->character;
            gap_conn_item_t *conn = p->conn;
            if (p->error_code != ATT_ERROR_NO_ERROR)
            {
                CO_LOG_ERR_2(BT_STS_CHARACTER_NOT_FOUND, p->char_uuid, p->error_code);
                break;
            }
            if (s->service_uuid == GATT_UUID_GAP_SERVICE)
            {
                if (p->char_uuid != GATT_CHAR_UUID_ENCRYPTED_DATA_KEY_MATERIAL &&
                        p->char_uuid != GATT_CHAR_UUID_APPEARANCE &&
                        p->char_uuid != GATT_CHAR_UUID_DEVICE_NAME)
                {
                    gattc_read_character_value(prf, c);
                }
                break;
            }
            if (s->service_uuid == GATT_UUID_GATT_SERVICE)
            {
                if (p->char_uuid == GATT_CHAR_UUID_SERVICE_CHANGED)
                {
                    CO_LOG_INFO_S_2(BT_STS_SERVICE_CHANGED, HSHG, conn->connhdl, c->char_value_handle);
                    conn->peer.gatt_server_has_service_changed_char = true;
                    gattc_write_cccd_descriptor(prf, c, false, true);
                }
                else if (p->char_uuid == GATT_CHAR_UUID_CLIENT_SUPP_FEATURES)
                {
                    app_ble_gatt_send_local_client_supp_features(prf, c);
                }
                else if (p->char_uuid != GATT_CHAR_UUID_DATABASE_HASH)
                {
                    gattc_read_character_value(prf, c);
                }
            }
            break;
        }
        case GATT_PROF_EVENT_CHAR_READ_RSP:
        {
            gatt_profile_char_read_rsp_t *p = param.char_read_rsp;
            bool read_success = (p->error_code == ATT_ERROR_NO_ERROR) && p->value_len;
            uint16_t char_uuid = gatt_char_16_uuid_le(p->character);
            gap_conn_item_t *conn = p->conn;
            const uint8_t *data = read_success ? p->value : NULL;

            // Database hash read rsp will trigger some ops
            if (char_uuid == GATT_CHAR_UUID_DATABASE_HASH)
            {
                CO_LOG_INFO_S_1(BT_STS_DATABASE_HASH, HDSH, conn->connhdl);
                conn->peer.gatt_server_has_database_hash_char |= read_success;
                // Load gatt client cache
                app_ble_check_load_client_cache(conn, data);
                // Check service is changed or not to report service changed
                gattc_recv_peer_database_hash(conn->connhdl, data,
                                              conn->peer.gatt_server_has_service_changed_char);
                // Discover basic service
                app_ble_client_discover_basic_service(conn->connhdl);
            }

            if (!read_success)
            {
                break;
            }

            // Peer device name store in app
            if (char_uuid == GATT_CHAR_UUID_DEVICE_NAME)
            {
                app_ble_client_recv_peer_device_name(prf, p->value, p->value_len);
            }
            else if (char_uuid == GATT_CHAR_UUID_APPEARANCE)
            {
                app_ble_client_recv_peer_appearance(prf, CO_COMBINE_UINT16_LE(p->value));
            }
            else if (char_uuid == GATT_CHAR_UUID_CENTRAL_ADDRESS_RESOLUTION)
            {
                CO_LOG_INFO_S_2(BT_STS_GATT_CENTRAL_ADDR_RESOLUTION, CRES, prf->connhdl, p->value[0]);
                if (conn)
                {
                    conn->peer.central_addr_reso_support = p->value[0] ? true : false;
                }
            }
            else if (char_uuid == GATT_CHAR_UUID_RPA_ONLY)
            {
                CO_LOG_INFO_S_2(BT_STS_ONLY_USE_RPA_AFTER_BONDING, ORPA, prf->connhdl, p->value[0]);
                if (conn)
                {
                    conn->peer.only_use_rpa_after_bonding = p->value[0] ? true : false;
                }
            }
            else if (char_uuid == GATT_CHAR_UUID_PERIPH_PREFER_CONN_PARAMS)
            {
                POSSIBLY_UNUSED gap_conn_prefer_params_t *conn_params = (gap_conn_prefer_params_t *)p->value;
                POSSIBLY_UNUSED uint16_t interval_min = co_uint16_le_to_host(conn_params->conn_interval_min_1_25ms);
                POSSIBLY_UNUSED uint16_t interval_max = co_uint16_le_to_host(conn_params->conn_interval_max_1_25ms);
                POSSIBLY_UNUSED uint16_t latency = co_uint16_le_to_host(conn_params->max_peripheral_latency);
                POSSIBLY_UNUSED uint16_t timeout_ms = co_uint16_le_to_host(conn_params->superv_timeout_10ms) * 10;
                CO_LOG_INFO_S_3(BT_STS_PERIPH_PERFERRED_CONN_PARAMS, PPAR, (p->value_len<<16)|prf->connhdl,
                    (interval_min<<16)|interval_max, (latency<<16)|timeout_ms);
            }
            else if (char_uuid == GATT_CHAR_UUID_LE_GATT_SECURITY_LEVELS)
            {
                gap_security_levels_t sec_levels = {0};
                gatt_security_level_t *sec = (gatt_security_level_t *)p->value;
                uint8_t mode = 0, level = 0;
                int count = p->value_len / sizeof(gatt_security_level_t);
                int i = 0;
                for (; i < count; i += 1)
                {
                    mode = sec[i].mode;
                    level = sec[i].level;

                    CO_LOG_INFO_S_3(BT_STS_GATT_PEER_SEC_LEVEL, SLVL, (i<<16)|count, mode, level);

                    if (mode == 1)
                    {
                        sec_levels.link_sec_level = level;
                    }
                    else if (mode == 2)
                    {
                        sec_levels.data_sign_sec_exist = true;
                        sec_levels.data_sign_sec_level = level;
                    }
                    else if (mode == 3)
                    {
                        sec_levels.big_sec_level = level;
                    }

                    app_ble_gatt_recv_peer_sec_levels(prf->connhdl, sec_levels);
                }
            }
            else if (char_uuid == GATT_CHAR_UUID_SERVER_SUPP_FEATURES)
            {
                CO_LOG_INFO_S_2(BT_STS_GATT_SERVER_SUPP_FEATURE, SFET, prf->connhdl, p->value[0]);
                if (conn)
                {
                    conn->peer.gatt_server_supp_eatt_bearer =
                        (p->value[0] & GATT_SERVER_FEAT_EATT_BEARER) ? true : false;
                }
            }
            break;
        }
        case GATT_PROF_EVENT_NOTIFY:
        {
            gatt_profile_recv_notify_t *notify = param.notify;
            if (notify->service->service_uuid == GATT_UUID_GATT_SERVICE && gatt_char_16_uuid_le(notify->character) == GATT_CHAR_UUID_SERVICE_CHANGED)
            {
                const gatt_service_changed_t *value = (gatt_service_changed_t *)notify->value;
                uint16_t start_handle = co_uint16_le_to_host(value->start_affected_handle);
                uint16_t end_handle = co_uint16_le_to_host(value->end_affected_handle);
                if (notify->value_len != sizeof(gatt_service_changed_t))
                {
                    CO_LOG_ERR_1(BT_STS_INVALID_LENGTH, notify->value_len);
                    break;
                }
                CO_LOG_INFO_S_3(BT_STS_PEER_SERVICE_CHANGED, SCHG, (prf->prf_id<<16)|notify->character->char_value_handle, start_handle, end_handle);

                if (notify->conn->peer.gatt_server_has_database_hash_char == false)
                {
                    gattc_recv_peer_service_changed(prf->connhdl, start_handle, end_handle);
                }
                else
                {
                    app_ble_gatt_read_peer_character_value(prf->connhdl, GATT_CHAR_UUID_DATABASE_HASH);
                }
            }
            break;
        }
        case GATT_PROF_EVENT_INCLUDE:
        case GATT_PROF_EVENT_DESC_READ_RSP:
        case GATT_PROF_EVENT_CHAR_WRITE_RSP:
        case GATT_PROF_EVENT_DESC_WRITE_RSP:
        default:
        {
            break;
        }
    }

    return true;
}
#endif /* BLE_GATT_CLIENT_SUPPORT */

void app_ble_gattc_check_discover_basic_service(uint16_t connhdl)
{
#if BLE_GATT_CLIENT_SUPPORT
    gap_conn_item_t *conn = gap_get_conn_item(connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_CONN_HANDLE, connhdl);
        return;
    }

    app_ble_client_discover_basic_service(conn->connhdl);
#endif
}

bt_status_t app_ble_gatt_update_enc_data_key_material(const gap_key_material_t *key_material)
{
    gatt_char_notify_t val_ind=
    {
        .character = g_gap_service_enc_data_key_material,
        .service = g_gap_service,
    };

    return gatts_send_value_indication(GAP_ALL_CONNS, &val_ind, (uint8_t *)key_material, sizeof(gap_key_material_t));
}

bt_status_t app_ble_gatt_read_peer_character_value(uint16_t connhdl, uint16_t uuid)
{
#if BLE_GATT_CLIENT_SUPPORT
    if (bt_defer_curr_func_2(app_ble_gatt_read_peer_character_value,
                             bt_fixed_param(connhdl), bt_fixed_param(uuid)))
    {
        return BT_STS_SUCCESS;
    }

    ble_global_t *g = ble_get_global();
    gap_conn_item_t *conn = NULL;
    gatt_prf_t prf = {0};

    conn = gap_get_conn_item(connhdl);
    if (conn == NULL)
    {
        CO_LOG_ERR_1(BT_STS_INVALID_CONN_HANDLE, connhdl);
        return BT_STS_INVALID_CONN_HANDLE;
    }

    prf.prf_id = g->gattc_profile_id;
    prf.connhdl = conn->connhdl;
    prf.con_idx = conn->con_idx;

    return gattc_read_character_by_uuid_of_service(&prf, 0x0001, 0xFFFF, uuid, NULL);
#else
    return BT_STS_NOT_SUPPORT;
#endif
}

void app_ble_gatt_server_service_changed_unaware(void)
{
    ble_global_t *g = ble_get_global();

    CO_LOG_INFO_S_0(BT_STS_SERVICE_CHANGED, LSHG);

    if (g->gatts_supp_database_hash == false)
    {
        return;
    }

    nv_record_blerec_set_change_unaware();

    app_ble_gatt_server_send_service_change(GAP_ALL_CONNS);
}

bt_status_t app_ble_clr_gatt_cli_cache_by_connhdl(uint16_t connhdl)
{
    BLE_ADDR_INFO_T peer_addr = {0};
    gap_conn_item_t *conn = NULL;

    conn = gap_get_conn_item(connhdl);
    if (conn)
    {
        peer_addr.addr_type = (conn->sec.peer_type & 0x01);
        memcpy(peer_addr.addr, conn->sec.peer_addr.address, sizeof(bt_bdaddr_t));
        nv_record_ble_gatt_cache_del(&peer_addr);
        return BT_STS_SUCCESS;
    }

    return BT_STS_FAILED;
}

bt_status_t app_ble_gap_dump_state_info(void)
{
    gap_state_info_t info = {0};
    uint8_t max_ext_adv = ARRAY_SIZE(info.adv_set_info);

    if (!gap_stack_is_ready())
    {
        return BT_STS_NOT_READY;
    }

    gap_get_local_state_info(&info);

    DEBUG_INFO(0, "ble status: scan %d init %d conn %d bt %d fl %d rl %d %d", info.scanning, info.initiating,
               info.le_acl_cnt, info.bt_acl_cnt, info.filter_list_size, info.resolv_list_size, info.addr_reso_en);

    DEBUG_INFO(0, "adv status: (hdl,sid,enable)=%x %x %x",
               ((info.adv_set_info[0].adv_hdl) << 16) | ((info.adv_set_info[0].adv_sid) << 8) |
               (info.adv_set_info[0].advertising) | 0x1000000,
               ((info.adv_set_info[1].adv_hdl) << 16) | ((info.adv_set_info[1].adv_sid) << 8) |
               (info.adv_set_info[1].advertising) | 0x2000000,
               (((max_ext_adv > 1 && info.adv_set_info[2].advertising) ? info.adv_set_info[2].adv_hdl : 0xFF) << 16) |
               (((max_ext_adv > 1 && info.adv_set_info[2].advertising) ? info.adv_set_info[2].adv_sid : 0xFF) << 8) |
               ((max_ext_adv > 1 && info.adv_set_info[2].advertising) ? info.adv_set_info[2].advertising : 0) | 0x3000000);

    DEBUG_INFO(0, "adv status: (hdl,sid,enable)=%x %x %x\n",
               (((max_ext_adv > 2 && info.adv_set_info[3].advertising) ? info.adv_set_info[3].adv_hdl : 0xFF) << 16) |
               (((max_ext_adv > 2 && info.adv_set_info[3].advertising) ? info.adv_set_info[3].adv_sid : 0xFF) << 8) |
               (((max_ext_adv > 2 && info.adv_set_info[3].advertising) ? info.adv_set_info[3].advertising : 0) | 0x4000000),
               (((max_ext_adv > 3 && info.adv_set_info[4].advertising) ? info.adv_set_info[4].adv_hdl : 0xFF) << 16) |
               (((max_ext_adv > 3 && info.adv_set_info[4].advertising) ? info.adv_set_info[4].adv_sid : 0xFF) << 8) |
               (((max_ext_adv > 3 && info.adv_set_info[4].advertising) ? info.adv_set_info[4].advertising : 0) | 0x6000000),
               (((max_ext_adv > 4 && info.adv_set_info[5].advertising) ? info.adv_set_info[5].adv_hdl : 0xFF) << 16) |
               (((max_ext_adv > 4 && info.adv_set_info[5].advertising) ? info.adv_set_info[5].adv_sid : 0xFF) << 8) |
               (((max_ext_adv > 4 && info.adv_set_info[5].advertising) ? info.adv_set_info[5].advertising : 0) | 0x6000000));

    return BT_STS_SUCCESS;
}

void app_ble_gatt_standard_service_init(void)
{
    ble_global_t *g = ble_get_global();
    uint16_t gap_service_attrs = 0;
    uint16_t gatt_service_attrs = 0;

    g->gatt_user_lid = gatts_register_server_user(app_ble_gatt_server_callback);

    if (g->gatt_user_lid == GATT_SRV_USR_INVALID)
    {
        CO_LOG_ERR_1(BT_STS_GATT_SERVICE, g->gatt_user_lid);
        return;
    }

    g->gatts_supp_eatt_bearer = true;
    g->gattc_supp_eatt_bearer = true;
    g->gattc_supp_recv_multi_notify = true;
    g->gatts_supp_database_hash = true;
    g->gattc_supp_robust_caching = true;

    gap_service_attrs = ARRAY_SIZE(g_gap_service_attr_list);

    gatt_service_attrs = ARRAY_SIZE(g_gatt_service_attr_list);

    if (g->gatts_supp_database_hash == false)
    {
        gatt_service_attrs -= 1;
    }

    gatts_register_user_service(g->gatt_user_lid, g_gap_service_attr_list, gap_service_attrs, NULL);

    gatts_register_user_service(g->gatt_user_lid, g_gatt_service_attr_list, gatt_service_attrs, NULL);

    gatts_register_user_service(g->gatt_user_lid, g_gatt_service_attr_list_without_db_hash, gatt_service_attrs - 1, NULL);

#if BLE_GATT_CLIENT_SUPPORT
    g->gattc_profile_id = gattc_register_profile(app_ble_gatt_client_callback, NULL);
#endif

#ifndef BLE_ONLY_ENABLED
    if (btif_l2cap_config_get().gatt_over_br_edr)
    {
        uint8_t btgatt_add_std_gap_service_sdp = true;
        uint8_t btgatt_add_std_gatt_service_sdp = true;
        int gap_sdp_attrs = ARRAY_SIZE(_gap_service_sdp_attrs);
        int gatt_sdp_attrs = ARRAY_SIZE(_gatt_service_sdp_attrs);

        if (!btif_l2cap_config_get().eatt_over_br_edr)
        {
            gap_sdp_attrs -= 1;

            gatt_sdp_attrs -= 1;
        }

        if (btgatt_add_std_gap_service_sdp)
        {
            btif_sdp_create_record(_gap_service_sdp_attrs, gap_sdp_attrs);
        }

        if (btgatt_add_std_gatt_service_sdp)
        {
            btif_sdp_create_record(_gatt_service_sdp_attrs, gatt_sdp_attrs);
        }
    }
#endif
}

void app_ble_gatt_standard_service_deinit(void)
{
    ble_global_t *g = ble_get_global();

#ifndef BLE_ONLY_ENABLED
    if (btif_l2cap_config_get().gatt_over_br_edr)
    {
        btif_sdp_remove_record(_gap_service_sdp_attrs);
        btif_sdp_remove_record(_gatt_service_sdp_attrs);
    }
#endif

#if BLE_GATT_CLIENT_SUPPORT
    gattc_unregister_profile(g->gattc_profile_id);
#endif

    gatts_unregister_service(g_gap_service_attr_list);
    gatts_unregister_service(g_gatt_service_attr_list);
    gatts_unregister_service(g_gatt_service_attr_list_without_db_hash);
    gatts_unregister_server_user(g->gatt_user_lid);
}

void app_ble_init(void)
{
    ble_global_t *g = ble_get_global();

    gap_config_t gap_cfg =
    {

#if defined(__GATT_OVER_BR_EDR__)
        .gatt_over_br_edr = true,
#endif

#if defined(__HFP_ACS_BV17_I__) || (defined(CTKD_ENABLE) && defined(IS_CTKD_OVER_BR_EDR_ENABLED))
        .smp_over_br_edr = true,
#endif

        .address_reso_support = true,

#if defined (__HOST_GEN_FULL_ECDH_KEY__)
        .smp_ecdh_calc_by_host = true,
#endif

        // * max adv interval should not exceed 0x1900 (6400*0.625ms=4000ms=4s)
        .max_adv_interval_limit = 0x1900,

        .gatt_ntf_cmd_q_size_max = 10,
    };

    gap_init(&gap_cfg, app_ble_recv_stack_global_event);

#if BLE_AUDIO_ENABLED
    gaf_prf_cfg_t gaf_cfg =
    {
        .rx_ntf_ind_timeout_s = 10,
        .gaf_supp_conn_max = BLE_CONNECTION_MAX,
    };

    gaf_prf_init(&gaf_cfg);
#endif /* BLE_AUDIO_ENABLED */

    memset(g, 0, sizeof(ble_global_t));

    ble_adv_mgr_init();

    // Default appearance value
    g->appearance_uuid_le = APPEARANCE_VALUE;

    app_ble_gatt_standard_service_init();

    app_ble_customif_init();

    ble_con_param_mgr_init();

#ifndef BLE_WATCH_ADAPTER
#if defined(BLE_DIP_ENABLE)
    ble_dip_init();
#endif

#if defined(BLE_HID_ENABLE)
    ble_hid_device_init();
#endif

#if (defined(BES_OTA) || defined(BES_OTA_BASIC))&& !defined(OTA_OVER_TOTA_ENABLED) && defined(CFG_APP_OTAC)
    ble_otac_init();
#endif

#if defined(__AMA_VOICE__)
    ble_ai_ama_init();
#endif

#if defined(__DMA_VOICE__)
    ble_ai_dma_init();
#endif

#if defined(__GMA_VOICE__)
    ble_ai_gma_init();
#endif

#if defined(__SMART_VOICE__)
    ble_ai_smart_voice_init();
#endif

#if defined(__TENCENT_VOICE__)
    ble_ai_tencent_voice_init();
#endif

#if defined(DUAL_MIC_RECORDING)
    ble_ai_recording_init();
#endif

#if defined(__CUSTOMIZE_VOICE__)
    ble_ai_customize_init();
#endif

#ifdef TILE_DATAPATH
    ble_tile_init();
#endif

#endif   /* BLE_WATCH_ADAPTER */

#if defined(BLE_HID_HOST)
    ble_hid_host_init();
#endif

#ifdef ANCS_ENABLED
    ble_ancs_init();
#endif

#if defined(BLE_IAS_ENABLED)
    ble_iac_init();
#endif

#if defined(CFG_APP_SAS_SERVER)
    ble_sass_init();
#endif

#if defined(BES_MOBILE_SAS)
    ble_sasc_init();
#endif

#ifdef CFG_APP_MCUC
    ble_mcuc_init();
#endif

#ifdef CFG_APP_MCUS
    ble_mcus_init();
#endif

#ifdef BLE_IAS_ENABLED
    ble_ias_init();
#endif

#ifdef BLE_APCS_ENABLED
    ble_apcs_init();
#endif

#ifdef BLE_WIRELESS_TRANS_SRV_ENABLED
    ble_wireless_trans_srv_init();
#endif

#ifdef BLE_WIRELESS_TRANS_CLI_ENABLED
    ble_wireless_trans_cli_init();
#endif

#ifdef BLE_WIFI_SRV_ENABLED
    ble_wifi_srv_init();
#endif

#ifdef BLE_LEGACY_APP_ENABLED
    ble_legacy_app_init();
#endif

#ifdef BLE_ROLESWITCH_ENABLED
    ble_rs_app_init();
#endif

#ifdef BLE_THROUGHPUT_TEST
    ble_throughput_init();
#endif

#if !defined(PREVIEW_LERA)

    #if (BLE_RAP_CLIENT_SUPPORT || BLE_RAP_SERVER_SUPPORT)
        lera_init();
    #endif

#elif (BLE_RAP_SERVER_SUPPORT)

    rrsp_init();

#endif

}

void app_ble_deinit(void)
{
    ble_global_t *g = ble_get_global();

#ifndef BLE_WATCH_ADAPTER
#if defined(BLE_DIP_ENABLE)
    ble_dip_deinit();
#endif

#if defined(BLE_HID_ENABLE)
    ble_hid_device_deinit();
#endif

#if defined(__AMA_VOICE__)
    ble_ai_ama_deinit();
#endif

#if defined(__DMA_VOICE__)
    ble_ai_dma_deinit();
#endif

#if defined(__GMA_VOICE__)
    ble_ai_gma_deinit();
#endif

#if defined(__SMART_VOICE__)
    ble_ai_smart_voice_deinit();
#endif

#if defined(__TENCENT_VOICE__)
    ble_ai_tencent_voice_deinit();
#endif

#if defined(DUAL_MIC_RECORDING)
    ble_ai_recording_deinit();
#endif

#if defined(__CUSTOMIZE_VOICE__)
    ble_ai_customize_deinit();
#endif

#ifdef TILE_DATAPATH
    ble_tile_deinit();
#endif

#endif   /* BLE_WATCH_ADAPTER */

#if defined(BLE_HID_HOST)
    ble_hid_host_deinit();
#endif

#if (BLE_AHP_SERVER_SUPPORT)
    ble_shp_deinit();
#endif

#ifdef ANCS_ENABLED
    ble_ancs_deinit();
#endif

#if defined(BLE_IAS_ENABLED)
    ble_iac_deinit();
#endif

#if defined(CFG_APP_SAS_SERVER)
    ble_sass_deinit();
#endif

#if defined(BES_MOBILE_SAS)
    ble_sasc_deinit();
#endif

#ifdef BLE_IAS_ENABLED
    ble_ias_deinit();
#endif

#ifdef BLE_WIRELESS_TRANS_SRV_ENABLED
    ble_wireless_trans_srv_deinit();
#endif

#ifdef BLE_WIRELESS_TRANS_CLI_ENABLED
    ble_wireless_trans_cli_deinit();
#endif

#ifdef BLE_LEGACY_APP_ENABLED
    ble_legacy_app_deinit();
#endif

#ifdef BLE_ROLESWITCH_ENABLED
    ble_rs_app_deinit();
#endif

    app_ble_customif_deinit();

    app_ble_gatt_standard_service_deinit();

    ble_adv_mgr_deinit();

    app_ble_custom_deinit();

#if BLE_AUDIO_ENABLED
    gaf_prf_deinit();
#endif /* BLE_AUDIO_ENABLED */

    gap_deinit();

    memset(g, 0, sizeof(ble_global_t));
}

uint32_t app_ble_save_ctx(uint8_t conidx, uint8_t *buf, uint16_t buf_len)
{
    uint16_t offset = 0;

#if (BLE_SEEMLESS_ENABLED)
    offset += ble_seemless_role_switch_handler(conidx, false, buf + offset, buf_len - offset);
#endif

#ifdef CFG_APP_DATAPATH_SERVER
    offset += ble_datapath_save_ctx(conidx, buf + offset, buf_len - offset);
#endif

    return offset;
}

uint32_t app_ble_restore_ctx(uint8_t conidx, uint8_t *buf, uint16_t buf_len)
{
    uint16_t offset = 0;

#if (BLE_SEEMLESS_ENABLED)
    offset += ble_seemless_role_switch_handler(conidx, true, buf + offset, buf_len - offset);
#endif

#ifdef CFG_APP_DATAPATH_SERVER
    offset += ble_datapath_restore_ctx(conidx, buf + offset, buf_len - offset);
#endif

    return offset;
}

static bool app_ble_stub_app_adv_prepare(ble_adv_activity_t *adv)
{
    ble_global_t *g = ble_get_global();
    gap_adv_param_t *adv_param = &adv->adv_param;

    adv->user = USER_STUB;
    adv_param->connectable = true;
    adv_param->use_legacy_pdu = true;
    adv_param->directed_adv = false;

    uint8_t ad_flags = GAP_FLAGS_SIMU_LE_BREDR_TO_SAME_DEVICE;
    gap_dt_add_data_type(&adv_param->adv_data, GAP_DT_FLAGS, &ad_flags, sizeof(ad_flags));

    DUMP8_I(adv_param->peer_addr.address, 6);

    return g->ble_stub_adv_enable;
}

void ble_core_enable_stub_adv(void)
{
    ble_global_t *g = ble_get_global();
    CO_LOG_INFO_S_0(BT_STS_ADV_STATUS, STBE);

    if (app_ble_adv_mgr_is_any_adv_registed())
    {
        g->ble_stub_adv_enable = false;
    }
    else
    {
        g->ble_stub_adv_enable = true;
    }

    app_ble_refresh_adv_state_generic();
}

void ble_core_disable_stub_adv(void)
{
    ble_global_t *g = ble_get_global();
    CO_LOG_INFO_S_0(BT_STS_ADV_STATUS, STBD);
    g->ble_stub_adv_enable = false;
    app_ble_refresh_adv_state_generic();
}

void app_ble_stub_user_init(void)
{
    DEBUG_INFO(0, "%s", __func__);

    if (app_ble_adv_mgr_is_any_adv_registed())
    {
        return;
    }

    app_ble_register_normal_adv(BLE_BASIC_ADV_HANDLE, app_ble_stub_app_adv_prepare);
}

static void app_ble_user_gap_event_handler(const struct hci_evt_packet_t *pkt)
{
    ble_global_t *g = ble_get_global();

    if (g->ble_user_gap_evt_handler != NULL)
    {
        g->ble_user_gap_evt_handler((ble_gap_evt_packet_t *)pkt);
    }
}

void app_ble_register_user_gap_event_report(app_ble_user_gap_evt_handler_t handler)
{
    if (handler == NULL)
    {
        return;
    }

    ble_global_t *g = ble_get_global();

    g->ble_user_gap_evt_handler = handler;

    gap_user_event_handler_register(app_ble_user_gap_event_handler);
}

void app_ble_unregister_user_gap_event_report(void)
{
    ble_global_t *g = ble_get_global();

    g->ble_user_gap_evt_handler = NULL;

    gap_user_event_handler_register(NULL);
}

#endif /* BLE_HOST_SUPPORT */
