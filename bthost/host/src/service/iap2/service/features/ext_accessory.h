#ifndef __EXT_ACCESSORY_H__
#define __EXT_ACCESSORY_H__
#include <stdint.h>
#include <stdbool.h>
#include "iap2_service_if.h"
#include "adapter_common_type.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef enum
{
    EA_SESSION_STATE_OPEN,
    EA_SESSION_STATE_CLOSE,
    EA_SESSION_STATE_MAX,
}ea_session_state_t;

typedef enum
{
    EA_DEVICE_STATE_OPEN,
    EA_DEVICE_STATE_CLOSE,
    EA_DEVICE_STATE_MAX,
}ea_device_state_t;

typedef struct
{
    ea_session_state_t state;
    bool protocol_id_valid;
    uint8_t protocol_id;
    uint16_t protocol_sess_id;
    const uint8_t* ea_protocol_name;
    uint8_t name_len;   // include '\0'
    uint8_t match_action;
}ea_protocol_group_t;

#define SESSION_COUNT_MAX (2)

typedef struct
{
    uint8_t device_id;
    iap2_link_info_t link_info;
    ea_device_state_t dev_state;
    ea_protocol_group_t pro_group[SESSION_COUNT_MAX];
}ea_device_t;

uint32_t mfi_fea_ext_accessory_devcie_save_ctx(iap2_link_info_t* link_info, uint8_t *buf, uint32_t buf_len);
uint32_t mfi_fea_ext_accessory_devcie_restore_ctx(iap2_link_info_t* link_info, uint8_t *buf, uint32_t buf_len);
bool mfi_fea_ext_accessory_check_send_data_state(iap2_link_info_t* link_info);
bool mfi_fea_ext_accessory_send_data(uint8_t* addr, uint16_t protocol_id, uint16_t data_len, uint8_t* buf);
ea_session_state_t mfi_fea_ext_accessory_device_get_protocol_state(iap2_link_info_t* link_info, uint8_t protocol_id, uint16_t* protocol_sess_id);
bool mfi_fea_ext_accessory_send_status_ea_session(iap2_link_info_t* link_info, uint16_t session_id, uint8_t status);
void mfi_fea_ext_accessory_init(app_iap2_information_t* ea_info, accessory_cb_t* cb);

#ifdef __cplusplus
}
#endif
#endif //__EXT_ACCESSORY_H__