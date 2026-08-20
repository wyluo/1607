/*
 * @Description:
 * @Author: 11140687 11140687@vivo.com
 * @Version: 0.0.1
 * @LastEditors: 11140687 11140687@vivo.com
 * @LastEditTime: 2024-12-20 09:42:08
 */
#ifndef __PLATFORM_LE_ADAPTER_H
#define __PLATFORM_LE_ADAPTER_H
#include "platform_bt_types.h"
#include "bt_sys_config.h"
typedef uint8_t TWS_UI_ROLE_E;
#define ADA_ACTV_ADV_MAX_NUM        (3)
/* ENVIRONMENT */
typedef struct
{
    bool initilized;
    struct
    {
        void (*le_acl_connected_event_report)(uint8_t addr_type, custom_base_bt_std_addr_t addr);
        void (*le_acl_disconnected_event_report)(uint8_t addr_type, custom_base_bt_std_addr_t addr, custom_base_bt_hci_result_e reason);
        void (*le_acl_encrypted_event_report)(void);
        void (*le_acl_eatt_connected_event_report)(void);
        void (*le_acl_conn_intv_updated_by_phone_event_report)(custom_base_bt_std_addr_t addr, uint32_t interval);
        void (*le_acl_addr_resolved_event_report)(custom_base_bt_std_addr_t unresolved_random_addr, custom_base_bt_std_addr_t resolved_public_addr);
    } ada_evt_cb;
    bool rpa_addr_used[BLE_CONNECTION_MAX];
    custom_base_bt_std_addr_t rpa_addr;
    uint8_t adv_actv_map[ADA_ACTV_ADV_MAX_NUM];
    uint8_t adv_started_map;
} ada_le_env_t;
typedef struct
{
    bool initilized;
    struct
    {
        void (*lea_bap_sink_pac_read_by_phone_report)(custom_base_bt_std_addr_t addr, uint32_t result);
        void (*lea_bap_sink_pac_reg_ntf_by_phone_report)(custom_base_bt_std_addr_t addr, uint32_t char_uuid, custom_base_bt_vcp_result_e result);
        void (*lea_bap_ase_codec_configure_report)(custom_base_bt_std_addr_t addr, custom_base_bt_bap_ase_control_result_e result);
        void (*lea_bap_ase_qos_configure_report)(custom_base_bt_std_addr_t addr, custom_base_bt_bap_ase_control_result_e result);
        void (*lea_bap_ase_enable_report)(custom_base_bt_std_addr_t addr, custom_base_bt_bap_ase_control_result_e result, custom_base_bt_bap_audio_context_e audio_context);
        void (*lea_bap_ase_disable_report)(custom_base_bt_std_addr_t addr, custom_base_bt_bap_ase_control_result_e result);
        void (*lea_iso_cis_established_report)(custom_base_bt_std_addr_t addr, custom_base_bt_bap_cis_established_pram_report_t *p_cis_param);
        void (*lea_iso_cis_disconnected_report)(custom_base_bt_std_addr_t addr, uint8_t disconnect_reason);
        void (*lea_mcp_start_char_reg_report)(custom_base_bt_std_addr_t addr, custom_base_bt_characteristic_uuid_e char_uuid);
        void (*lea_mcp_char_reg_result_report)(custom_base_bt_std_addr_t addr, custom_base_bt_characteristic_uuid_e char_uuid, uint16_t result);
        void (*lea_mcp_media_state_change_report)(custom_base_bt_std_addr_t addr, custom_base_bt_media_state_e state);
        void (*lea_tmap_role_read_result_report)(custom_base_bt_std_addr_t addr, uint32_t result, uint16_t audio_role);
        void (*lea_vcp_vcs_char_reg_by_phone_report)(custom_base_bt_std_addr_t addr, uint32_t char_uuid, custom_base_bt_vcp_result_e result);
        void (*lea_vcp_vcs_vol_set_by_phone_report)(custom_base_bt_std_addr_t addr, uint8_t volume_setting);
    } ada_evt_cb;
} ada_lea_env_t;
extern ada_le_env_t ada_le_env;
extern ada_lea_env_t ada_lea_env;
/* MACRO */
#define ADA_LE_INVALID_UINT8_LID       (0xFF)
#define ADA_LE_IF_NOT_INITILIZED()     do { if (ada_le_env.initilized == false) { return; } } while(0)
#define ADA_LEA_INVALID_UINT8_LID      (0xFF)
#define ADA_LEA_IF_NOT_INITILIZED()     do { if (ada_lea_env.initilized == false) { return; } } while(0)
/**
 * @Description: LE 设置广播相关的参数，包括广播类型、广播类容等  【入参： 1、广播相关参数，详情看结构体 BLE_ADV_PARAM_T】
 * @brief:根据参数param的成员adv_user，来确定当前这个广播设置属于什么广播类型，比如adv_user为USER_VIVO_FASTPAIR，
 * 意味着当前的广播是vfp广播，需要在SDK中新增/维护一个对应的广播实例，并填充param数据，当再调用vivo_adp_bt_le_adv_start的参数为USER_VIVO_FASTPAIR时，
 * 将此广播打开。如果再次调用此函数，当adv_user为USER_SWIFT时，需要在SDK中新增/维护一个对应的广播实例。如果也start这个广播。
 * USER_VIVO_FASTPAIR和USER_SWIFT这两个广播，需要交替同时执行。
 * @param  BLE_ADV_PARAM_T *param
 * @参数类型解释
 *
 * @return {*}
 */
void ada_le_adapter_init(void);
uint8_t ada_bt_le_get_actv_user_by_adv_user(custom_base_bt_ble_adv_user_e adv_user);
uint8_t ada_bt_le_set_actv_user_by_adv_user(custom_base_bt_ble_adv_user_e adv_user);
#endif //__PLATFORM_LE_ADAPTER_H