#ifndef __IAP2_SERVICE_ITF__
#define __IAP2_SERVICE_ITF__
#include <stdint.h>
#include <stdbool.h>
#include "spp_api.h"
#include "bt_iap2_types.h"

#ifdef __cplusplus
extern "C" {
#endif

#define IAP2_HI_BYTE(X) (((X) >> 8) & 0xFF)
#define IAP2_LO_BYTE(X) ((X) & 0xFF)

#define IAP2_MATCH_ACTION_NO_PROMPT                                 0
#define IAP2_MATCH_ACTION_DEVICE_MAY_PROMPT_AND_FIND_APP_BUTTON     1
#define IAP2_MATCH_ACTION_DEVICE_NO_PROMPT_AND_FIND_APP_BUTTON      2

/** The default config of Parameter Max Length
#define NameMaxLen                        (32)
#define ModelIdentifierMaxLen             (16)
#define ManufacturerMaxLen                (11)
#define SerialNumberMaxLen                (17)
#define FirmwareVersionMaxLen             (6)
#define HardwareVersionMaxLen             (6)
#define MessagesSentByAccessoryMaxLen     (6)
#define MessagesReceivedFromDeviceMaxLen  (6)
#define PowerProvidingCapabilityMaxLen    (1)
#define MaximumCurrentDrawnFromDeviceMaxLen  (2)
#define AppMatchTeamIdMaxLen              (11)
#define CurrentLanguageMaxLen             (3)
#define SupportedLanguageMaxLen           (4)
#define BluetoothTransportComponentNameMaxLen      (15)
#define ProductPlanUIDMaxLen              (17)
*/
#define NameMaxLen                                  (BT_IAP2_NAME_MAX_LEN)
#define ModelIdentifierMaxLen                       (BT_IAP2_MODEL_IDENTIFIER_MAX_LEN)
#define ManufacturerMaxLen                          (BT_IAP2_MANUFACTURER_MAX_LEN)
#define SerialNumberMaxLen                          (BT_IAP2_SERIAL_NUMBER_MAX_LEN)
#define FirmwareVersionMaxLen                       (BT_IAP2_FIRMWARE_VERSION_MAX_LEN)
#define HardwareVersionMaxLen                       (BT_IAP2_HARDWARE_VERSION_MAX_LEN)
#define MessagesSentByAccessoryMaxLen               (BT_IAP2_MESSAGES_SENT_BY_ACCESSORY_MAX_LEN)
#define MessagesReceivedFromDeviceMaxLen            (BT_IAP2_MESSAGES_RECEIVED_FROM_DEVICE_MAX_LEN)
#define PowerProvidingCapabilityMaxLen              (BT_IAP2_POWER_PROVIDING_CAPABILITY_MAX_LEN)
#define MaximumCurrentDrawnFromDeviceMaxLen         (BT_IAP2_MAXIMUM_CURRENT_DRAWN_FROM_DEVICE_MAX_LEN)
#define AppMatchTeamIdMaxLen                        (BT_IAP2_APP_MATCH_TEAM_ID_MAX_LEN)
#define CurrentLanguageMaxLen                       (BT_IAP2_CURRENT_LANGUAGE_MAX_LEN)
#define SupportedLanguageMaxLen                     (BT_IAP2_SUPPORTED_LANGUAGE_MAX_LEN)
#define BluetoothTransportComponentNameMaxLen       (BT_IAP2_BLUETOOTH_TRANSPORT_COMPONENT_NAME_MAX_LEN)
#define ProductPlanUIDMaxLen                        (BT_IAP2_PRODUCT_PLAN_UID_MAX_LEN)

#define IAP2_POWER_PROVIDING_CAPABILITY_NONE        0 // Shall be None if the accessory does not provide power to the device

typedef struct
{
    uint8_t protocol_id;
    const uint8_t ea_protocol_name[40]; // include '\0'
    uint8_t match_action;
} app_iap2_ea_protocol_group_t;

typedef struct
{
    uint8_t ComponentIdentifier[2];
    uint8_t ComponentName[BluetoothTransportComponentNameMaxLen];
    uint8_t MediaAccessControlAddress[6];
} bluetooth_transport_component_group_t;

typedef struct
{
    uint8_t Name[NameMaxLen];
    uint8_t ModelIdentifier[ModelIdentifierMaxLen];
    uint8_t Manufacturer[ManufacturerMaxLen];
    uint8_t SerialNumber[SerialNumberMaxLen];
    uint8_t firmware_version[FirmwareVersionMaxLen];
    uint8_t HardwareVersion[HardwareVersionMaxLen];

    uint8_t MessagesSentByAccessory[MessagesSentByAccessoryMaxLen];
    uint8_t len_MessagesSentByAccessory;

    uint8_t MessagesReceivedFromDevice[MessagesReceivedFromDeviceMaxLen];
    uint8_t len_MessagesReceivedFromDevice;

    uint8_t PowerProvidingCapability[PowerProvidingCapabilityMaxLen];
    uint8_t len_PowerProvidingCapability;

    uint8_t MaximumCurrentDrawnFromDevice[MaximumCurrentDrawnFromDeviceMaxLen];
    uint8_t len_MaximumCurrentDrawnFromDevice;

    app_iap2_ea_protocol_group_t* ea_group;
    uint8_t ea_group_count;
    uint8_t AppMatchTeamId[AppMatchTeamIdMaxLen];
    uint8_t CurrentLanguage[CurrentLanguageMaxLen];
    uint8_t len_CurrentLanguage;
    uint8_t SupportedLanguage[SupportedLanguageMaxLen];
    bluetooth_transport_component_group_t* bt_trans_group;
    uint8_t ProductPlanUID[ProductPlanUIDMaxLen];
} app_iap2_information_t;

typedef void (*ext_accessory_notify_start_ea_session_cb)(uint8_t* addr, uint8_t protocol_id, uint16_t protocol_sess_id);
typedef void (*ext_accessory_notify_stop_ea_session_cb)(uint8_t* addr, uint8_t protocol_id);
typedef void (*ext_accessory_notify_data_recv_cb)(uint8_t* addr, uint8_t protocol_id, uint16_t data_len, uint8_t* buf);
typedef void (*ext_accessory_notify_data_tx_done_cb)(uint8_t* addr);
typedef void (*accessory_authen_state_cb)(uint8_t* addr, bool authen_state);
typedef void (*accessory_ident_state_cb)(uint8_t* addr, bool ident_state);

typedef struct accessory_cb
{
    ext_accessory_notify_start_ea_session_cb start_ea_cb;
    ext_accessory_notify_stop_ea_session_cb stop_ea_cb;
    ext_accessory_notify_data_recv_cb ea_data_recv_cb;
    ext_accessory_notify_data_tx_done_cb ea_data_tx_done_cb;
    accessory_authen_state_cb authen_state_cb;
    accessory_ident_state_cb ident_state_cb;
} accessory_cb_t;

//
// Control session messages (EA protocol)
//
#define StartExternalAccessoryProtocolSession                                   0xEA00 /* from device */
#define StartExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolIdentifier            0
#define StartExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolSessionIdentifier     1

#define StopExternalAccessoryProtocolSession                                    0xEA01 /* from device */
#define StopExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolSessionIdentifier      0

#define StatusExternalAccessoryProtocolSession                                  0xEA03 /* to device */
#define StatusExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolSessionIdentifier    0
#define StatusExternalAccessoryProtocolSession_id_ExternalAccessoryProtocolSessionStatus        1
#define SessionStatusOK 0
#define SessionClose    1

#define IAP2_POWER_PROVIDING_CAPABILITY_NONE        0 // Shall be None if the accessory does not provide power to the device
#define IAP2_MAX_POWER_DRAWN_FROM_THE_DEVICE_NONE   0   // Shall be 0 if accessory does not draw power from the device

//
// Control session messages (app_launch)
//
#define RequestAppLaunch                        (0xEA02) /* from accessory */

#define RequestAppLaunch_id_AppBundleID         (0)

#define RequestAppLaunch_id_AppLaunchMethod     (1)
#define AppLaunchMethod_id_with_user_alert      (0) // default value
#define AppLaunchMethod_id_without_user_alert   (1)

//
// Control session messages (app_launch)
//
#define ExternalAccessoryAppCategories                  (3)
#define ExternalAccessoryAppListMax                     (4)

#define StartAppDiscoveryUpdates                        (0xAD00) /* from accessory */
#define AppDiscoveryUpdate                              (0xAD01) /* from accessory */
#define StopAppDiscoveryUpdates                         (0xAD02) /* from accessory */

//
// IAP2 Module Config
//
typedef struct {
    bool enable_default_accessory_name;
    bool enable_default_reconnect;
    bool enable_default_i2c_module;
    bool enable_recv_flow_control;
    bool enable_send_flow_control;
    bool enable_delay_detect;
    bool enable_print_info_when_initialed;
    bool enable_check_mfi_when_initialed;
    uint16_t delay_detect_time;
    uint16_t tws_sync_min_interval_ms;
} iap2_service_config_t;

void iap2_service_init(void);
iap2_service_config_t* iap2_service_get_config();
bool iap2_service_is_recv_flow_control_enable();
#ifdef __cplusplus
}
#endif

#endif // __IAP2_SERVICE_ITF__