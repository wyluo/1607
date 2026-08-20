#pragma once
#include <stdint.h>
//#include "osal_basic.h"
//#include "sdk_macros.h"
#ifdef __cplusplus
extern "C" {
#endif
#include <stdint.h>
typedef char tBD_NAME[47 + 1]; /* Device name */
#define BD_NAME_LEN_MAX (sizeof(tBD_NAME) - 1)
/* Device name of peer (may be truncated to save space in BTM database) */
typedef char tRMT_BD_NAME[47 + 1];
#define RMT_BD_NAME_LEN_MAX (sizeof(tRMT_BD_NAME) - 1)
#define RMT_BD_NAME_LEN_MIN(len) (len <= RMT_BD_NAME_LEN_MAX ? len : RMT_BD_NAME_LEN_MAX)
typedef unsigned char tBT_ADDR[6];
#define VIVO_OS_DEFAULT_BLUETOOTH_NAME                "vivo_test" //默认使用的蓝牙名称
#define VIVO_OS_DEFAULT_BT_NAME_LENGTH                32 //蓝牙名默认长度为32个字节
#define VIVO_OS_DEFAULT_BT_NAME_LENGTH_MAX            248 //蓝牙协议规定的蓝牙名称最长是248个字节
#define VIVO_OS_BD_ADDR_LEN                           (6) //标准使用的简化蓝牙地址长度
#define VIVO_OS_BT_ADDR_STR_WITH_DLIM_LEN_MAX         (18)
#define VIVO_OS_BT_ADDR_STR_LEN_MAX                   (13)
#define VIVO_OS_BT_LINKEY_LEN                         (16) //使用标准的蓝牙linkey长度
#define VIVO_EXT_ADV_DATA_LEN                         (251)
#define VIVO_SCAN_RSP_EX_DATA_LEN                     (251)
#define VIVO_SUPPORT_PAIRED_RECORD_NUM                (6) //支持的配对记录的数量
/* 参考
  7.7.65.2 LE Advertising Report event
   Address_Type:
    0x00 Public Device Address
    0x01 Random Device Address
    0x02 Public Identity Address (Corresponds to Resolved Private Address)
    0x03 Random (static) Identity Address (Corresponds to Resolved Private Address)
    All other values Reserved for future use
  7.8.5 LE Set Advertising Parameters command
   Own_Address_Type:
    0x00 Public Device Address (default)
    0x01 Random Device Address
    0x02 Controller generates Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the public address.
    0x03 Controller generates Resolvable Private Address based on the local IRK from the resolving list. If the resolving list contains no matching entry, use the random address from LE_Set_Random_Address.
    All other values Reserved for future use
 */
#define BT_ADDR_LE_PUBLIC       0x00
#define BT_ADDR_LE_RANDOM       0x01
#define BT_ADDR_LE_PUBLIC_ID    0x02
#define BT_ADDR_LE_RANDOM_ID    0x03
#define BT_ADDR_LE_UNRESOLVED   0xFE   /* Resolvable Private Address
                                        * (Controller unable to resolve)
                                        */
#define BT_ADDR_LE_ANONYMOUS    0xFF   /* No address provided
                                        * (anonymous advertisement)
                                        */
/** Bluetooth LE Device Address */
typedef struct {
    tBT_ADDR a;
    uint8_t type;
} tLE_ADDR;
typedef struct {
    tBT_ADDR a;
} bdaddr;
#ifdef __cplusplus
#include <string.h>
struct tLE_ADDR_hash {
    size_t operator()(const tLE_ADDR & x) const {
        return x.a[0] + x.a[1] + x.a[2] + x.a[3] + x.a[4] + x.a[5];
    }
};
struct tLE_ADDR_equal {
    bool operator()(const tLE_ADDR & lhs, const tLE_ADDR & rhs) const {
        return memcmp(&lhs, &rhs, sizeof(tLE_ADDR)) == 0;
    }
};
#endif
/** Check if a Bluetooth LE random address is resolvable private address. */
#define BT_ADDR_IS_RPA(a)     (((a)->val[5] & 0xc0) == 0x40)
/** Check if a Bluetooth LE random address is a non-resolvable private address.
 */
#define BT_ADDR_IS_NRPA(a)    (((a)->val[5] & 0xc0) == 0x00)
/** Check if a Bluetooth LE random address is a static address. */
#define BT_ADDR_IS_STATIC(a)  (((a)->val[5] & 0xc0) == 0xc0)
/** Set a Bluetooth LE random address as a resolvable private address. */
#define BT_ADDR_SET_RPA(a)    ((a)->val[5] = (((a)->val[5] & 0x3f) | 0x40))
/** Set a Bluetooth LE random address as a non-resolvable private address. */
#define BT_ADDR_SET_NRPA(a)   ((a)->val[5] &= 0x3f)
/** Set a Bluetooth LE random address as a static address. */
#define BT_ADDR_SET_STATIC(a) ((a)->val[5] |= 0xc0)
/** EIR/AD data type definitions */
#define BT_DATA_FLAGS                   0x01 /* AD flags */
#define BT_DATA_UUID16_SOME             0x02 /* 16-bit UUID, more available */
#define BT_DATA_UUID16_ALL              0x03 /* 16-bit UUID, all listed */
#define BT_DATA_UUID32_SOME             0x04 /* 32-bit UUID, more available */
#define BT_DATA_UUID32_ALL              0x05 /* 32-bit UUID, all listed */
#define BT_DATA_UUID128_SOME            0x06 /* 128-bit UUID, more available */
#define BT_DATA_UUID128_ALL             0x07 /* 128-bit UUID, all listed */
#define BT_DATA_NAME_SHORTENED          0x08 /* Shortened name */
#define BT_DATA_NAME_COMPLETE           0x09 /* Complete name */
#define BT_DATA_TX_POWER                0x0a /* Tx Power */
#define BT_DATA_SM_TK_VALUE             0x10 /* Security Manager TK Value */
#define BT_DATA_SM_OOB_FLAGS            0x11 /* Security Manager OOB Flags */
#define BT_DATA_SOLICIT16               0x14 /* Solicit UUIDs, 16-bit */
#define BT_DATA_SOLICIT128              0x15 /* Solicit UUIDs, 128-bit */
#define BT_DATA_SVC_DATA16              0x16 /* Service data, 16-bit UUID */
#define BT_DATA_GAP_APPEARANCE          0x19 /* GAP appearance */
#define BT_DATA_LE_BT_DEVICE_ADDRESS    0x1b /* LE Bluetooth Device Address */
#define BT_DATA_LE_ROLE                 0x1c /* LE Role */
#define BT_DATA_SOLICIT32               0x1f /* Solicit UUIDs, 32-bit */
#define BT_DATA_SVC_DATA32              0x20 /* Service data, 32-bit UUID */
#define BT_DATA_SVC_DATA128             0x21 /* Service data, 128-bit UUID */
#define BT_DATA_LE_SC_CONFIRM_VALUE     0x22 /* LE SC Confirmation Value */
#define BT_DATA_LE_SC_RANDOM_VALUE      0x23 /* LE SC Random Value */
#define BT_DATA_URI                     0x24 /* URI */
#define BT_DATA_LE_SUPPORTED_FEATURES   0x27 /* LE Supported Features */
#define BT_DATA_CHANNEL_MAP_UPDATE_IND  0x28 /* Channel Map Update Indication */
#define BT_DATA_MESH_PROV               0x29 /* Mesh Provisioning PDU */
#define BT_DATA_MESH_MESSAGE            0x2a /* Mesh Networking PDU */
#define BT_DATA_MESH_BEACON             0x2b /* Mesh Beacon */
#define BT_DATA_BIG_INFO                0x2c /* BIGInfo */
#define BT_DATA_BROADCAST_CODE          0x2d /* Broadcast Code */
#define BT_DATA_CSIS_RSI                0x2e /* CSIS Random Set ID type */
#define BT_DATA_MANUFACTURER_DATA       0xff /* Manufacturer Specific Data */
struct bt_data {
    uint8_t type;
    uint8_t data_len;
    /* 最开始bt_data设计的目的是为了遍历ble/bt的LTV（长度、类型、值）数据，只需要读即可，
       所以这里const uint8_t修饰。
       后面发现在管理ble的广播时，还需做一些增删改的操作，所以增加一个union类型vdata，取名
       valiant data，这里data和vdata是union关系，是同一个内存对象，永远是相等的，当需要可
       读写时就用vdata，只需要读操作时就用data */
    union {
        const uint8_t *data;
        uint8_t *vdata;
    };
};
/**
 * @brief Helper to declare elements of bt_data arrays
 *
 * This macro is mainly for creating an array of struct bt_data
 * elements which is then passed to e.g. @ref bt_le_adv_start().
 *
 * @param _type Type of advertising data field
 * @param _data Pointer to the data field payload
 * @param _data_len Number of bytes behind the _data pointer
 */
#define BT_DATA(_type, _data, _data_len) \
    { \
        .type = (_type), \
        .data_len = (_data_len), \
        .data = (const uint8_t *)(_data), \
    }
#define BT_DATA_BUILD(_type, _bytes...)       \
    ((struct bt_data []){BT_DATA(_type, ((uint8_t []) { _bytes }), \
        sizeof((uint8_t []) { _bytes }))})
/**
 * @brief Helper to declare elements of bt_data arrays
 *
 * This macro is mainly for creating an array of struct bt_data
 * elements which is then passed to e.g. @ref bt_le_adv_start().
 *
 * @param _type Type of advertising data field
 * @param _bytes Variable number of single-byte parameters
 */
#define BT_DATA_BYTES(_type, _bytes...) \
    BT_DATA(_type, ((uint8_t []) { _bytes }), \
        sizeof((uint8_t []) { _bytes }))
enum {
    UUID_TYPE_16BIT = 16,
    UUID_TYPE_32BIT = 32,
    UUID_TYPE_128BIT = 128,
};
typedef struct {
    unsigned char type;
    union {
        unsigned char UUID16BIT[2];
        unsigned char UUID32BIT[4];
        unsigned char UUID128BIT[16];
        unsigned char UUID[0];
    };
} tUUID;
#define UUID_DATA_SIZE(t_uuid)   ((t_uuid)->type == 16 ? 2 : ((t_uuid)->type == 128 ? 16 : 4))
#define UUID_HEADER_SIZE(t_uuid) (1)
#define UUID_MAX_SIZE            16
#define BT_UUID_GATT_PRIMARY_VAL 0x2800
/** @def BT_UUID_GATT_PRIMARY
 *  @brief GATT Primary Service
 */
#define BT_UUID_GATT_PRIMARY BT_UUID_DECLARE_16(BT_UUID_GATT_PRIMARY_VAL)
/** @def BT_UUID_GATT_SECONDARY_VAL
 *  @brief GATT Secondary Service UUID value
 */
#define BT_UUID_GATT_SECONDARY_VAL 0x2801
/** @def BT_UUID_GATT_SECONDARY
 *  @brief GATT Secondary Service
 */
#define BT_UUID_GATT_SECONDARY BT_UUID_DECLARE_16(BT_UUID_GATT_SECONDARY_VAL)
/** @def BT_UUID_GATT_INCLUDE_VAL
 *  @brief GATT Include Service UUID value
 */
#define BT_UUID_GATT_INCLUDE_VAL 0x2802
/** @def BT_UUID_GATT_INCLUDE
 *  @brief GATT Include Service
 */
#define BT_UUID_GATT_INCLUDE BT_UUID_DECLARE_16(BT_UUID_GATT_INCLUDE_VAL)
/** @def BT_UUID_GATT_CHRC_VAL
 *  @brief GATT Characteristic UUID value
 */
#define BT_UUID_GATT_CHRC_VAL 0x2803
/** @def BT_UUID_GATT_CHRC
 *  @brief GATT Characteristic
 */
#define BT_UUID_GATT_CHRC BT_UUID_DECLARE_16(BT_UUID_GATT_CHRC_VAL)
/** @def BT_UUID_GATT_CEP_VAL
 *  @brief GATT Characteristic Extended Properties UUID value
 */
#define BT_UUID_GATT_CEP_VAL 0x2900
/** @def BT_UUID_GATT_CEP
 *  @brief GATT Characteristic Extended Properties
 */
#define BT_UUID_GATT_CEP BT_UUID_DECLARE_16(BT_UUID_GATT_CEP_VAL)
/** @def BT_UUID_GATT_CUD_VAL
 *  @brief GATT Characteristic User Description UUID value
 */
#define BT_UUID_GATT_CUD_VAL 0x2901
/** @def BT_UUID_GATT_CUD
 *  @brief GATT Characteristic User Description
 */
#define BT_UUID_GATT_CUD BT_UUID_DECLARE_16(BT_UUID_GATT_CUD_VAL)
/** @def BT_UUID_GATT_CCC_VAL
 *  @brief GATT Client Characteristic Configuration UUID value
 */
#define BT_UUID_GATT_CCC_VAL 0x2902
/** @def BT_UUID_GATT_CCC
 *  @brief GATT Client Characteristic Configuration
 */
#define BT_UUID_GATT_CCC BT_UUID_DECLARE_16(BT_UUID_GATT_CCC_VAL)
/** @def BT_UUID_GATT_SCC_VAL
 *  @brief GATT Server Characteristic Configuration UUID value
 */
#define BT_UUID_GATT_SCC_VAL 0x2903
/** @def BT_UUID_GATT_SCC
 *  @brief GATT Server Characteristic Configuration
 */
#define BT_UUID_GATT_SCC BT_UUID_DECLARE_16(BT_UUID_GATT_SCC_VAL)
/** @def BT_UUID_GATT_CPF_VAL
 *  @brief GATT Characteristic Presentation Format UUID value
 */
#define BT_UUID_GATT_CPF_VAL 0x2904
/** @def BT_UUID_GATT_CPF
 *  @brief GATT Characteristic Presentation Format
 */
#define BT_UUID_GATT_CPF BT_UUID_DECLARE_16(BT_UUID_GATT_CPF_VAL)
/** @def BT_UUID_GATT_CAF_VAL
 *  @brief GATT Characteristic Aggregated Format UUID value
 */
#define BT_UUID_GATT_CAF_VAL 0x2905
/** @def BT_UUID_GATT_CAF
 *  @brief GATT Characteristic Aggregated Format
 */
#define BT_UUID_GATT_CAF BT_UUID_DECLARE_16(BT_UUID_GATT_CAF_VAL)
/** @brief Helper to declare a 16-bit UUID inline.
 *
 *  @param value 16-bit UUID value in host endianness.
 *
 *  @return Pointer to a generic UUID.
 */
#define BT_UUID_DECLARE_16(value) ((tUUID *)((tUUID[]){ BT_UUID_INIT_16(value) }))
/** @brief Initialize a 16-bit UUID.
 *
 *  @param value 16-bit UUID value in host endianness.
 */
#define BT_UUID_INIT_16(value)                                                                                         \
    {                                                                                                                  \
        .type = UUID_TYPE_16BIT, .UUID16BIT = { BT_UUID_16_ENCODE(value) },                                            \
    }
#define BT_UUID_16_ENCODE(w16) (((w16) >> 0) & 0xFF), (((w16) >> 8) & 0xFF)
/** @brief Helper to declare a 128-bit UUID inline.
 *
 *  @param value 128-bit UUID array values in little-endian format.
 *               Can be combined with @ref BT_UUID_128_ENCODE to declare a
 *               UUID from the readable form of UUIDs.
 *
 *  @return Pointer to a generic UUID.
 */
#define BT_UUID_DECLARE_128(value...) ((tUUID *)((tUUID[]){ BT_UUID_INIT_128(value) }))
/** @brief Initialize a 128-bit UUID.
 *
 *  @param value 128-bit UUID array values in little-endian format.
 *               Can be combined with @ref BT_UUID_128_ENCODE to initialize a
 *               UUID from the readable form of UUIDs.
 */
#define BT_UUID_INIT_128(value...)                                                                                     \
    {                                                                                                                  \
        .type = UUID_TYPE_128BIT, .UUID128BIT = { value },                                                             \
    }
/*STANDARD COD RULE*/
#define STANDARD_COD_DEFAULT_VALUE              0xFFFFFFFF
/*SERVER CLASS*/
#define COD_INFORMATION_BIT                     1<<23
#define COD_TELEPHONY_BIT                       1<<22
#define COD_AUDIO_BIT                           1<<21
#define COD_OBJECT_TRANSFER_BIT                 1<<20
#define COD_CAPTURING_BIT                       1<<19
#define COD_RENDERING_BIT                       1<<18
#define COD_NETWORKING_BIT                      1<<17
#define COD_POSITIONING_BIT                     1<<16
#define COD_RESERVED_15_BIT                     1<<15
#define COD_RESERVED_14_BIT                     1<<14
#define COD_LIMITED_DISCOVERABLE_MODE_13_BIT    1<<13
/*MAJOR DEVICES CLASS*/
#define COD_MAJOR_CLASS_12_BIT                  1<<12
#define COD_MAJOR_CLASS_11_BIT                  1<<11
#define COD_MAJOR_CLASS_10_BIT                  1<<10
#define COD_MAJOR_CLASS_9_BIT                   1<<9
#define COD_MAJOR_CLASS_8_BIT                   1<<8
/*MINOR DEVICES CLASS*/
#define COD_MAJOR_CLASS_7_BIT                   1<<7
#define COD_MAJOR_CLASS_6_BIT                   1<<6
#define COD_MAJOR_CLASS_5_BIT                   1<<5
#define COD_MAJOR_CLASS_4_BIT                   1<<4
#define COD_MAJOR_CLASS_3_BIT                   1<<3
#define COD_MAJOR_CLASS_2_BIT                   1<<2
/*MINOR DEVICES CLASS*/
#define COD_TYPE_CLASS_1_BIT                    1<<1
#define COD_TYPE_CLASS_0_BIT                    1<<0
typedef enum
{
    COD_MAJOR_CLASS_MISCELLANEOUS               = 0x00,
    COD_MAJOR_CLASS_COMPUTER                    = 0x01,
    COD_MAJOR_CLASS_PHONE                       = 0x02,
    COD_MAJOR_CLASS_NETWORK_ACESS               = 0x03,
    COD_MAJOR_CLASS_NETWORK_AUDIO_VIDEO         = 0x04,
    COD_MAJOR_CLASS_NETWORK_PERIPHERAL          = 0x05,
    COD_MAJOR_CLASS_NETWORK_IMAGING             = 0x06,
    COD_MAJOR_CLASS_NETWORK_WEARABLE            = 0x07,
    COD_MAJOR_CLASS_NETWORK_TOY                 = 0x08,
    COD_MAJOR_CLASS_NETWORK_HEALTH              = 0x09,
    COD_MAJOR_CLASS_NETWORK_UNCATEGORIZED       = 0x1F,
} conn_cod_major_class_t;
/** @brief Encode 128 bit UUID into array values in little-endian format.
 *
 *  Helper macro to initialize a 128-bit UUID array value from the readable form
 *  of UUIDs, or encode 128-bit UUID values into advertising data
 *  Can be combined with BT_UUID_DECLARE_128 to declare a 128-bit UUID.
 *
 *  Example of how to declare the UUID `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
 *
 *  @code
 *  BT_UUID_DECLARE_128(
 *       BT_UUID_128_ENCODE(0x6E400001, 0xB5A3, 0xF393, 0xE0A9, 0xE50E24DCCA9E))
 *  @endcode
 *
 *  Example of how to encode the UUID `6E400001-B5A3-F393-E0A9-E50E24DCCA9E`
 *  into advertising data.
 *
 *  @code
 *  BT_DATA_BYTES(BT_DATA_UUID128_ALL,
 *       BT_UUID_128_ENCODE(0x6E400001, 0xB5A3, 0xF393, 0xE0A9, 0xE50E24DCCA9E))
 *  @endcode
 *
 *  Just replace the hyphen by the comma and add `0x` prefixes.
 *
 *  @param w32 First part of the UUID (32 bits)
 *  @param w1  Second part of the UUID (16 bits)
 *  @param w2  Third part of the UUID (16 bits)
 *  @param w3  Fourth part of the UUID (16 bits)
 *  @param w48 Fifth part of the UUID (48 bits)
 *
 *  @return The comma separated values for UUID 128 initializer that
 *          may be used directly as an argument for
 *          @ref BT_UUID_INIT_128 or @ref BT_UUID_DECLARE_128
 */
#define BT_UUID_128_ENCODE(w32, w1, w2, w3, w48)                                                                       \
    (((w48) >> 0) & 0xFF), (((w48) >> 8) & 0xFF), (((w48) >> 16) & 0xFF), (((w48) >> 24) & 0xFF),                      \
            (((w48) >> 32) & 0xFF), (((w48) >> 40) & 0xFF), (((w3) >> 0) & 0xFF), (((w3) >> 8) & 0xFF),                \
            (((w2) >> 0) & 0xFF), (((w2) >> 8) & 0xFF), (((w1) >> 0) & 0xFF), (((w1) >> 8) & 0xFF),                    \
            (((w32) >> 0) & 0xFF), (((w32) >> 8) & 0xFF), (((w32) >> 16) & 0xFF), (((w32) >> 24) & 0xFF)
#define UUID_HANDSFREE              0x111E
#define UUID_HANDSFREE_AUDIOGATEWAY 0x111F
#define UUID_REMOTE_CONTROL_TARGET  0x110C
#define UUID_REMOTE_CONTROL         0x110E
#define UUID_AUDIO_SINK             0x110B
#define UUID_REMOTE_CONTROL_CTL     0x110F
#define UUID_GATT_SERVICE           0x1801
#define SPP_UUID_STR                "00001101-0000-1000-8000-00805F9B34FB"
#define UUID_STR_MAX_LEN            37
#define BT_UUID_SPP     BT_UUID_DECLARE_128(                                             \
        BT_UUID_128_ENCODE(0x00001101, 0x0000, 0x1000, 0x8000, 0x00805F9B34FB))
// wechat use
#define BT_UUID_WECHAT  BT_UUID_DECLARE_128(                                             \
        BT_UUID_128_ENCODE(0x0000FEEA, 0x0000, 0x1000, 0x8000, 0x00805F9B34FB))
#define ANCS_UUID_STR                        "7905f431-b5ce-4e99-a40f-4b1e122d00d0"
#define ANCS_NOTIFY_SOURCE_CHAR_UUID_STR     "9FBF120D-6301-42D9-8C58-25E699A21DBD"
#define ANCS_CTL_POINT_CHAR_UUID_STR         "69D1D8F3-45E1-49A8-9821-9BBDFDAAD9D9"
#define ANCS_DATA_SOURCE_CHAR_UUID_STR       "22EAC6E9-24D6-4BB5-BE44-B36ACE7C7BFB"
//HFP type define start
#define BT_HFP_INITIALISING                            0x0001
/*! SLC States */
#define BT_HFP_SLC_DISCONNECTED                        0x0002
#define BT_HFP_SLC_CONNECTING                          0x0004
#define BT_HFP_SLC_CONNECTED                           0x0008
#define BT_HFP_SLC_DISCONNECTING                       0x0010
/*! Local vs. Remote */
#define BT_HFP_STATE_REMOTE                            0x0400
#define BT_HFP_STATE_LOCAL                             0x0800
/*! Application HFP call states */
typedef enum
{
    /*! Call States */
    BT_HFP_STATE_CALL_HANGUP                           = 0x0010,
    BT_HFP_CALL_INCOMING                               = 0x0020,
    BT_HFP_STATE_CALL_OUTGOING                         = 0x0040,
    BT_HFP_STATE_CALL_ACTIVE                           = 0x0080,
    BT_HFP_STATE_CALL_HELD                             = 0x0100,
    BT_HFP_STATE_CALL_MULTIPARTY                       = 0x0200,
} conn_hfp_call_state_type_t;
/*! Application HFP state machine states */
typedef enum
{
    /*! Initial state */
    HFP_MACHINE_STATE_NULL                              = 0,
    /*! Initialising HFP instance */
    HFP_MACHINE_STATE_INITIALISING_HFP                  = BT_HFP_INITIALISING,
    /*! No HFP connection, ready for remote connection */
    HFP_MACHINE_STATE_DISCONNECTED                      = BT_HFP_SLC_DISCONNECTED,
    /*! Locally initiated connection in progress */
    HFP_MACHINE_STATE_CONNECTING_LOCAL                  = BT_HFP_SLC_CONNECTING | BT_HFP_STATE_LOCAL,
    /*! Remotely initiated connection is progress */
    HFP_MACHINE_STATE_CONNECTING_REMOTE                 = BT_HFP_SLC_CONNECTING | BT_HFP_STATE_REMOTE,
    /* HFP_STATE_CONNECTED (Parent state) */
    /*! HFP connected, no call in progress */
    HFP_MACHINE_STATE_CONNECTED_IDLE                    = BT_HFP_SLC_CONNECTED,
    /*! HFP connected, outgoing call in progress */
    HFP_MACHINE_STATE_CONNECTED_OUTGOING                = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_OUTGOING,
    /*! HFP connected, incoming call in progress */
    HFP_MACHINE_STATE_CONNECTED_INCOMING                = BT_HFP_SLC_CONNECTED | BT_HFP_CALL_INCOMING,
    /*! HFP connected, active call in progress */
    HFP_MACHINE_STATE_CONNECTED_ACTIVE                  = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_ACTIVE,
    /*! HFP connected, active call in progress with second incoming call */
    HFP_MACHINE_STATE_CONNECTED_ACTIVE_WITH_INCOMING    = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_ACTIVE | BT_HFP_CALL_INCOMING,
    /*! HFP connected, active call in progress with second incoming call */
    HFP_MACHINE_STATE_CONNECTED_ACTIVE_WITH_OUTGOING    = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_ACTIVE | BT_HFP_STATE_CALL_OUTGOING,
    /*! HFP connected, active call in progress with second incoming call */
    HFP_MACHINE_STATE_CONNECTED_ACTIVE_WITH_HELD        = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_ACTIVE | BT_HFP_STATE_CALL_HELD,
    /*! HFP connected, active call in progress with second incoming call */
    HFP_MACHINE_STATE_CONNECTED_HELD                    = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_HELD,
    /*! HFP connected, active call in progress with second incoming call */
    HFP_MACHINE_STATE_CONNECTED_MULTIPARTY              = BT_HFP_SLC_CONNECTED | BT_HFP_STATE_CALL_ACTIVE| BT_HFP_STATE_CALL_MULTIPARTY,
    /*! HFP disconnecting in progress */
    HFP_MACHINE_STATE_DISCONNECTING                     = BT_HFP_SLC_DISCONNECTING
} conn_hfp_state_type_t;
//HFP type define stop
/*! Avrcp playing status */
typedef enum
{
    /*! Avrcp playing status */
    BT_AVRCP_IDLE,
    BT_AVRCP_PLAYING,
    BT_AVRCP_PAUSE,
    BT_AVRCP_STOPED,
} conn_avrcp_playing_status_type_t;
typedef enum
{
    ADV_STATUS_NULL = 0x00,
    ADV_STATUS_ADVING = 0x01,
    ADV_STATUS_STOPPED ,
    ADV_STATUS_MAX
} LE_ADV_STATUS_E;
/**
 * @Description:  LE 广播 可以分为多个组，LE广播控制器 依次 执行这些广播（如果执行了start）
 */
typedef enum
{
    VIVO_USER_INUSE = 0,
    VIVO_USER_ALL = VIVO_USER_INUSE,
    VIVO_USER_STUB,
    VIVO_USER_GFPS,
    VIVO_USER_SWIFT,
    VIVO_USER_GSOUND,
    VIVO_USER_AI,
    VIVO_USER_INTERCONNECTION,
    VIVO_USER_TILE,
    VIVO_USER_OTA,
    VIVO_USER_BLE_AUDIO,
    VIVO_USER_SPOT,
    VIVO_USER_BLE_CUSTOMER_0,
    VIVO_USER_BLE_CUSTOMER_1,
    VIVO_USER_VIVO_FASTPAIR,
    VIVO_USER_VIVO_FASTPAIR_EXT,
    VIVO_USER_BLE_DEMO0,
    VIVO_USER_BLE_DEMO1,
    VIVO_BLE_ADV_USER_NUM,
} VIVO_BLE_ADV_USER_E;
/**
 * @Description:  广播过滤规则
 */
typedef enum
{
    /// Allow both scan and connection requests from anyone
    VIVO_ADV_ALLOW_SCAN_ANY_CON_ANY = 0x00,
    /// Allow both scan req from White List devices only and connection req from anyone
    VIVO_ADV_ALLOW_SCAN_WLST_CON_ANY,
    /// Allow both scan req from anyone and connection req from White List devices only
    VIVO_ADV_ALLOW_SCAN_ANY_CON_WLST,
    /// Allow scan and connection requests from White List devices only
    VIVO_ADV_ALLOW_SCAN_WLST_CON_WLST,
} VIVO_BLE_ADV_FILTER_POLICY_E;
/**
 * @Description:  --广播的类型（扫描/连接方式）
 */
typedef enum
{
    /// Connectable and scannable undirected advertising
    VIVO_ADV_TYPE_UNDIRECT = 0,
    /// Directed connectable with Low Duty Cycle
    VIVO_ADV_TYPE_DIRECT_LDC,
    /// Directed connectable with High Duty Cycle
    VIVO_ADV_TYPE_DIRECT_HDC,
    /// Non-connectable but Scannable undirected advertising
    VIVO_ADV_TYPE_NON_CONN_SCAN,
    /// Non-connectable and nonscannable undirected
    VIVO_ADV_TYPE_NON_CONN_NON_SCAN,
    /// Undirected connectable but scannable with extended ADV
    VIVO_ADV_TYPE_CONN_EXT_ADV,
    /// Directed connectable no scannable with extended ADV
    VIVO_ADV_TYPE_EXT_CON_DIRECT,
    /// Type MAx Number
    VIVO_ADV_TYPE_MAX,
} VIVO_BLE_ADV_TYPE_E;
/**
 * @Description:  --广播模式（传统/拓展）
 */
typedef enum
{
    /// Legacy advertising
    VIVO_ADV_MODE_LEGACY = 0,
    /// Extended advertising
    VIVO_ADV_MODE_EXTENDED,
    /// Periodic advertising
    VIVO_ADV_MODE_PERIODIC,
} VIVO_ADV_MODE_E;
/**
 * @Description:  -可发现模式
 */
typedef enum
{
    /// Mode in non-discoverable
    VIVO_ADV_DISC_MODE_NON_DISC = 0,
    /// Mode in general discoverable
    VIVO_ADV_DISC_MODE_GEN_DISC,
    /// Mode in limited discoverable
    VIVO_ADV_DISC_MODE_LIM_DISC,
    /// Broadcast mode without presence of AD_TYPE_FLAG in advertising data
    VIVO_ADV_DISC_MODE_BEACON,
    VIVO_ADV_DISC_MODE_MAX,
} VIVO_ADV_DISC_MODE_E;
typedef enum
{
    VIVO_BLE_ADV_TX_POWER_LEVEL_0,
    VIVO_BLE_ADV_TX_POWER_LEVEL_1,
    VIVO_BLE_ADV_TX_POWER_LEVEL_2,
} VIVO_BLE_ADV_TX_POWER_LEVEL_E;
/**
 * @Description:  -广播内容
 */
typedef struct
{
    VIVO_BLE_ADV_USER_E adv_user; // ---提供多组广播
    VIVO_BLE_ADV_FILTER_POLICY_E filter_pol; // 广播过滤规则
    VIVO_BLE_ADV_TYPE_E advType; //---广播的类型（扫描/连接方式）
    VIVO_ADV_MODE_E advMode; //--广播模式（传统/拓展）
    VIVO_ADV_DISC_MODE_E discMode; //--可发现模式
    uint32 advInterval;     // 默认的广播间隔
    uint32 advUserInterval; //-- 特定的广播间隔
    // Maximum power level
    VIVO_BLE_ADV_TX_POWER_LEVEL_E advTxPwr;     // -- 广播tx power
    uint8_t advDataLen;                    // 广播内容长度   传统为23字节 拓展为251字节
    uint8* p_advData;     // 
    uint8 scanRspDataLen;                // 扫描回应内容长度 传统为23字节 拓展为251字节
    uint8* p_scanRspData; // 
    uint8 localAddrType;                 // 地址类型 默认使用public
    bdaddr localAddr;                      // 地址buffer  6个字节
} VIVO_BLE_ADV_PARAM_T;
/**
 * @Description:  -HCI上报的错误码
 */
typedef enum
{
    HCI_SUCCESS,
    HCI_ERROR_ILLEGAL_COMMAND,
    HCI_ERROR_NO_CONNECTION,
    HCI_ERROR_HARDWARE_FAIL,
    HCI_ERROR_PAGE_TIMEOUT,
    HCI_ERROR_AUTH_FAIL,
    HCI_ERROR_KEY_MISSING,
    HCI_ERROR_MEMORY_FULL,
    HCI_ERROR_CONN_TIMEOUT,
    HCI_ERROR_MAX_NR_OF_CONNS,
    HCI_ERROR_MAX_NR_OF_SCO,
    HCI_ERROR_MAX_NR_OF_ACL,
    HCI_ERROR_COMMAND_DISALLOWED,
    HCI_ERROR_REJ_BY_REMOTE_NO_RES,
    HCI_ERROR_REJ_BY_REMOTE_SEC,
    HCI_ERROR_REJ_BY_REMOTE_PERS,
    HCI_ERROR_HOST_TIMEOUT,
    HCI_ERROR_UNSUPPORTED_FEATURE,
    HCI_ERROR_ILLEGAL_FORMAT,
    HCI_ERROR_OETC_USER,
    HCI_ERROR_OETC_LOW_RESOURCE,
    HCI_ERROR_OETC_POWERING_OFF,
    HCI_ERROR_CONN_TERM_LOCAL_HOST,
    HCI_ERROR_AUTH_REPEATED,
    HCI_ERROR_PAIRING_NOT_ALLOWED,
    HCI_ERROR_UNKNOWN_LMP_PDU,
    HCI_ERROR_UNSUPPORTED_REM_FEATURE,
    HCI_ERROR_SCO_OFFSET_REJECTED,
    HCI_ERROR_SCO_INTERVAL_REJECTED,
    HCI_ERROR_SCO_AIR_MODE,
    HCI_ERROR_INVALID_LMP_PARAMETERS,
    HCI_ERROR_UNSPECIFIED,
    HCI_ERROR_UNSUPP_LMP_PARAM,
    HCI_ERROR_ROLE_CHANGE_NOT_ALLOWED,
    HCI_ERROR_LMP_RESPONSE_TIMEOUT,
    HCI_ERROR_LMP_TRANSACTION_COLLISION,
    HCI_ERROR_LMP_PDU_NOT_ALLOWED,
    HCI_ERROR_ENC_MODE_NOT_ACCEPTABLE,
    HCI_ERROR_QOS_NOT_SUPPORTED,
    HCI_ERROR_INSTANT_PASSED,
    HCI_ERROR_PAIR_UNIT_KEY_NO_SUPPORT,
    HCI_ERROR_DIFFERENT_TRANSACTION_COLLISION,
    HCI_ERROR_SCM_INSUFFICIENT_RESOURCES,
    HCI_ERROR_QOS_UNACCEPTABLE_PARAMETER,
    HCI_ERROR_QOS_REJECTED,
    HCI_ERROR_CHANNEL_CLASS_NO_SUPPORT,
    HCI_ERROR_INSUFFICIENT_SECURITY,
    HCI_ERROR_PARAM_OUT_OF_MAND_RANGE,
    HCI_ERROR_SCM_NO_LONGER_REQD,
    HCI_ERROR_ROLE_SWITCH_PENDING,
    HCI_ERROR_SCM_PARAM_CHANGE_PENDING,
    HCI_ERROR_RESVD_SLOT_VIOLATION,
    HCI_ERROR_ROLE_SWITCH_FAILED,
    HCI_ERROR_INQUIRY_RESPONSE_DATA_TOO_LARGE,
    HCI_ERROR_SP_NOT_SUPPORTED_BY_HOST,
    HCI_ERROR_HOST_BUSY_PAIRING,
    HCI_ERROR_CONN_REJ_NO_SUITABLE_CHANNEL_FOUND,
    HCI_ERROR_CONTROLLER_BUSY,
    HCI_ERROR_UNNACEPTABLE_CONN_PARAMETERS,
    HCI_ERROR_DIRECTED_ADVERTISING_TIMEOUT,
    HCI_ERROR_CONN_TERMINATED_DUE_TO_MIC_FAILURE,
    HCI_ERROR_CONNECTION_FAILED_TO_BE_ESTABLISHED,
    HCI_ERROR_MAC_CONNECTION_FAILED,
    HCI_ERROR_COARSE_CLOCK_ADJUST_REJECTED,
    HCI_ERROR_TYPE0_SUBMAP_NOT_DEFINED,
    HCI_ERROR_UNKNOWN_ADVERTISER_IDENTIFIER,
    HCI_ERROR_LIMIT_REACHED,
    HCI_ERROR_OPERATION_CANCELLED_BY_HOST,
    HCI_ERROR_UNRECOGNISED
} HCI_STATUS_E;
/**
 * @Description:  LE的加密信息  LTK
 */
typedef struct
{
    uint16_t ltk[8];
} BLE_SM_ENCRYPT_KEY_T;
/**
 * @Description:  BR的加密信息  link key
 */
typedef struct
{
    uint16_t link_key_type;
    uint16_t link_key[8];
} BR_EDR_SM_ENCRYPT_KEY_T;
typedef enum
{
    VIVO_BT_ADDR_TYPE_PUBLIC = 0x00,
    VIVO_BT_ADDR_TYPE_RANDOM = 0x01,
    VIVO_BT_ADDR_TYPE_PUBLIC_ID = 0x02,
    VIVO_BT_ADDR_TYPE_RANDOM_ID,
    VIVO_BT_ADDR_TYPE_UNRESOLVED, /* Resolvable Private Address
                                 * (Controller unable to resolve)
                                 */
    VIVO_BT_ADDR_TYPE_ANONYMOUS   /* No address provided
                                 * (anonymous advertisement)
                                 */
} VIVO_BT_ADDR_TYPE_E;
// --------------------------------------------------
//以下为BAP相关的数据
/**
 * @Description:  ASE交互过程的结果返回
 */
typedef enum {
    GATT_ASCS_ASE_RESULT_SUCCESS = 0x00,
    GATT_ASCS_ASE_RESULT_UNSUPPORTED_AUDIO_CAPABILITIES = 0x06,
    GATT_ASCS_ASE_RESULT_UNSUPPORTED_CONFIGURATION_PARAMETER_VALUE = 0x07,
    GATT_ASCS_ASE_RESULT_REJECTED_CONFIGURATION_PARAMETER_VALUE = 0x08,
    GATT_ASCS_ASE_RESULT_INVALID_CONFIGURATION_PARAMETER_VALUE = 0x09,
    GATT_ASCS_ASE_RESULT_UNSUPPORTED_METADATA = 0x0A,
    GATT_ASCS_ASE_RESULT_REJECTED_METADATA = 0x0B,
    GATT_ASCS_ASE_RESULT_INVALID_METADATA = 0x0C,
    GATT_ASCS_ASE_RESULT_INSUFFICIENT_RESOURCES = 0x0D,
    GATT_ASCS_ASE_RESULT_UNSPECIFIED_ERROR = 0x0E
} BAP_ASE_CONTROL_RESULT_E;
/**
 * @Description:  ASE交互过程的结果返回
 */
typedef enum {
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_UNSPECIFIED = 0x00,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_CODEC_ID = 0x01,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_CODEC_SPECIFIC_CONFIGURATION = 0x02,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_SDU_INTERVAL = 0x03,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_FRAMING = 0x04,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_PHY = 0x05,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_MAXIMUM_SDU_SIZE = 0x06,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_RETRANSMISSION_NUMBER = 0x07,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_MAX_TRANSPORT_LATENCY = 0x08,
    GATT_ASCS_ASE_RESULT_ADDITIONAL_INFO_PARAMETER_PRESENTATION_DELAY = 0x09
} BAP_ASE_CONTROL_ADDITIONAL_INFO_RESULT_E;
/**
 * @Description:  ASE enable的context值
 */
typedef enum {
    AUDIO_CONTEXT_TYPE_UNKNOWN         = 0x0000,
    AUDIO_CONTEXT_TYPE_UNSPECIFIED     = 0x0001,
    AUDIO_CONTEXT_TYPE_CONVERSATIONAL  = 0x0002,
    AUDIO_CONTEXT_TYPE_MEDIA           = 0x0004,
    AUDIO_CONTEXT_TYPE_GAME            = 0x0008,
    AUDIO_CONTEXT_TYPE_INSTRUCTIONAL   = 0x0010,
    AUDIO_CONTEXT_TYPE_VOICE_ASSISTANT = 0x0020,
    AUDIO_CONTEXT_TYPE_LIVE            = 0x0040,
    AUDIO_CONTEXT_TYPE_SOUND_EFFECTS   = 0x0080,
    AUDIO_CONTEXT_TYPE_NOTIFICATIONS   = 0x0100,
    AUDIO_CONTEXT_TYPE_RINGTONE        = 0x0200,
    AUDIO_CONTEXT_TYPE_ALERTS          = 0x0400,
    AUDIO_CONTEXT_TYPE_EMERGENCY_ALARM = 0x0800
} BAP_AUDIO_CONTEXT_E;
/**
 * @Description:  具体的音频类型
 */
typedef enum
{
    LEA_AUDIO_TYPE_NONE,
    LEA_AUDIO_TYPE_MONO_RECORDING,
    LEA_AUDIO_TYPE_STEREO_RECORDING,
    LEA_AUDIO_TYPE_KTV,
    LEA_AUDIO_TYPE_GAMING_MODE,
    LEA_AUDIO_TYPE_CALL,
    LEA_AUDIO_TYPE_MEDIA,
    LEA_AUDIO_TYPE_MAX
} LEA_AUDIO_TYPE_E;
/**
 * @Description:  ase 详细的操作 */
typedef enum {
    BAP_SERVER_ASE_CODEC_CONFIGURED_IND = 0,
    BAP_SERVER_ASE_CODEC_CONFIGURED_CFM = 1,
    BAP_SERVER_ASE_QOS_CONFIGURED_IND = 2,
    BAP_SERVER_ASE_ENABLED_IND = 3,
    BAP_SERVER_CIS_ESTABLISHED_IND = 4,
    BAP_SERVER_CIS_DISCONNECTED_IND = 5,
    BAP_SERVER_CIS_DISCONNECTED_CFM = 6,
    BAP_SERVER_ASE_RECEIVER_START_READY_IND = 7,
    BAP_SERVER_ASE_DISABLED_IND = 8,
    BAP_SERVER_ASE_RECEIVER_STOP_READY_IND = 9,
    BAP_SERVER_ASE_UPDATE_METADATA_IND = 10,
    BAP_SERVER_ASE_RELEASED_IND = 11,
    BAP_SERVER_SETUP_DATA_PATH_CFM = 12,
    BAP_SERVER_REMOVE_DATA_PATH_CFM = 13,
    BAP_SERVER_BASS_SCANNING_STATE_IND = 14,
    BAP_SERVER_BASS_ADD_SOURCE_IND = 15,
    BAP_SERVER_BASS_MODIFY_SOURCE_IND = 16,
    BAP_SERVER_BASS_BROADCAST_CODE_IND = 17,
    BAP_SERVER_BASS_REMOVE_SOURCE_IND = 18,
    BAP_SERVER_ISOC_BIG_CREATE_SYNC_CFM = 19,
    BAP_SERVER_ISOC_BIG_TERMINATE_SYNC_IND = 20,
    BAP_SERVER_BIGINFO_ADV_REPORT_IND = 21,
    BAP_SERVER_CONFIG_CHANGE_IND = 22
} BAP_SERVER_CMD_E;
/**
 * @Description:  建立CIS完成后，需要上报这些参数 */
typedef struct {
    uint16 maxPduMtoS;
    uint16 maxPduStoM;
    uint16 isoInterval;
    uint8  nse;
    uint8  bnMtoS;
    uint8  bnStoM;
    uint8  ftMtoS;
    uint8  ftStoM;
}  BAP_CIS_ESTABLISHED_PARAM_REPORT_T;
/**
 * @Description:  断开CIS完成后，需要上报这些参数 */
typedef struct {
    bdaddr * addr;//断开CIS的手机设备的地址
    HCI_STATUS_E disconnect_reason; //断开原因 
}  BAP_CIS_DISCONNECTED_REPORT_T;
/**
 * @Description:  相对重要的LEA的特性的UUID */
typedef enum {
    CHAR_MEDIA_CONTROL_POINT = 0x2BA4,
    CHAR_MEDIA_STATE = 0x2BA3,
    CHAR_VOLUME_STATE = 0x2B7D,
    CHAR_VOLUME_FLAGS = 0x2B7F,
    CHAR_TMAP_ROLE =  0x2B51
} CHARACTERISTIC_UUID_E;
/**
 * @Description:  audio source  音频源 */
typedef enum {
    AUDIO_SOURCE_NONE,
    AUDIO_SOURCE_A2DP_1,
    AUDIO_SOURCE_A2DP_2,
    AUDIO_SOURCE_USB,
    AUDIO_SOURCE_LINE_IN,
    AUDIO_SOURCE_LE_AUDIO_UNICAST_1,
    AUDIO_SOURCE_LE_AUDIO_UNICAST_2,
    AUDIO_SOURCE_LE_AUDIO_BROADCAST,
    AUDIO_SOURCE_LE_AUDIO_UNICAST_SENDER,
    AUDIO_SOURCE_LE_AUDIO_BROADCAST_SENDER,
    MAX_AUDIO_SOURCES
} AUDIO_SOURCE_E;
/**
 * @Description: media control  给其它模块来调用  执行具体的媒体控制 */
typedef enum
{
    NONE = 0,
    PLAY,
    PAUSE,
    TOGGLE,
    STOP,
    FORWARD,
    BACKWARD,
    MAX
} MEDIA_CONTROL_COMMAND_E;
/**
 * @Description: 手机返回给耳机 当前的媒体状态 media state */
typedef enum {
    MEDIA_SERVER_STATE_INACTIVE,
    MEDIA_SERVER_STATE_PLAYING,
    MEDIA_SERVER_STATE_PAUSED,
    MEDIA_SERVER_STATE_SEEKED
} MEDIA_STATE_E;
/**
 * @Description: VCP交互中，gatt反馈的错误码 */
  typedef enum {
    GATT_SERVER_OPCODE_SUCCESS = 0x1,
    GATT_VCS_SERVER_ERR_OPCODE_NOT_SUPPORTED = 0x81,
    GATT_VCS_SERVER_ERR_INVALID_CHANGE_COUNTER = 0x80
} VCP_RESULT_E;
/**
 * @Description: PACS编解码类型，针对LAE的编解码*/
typedef enum {
    CODEC_TYPE_NONE,
    CODEC_TYPE_APTX_GAME,
    CODEC_TYPE_APTX_LOSSLESS,
    CODEC_TYPE_LHDC
} CODEC_TYPE_E;
/**
 * @Description: CSIP  sirk的加密类型*/
typedef enum {
    ENCRYPTED_FORM,
    PLAIN_TEXT_FORM  // 优先
} ENCRYPT_FORM_E;
/**
 * @Description: TMAP  音频角色声明*/
typedef enum {
    TMAP_ROLE_CALL_GATEWAY = 0x0001,
    TMAP_ROLE_CALL_TERMINAL = 0x0002,
    TMAP_ROLE_UNICAST_MEDIA_SENDER = 0x0004,
    TMAP_ROLE_UNICAST_MEDIA_RECEIVER = 0x0008,
    TMAP_ROLE_BROADCAST_MEDIA_SENDER = 0x0010,
    TMAP_ROLE_BROADCAST_MEDIA_RECEIVER = 0x0020
} TMAP_ROLE_E;
typedef enum {
    TMAP_CLIENT_STATUS_SUCCESS = 0x0000,
    TMAP_CLIENT_STATUS_NOT_SUPPORTED = 0x0001,
    TMAP_CLIENT_STATUS_COMMAND_INCOMPLETE = 0x0002,
    TMAP_CLIENT_STATUS_DISCOVERY_ERR = 0x0003,
    TMAP_CLIENT_STATUS_FAILED = 0x0004,
    TMAP_CLIENT_STATUS_IN_PROGRESS = 0x0005,
    TMAP_CLIENT_STATUS_INVALID_PARAMETER = 0x0006,
    TMAP_CLIENT_STATUS_ACTIVE_CONN_PRESENT = 0x0007,
    TMAP_CLIENT_STATUS_SUCCESS_TMAS_SRVC_NOT_FOUND = 0x0008
} TMAP_GATT_RESULT_E;
#define CONNECTION_MULTIPOINT_NUM                  2//Supprot connection coexist num.
#define CONNECTION_CAPACITY_NUM                    3//Supprot connection coexist num.
#define CONNECTION_CAPACITY_NUM_MAX                8//Supprot connection device can dealwith max num.
#define CONNECTION_LEA_LINK_NUM_MAX                2//Supprot connection with sample handset.
#define CONNECTION_LINK_NUM_MAX                    8//Supprot connection link max,(1box)+(1peer)+(1br+2lea acl)+(1br+2lea acl).
#define CONNECTION_COD_RECORD_NUM_MAX              (CONNECTION_CAPACITY_NUM_MAX+3)//Supprot record cod value num.
#define CONNECTION_SAMEPRIORITY_BARGEIN_ENABLE     1//If you wanna allows the last source bargein the forward source have same priority,enable it.
#define CONNECTION_DEBUG_LOG_ENABLE                0//If you wanna debug connection device function,enable it.
#define CONNECTION_7_BIT                           1<<7
#define CONNECTION_6_BIT                           1<<6
#define CONNECTION_5_BIT                           1<<5
#define CONNECTION_4_BIT                           1<<4
#define CONNECTION_3_BIT                           1<<3
#define CONNECTION_2_BIT                           1<<2
#define CONNECTION_1_BIT                           1<<1
#define CONNECTION_0_BIT                           1<<0
#define AUDIO_DEVICE_CONNECTION_CAPACITY_NUM       2
/* Physical connection type,contact or wireless*/
typedef enum
{
    CONNECTION_NONE,
    CONNECTION_CONTACT,
    CONNECTION_WIRELESS,
} conn_device_phy_type_t;
/* Link serice for object,like peer,bredr,lea and so on*/
typedef enum
{
    CONNECTION_OBJECT_NONE,
    CONNECTION_OBJECT_PEER_ACL = 1,
    CONNECTION_OBJECT_PEER_A2DP = 2,
    CONNECTION_OBJECT_PEER_HFP = 3,
    CONNECTION_OBJECT_CLASSIC_BT_ACL = 32,
    CONNECTION_OBJECT_CLASSIC_BT_A2DP = 33,
    CONNECTION_OBJECT_HFP = 34,
    CONNECTION_OBJECT_AVRCP = 35,
    CONNECTION_OBJECT_RFCOMM = 36,
    CONNECTION_OBJECT_GAIA = 37,
    CONNECTION_OBJECT_LEA_ACL = 129,
    CONNECTION_OBJECT_LEA_BAP_SERVER = 130,
} conn_device_object_type_t;
/* Link class,bredr,lea,peer*/
typedef enum
{
    CONNECTION_CLASS_NONE = 0x00,
    CONNECTION_CLASS_PEER = 0x01,
    CONNECTION_CLASS_BREDR = 0x02,
    CONNECTION_CLASS_LEA = 0x04,
} conn_device_class_type_t;
/* Contact connection serice for object,like box*/
typedef enum
{
    CONTACT_NONE,
    CONTACT_BOX,
} conn_device_contact_type_t;
/* Contact connection serice for object,like box*/
typedef enum
{
    CONN_NONE,
    CONN_BASIC,
    CONN_PROFILE,
} conn_level_type_t;
/* Wireless connection serice for object,like peer or terminal*/
typedef enum
{
    WIRELESS_NONE,
    WIRELESS_PEER,
    WIRELESS_TERMINAL,
} conn_device_wireless_type_t;
/* The save type of connetcion service*/
typedef enum
{
    CONNECTION_SAVE_NONE,
    CONNECTION_SAVE_COD,
    CONNECTION_SAVE_DEVICE,
    CONNECTION_SAVE_ALL,
} conn_service_save_to_flash_type_t;
/* Device connection status*/
typedef enum
{
    LINK_STATUS_NONE,
    LINK_STATUS_CONNECTE_START,
    LINK_STATUS_CONNECTED,
    LINK_STATUS_CONNECTING,
    LINK_STATUS_DISCONNECING,
    LINK_STATUS_DISCONNECTED,
} conn_device_connection_status_t;
/* Common play/pause status*/
typedef enum
{
    IDLE_STATUS,
    STARTING_STATUS,
    STARTED_STATUS,
    STOPING_STATUS,
    STOPED_STATUS,
} conn_play_status_t;
/* Avrcp playing status*/
typedef enum
{
    AVRCP_PLYING_STATUS_IDLE,
    AVRCP_PLYING_STATUS_PLAY,
    AVRCP_PLYING_STATUS_PAUSE,
    AVRCP_PLYING_STATUS_STOP,
} conn_avrcp_play_status_t;
/* Device connection addr*/
typedef struct
{
    /* local addr*/
    bdaddr loacl_addr;
    /* tws peer addr*/
    bdaddr tws_peer_addr;
    /* local addr*/
    bdaddr master_addr;
    /* tws peer addr*/
    bdaddr slave_addr;
} conn_device_addr_type_t;
typedef struct
{
    conn_device_phy_type_t  conn_phy_type;
    conn_device_class_type_t conn_has_linked_remote_class;
    conn_device_contact_type_t conn_contact_type;
    conn_device_wireless_type_t conn_wireless_type;
} conn_device_id_type_t;
typedef struct
{
    /* connection type*/
    conn_device_id_type_t device_link_id_info;
    /* connection addr*/
    bdaddr handset_addr;
    /* cod 设备类型*/
    uint32_t headset_cod_value;
    /* 远端的蓝牙名*/
    char handset_name[VIVO_OS_DEFAULT_BT_NAME_LENGTH];
} conn_device_id_info_t;
typedef struct
{
    /* allow battery report*/
    bool enable_bat_report;
} conn_device_feature_type_t;
typedef struct
{
    /* avrcp info*/
    conn_device_connection_status_t avrcp_conn_status;
} conn_avrcp_state_type_t;
typedef struct
{
    /* rfcomm info*/
    conn_device_connection_status_t rfcomm_conn_status;
    /* rfcomm connection sequence*/
    uint8_t rfcomm_conn_sequence;
    uint8_t rfcomm_channel_num;
} conn_rfcomm_status_type_t;
typedef struct
{
    conn_device_object_type_t link_object;
    conn_device_class_type_t link_class;
    conn_level_type_t link_type;
    bdaddr addr;
    uint8_t conn_id;//diffent class or object,the conn_id has diffent define;
    uint16_t conn_handle;
    uint8_t *payload;
    uint8_t length;
} conn_status_change_para_type_t;
typedef struct
{
    /* acl connection info*/
    conn_device_connection_status_t acl_conn_status;
    /* acl connection sequence*/
    uint8_t acl_conn_sequence;
    /* hfp connection info*/
    conn_device_connection_status_t hfp_profile_conn_status;
    /* hfp connection sequence*/
    uint8_t hfp_conn_sequence;
    conn_hfp_state_type_t hfp_call_state;
    /* a2dp connection info*/
    conn_device_connection_status_t a2dp_profile_conn_status;
    /* a2dp connection sequence*/
    uint8_t a2dp_conn_sequence;
    /* avrcp connection info*/
    conn_device_connection_status_t avrcp_conn_status;
    /* avrcp connection sequence*/
    uint8_t avrcp_conn_sequence;
    conn_avrcp_play_status_t avrcp_play_status;
    /* gaia connection info*/
    conn_device_connection_status_t gaia_conn_status;
    /* gaia connection sequence*/
    uint8_t gaia_conn_sequence;
    /* customizlation rfcomm connection info*/
    conn_rfcomm_status_type_t rfcomm_conn_status[CONNECTION_MULTIPOINT_NUM];
} conn_br_edr_link_info_type_t;
typedef struct
{
    /* tws addr info*/
    conn_device_addr_type_t addr;
    /* tws has linked class*/
    conn_device_class_type_t peer_has_linked_remote_class;
    /* peer acl connection status*/
    conn_device_connection_status_t peer_base_conn_status;
    /* peer profile connection status*/
    conn_device_connection_status_t peer_hfp_profile_conn_status;
    conn_device_connection_status_t peer_a2dp_profile_conn_status;
    /* peer mirror connection status*/
    conn_device_connection_status_t peer_mirror_conn_status;
} conn_peer_link_info_type_t;
/**
 * @Description:  ase 的状态 */
typedef enum
{
    GATT_ASCS_SERVER_ASE_STATE_IDLE             = 0x00,
    GATT_ASCS_SERVER_ASE_STATE_CODEC_CONFIGURED = 0x01,
    GATT_ASCS_SERVER_ASE_STATE_QOS_CONFIGURED   = 0x02,
    GATT_ASCS_SERVER_ASE_STATE_ENABLING         = 0x03,
    GATT_ASCS_SERVER_ASE_STATE_STREAMING        = 0x04,
    GATT_ASCS_SERVER_ASE_STATE_DISABLING        = 0x05,
    GATT_ASCS_SERVER_ASE_STATE_RELEASING        = 0x06,
    GATT_ASCS_SERVER_CIS_ESTABLISHED,
    GATT_ASCS_SERVER_CIS_DISCONNECTED
} conn_gatt_ascs_state_type_t;
typedef struct
{
    /* Lea connection info*/
    conn_device_connection_status_t lea_acl_conn_status;
    /* lea acl connection sequence*/
    uint8_t lea_acl_conn_sequence;
    /* lea ase qos configured*/
    bool lea_is_ase_qos_configured;
    /* lea ase qos sequence*/
    uint8_t lea_ase_qos_sequence;
    /* lea ase is enable*/
    bool lea_is_ase_enable;
    /* lea ase enable sequence*/
    uint8_t lea_ase_enable_sequence;
    /* lea cis is established*/
    bool lea_is_cis_established;
    /* lea acl is disconnected by AT*/
    bool lea_acl_is_disc_by_AT;
    /* lea cis established sequence*/
    uint8_t lea_cis_established_sequence;
    BAP_SERVER_CMD_E lea_bap_server_state;
    BAP_AUDIO_CONTEXT_E audio_context;
} conn_lea_conn_info_type_t;
typedef struct
{
    /* Lea local connection info*/
    conn_lea_conn_info_type_t conn_lea_local_info;
    /* Lea peer connection info*/
    conn_lea_conn_info_type_t conn_lea_peer_info;
} conn_lea_all_conn_info_type_t;
typedef struct
{
    /* device base connection info*/
    conn_device_id_info_t conn_device_id_info;
    /* device connection feature info*/
    conn_device_feature_type_t conn_device_feature_para;
    /* br/edr connection feature info*/
    conn_br_edr_link_info_type_t conn_br_edr_info;
    /* lea connection feature info*/
    conn_lea_all_conn_info_type_t conn_lea_info;
    // 设备正式连接成功的flag
    bool conn_is_formal;
    // 正式连接成功设备的sequence number
    uint8_t conn_formal_seq_num;
} conn_remote_conn_info_type_t;
typedef struct
{
    /* is allow dualconn flag*/
    bool enable_dualconn;
} conn_cfg_type_t;
typedef struct
{
    /* remote connection info*/
    conn_remote_conn_info_type_t conn_remote[CONNECTION_CAPACITY_NUM] ;
    /* peer connection feature info*/
    conn_peer_link_info_type_t conn_peer;
    /* common feature like: enable dualconn*/
    conn_cfg_type_t conn_cfg;
} conn_all_device_info_type_t;
typedef struct
{
    /* peer connection number*/
    uint8_t peer_connected_num;
    /* bredr connection number*/
    uint8_t bredr_connected_num;
    /* bredr a2dp profile number*/
    uint8_t bredr_a2dp_connected_num;
    /* bredr avrcp profile number*/
    uint8_t bredr_avrcp_connected_num;
    /* bredr hfp profile number*/
    uint8_t bredr_hfp_connected_num;
    /* lea acl number*/
    uint8_t lea_acl_connected_num;
    /* lea ase qos number*/
    uint8_t lea_ase_qos_num;
    /* lea cis established number*/
    uint8_t lea_cis_established_num;
    /* handset connected number*/
    uint8_t handset_connected_num;
    /* gaia connected number*/
    uint8_t gaia_connected_num;
} conn_link_num_type_t;
typedef struct
{
    conn_link_num_type_t local;
    conn_link_num_type_t peer;
} conn_all_link_status_type_t;
typedef struct
{
    /* 单台设备的配对信息*/
    /* 远端的蓝牙设备地址*/
    bdaddr handset_addr;
    /* 远端的蓝牙名*/
    char handset_name[VIVO_OS_DEFAULT_BT_NAME_LENGTH];
    /* 经典蓝牙的linkey*/
    uint8 connected_class_bt_linkey[VIVO_OS_BT_LINKEY_LEN];
    /* lea的配对记录*/
    uint8 connected_lea_linkey[VIVO_OS_BT_LINKEY_LEN];
    /* cod 设备类型*/
    uint32_t headset_cod_value;
    /* 是否为vivo设备*/
    bool is_vivo_handset;
    /* 防止数据被篡改，此处加一个16bit的校验数据*/
    uint16_t check_num;
} conn_remote_handset_paired_record_t;
typedef struct
{
    /* 已经配对的设备数 */
    uint8_t paired_num;
    /* 连接的tws的linkey信息 */
    uint8 connected_tws_linkey[VIVO_OS_BT_LINKEY_LEN];
    /* 耳机端保存的全部设备的配对信息*/
    conn_remote_handset_paired_record_t paired_record[VIVO_SUPPORT_PAIRED_RECORD_NUM];
} conn_paired_record_t;
typedef enum {
  VIVO_ADV_ID_VFP,
  VIVO_ADV_ID_SWIFT,
  VIVO_ADV_ID_USER_GOOGLE_FP,
/*   扩展广播     */
  VIVO_ADV_ID_LEA_EXT,
  VIVO_ADV_ID_VFP_EXT,
  VIVO_ADV_ID_NUM,
}vivo_adv_id_t;
typedef enum{
  VIVO_LE_LEGACY_ADV,
  VIVO_LE_EXT_ADV,
}vivo_le_type_t;
typedef enum{
  VIVO_LE_ADV_INTVL_NULL,
  VIVO_LE_ADV_INTVL_SLOW,//1
  VIVO_LE_ADV_INTVL_MID,//2
  VIVO_LE_ADV_INTVL_FAST,//3
  VIVO_LE_ADV_INTVL_OTHER,//4
}vivo_le_adv_interval_t;
typedef struct {
    vivo_adv_id_t           id;
    bool                    is_enable;
    vivo_le_type_t          le_type;
    bool                    is_update_interval;
    vivo_le_adv_interval_t  interval;
    bool                    is_update_single;
    bool                    is_usb_charger;
    uint32                  start_time;
    uint32                  next_awake_time;
    uint32                  timeout;
    uint8                   adv_data_size;
    uint8*                  adv_data;
    uint8                   rsp_data_size;
    uint8*                  rsp_data;
}vivo_le_adv_info_t;
#ifdef __cplusplus
}
#endif