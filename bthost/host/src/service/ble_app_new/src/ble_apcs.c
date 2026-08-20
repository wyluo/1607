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
#ifdef BLE_HOST_SUPPORT

#ifdef BLE_APCS_ENABLED
#include "bthost_logger.h"
#include "gatt_service.h"

#include "ble_apc.h"

#define BLE_APCS_ERR_VALUE_NOT_BOOLEAN  (0x80)

#define GATT_UUID_APC_SERVICE                                       (0x7FA5) // Audio Processing Control

#define GATT_CHAR_UUID_ECHO_CANCELLATION_SWITCH                     (0x7FB0)
#define GATT_CHAR_UUID_NOISE_REDUCTION_SWITCH                       (0x7FB1)
#define GATT_CHAR_UUID_NOISE_REDUCTION_SETTING                      (0x7FB2)
#define GATT_CHAR_UUID_BINAURALIZATION_SWITCH                       (0x7FA1)
#define GATT_CHAR_UUID_SCENE_STEERING_SWITCH                        (0x7FA2)

typedef struct apcs_env
{
    bool initilized;
    // Client configurations
    uint16_t cli_cfg_bf[BLE_CONNECTION_MAX];
    // EC SW
    bool echo_cancellation_on;
    // NR SW
    bool noise_reduction_on;
    // NR SETTING
    bool noise_reduction_en;
    // BR SW
    bool binauralization_on;
    // SS SW
    bool scene_steering_on;
} apcs_env_t;

static bool apcs_gatt_server_callback(gatt_svc_t *svc, gatt_server_event_t event,
                                      gatt_server_callback_param_t param);

/*apcs environment*/
static apcs_env_t apcs_env = {.noise_reduction_en = true};

/*apcs declaration*/
GATT_DECL_PRI_SERVICE(APC_SERVICE, GATT_UUID_APC_SERVICE);

GATT_DECL_CHAR(ECHO_CANCELLATION_SWITCH, GATT_CHAR_UUID_ECHO_CANCELLATION_SWITCH,
               GATT_RD_REQ | GATT_WR_REQ | GATT_NTF_PROP, ATT_WR_ENC);

GATT_DECL_CCCD_DESCRIPTOR(ECHO_CANCELLATION_SWITCH_CCCD, ATT_SEC_NONE);

GATT_DECL_CHAR(NOISE_REDUCTION_SWITCH, GATT_CHAR_UUID_NOISE_REDUCTION_SWITCH,
               GATT_RD_REQ | GATT_WR_REQ | GATT_NTF_PROP, ATT_WR_ENC);

GATT_DECL_CCCD_DESCRIPTOR(NOISE_REDUCTION_SWITCH_CCCD, ATT_SEC_NONE);

GATT_DECL_CHAR(NOISE_REDUCTION_SETTING, GATT_CHAR_UUID_NOISE_REDUCTION_SETTING,
               GATT_RD_REQ | GATT_WR_REQ | GATT_NTF_PROP, ATT_WR_ENC);

GATT_DECL_CCCD_DESCRIPTOR(NOISE_REDUCTION_SETTING_CCCD, ATT_SEC_NONE);

GATT_DECL_CHAR(BINAURALIZATION_SWITCH, GATT_CHAR_UUID_BINAURALIZATION_SWITCH,
               GATT_RD_REQ | GATT_WR_REQ | GATT_NTF_PROP, ATT_WR_ENC);

GATT_DECL_CCCD_DESCRIPTOR(BINAURALIZATION_SWITCH_CCCD, ATT_SEC_NONE);

GATT_DECL_CHAR(SCENE_STEERING_SWITCH, GATT_CHAR_UUID_SCENE_STEERING_SWITCH,
               GATT_RD_REQ | GATT_WR_REQ | GATT_NTF_PROP, ATT_WR_ENC);

GATT_DECL_CCCD_DESCRIPTOR(SCENE_STEERING_SWITCH_CCCD, ATT_SEC_NONE);

static const gatt_attribute_t apc_service_attr_list[] =
{
    /* Service */
    gatt_attribute(APC_SERVICE),
    /* Characteristics */
    gatt_attribute(ECHO_CANCELLATION_SWITCH),
    gatt_attribute(ECHO_CANCELLATION_SWITCH_CCCD),
    /* Characteristics */
    gatt_attribute(NOISE_REDUCTION_SWITCH),
    gatt_attribute(NOISE_REDUCTION_SWITCH_CCCD),
    /* Characteristics */
    gatt_attribute(NOISE_REDUCTION_SETTING),
    gatt_attribute(NOISE_REDUCTION_SETTING_CCCD),
    /* Characteristics */
    gatt_attribute(BINAURALIZATION_SWITCH),
    gatt_attribute(BINAURALIZATION_SWITCH_CCCD),
    /* Characteristics */
    gatt_attribute(SCENE_STEERING_SWITCH),
    gatt_attribute(SCENE_STEERING_SWITCH_CCCD),
};

static uint8_t apcs_character_to_char_type_enum(const uint8_t *character)
{
    if (character == ECHO_CANCELLATION_SWITCH)
    {
        return APCS_CHAR_TYPE_EC_SWITCH;
    }
    else if (character == NOISE_REDUCTION_SWITCH)
    {
        return APCS_CHAR_TYPE_NR_SWITCH;
    }
    else if (character == NOISE_REDUCTION_SETTING)
    {
        return APCS_CHAR_TYPE_NR_SETTING;
    }
    else if (character == BINAURALIZATION_SWITCH)
    {
        return APCS_CHAR_TYPE_BR_SWITCH;
    }
    else if (character == SCENE_STEERING_SWITCH)
    {
        return APCS_CHAR_TYPE_SS_SWITCH;
    }

    return APCS_CHAR_TYPE_MAX;
}

static void apcs_char_value_send_notify(uint8_t char_type, const uint8_t *character, uint8_t val)
{
    uint8_t con_lid = 0;
    uint32_t con_bfs = 0;

    for (con_lid = 0; con_lid < BLE_CONNECTION_MAX; con_lid++)
    {
        if (apcs_env.cli_cfg_bf[con_lid] & (1 << char_type))
        {
            con_bfs |= (1 << con_lid);
        }
    }

    const gatt_char_notify_t char_ntf =
    {
        .service = APC_SERVICE,
        .character = character,
    };

    gatts_send_value_notification(con_bfs, &char_ntf, &val, sizeof(val));
}

static void apcs_char_value_read_handler(gatt_svc_t *svc, uint32_t token,
                                         const uint8_t *character)
{
    uint8_t val = 0;
    uint8_t char_type = apcs_character_to_char_type_enum(character);

    switch (char_type)
    {
        case (APCS_CHAR_TYPE_EC_SWITCH):
        {
            val = apcs_env.echo_cancellation_on;
        }
        break;
        case (APCS_CHAR_TYPE_NR_SWITCH):
        {
            val = apcs_env.noise_reduction_en ? apcs_env.noise_reduction_on : 0;
        }
        break;
        case (APCS_CHAR_TYPE_NR_SETTING):
        {
            val = apcs_env.noise_reduction_en;
        }
        break;
        case (APCS_CHAR_TYPE_BR_SWITCH):
        {
            val = apcs_env.binauralization_on;
        }
        break;
        case (APCS_CHAR_TYPE_SS_SWITCH):
        {
            val = apcs_env.scene_steering_on;
        }
        break;
        default:
            break;
    }

    gatts_send_read_rsp(svc->connhdl, token, 0, (uint8_t *)&val, sizeof(val));
}

static void apcs_char_value_write_handler(gatt_svc_t *svc, uint32_t token,
                                             const uint8_t *character, uint8_t val)
{
    uint8_t char_type = apcs_character_to_char_type_enum(character);

    switch (char_type)
    {
        case (APCS_CHAR_TYPE_EC_SWITCH):
        {
            apcs_env.echo_cancellation_on = val;
        }
        break;
        case (APCS_CHAR_TYPE_NR_SWITCH):
        {
            if (apcs_env.noise_reduction_en == false)
            {
                gatts_send_write_rsp(svc->connhdl, token,
                                     BLE_APCS_ERR_VALUE_NOT_BOOLEAN);
                return;
            }
        }
        break;
        case (APCS_CHAR_TYPE_NR_SETTING):
        {
            apcs_env.noise_reduction_en = val;
        }
        break;
        case (APCS_CHAR_TYPE_BR_SWITCH):
        {
            apcs_env.binauralization_on = val;
        }
        break;
        case (APCS_CHAR_TYPE_SS_SWITCH):
        {
            apcs_env.scene_steering_on = val;
        }
        break;
        default:
            break;
    }

    gatts_send_write_rsp(svc->connhdl, token, 0);

    apcs_char_value_send_notify(char_type, character, val);
}

static void apcs_desc_value_read_handler(gatt_svc_t *svc, uint32_t token,
                                            const uint8_t *character)
{
    uint8_t con_lid = gap_zero_based_conidx(svc->con_idx);
    uint16_t val = 0x0000;
    uint8_t char_type = apcs_character_to_char_type_enum(character);

    if (char_type < APCS_CHAR_TYPE_MAX)
    {
        val = (1 << char_type) & apcs_env.cli_cfg_bf[con_lid];
        val = val != 0 ? 0x0001 : 0;
    }

    gatts_send_read_rsp(svc->connhdl, token, 0, (uint8_t *)&val, sizeof(val));
}

static void apcs_desc_value_write_handler(gatt_svc_t *svc, uint32_t token,
                                             const uint8_t *character, bool enable_ntf)
{
    uint8_t con_lid = gap_zero_based_conidx(svc->con_idx);
    uint8_t char_type = apcs_character_to_char_type_enum(character);

    if (char_type < APCS_CHAR_TYPE_MAX)
    {
        if (enable_ntf == true)
        {
            apcs_env.cli_cfg_bf[con_lid] |= (1 << char_type);
        }
        else
        {
            apcs_env.cli_cfg_bf[con_lid] &= ~(1 << char_type);
        }
    }

    gatts_send_write_rsp(svc->connhdl, token, 0);
}

/*apcs gatt service callback*/
static bool apcs_gatt_server_callback(gatt_svc_t *svc, gatt_server_event_t event,
                                      gatt_server_callback_param_t param)
{
    switch (event)
    {
        case GATT_SERV_EVENT_CHAR_WRITE:
        {
            gatt_server_char_write_t *p = param.char_write;

            if (p->value_len != sizeof(uint8_t))
            {
                p->rsp_error_code = ATT_ERROR_INVALID_VALUE_LEN;
                return false;
            }

            if (p->value[0] != 0x01 && p->value[0] != 0x00)
            {
                p->rsp_error_code = BLE_APCS_ERR_VALUE_NOT_BOOLEAN;
                return false;
            }

            apcs_char_value_write_handler(svc, p->token, p->character, p->value[0]);
            return true;
        }
        case GATT_SERV_EVENT_CHAR_READ:
        {
            gatt_server_char_read_t *p = param.char_read;

            apcs_char_value_read_handler(svc, p->token, p->character);
            return true;
        }
        case GATT_SERV_EVENT_DESC_READ:
        {
            gatt_server_desc_read_t *p = param.desc_read;

            apcs_desc_value_read_handler(svc, p->token, p->character);
            return true;
        }
        case GATT_SERV_EVENT_DESC_WRITE:
        {
            gatt_server_desc_write_t *p = param.desc_write;

            if (p->value_len != sizeof(uint16_t))
            {
                p->rsp_error_code = ATT_ERROR_INVALID_VALUE_LEN;
                return false;
            }

            uint16_t ntf_ind_bf = CO_COMBINE_UINT16_LE(p->value);

            if (ntf_ind_bf & ~(0x0001))
            {
                p->rsp_error_code = ATT_ERROR_VALUE_NOT_ALLOWED;
                return false;
            }

            apcs_desc_value_write_handler(svc, p->token, p->character,
                                          (ntf_ind_bf & 0x0001) != 0);
            return true;
        }
        default:
        {
            break;
        }
    }

    return false;
}

int ble_apcs_init(void)
{
    uint16_t status = BT_STS_SUCCESS;

    if (apcs_env.initilized == true)
    {
        return BT_STS_NOT_ALLOW;
    }

    status = gatts_register_service(apc_service_attr_list,
                                    sizeof(apc_service_attr_list) / sizeof(apc_service_attr_list[0]),
                                    apcs_gatt_server_callback, NULL);

    DEBUG_INFO(0, "status: %d", status);

    if (status == BT_STS_SUCCESS)
    {
        apcs_env.initilized = true;
    }

    return status;
}

int ble_apcs_deinit(void)
{
    uint16_t status = BT_STS_SUCCESS;

    if (apcs_env.initilized == false)
    {
        return BT_STS_NOT_ALLOW;
    }

    status = gatts_unregister_service(apc_service_attr_list);

    if (status == BT_STS_SUCCESS)
    {
        apcs_env.initilized = false;
    }

    return status;
}

int ble_apcs_update_control(uint8_t char_type, bool val)
{
    const uint8_t *character = NULL;
    bool *p_val = NULL;

    switch (char_type)
    {
        case (APCS_CHAR_TYPE_EC_SWITCH):
        {
            p_val = &apcs_env.echo_cancellation_on;
            character = ECHO_CANCELLATION_SWITCH;
        }
        break;
        case (APCS_CHAR_TYPE_NR_SWITCH):
        {
            p_val = &apcs_env.noise_reduction_on;
            character = NOISE_REDUCTION_SWITCH;
        }
        break;
        case (APCS_CHAR_TYPE_NR_SETTING):
        {
            p_val = &apcs_env.noise_reduction_en;
            character = NOISE_REDUCTION_SETTING;
        }
        break;
        case (APCS_CHAR_TYPE_BR_SWITCH):
        {
            p_val = &apcs_env.binauralization_on;
            character = BINAURALIZATION_SWITCH;
        }
        break;
        case (APCS_CHAR_TYPE_SS_SWITCH):
        {
            p_val = &apcs_env.scene_steering_on;
            character = SCENE_STEERING_SWITCH;
        }
        break;
        default:
            return BT_STS_NOT_SUPPORT;
    }

    if (*p_val != val)
    {
        *p_val = val;
        apcs_char_value_send_notify(char_type, character, val);
    }

    return BT_STS_SUCCESS;
}

#endif /// BLE_APCS_ENABLED
#endif /// BLE_HOST_SUPPORT
