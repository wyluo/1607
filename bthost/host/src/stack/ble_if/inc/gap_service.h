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
#ifndef __BT_GAP_SERVICE_H__
#define __BT_GAP_SERVICE_H__

/**
 * INCLUDE FILES
 *
 */

#include "bt_common_define.h"
#include "bt_stack_status.h"
#include "bt_stack_event.h"
#include "hci_service.h"

/**
 * MACRO DEFINES
 *
 *
 */
#define GAP_UNKNOWN_TX_POWER                        (0x7F)
#define GAP_UNKNOWN_RSSI                            (0x7F)
#define GAP_UNKNOWN_CONN_INTERVAL                   (0xFFFF)
#define GAP_INVALID_CONIDX                          (0xFF)
#define GAP_INVALID_ADV_HANDLE                      (0xFF)
#define GAP_INVALID_SCAN_HANDLE                     (0xFF)
#define GAP_INVALID_INIT_HANDLE                     (0xFF)
#define GAP_INVALID_ADV_SET_ID                      (0xFF)
#define GAP_PA_NO_SUBEVENT                          (0xFF)
#define GAP_INVALID_SYNC_HANDLE                     (0xFFFF)
#define GAP_INVALID_CONN_HANDLE                     (0xFFFF)
#define GAP_KEY_LEN                                 (16)
#define GAP_IV_LEN                                  (8)
#define GAP_RAND_LEN                                (8)
#define GAP_EDIV_LEN                                (2)
#define GAP_PUB_KEY_LEN                             (32)
#define GAP_ADDR_LEN                                (6)
#define GAP_COD_LEN                                 (3)
#define GAP_ADV_SID_MAX                             (0xF)
#define GAP_DEFAULT_RPA_TIMEOUT                     (900) // 15min
#define GAP_BONDED_DEVICE_NAME_LEN                  (32)
#define GAP_MAX_DEVICE_NAME_LEN                     (248)
#define GAP_ALL_CONNS                               (0xFFFFFFFF)
#define GAP_RESOLVABLE_TAG_LEN                      (6)
#define GAP_DECISION_DATA_MAX_LEN                   (8)
#define GAP_FILTER_INVALID_USER                     (0x7F)
#define GAP_ADDR_ANONYMOUS_TYPE                     (0xFF)
#define GAP_DYN_ADV_HANDLE_START                    (0x10)
#define GAP_MAX_ADV_HANDLE_VALUE                    (0xEF)
#define GAP_MAX_ADV_ACTIVITY                        (5)
#define GAP_MAX_LEGACY_ADV_DATA_LEN                 (31)
#define GAP_MAX_EXTEND_ADV_DATA_LEN                 (251)
#define GAP_MAX_SUBEVT_DATA_LEN                     (251)
#define GAP_MAX_SUBEVT_MAX_INDEX                    (0x7F)
#define GAP_LE_LIMIT_ADV_TIMEOUT                    (30*1000) // max 180s, max advertising time in limited discoverable mode, required value
#define GAP_MAX_FILTER_LIST_SIZE                    (10)
#define GAP_MAX_RESOLV_LIST_SIZE                    (10)
#define GAP_MAX_ADV_MONITOR_LIST_SIZE               (10)
#define GAP_MAX_NUM_PA_SYNC_LIST                    (8)
#define GAP_MAX_PEND_BLE_INIT                       (5)
#define GAP_MAX_ADV_PARAM_FOR_CONN                  (GAP_MAX_ADV_ACTIVITY + 2)
#define GAP_MAX_PAYLOAD_NUM_PER_PACKET              (4)
#define GAP_MAX_PER_ADV_DATA_LEN                    (252)
#define GAP_MAX_ADV_INTERVAL_LIMIT                  (0x1900) // 0x1900*0.625ms = 6400*0.625ms = 4s
#define GAP_MIN_CONN_INTVL_DEFAULT_125US            (0x0A)
#define GAP_ADDR_TYPE_PRIVACY_ON_BIT                (0x02)

#define GAP_FEAT_PAGE_MAX_SIZE_U8                   (248)
#define GAP_FEAT_PAGE_0_NUM_U32                     (2)
#define GAP_FEAT_PAGE_1_NUM_U32                     (1)
#define GAP_FEAT_LE_ENCRYPTION                      (0x00000001) /* send to peer (Y) host controlled (N) */
#define GAP_FEAT_CONN_PARAM_REQ_PROC                (0x00000002) /* (Y) (N) */
#define GAP_FEAT_EXT_REJ_INDICATION                 (0x00000004) /* (Y) (N) */
#define GAP_FEAT_PERIPH_INIT_FEAT_EXCHG             (0x00000008) /* (Y) (N) */
#define GAP_FEAT_LE_PING                            (0x00000010) /* (O) (N) */
#define GAP_FEAT_LE_DATA_LENGTH_EXT                 (0x00000020) /* (Y) (N) */
#define GAP_FEAT_LL_PRIVACY                         (0x00000040) /* (O) (N) */
#define GAP_FEAT_EXT_SCAN_FILTER_POLICIES           (0x00000080) /* (O) (N) */
#define GAP_FEAT_LE_2M_PHY                          (0x00000100) /* (Y) (N) */
#define GAP_FEAT_TX_STABLE_MOD_INDEX                (0x00000200) /* (Y) (N) */
#define GAP_FEAT_RX_STABLE_MOD_INDEX                (0x00000400) /* (Y) (N) */
#define GAP_FEAT_LE_CODED_PHY                       (0x00000800) /* (Y) (N) */
#define GAP_FEAT_LE_EXT_ADVERTISING                 (0x00001000) /* (O) (N) */
#define GAP_FEAT_LE_PERIODIC_ADVERTISING            (0x00002000) /* (O) (N) */
#define GAP_FEAT_CHANNEL_SEL_ALGO_2                 (0x00004000) /* (Y) (N) */
#define GAP_FEAT_LE_POWER_CLASS_1                   (0x00008000) /* (Y) (N) */
#define GAP_FEAT_MIN_NUM_USED_CHANS_PROC            (0x00010000) /* (Y) (N) */
#define GAP_FEAT_CONN_CTE_REQUEST                   (0x00020000) /* (Y) (N) */
#define GAP_FEAT_CONN_CTE_RESPONSE                  (0x00040000) /* (Y) (N) */
#define GAP_FEAT_CONNLESS_CTE_TX                    (0x00080000) /* (O) (N) */
#define GAP_FEAT_CONNLESS_CTE_RX                    (0x00100000) /* (O) (N) */
#define GAP_FEAT_CTE_TX_ANTENNA_SWITCH_AOD          (0x00200000) /* (O) (N) */
#define GAP_FEAT_CTE_RX_ANTENNA_SWITCH_AOA          (0x00400000) /* (O) (N) */
#define GAP_FEAT_RX_CONSTANT_TONE_EXTS              (0x00800000) /* (Y) (N) */
#define GAP_FEAT_PAST_SENDER                        (0x01000000) /* (Y) (N) */
#define GAP_FEAT_PAST_RECIPIENT                     (0x02000000) /* (Y) (N) */
#define GAP_FEAT_SLEEP_CLOCK_ACC_UPDATES            (0x04000000) /* (Y) (N) */
#define GAP_FEAT_REMOTE_PUB_KEY_VALIDATION          (0x08000000) /* (N) (N) */
#define GAP_FEAT_CIS_CENTRAL                        (0x10000000) /* (Y) (N) */
#define GAP_FEAT_CIS_PERIPHERAL                     (0x20000000) /* (Y) (N) */
#define GAP_FEAT_ISO_BROADCASTER                    (0x40000000) /* (Y) (N) */
#define GAP_FEAT_SYNCED_RECEIVER                    (0x80000000) /* (Y) (N) */
#define GAP_HIGH_FEAT_CIS_HOST_SUPPORT              (0x00000001) /* (Y) (Y) */
#define GAP_HIGH_FEAT_LE_POWER_CTRL_REQ             (0x00000002) /* (Y) (N) */ // shall always have the same value as next bit
#define GAP_HIGH_FEAT_LE_POWER_CTRL_RQS             (0x00000004) /* (Y) (N) */ // shall always have the same value as prev bit
#define GAP_HIGH_FEAT_LE_PATH_LOSS_MONITOR          (0x00000008) /* (Y) (N) */
#define GAP_HIGH_FEAT_PA_ADI_SUPPORT                (0x00000010) /* (O) (N) */
#define GAP_HIGH_FEAT_CONN_SUBRATING                (0x00000020) /* (Y) (N) */
#define GAP_HIGH_FEAT_CONN_SUBRAT_HOST_SUPP         (0x00000040) /* (Y) (Y) */
#define GAP_HIGH_FEAT_CHANNEL_CLASSIFY              (0x00000080) /* (Y) (N) */
#define GAP_HIGH_FEAT_ADV_CODING_SEL                (0x00000100) /* (Y) (N) */
#define GAP_HIGH_FEAT_ADV_CODSEL_HOST_SUPP          (0x00000200) /* (Y) (Y) */
#define GAP_HIGH_FEAT_DECISION_ADV_FILTER           (0x00000400) /* (N) (N) */
#define GAP_HIGH_FEAT_PA_WITH_RSP_ADVTISER          (0x00000800) /* (Y) (N) */
#define GAP_HIGH_FEAT_PA_WITH_RSP_SCANNER           (0x00001000) /* (Y) (N) */
#define GAP_HIGH_FEAT_UNSEG_FRAMED_MODE             (0x00002000) /* (Y) (N) */
#define GAP_HIGH_FEAT_CHANNEL_SOUNDING              (0x00004000) /* (Y) (N) */
#define GAP_HIGH_FEAT_CS_HOST_SUPPORT               (0x00008000) /* (Y) (Y) */
#define GAP_HIGH_FEAT_CS_TONE_QUAL_IND              (0x00010000) /* (N) (N) */
#define GAP_HIGH_FEAT_ISO_PARAM_UPD_HOST_SUPP       (0x20000000) /* (Y) (Y) */
#define GAP_HIGH_FEAT_ISO_PARAM_UPDATE              (0x40000000) /* (Y) (N) */
#define GAP_HIGH_FEAT_LL_EXT_FEAT_SET               (0x80000000) /* (Y) (N) */
#define GAP_LL_EXT_FEAT_MONITORING_ADVTISER         (0x00000001) /* (N) (N) */
#define GAP_LL_EXT_FEAT_FRAME_SPACE_UPDATE          (0x00000002) /* (Y) (N) */
#define GAP_LL_EXT_FEAT_SHORT_CONN_INTVL            (0x00000100) /* (Y) (N) */
#define GAP_LL_EXT_FEAT_SCI_HOST_SUPP               (0x00000200) /* (Y) (Y) */
#define GAP_LL_EXT_FEAT_HDT_SUPP                    (0x00002000) /* (N) (N) */

#define GAP_HOST_FEAT_BIT_CIS_HOST_SUPPORT          (32)
#define GAP_HOST_FEAT_BIT_CONN_SUBRAT_HOST_SUPP     (38)
#define GAP_HOST_FEAT_BIT_ADV_CODSEL_HOST_SUPP      (41)
#define GAP_HOST_FEAT_BIT_CS_HOST_SUPPORT           (47)
#define GAP_HOST_FEAT_BIT_SCI_HOST_SUPP             (73)
#define GAP_HOST_FEAT_BIT_CS_ENHANCEMENT_1          (75)
#define GAP_HOST_FEAT_BIT_ISO_PARAM_UPD_HOST_SUPP   (87)
#define GAP_HOST_FEAT_BIT_IPU_TL_CHANGE_HOST_SUPP   (89)
#define GAP_HOST_FEAT_BIT_OP_ENC_HOST_SUPP          (90)

/* Byte[6] bit7 (LE event mask v2 bit 55) = 1: enable CS enhancement */
#define GAP_HOST_SET_LE_EVENT_MASK                  {0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xDF, 0x37, 0x07}

#define GAP_DT_FLAGS                                (0x01) // all numerical multi-byte entities and values shall use little-endian byte order
#define GAP_DT_SRVC_UUID_16_INCP_LIST               (0x02)
#define GAP_DT_SRVC_UUID_16_CMPL_LIST               (0x03)
#define GAP_DT_SRVC_UUID_32_INCP_LIST               (0x04)
#define GAP_DT_SRVC_UUID_32_CMPL_LIST               (0x05)
#define GAP_DT_SRVC_UUID_128_INCP_LIST              (0x06)
#define GAP_DT_SRVC_UUID_128_CMPL_LIST              (0x07)
#define GAP_DT_SHORT_LOCAL_NAME                     (0x08)
#define GAP_DT_COMPLETE_LOCAL_NAME                  (0x09)
#define GAP_DT_TX_POWER_LEVEL                       (0x0A)
#define GAP_DT_CLASS_OF_DEVICE                      (0x0D)
#define GAP_DT_SSP_HASH_C                           (0x0E)
#define GAP_DT_SSP_HASH_C_192                       (0x0E)
#define GAP_DT_SSP_RANDOMIZER_R                     (0x0F)
#define GAP_DT_SSP_RANDOMIZER_R_192                 (0x0F)
#define GAP_DT_DEVICE_ID                            (0x10)
#define GAP_DT_SM_TK_VALUE                          (0x10)
#define GAP_DT_SM_OOB_FLAGS                         (0x11)
#define GAP_DT_PERIPERAL_CONN_INTERVAL              (0x12)
#define GAP_DT_SRVC_SOLI_16_UUID_LIST               (0x14)
#define GAP_DT_SRVC_SOLI_128_UUID_LIST              (0x15)
#define GAP_DT_SERVICE_DATA                         (0x16)
#define GAP_DT_SERVICE_DATA_16BIT_UUID              (0x16)
#define GAP_DT_PUBLIC_TARGET_ADDRESS                (0x17)
#define GAP_DT_RANDOM_TARGET_ADDRESS                (0x18)
#define GAP_DT_APPEARANCE                           (0x19)
#define GAP_DT_ADV_INTERVAL                         (0x1A)
#define GAP_DT_LE_DEVICE_ADDRESS                    (0x1B)
#define GAP_DT_LE_ROLE                              (0x1C)
#define GAP_DT_SSP_HASH_C_256                       (0x1D)
#define GAP_DT_SSP_RANDOMIZER_R_256                 (0x1E)
#define GAP_DT_SRVC_SOLI_32_UUID_LIST               (0x1F)
#define GAP_DT_SERVICE_DATA_32BIT_UUID              (0x20)
#define GAP_DT_SERVICE_DATA_128BIT_UUID             (0x21)
#define GAP_DT_LE_SC_CONFIRM_VALUE                  (0x22)
#define GAP_DT_LE_SC_RANDOM_VALUE                   (0x23)
#define GAP_DT_URI                                  (0x24)
#define GAP_DT_INDOOR_POSITIONING                   (0x25)
#define GAP_DT_TRANSPORT_DISCOVERY_DATA             (0x26)
#define GAP_DT_LE_SUPPORTED_FEATURES                (0x27)
#define GAP_DT_CHAN_MAP_UPDATE_IND                  (0x28)
#define GAP_DT_MESH_PB_ADV                          (0x29)
#define GAP_DT_MESH_MESSAGE                         (0x2A)
#define GAP_DT_MESH_BEACON                          (0x2B)
#define GAP_DT_BIG_INFO                             (0x2C)
#define GAP_DT_BROADCAST_CODE                       (0x2D)
#define GAP_DT_RESOLVABLE_SET_ID                    (0x2E)
#define GAP_DT_ADV_INTERVAL_LONG                    (0x2F)
#define GAP_DT_BROADCAST_NAME                       (0x30)
#define GAP_DT_ENCRYPTED_ADV_DATA                   (0x31)
#define GAP_DT_PA_RSP_TIMING_INFO                   (0x32)
#define GAP_DT_3D_INFO_DATA                         (0x3D)
#define GAP_DT_MANUFACTURER_DATA                    (0xFF)

/**
 * The Encrypted Data data type consists of an encrypted payload secured with a pre-shared
 * session key, a pre-shared initializaiton vector, and randomizer. It is authenticated using
 * a message integerity check (MIC). The session key and iv can be shared by GATT Encrypted
 * Data Key Meterial Characteristic. The Encrypted Data data type shall contain Randomizer,
 * Payload, and MIC fields. The Payload field shall contain a sequence of one or more AD
 * structures that are encrypted.
 *
 * The Payload and MIC fields shall be encrypted using the CCM algorithm with following changes:
 *      The packetCounter and directionBit of the CCM nonce shall be set to the Randomizer field.
 *      In the B1 block, octet 2 shall equal 0xEA.
 *
 * LL CCM 13-byte nonce: From MSB to LSB
 * IV[7][6][5][4][3][2][1][0]|[directionBit|packetCounter[4]&7]|packetCounter[3][2][1][0]
 *
 * AD Type 13-byte nonce: From MSB to LSB
 * IV[7][6][5][4][3][2][1][0]|Randomizer[4]Randomizer[3]Randomizer[2]Randomizer[1]Randomizer[0]
 *
 * <<Encrypted Data>> AD Type:
 * [Len|ED Tag|---------------------Encrypted Data------------------------]
 *            |Randomizer 5B|-----------Payload--------------------|MIC 4B]
 *                          [Len|ESL TAG|ESL][Len|LN Tag|Local Name]
 */

#define GAP_ED_TYPE_ADD_AUTH_DATA                   (0xEA)

/**
 * Simultaneous LE and BR/EDR to Same Device Capable (Controller) indicates
 * that the Controller supports simultaneous LE and BR/EDR links to the
 * same remote device. The local Host uses this feature bit to determine
 * whether the Controller has capable of or not for some reason. A remote device does not
 * use this feature bit. This bit requires LE Supported (Controller) feature
 * bit. The Host shall ignore the 'Simultaneous LE and BR/EDR to Same Device
 * Capable (Controller)' bit in the Flags AD type.
 *
 */
#define GAP_FLAGS_LE_NON_DISCOVERABLE_MODE          (0x00)
#define GAP_FLAGS_LE_LIMITED_DISCOVERABLE_MODE      (0x01)
#define GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE      (0x02)
#define GAP_FLAGS_BR_EDR_NOT_SUPPORT                (0x04)
#define GAP_FLAGS_SIMU_LE_BREDR_TO_SAME_DEVICE      (0x08)

#define gap_continue_loop                           (true)
#define gap_end_loop                                (false)

#define gap_zero_based_conidx(con_idx)              ((con_idx) & 0xF)
#define gap_zero_based_conidx_to_ble_conidx(conidx) (BLE_DEVICE_ID_BASE + ((conidx) & 0xf))
#define gap_zero_based_ble_conidx_as_hdl(conidx)    (gap_get_conn_hdl(gap_zero_based_conidx_to_ble_conidx(conidx)))

#define SMP_MIN_ENC_KEY_SIZE                        (7)
#define SMP_MAX_ENC_KEY_SIZE                        (16)

#define SMP_AUTH_BONDING_MASK                       (0x03)
#define SMP_AUTH_NON_BONDING                        (0x00)
#define SMP_AUTH_BONDING                            (0x01)
#define SMP_AUTH_MITM_PROTECT                       (0x04)
#define SMP_AUTH_SC_SUPPORT                         (0x08) // LE Secure Connection Pairing support flag
#define SMP_AUTH_KEYPRESS_NOTIFY                    (0x10) // PairingKeypressNotification shall be generated if both side set support
#define SMP_AUTH_CT2_SUPPORT                        (0x20) // support for the h7 function or not for some reason

#define GATT_UUID_LEN_16BITS                        (2)
#define GATT_UUID_LEN_128BITS                       (16)

/**
 * ENUMERATIONS
 *
 *
 */
typedef enum
{
    GAP_PHY_LE_UNKNOWN = 0x00,
    GAP_PHY_LE_1M = 0x01,
    GAP_PHY_LE_2M = 0x02,
    GAP_PHY_LE_CODED = 0x03,
    GAP_PHY_LE_HDT = 0x05,
    GAP_PHY_LE_HDTP = 0x08,
} gap_le_phy_t;

typedef enum
{
    GAP_LE_PHY_UNKNOWN = 0x00,
    GAP_LE_PHY_1M = 0x01,
    GAP_LE_PHY_2M = 0x02,
    GAP_LE_PHY_CODED_S8_CODING = 0x03,
    GAP_LE_PHY_CODED_S2_CODING = 0x04,
} gap_le_detail_phy_t;

typedef enum
{
    GAP_PHY_BIT_LE_1M = 0x01,      // bit 0
    GAP_PHY_BIT_LE_2M = 0x02,      // bit 1
    GAP_PHY_BIT_LE_CODED = 0x04,   // bit 2
    GAP_PHY_BIT_LE_HDT = 0x10,     // bit 4
    GAP_PHY_BIT_LE_HDTP = 0x80,    // bit 7
    GAP_PHY_BIT_ALL_MASK = 0x97,
} gap_phy_bit_t;

typedef enum
{
    /// Below are prefer rate enumerations
    GAP_CODED_PHY_NO_PREFER_CODING = 0x00,
    GAP_CODED_PHY_PREFER_S2_CODING = 0x01,
    GAP_CODED_PHY_PREFER_S8_CODING = 0x02,
    GAP_CODED_PHY_REQUIR_S2_CODING = 0x03,
    GAP_CODED_PHY_REQUIR_S8_CODING = 0x04,
    /// Below are prefer rate bits
    GAP_HDT_PHY_PREFER_BIT_HDT_2    = 0x04,
    GAP_HDT_PHY_PREFER_BIT_HDT_3    = 0x08,
    GAP_HDT_PHY_PREFER_BIT_HDT_4    = 0x10,
    GAP_HDT_PHY_PREFER_BIT_HDT_6    = 0x20,
    GAP_HDT_PHY_PREFER_BIT_HDT_7_5  = 0x40,
    /// Below is prefer mic length 64 bits bit
    GAP_HDT_PHY_PREFER_BIT_MIC_64   = 0x80,
    /// Below are prefer packet format @see gap_hdt_pkt_fmt_e
    GAP_HDT_PHY_PREFER_PKT_FMT_ANY  = 0x0000,
    GAP_HDT_PHY_PREFER_PKT_FMT_0    = 0x0100,
    GAP_HDT_PHY_PREFER_PKT_FMT_1    = 0x0200,

    GAP_PHY_OPT_PREFER_MASK         = 0x3FF,
} gap_phy_opt_prefer_t;

typedef enum
{
    // Coded PHY S=8
    GAP_PHY_RATES_BIT_CODED_S8 = 0x01,
    // Coded PHY S=2
    GAP_PHY_RATES_BIT_CODED_S2 = 0x02,
    // Coded PHY Rates bit mask
    GAP_PHY_RATES_BIT_CODED_MASK = 0x03,
    // LE HDT PHY HDT2
    GAP_PHY_RATES_BIT_LE_HDT_2 = 0x01,
    // LE HDT PHY HDT3
    GAP_PHY_RATES_BIT_LE_HDT_3 = 0x02,
    // LE HDT PHY HDT4
    GAP_PHY_RATES_BIT_LE_HDT_4 = 0x04,
    // LE HDT PHY HDT5
    GAP_PHY_RATES_BIT_LE_HDT_5 = 0x08,
    // LE HDT PHY HDT7.5
    GAP_PHY_RATES_BIT_LE_HDT_7_5 = 0x10,
    // LE HDT PHY Rates bit mask
    GAP_PHY_RATES_BIT_LE_HDT_MASK = 0x1F,

    GAP_PHY_RATES_BIT_ALL_MASK = 0x1F,
} gap_phy_rates_bf;

typedef enum
{
    GAP_SPACING_TYPE_BIT_T_IFS_ACL_CP = 0x01, // bit 0
    GAP_SPACING_TYPE_BIT_T_IFS_ACL_PC = 0x02, // bit 1
    GAP_SPACING_TYPE_BIT_T_MCES = 0x04, // bit 2
    GAP_SPACING_TYPE_BIT_T_IFS_CIS = 0x08, // bit 3
    GAP_SPACING_TYPE_BIT_T_MSS_CIS = 0x10, // bit 4

    GAP_SPACING_TYPE_BIT_MASK = 0x1F,
} gap_spacing_types_bit_e;

typedef enum
{
    GAP_MIC_LEN_32BITS = 0x00,
    GAP_MIC_LEN_64BITS = 0x01,
    GAP_MIC_LEN_128BITS = 0x02,
    GAP_MIC_LEN_BITS_MAX,
    GAP_MIC_IS_NOT_USED = 0xFF,
} gap_mic_len_e;

typedef enum
{
    /// Use LTK provided in Long_Term_Key field
    GAP_ENC_TYPE_PROVIDED_LTK = 0x00,
    /// Use opportunistic encryption with encryption key schedule.
    GAP_ENC_TYPE_OP_ENC_KSCH = 0x01,
    /// Encryption type max
    GAP_ENC_TYPE_MAX,
} gap_enc_type_e;

typedef enum
{
    /// LL Encryption disabled
    GAP_LL_ENC_EN_OFF = 0x00,
    /// LL Encryption enabled (BR/EDR E0 or LE AES CCM)
    GAP_LL_ENC_EN_BR_E0_LE_AES_CCM = 0x01,
    /// LL Encryption enabled (BR/EDR AES CCM)
    GAP_LL_ENC_EN_BR_AES_CCM = 0x02,
    /// LL Encryption enable type max
    GAP_LL_ENC_EN_TYPE_MAX,
} gap_ll_enc_en_type_e;

typedef enum
{
    /// 0x00 Encryption Key Schedule based encryption is not used for LE.
    GAP_EKS_EN_EKS_NOT_USED = 0x00,
    /// 0x01 Encryption Key Schedule based encryption is used with AES-CCM for LE.
    GAP_EKS_EN_AES_CCM_USED = 0x01,
    /// 0x02 Encryption Key Schedule based opportunistic encryption is used with AES-CCM for LE
    GAP_EKS_EN_OP_AES_CCM_USED = 0x02,
    /// EKS Encryption enable type max
    GAP_EKS_EN_TYPE_MAX,
} gap_eks_en_type_e;

typedef enum
{
    /// 0x00 Random key pair used in Encryption Start with Key Schedule procedure.
    GAP_EKS_DBG_FLAG_USE_RANDOM_KEY_PAIR = 0x00,
    /// 0x01 Debug key pair used in Encryption Start with Key Schedule procedure
    GAP_EKS_DBG_FLAG_USE_DEBUG_KEY_PAIR = 0x01,
    /// EKS Debug flag max
    GAP_EKS_DBG_FLAG_MAX,
} gap_eks_dbg_flag_e;

typedef enum
{
    /// 0 = Host prefers to use HDT packets with any supported PFI
    GAP_HDT_PKT_FORMAT_PFI_ANY = 0x00,
    /// 1 = Host prefers to use HDT packet format 0 only for data
    GAP_HDT_PKT_FORMAT_0_DATA_ONLY = 0x01,
    /// 2 = Host prefers to use HDT packet format 1 only for data
    GAP_HDT_PKT_FORMAT_1_DATA_ONLY = 0x02,
    /// 3 = Reserved for future use
    GAP_HDT_PKT_FORMAT_MAX = 0x03,
} gap_hdt_pkt_fmt_e;

typedef enum
{
    SMP_IO_DISPLAY_ONLY        = 0x00,
    SMP_IO_DISPLAY_YES_NO      = 0x01, // 'yes'could be indicated by pressing a button within a certim time limit otherwise 'no' would be assumed
    SMP_IO_KEYBOARD_ONLY       = 0x02,
    SMP_IO_NO_INPUT_NO_OUTPUT  = 0x03,
    SMP_IO_KEYBOARD_DISPLAY    = 0x04,
    SMP_IO_MAX_CPAS,
} smp_io_cap_t;

typedef enum
{
    SMP_METHOD_NONE             = 0x00,
    SMP_JUST_WORKS              = 0x01,
    SMP_PASSKEY_ENTRY           = 0x02,
    SMP_OOB_METHOD              = 0x03,
    SMP_NUMERIC_COMPARE         = 0x04,
    SMP_SECURE_JUST_WORKS       = 0x11,
    SMP_SECURE_PASSKEY_ENTRY    = 0x12,
    SMP_SECURE_OOB_METHOD       = 0x13,
    SMP_SECURE_NUMERIC_COMPARE  = 0x14,
} smp_pairing_method_t;

typedef enum
{
    SMP_KDIST_ENC_KEY  = 0x01, // LTK EDIV Rand (legacy pairing), or br gen LTK from Link Key
    SMP_KDIST_ID_KEY   = 0x02, // IRK IA
    SMP_KDIST_SIGN_KEY = 0x04, // CSRK
    SMP_KDIST_LINK_KEY = 0x08, // le gen Link Key from LTK
} smp_key_dist_t;

/**
 * LE security mode 1 levels:
 *      Level 1 - No security (no authentication and no encryption)
 *      Level 2 - Unauthenticated pairing with encryption
 *      Level 3 - Authenticated pairing with encryption
 *      Level 4 - Authenticated LE Secure Connections pairing with encryption using a 128-bit enc key
 * LE Secure Connecitons Only mode (LE security mode 1 level 4)
 *
 * LE security mode 2 levels:
 *      shall not be used when a connection is operating in mode 1 level 2/3/4
 *      Level 1 - Unauthenticated pairing with data signing
 *      Level 2 - Authenticated pairing with data signing
 *
 * LE security mode 3 levels:
 *      shall be used to broadcast a BIG in an ISO Broadcaster or receive a BIS in a Synced Receiver
 *      Level 1 - No security (no authentication and no encryption)
 *      Level 2 - Use of unauthenticated Broadcast_Code
 *      Level 3 - Use of authenticated Broadcast_Code
 *
 * LE security mode 4 levels:
 *      shall be used to encryption and message integrity without requiring the pairing or bonding features.
 *      Level 1 - Encrypted transient connection with a Transient Application Key (TAK).
 *
 */
/// LE security mode
typedef enum
{
    GAP_LE_SEC_MODE_1               = 0x01,
    GAP_LE_SEC_MODE_2               = 0x02,
    GAP_LE_SEC_MODE_3               = 0x03,
    GAP_LE_SEC_MODE_4               = 0x04,
} gap_le_sec_mode_t;

/// LE security mode 1 levels
typedef enum
{
    GAP_SEC_NO_SECURITY             = 0x01,
    GAP_SEC_UNAUTHENTICATED         = 0x02,
    GAP_SEC_AUTHENTICATED           = 0x03,
    GAP_SEC_SC_AUTHENTICATED        = 0x04,
} gap_link_sec_level_t;

/// LE security mode 2 levels
typedef enum
{
    GAP_DATA_SIGN_NO_SECURITY       = 0x00,
    GAP_DATA_SIGN_UNAUTHENTICATED   = 0x01,
    GAP_DATA_SIGN_AUTHENTICATED     = 0x02,
} gap_data_sign_level_t;

/// LE security mode 3 levels
typedef enum
{
    GAP_BIG_SEC_NO_SECURITY         = 0x01,
    GAP_BIG_SEC_UNAUTHENTICATED     = 0x02,
    GAP_BIG_SEC_AUTHENTICATED       = 0x03,
} gap_big_sec_level_t;

/// LE security mode 4 levels
typedef enum
{
    GAP_TRANSIENT_ENC_WITH_TAK      = 0x01,
} gap_transient_sec_level_t;

typedef enum
{
    /// Long Term Key
    GAP_KEY_TYPE_LTK                = 0x00,
    /// Transient App key
    GAP_KEY_TYPE_TAK,
    /// Key type max
    GAP_KEY_TYPE_MAX,
} gap_enc_key_type_e;

typedef enum
{
    GAP_SAM_JUST_WORKS              = 0x01,
    GAP_SAM_PASSKEY_ENTRY           = 0x02,
    GAP_SAM_OOB_METHOD              = 0x04,
    GAP_SAM_NUMERIC_COMPARE         = 0x08,
    GAP_SAM_SECURE_JUST_WORKS       = 0x10,
    GAP_SAM_SECURE_PASSKEY_ENTRY    = 0x20,
    GAP_SAM_SECURE_OOB_METHOD       = 0x40,
    GAP_SAM_SECURE_NUMERIC_COMPARE  = 0x80,
} gap_sec_accept_method_t;

typedef enum
{
    GAP_USER_NUMERIC_CONFIRM = 1,
    GAP_USER_LTK_REQUEST_CONFIRM,
    GAP_USER_INPUT_6_DIGIT_PASSKEY,
    GAP_USER_DISPLAY_6_DIGIT_PASSKEY,
    GAP_USER_GET_OOB_LEGACY_TK_VALUE,
    GAP_USER_GET_LOCAL_OOB_AUTH_DATA,
    GAP_USER_GET_PEER_OOB_AUTH_DATA,
    /// Only when @see smp_ecdh_calc_by_host
    GAP_USER_GET_ECDH_PUBLIC_KEY,
    GAP_USER_GET_ECDH_GEN_DHKEY,
} gap_user_confirm_type_t;

typedef enum
{
    GAP_LE_LOCAL_TX_POWER_RANGE = 1,
    GAP_LE_ADV_TX_POWER_LEVEL,
    GAP_LE_CONN_LOCAL_TX_POWER,
    GAP_LE_CONN_REMOTE_TX_POWER,
} gap_le_tx_power_type_t;

typedef enum
{
    GAP_RECV_PEER_IRK_IDENTITY = 1,
    GAP_RECV_PEER_CSRK,
    // Only be used in BLE Transport
    GAP_RECV_DERIVED_BT_LINK_KEY,
} gap_key_dist_type_t;

typedef enum
{
    GAP_SCAN_EVENT_STARTED = BT_EVENT_GAP_SCAN_EVENT_START,
    GAP_SCAN_EVENT_STOPPED,
    GAP_SCAN_EVENT_ADV_REPORT,
    GAP_SCAN_EVENT_MONITORED_ADV,
    GAP_SCAN_EVENT_SET_PARAM,
    GAP_SCAN_EVENT_MAX = BT_EVENT_GAP_SCAN_EVENT_END,
} gap_scan_event_t;

typedef enum
{
    GAP_PA_SYNC_EVENT_SYNC_ESTABLISHED = BT_EVENT_GAP_PA_SYNC_EVENT_START,
    GAP_PA_SYNC_EVENT_SYNC_TERMINATED,
    GAP_PA_SYNC_EVENT_PA_REPORT,
    GAP_PA_SYNC_EVENT_BIG_INFO_REPORT,
    GAP_PA_SYNC_EVENT_SYNC_STARTED,
    GAP_PA_SYNC_EVENT_PAST_PARAM_SET,
    GAP_PA_SYNC_EVENT_MAX = BT_EVENT_GAP_PA_SYNC_EVENT_END,
} gap_pa_sync_event_t;

typedef enum
{
    /// GAP Advertising Event report
    GAP_ADV_EVENT_CREATED,
    GAP_ADV_EVENT_STARTED = BT_EVENT_GAP_ADV_EVENT_START,
    GAP_ADV_EVENT_STOPPED,
    GAP_ADV_EVENT_SET_DATA,
    GAP_ADV_EVENT_SCAN_REQ,
    GAP_ADV_EVENT_PA_ENABLED,
    GAP_ADV_EVENT_PA_DISABLED,
    GAP_ADV_EVENT_PA_SUBEVENT_DATA_REQ,
    GAP_ADV_EVENT_PA_RESPONSE_REPORT,
    GAP_ADV_EVENT_MAX = BT_EVENT_GAP_ADV_EVENT_END,
    /// GAP Initiating Scan Event report
    GAP_INIT_EVENT_SCAN_STARTED = BT_EVENT_GAP_SCAN_EVENT_START,
    GAP_INIT_EVENT_SCAN_STOPPED,
    GAP_INIT_EVENT_SCAN_ADV_REPORT,
    GAP_INIT_EVENT_SCAN_MONITORED_ADV,
    GAP_INIT_EVENT_SCAN_SET_PARAM,
    GAP_INIT_EVENT_SCAN_MAX = BT_EVENT_GAP_SCAN_EVENT_END,
    /// GAP Initiating Connct Event report
    GAP_INIT_EVENT_INIT_STARTED = BT_EVENT_GAP_INIT_EVENT_START, // initiating started to start creating connection
    GAP_INIT_EVENT_INIT_STOPPED, // initiating stopped due to conn established or failed
    GAP_INIT_EVENT_MAX = BT_EVENT_GAP_INIT_EVENT_END,
    /// GAP Connection Event report
    GAP_CONN_EVENT_OPENED = BT_EVENT_GAP_CONN_EVENT_START,
    GAP_CONN_EVENT_CLOSED,
    GAP_CONN_EVENT_FAILED,
    GAP_CONN_EVENT_CACHE,
    GAP_CONN_EVENT_MTU_EXCHANGED,
    GAP_CONN_EVENT_USER_CONFIRM,
    GAP_CONN_EVENT_ENCRYPTED,
    GAP_CONN_EVENT_RECV_KEY_DIST,
    GAP_CONN_EVENT_UPDATE_REQ,
    GAP_CONN_EVENT_PARAMS_UPDATE,
    GAP_CONN_EVENT_SUBRATE_CHANGE,
    GAP_CONN_EVENT_PHY_UPDATE,
    GAP_CONN_EVENT_TX_POWER_REPORT,
    GAP_CONN_EVENT_RECV_KEY_METERIAL,
    GAP_CONN_EVENT_RECV_SEC_REQUEST,
    GAP_CONN_EVENT_RECV_SMP_REQUIRE,
    GAP_CONN_EVENT_PAIRING_COMPLETE,
    GAP_CONN_EVENT_FRAME_SPACE_UPDATE,
    GAP_CONN_EVENT_RECV_MTU_EXC_REQ,
    GAP_CONN_EVENT_RECV_BOND_DATA,
    GAP_CONN_EVENT_REMOTE_VERSION,
    GAP_CONN_EVENT_CONN_RATE_CHANGE,
    GAP_CONN_EVENT_REMOTE_FEATURES,
    GAP_CONN_EVENT_DATA_LEN_UPDATE,
    GAP_CONN_EVENT_SUGGEST_TX_SIZE,
    GAP_CONN_EVENT_MAX = BT_EVENT_GAP_CONN_EVENT_END,
} gap_conn_event_t;

typedef enum
{
    GAP_EVENT_RECV_STACK_READY = BT_EVENT_GAP_GLOBAL_EVENT_START,
    GAP_EVENT_REFRESH_ADVERTISING,
    GAP_EVENT_RECV_TX_POWER_LEVEL,
    GAP_EVENT_RECV_DERIVED_BLE_LTK,
    GAP_EVENT_MONITORED_ADV_LIST_OP,
    GAP_EVENT_DECISION_INSTUCTIONS,
    GAP_EVENT_HOST_RPA_GENERATED,
    GAP_EVENT_GATT_OVER_BREDR_STATE,
    GAP_EVENT_BREDR_SEC_INFO_REQ,
    GAP_EVENT_SMP_KEY_DISTRIBUTE_REQ,
    GAP_EVENT_LOC_CONTROLER_FEATURES,
    GAP_EVENT_RECV_BREDR_KEY_DIST,
    GAP_EVENT_RECV_BREDR_SMP_REQUEST,
    GAP_EVENT_MAX = BT_EVENT_GAP_GLOBAL_EVENT_END,
} gap_global_event_t;

typedef enum
{
    SMP_ERROR_NO_ERROR                  = 0x00,
    SMP_ERROR_PASSKEY_ENTRY_FAILED      = 0x01,
    SMP_ERROR_OOB_NOT_AVAILABLE         = 0x02,
    SMP_ERROR_AUTH_REQUIREMENTS         = 0x03,
    SMP_ERROR_CONFIRM_VALUE_FAILED      = 0x04,
    SMP_ERROR_PAIRING_NOT_SUPPORT       = 0x05,
    SMP_ERROR_ENC_KEY_SIZE              = 0x06,
    SMP_ERROR_CMD_NOT_SUPPORT           = 0x07,
    SMP_ERROR_UNSPECIFIED_REASON        = 0x08,
    SMP_ERROR_REPEATED_ATTEMPTS         = 0x09,
    SMP_ERROR_INVALID_PARAMS            = 0x0a,
    SMP_ERROR_DHKEY_CHECK_FAILED        = 0x0b,
    SMP_ERROR_NUM_COMPARISON_FAILED     = 0x0c,
    SMP_ERROR_BEEDR_PAIRING_IN_PROGRESS = 0x0d,
    SMP_ERROR_CTKD_NOT_ALLOWED          = 0x0e,
    SMP_ERROR_KEY_REJECTED              = 0x0f,
    SMP_ERROR_STATUS_CONTINUE           = 0x80, // local use error code
    SMP_ERROR_STATUS_FINISHED           = 0x81,
    SMP_ERROR_STATUS_FAILED             = 0x82,
    SMP_ERROR_INVALID_SMP_CONN          = 0x83,
    SMP_ERROR_INVALID_RESULT            = 0x84,
    SMP_ERROR_HCI_STATUS_ERROR          = 0x85,
    SMP_ERROR_AES_RESULT_FAILED         = 0x86,
    SMP_ERROR_AES_CMAC_FAILED           = 0x87,
    SMP_ERROR_LE_ENC_CMD_FAILED         = 0x88,
    SMP_ERROR_GEN_TK_RAND_FAILED        = 0x89,
    SMP_ERROR_GEN_RANDOM_FAILED         = 0x8A,
    SMP_ERROR_GEN_CFM_VALUE_FAILED      = 0x8B,
    SMP_ERROR_GEN_STK_FAILED            = 0x8C,
    SMP_ERROR_GEN_PUB_KEY_FAILED        = 0x8D,
    SMP_ERROR_GEN_USER_VALUE_FAILED     = 0x8E,
    SMP_ERROR_GEN_DHKEY_FAILED          = 0x8F,
    SMP_ERROR_GEN_F5_KEY_T_FAILED       = 0x90,
    SMP_ERROR_GEN_MACKEY_FAILED         = 0x91,
    SMP_ERROR_GEN_LTK_FAILED            = 0x92,
    SMP_ERROR_GEN_CHECK_VALUE_FAILED    = 0x93,
    SMP_ERROR_ENABLE_ENC_FAILED         = 0x94,
    SMP_ERROR_GEN_ILK_FAILED            = 0x95,
    SMP_ERROR_GEN_ILTK_FAILED           = 0x96,
    SMP_ERROR_LK_FROM_ILK_FAILED        = 0x97,
    SMP_ERROR_LTK_FROM_ILTK_FAILED      = 0x98,
    SMP_ERROR_SMP_TIMER_TIMEOUT         = 0x99,
    SMP_ERROR_ENCRYPTION_FAILED         = 0x9A,
    SMP_ERROR_GET_OOB_DATA_FAILED       = 0x9B,
    SMP_ERROR_RX_PEER_PAIRING_FAIL      = 0x9C,
    SMP_ERROR_MIC_ERROR                 = 0x9D
} smp_error_code_t;

typedef enum
{
    GAP_AUTH_STARTED_BY_NONE                = 0x00,
    GAP_AUTH_STARTED_BY_BLE_TEST            = 0x01,
    GAP_AUTH_STARTED_BY_GATT_READY          = 0x02,
    GAP_AUTH_STARTED_BY_UPPER_APP           = 0x03,
    GAP_AUTH_STARTED_BY_ADDRESS             = 0x04,
    GAP_AUTH_STARTED_BY_RECV_SEC_LEVELS     = 0x05,
    GAP_AUTH_STARTED_BY_INIT_COMPLETE       = 0x06,
    GAP_AUTH_STARTED_BY_NOTIFY_SEC_CHECK    = 0x07,
    GAP_ATUH_STARTED_BY_RX_RSP_SEC_ERROR    = 0x08,
    GAP_ATUH_STARTED_BY_RX_REQ_SEC_ERROR    = 0x09,
    GAP_AUTH_STARTED_BY_EATT_SEC_FAIL       = 0x0A,
    GAP_AUTH_STARTED_BY_BTHOST_RPC          = 0x0B,
} gap_who_started_auth_t;

typedef enum
{
    GAP_CTE_TYPE_AOA = 0x00,
    GAP_CTE_TYPE_AOA_1US_SLOTS = 0x01,
    GAP_CTE_TYPE_AOA_2US_SLOTS = 0x02,
    GAP_CTE_TYPE_NO_CTE = 0xFF,
} gap_le_cte_type_t;

enum gap_monitored_advertisers_condition
{
    GAP_MONITORED_ADV_COND_BELOW_RSSI = 0,
    GAP_MONITORED_ADV_COND_GREATER_RSSI = 1,
};

typedef enum
{
    GAP_ADV_DATA      = 0x00,
    GAP_ADV_RSP_DATA,
    GAP_ADV_PER_DATA,
    GAP_DECISION_DATA,
    GAP_ADV_UNKNOW_DATA,
} gap_adv_data_type_t;

typedef enum
{
    GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS = 0x00,
    GAP_ADV_ACCEPT_ALL_CONN_REQS_BUT_ONLY_SCAN_REQS_IN_LIST = 0x01,
    GAP_ADV_ACCEPT_ALL_SCAN_REQS_BUT_ONLY_CONN_REQS_IN_LIST = 0x02,
    GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS_IN_LIST = 0x03,
} gap_adv_policy_t;

typedef enum
{
    GAP_ADV_CHANNEL_UNKNOWN = 0x00,
    GAP_ADV_CHANNEL_37 = 0x01,
    GAP_ADV_CHANNEL_38 = 0x02,
    GAP_ADV_CHANNEL_39 = 0x04,
} gap_adv_channel_t;

typedef enum
{
    GAP_ADV_DATA_INTER_FRAGMENT = 0x00,
    GAP_ADV_DATA_FIRST_FRAGMENT = 0x01,
    GAP_ADV_DATA_LAST_FRAGMENT = 0x02,
    GAP_ADV_DATA_COMPLETE = 0x03,
    GAP_ADV_DATA_UNCHANGED = 0x04, // just update Advertising DID of the adv
} gap_adv_data_op_t;

typedef enum
{
    GAP_ADV_DISABLE_BY_NONE                     = 0x00,
    GAP_ADV_DISABLE_BY_APP_BLE                  = 0x01,
    GAP_ADV_DISABLE_BY_SEND_CMD_FAIL            = 0x02,
    GAP_ADV_DISABLE_BY_SET_PARAM_FAIL           = 0x03,
    GAP_ADV_DISABLE_BY_SEND_ENABLE_FAIL         = 0x04,
    GAP_ADV_DISABLE_BY_ADV_TIMEOUT              = 0x05,
    GAP_ADV_DISABLE_BY_BIG_CLEANUP              = 0x06,
    GAP_ADV_DISABLE_BY_BIG_DISABLE              = 0x07,
    GAP_ADV_DISABLE_ALL_BY_BLE_TEST             = 0x08,
    GAP_ADV_DISABLE_ALL_BY_UPPER_APP            = 0x09,
    GAP_ADV_DISABLE_ALL_BY_RESOLVE              = 0x0A,
    GAP_ADV_DISABLE_ALL_BY_FILTER               = 0x0B,
    GAP_ADV_DISABLE_LOW_PRIORITY_BUT_NOT_FREE   = 0x0C,
    GAP_ADV_DISABLE_OLD_PARAM_BUT_NOT_FREE      = 0x0D,
    GAP_ADV_TIMEOUT_AND_RESTART_NOT_FREE        = 0x0E,
    GAP_ADV_DISABLE_BY_LEGACY_CONN_COMPLETE     = 0x0F,
    GAP_ADV_DISABLE_BY_ADV_SET_TERMINATE        = 0x10,
    GAP_ADV_DISABLE_BY_DISABLE_COMPLETE         = 0x11,
} gap_who_disable_adv_t;

enum gap_adv_event_types_bit
{
    // AdvMode 0b00
    GAP_ADV_EVENT_TYPES_NOCONN_NOSCAN_BIT = 0x01,
    // AdvMode 0b01
    GAP_ADV_EVENT_TYPES_CONN_UNDIRECT_BIT = 0x02,
    // AdvMode 0b10
    GAP_ADV_EVENT_TYPES_SCAN_UNDIRECT_BIT = 0x04,
};

typedef gap_conn_event_t gap_adv_event_t;

enum gap_scanning_filter_policy
{
    GAP_SCAN_FILTER_POLICY_BASIC_UNFILTERED = 0b0000,
    GAP_SCAN_FILTER_POLICY_BASIC_FILTERED   = 0b0001,
    GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED   = 0b0010,
    GAP_SCAN_FILTER_POLICY_EXT_FILTERED     = 0b0011,

    GAP_SCAN_FILTER_POLICY_MASK             = 0b0011,
    // Below are Core spec 6.0 feature
    GAP_SCAN_FILTER_MODE_NO_DECISIONS       = 0b0000,
    GAP_SCAN_FILTER_MODE_ALL_PDU            = 0b0100,
    GAP_SCAN_FILTER_MODE_DECISIONS_ONLY     = 0b1100,

    GAP_SCAN_FILTER_MODE_MASK               = 0b1100,
};

typedef enum
{
    GAP_DUP_FILTER_DISABLE = 0,
    GAP_DUP_FILTER_ENABLED = 1,
    GAP_DUP_FILTER_ENABLED_AND_RESET_ON_EACH_PERIOD = 2,
} gap_dup_filter_op_t;

enum gap_initiator_filter_policy
{
    /// No filter no decisions, only peer type and address
    GAP_INIT_FILTER_POLICY_NO_FILTER_NO_DECISIONS   = 0x00,
    /// Use filter but no not process decisions
    GAP_INIT_FILTER_POLICY_USE_FILTER_NO_DECISIONS  = 0x01,
    /// Only process all decisions no filter
    GAP_INIT_FILTER_POLICY_NO_FILTER_ALL_DECISIONS  = 0x02,
    /// Use filter to all pdus
    GAP_INIT_FILTER_POLICY_USE_FILTER_TO_ALL_PDUS   = 0x03,
    /// Process all decisions and other PDUs use filter
    GAP_INIT_FILTER_POLICY_OTHER_FILTER_DECISIONS   = 0x04,

    GAP_INIT_FILTER_POLICY_MASK                     = 0x07,
};

typedef gap_conn_event_t gap_init_event_t;

enum gap_decision_instuct_flags
{
    GAP_DECISION_I_FLAG_NEVER_PASSES_TEST    = 0b0000,
    GAP_DECISION_I_FLAG_NO_RELEVANT_NO_CHECK = 0b1000,
    GAP_DECISION_I_FLAG_RELEVANT_CHECK_FAIL  = 0b0100,
    GAP_DECISION_I_FLAG_RELEVANT_CHECK_PASS  = 0b0010,

    GAP_DECISION_I_FLAG_MASK  = 0b1110,
};

enum gap_decision_instuct_fields
{
    // Resolvable Tag subfield
    GAP_DECISION_FIELDS_RESOLVABLE_TAG       = 0x00,
    // AdvMode field (which is always present), just check
    GAP_DECISION_FIELDS_ADV_MODE             = 0x06,
    // The relevant field is the RSSI field
    GAP_DECISION_FIELDS_RSSI                 = 0x07,
    // Using TxPower field and the RSSI to calculated this
    GAP_DECISION_FIELDS_PATH_LOSS            = 0x08,
    // AdvA field, which matches addresses
    GAP_DECISION_FIELDS_ADVA                 = 0x09,
    // N = the relevant field is the Arbitrary Data
    // but only if it contains exactly N - 16 octets
    GAP_DECISION_FIELDS_EXACTLY_N_BYTES_MIN  = 0x11,
    GAP_DECISION_FIELDS_EXACTLY_N_BYTES_MAX  = 0x18,
    // but only if it contains at least N - 32 octets
    GAP_DECISION_FIELDS_LEAST_N_BYTES_MIN    = 0x21,
    GAP_DECISION_FIELDS_LEAST_N_BYTES_MAX    = 0x28,
    // but only if it contains [1, N - 48] octets;
    GAP_DECISION_FIELDS_MOST_N_BYTES_MIN     = 0x31,
    GAP_DECISION_FIELDS_MOST_N_BYTES_MAX     = 0x38,
    // 240 to 255 is Vendor-specific
    GAP_DECISION_FIELDS_VENDOR_SPECIFIC_MIN = 0xF0,
    GAP_DECISION_FIELDS_VENDOR_SPECIFIC_MAX = 0xFF,
};

enum gap_connection_role
{
    /// Device Central role
    GAP_ROLE_CENTRAL = 0x00,
    /// Device Periperal Role
    GAP_ROLE_PERIPHERAL = 0x01,

    GAP_ROLE_MAX,
};

typedef enum gap_pairing_pdu_type
{
    /// Pairing request pdu
    GAP_PAIRING_PDU_REQUEST = 0x00,
    /// Pairing response pdu
    GAP_PAIRING_PDU_RESPONSE = 0x01,
} gap_pairing_pdu_e;

typedef enum gap_features_type
{
    /// Local supported features page 0
    GAP_FEAT_TYPE_LOCAL_FEAT_PAGE_0,
    /// Local supported all features page
    GAP_FEAT_TYPE_LOCAL_ALL_FEAT_PAGES,
    /// Min supported connection interval
    GAP_FEAT_TYPE_MIN_SUPP_CONN_INTVL,
    /// EKS debug mode read report
    GAP_FEAT_TYPE_EKS_DEBUG_MODE,

    GAP_FEAT_TYPE_MAX,
} gap_feat_type_e;

typedef enum gap_eks_debug_mode
{
    /// Local and remote dbg key forbidden
    GAP_EKS_DBG_KEY_LOCAL_AND_REMOTE_FORBIDDEN = 0,
    /// Local dbg key forbidden, remote dbg key accepted
    GAP_EKS_DBG_KEY_LOCAL_FORBIDDEN_REMOTE_ACCEPT = 1,
    /// Local dbg key allowed, remote dbg key accpeted
    GAP_EKS_DBG_KEY_LOCAL_AND_REMOTE_ALLOWED = 2,
} gap_eks_debug_mode_e;

/**
 * TYPEDEFINES
 *
 *
 */
typedef struct
{
    smp_io_cap_t io_cap;
    uint8_t has_oob_data;
    uint8_t auth_req;
    uint8_t max_enc_key_size;
    uint8_t init_key_dist;
    uint8_t resp_key_dist;
} smp_requirements_t;

typedef struct
{
    uint16_t conn_interval_min_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 0xFFFF no specific value
    uint16_t conn_interval_max_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 0xFFFF no specific value
} gap_conn_interval_t;

typedef struct gap_conn_prefer_params_t
{
    uint16_t conn_interval_min_1_25ms; // connection interal = interval * 1.25ms
    uint16_t conn_interval_max_1_25ms; // connection interal = interval * 1.25ms
    uint16_t max_peripheral_latency; // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
    uint16_t superv_timeout_10ms; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
} gap_conn_prefer_params_t;

typedef struct
{
    uint16_t conn_interval_min_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t conn_interval_max_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t max_peripheral_latency; // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
    uint16_t superv_timeout_10ms; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
    uint16_t min_ce_length_slots; // min len of connection event, 0x00 to 0xFFFF * 0.625ms
    uint16_t max_ce_length_slots; // max len of connection event, 0x00 to 0xFFFF * 0.625ms
} gap_update_params_t;

typedef struct
{
    union
    {
        // Conn params request or accept
        gap_update_params_t params;
        /// Same as @see gap_update_params_t
        struct
        {
            uint16_t conn_interval_min_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
            uint16_t conn_interval_max_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
            uint16_t max_peripheral_latency; // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
            uint16_t superv_timeout_10ms; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
            uint16_t min_ce_length_slots; // min len of connection event, 0x00 to 0xFFFF * 0.625ms
            uint16_t max_ce_length_slots; // max len of connection event, 0x00 to 0xFFFF * 0.625ms
        };
    };
    /// Token from request and need set to accept
    uint32_t request_token;
} gap_request_params_t;

typedef gap_request_params_t gap_accept_params_t;

typedef struct
{
    uint16_t subrate_factor_min; // min subrate factor to be applied to the underlying conn interval, 0x01 to 0x01F4
    uint16_t subrate_factor_max; // max subrate factor to be applied to the underlying conn interval, 0x01 to 0x01F4
    uint16_t max_peripheral_latency; // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
    uint16_t conn_continuation_number; // 0x00 to 0x01F3, default 0x00, num of underlying conn events to remain active after a packet contain a LL PDU with non-zero length is sent or received
    uint16_t superv_timeout_10ms; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
} gap_subrate_params_t;

typedef struct
{
    uint16_t conn_interval_min_125us; // 0x03 to 0x7D00 * 125us, 375us to 4s
    uint16_t conn_interval_max_125us; // 0x03 to 0x7D00 * 125us, 375us to 4s
    uint16_t subrate_factor_min; // min subrate factor to be applied to the underlying conn interval, 0x01 to 0x01F4
    uint16_t subrate_factor_max; // max subrate factor to be applied to the underlying conn interval, 0x01 to 0x01F4
    uint16_t max_peripheral_latency; // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
    uint16_t conn_continuation_number; // 0x00 to 0x01F3, default 0x00, num of underlying conn events to remain active after a packet contain a LL PDU with non-zero length is sent or received
    uint16_t superv_timeout_10ms; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
    uint16_t min_ce_length_125us; // min len of connection event, 0x00 to 0xFFFF * 125us
    uint16_t max_ce_length_125us; // max len of connection event, 0x00 to 0xFFFF * 125us
} gap_conn_rate_params_t;

typedef struct
{
    uint16_t frame_space_min_us; // min subrate factor to be applied to the underlying conn interval, 0x01 to 0x01F4
    uint16_t frame_space_max_us; // max subrate factor to be applied to the underlying conn interval, 0x01 to 0x01F4
    uint8_t phy_bits; // @see gap_phy_bit_t at least one bit
    uint16_t spacing_types_bits; // @see gap_spacing_types_bit_e at least one bit
} gap_frame_space_param_t;

typedef struct
{
    gap_link_sec_level_t link_sec;
    gap_data_sign_level_t data_sign_sec;
    gap_transient_sec_level_t transient_sec;
    uint8_t enc_key_size; // @see SMP_MAX_ENC_KEY_SIZE
    uint8_t accept_method; // @see smp_pairing_method_t
    /// Below are HDT features
    uint8_t hdt_mic_length; // @see gap_mic_len_e
    uint8_t encryption_type; // @see gap_enc_type_e
} gap_sec_level_t;

typedef struct
{
    uint8_t link_sec_level: 3; // 0 not exist, 1 no security, 2 unauth, 3 auth, 4 sc auth
    uint8_t big_sec_level: 2; // 0 not exist, 1 no security, 2 unauth, 3 auth
    uint8_t data_sign_sec_level: 2; // 0 no security, 1 unauth, 2 auth
    uint8_t data_sign_sec_exist: 1;
} gap_security_levels_t;

typedef struct
{
    uint8_t session_key_le[GAP_KEY_LEN]; // the shared session key
    uint8_t iv_le[GAP_IV_LEN]; // initialization vector, used as the IV for encrypting and authenticating the Encrypted Data
} __attribute__((packed)) gap_key_material_t;

typedef struct
{
    gap_key_material_t data;
    bool is_exist;
} gap_encrypted_data_key_material_t;

typedef struct
{
    uint16_t desc_hdl;
    uint16_t desc_uuid;
} __attribute__((packed)) gatt_desc_cache_t;

typedef struct
{
    uint16_t desc_hdl;
    uint8_t uuid_128_le[GATT_UUID_LEN_128BITS];
} __attribute__((packed)) gatt_128_desc_cache_t;

typedef struct
{
    uint16_t char_end_handle;
    uint16_t char_value_handle;
    uint16_t char_cccd_handle;
    uint8_t rfu: 6;
    uint8_t reliable_write: 1;
    uint8_t writable_aux: 1;
    uint8_t char_prop;
    uint16_t char_uuid;
} __attribute__((packed)) gatt_char_cache_t;

typedef struct
{
    uint16_t char_end_handle;
    uint16_t char_value_handle;
    uint16_t char_cccd_handle;
    uint8_t rfu: 6;
    uint8_t reliable_write: 1;
    uint8_t writable_aux: 1;
    uint8_t char_prop;
    uint8_t uuid_128_le[GATT_UUID_LEN_128BITS];
} __attribute__((packed)) gatt_128_char_cache_t;

typedef struct
{
    uint16_t start_handle;
    uint16_t end_handle;
    uint16_t service_uuid;
} __attribute__((packed)) gatt_service_cache_t;

typedef struct
{
    uint16_t start_handle;
    uint16_t end_handle;
    uint8_t uuid_128_le[GATT_UUID_LEN_128BITS];
} __attribute__((packed)) gatt_128_service_cache_t;

typedef struct
{
    uint8_t server_cache_is_exist: 1;
    uint8_t service_change_unaware: 1;
    uint8_t gatt_client_supp_robust_caching: 1;
    uint8_t gatt_client_supp_eatt_bearer: 1;
    uint8_t gatt_client_supp_recv_multi_notify: 1;
    uint8_t gatt_server_supp_eatt_bearer: 1;
    uint8_t gatt_server_has_service_changed_char: 1;
    uint8_t gatt_server_has_database_hash_char: 1;
} __attribute__((packed)) gatt_server_cache_t;

typedef struct
{
    uint8_t peer_database_hash[GAP_KEY_LEN];
    uint8_t peer_16_service_count;
    uint8_t peer_128_service_count;
    uint8_t peer_16_character_count;
    uint8_t peer_128_character_count;
    uint8_t peer_16_descriptor_count;
    uint8_t peer_128_descriptor_count;
    gatt_service_cache_t *peer_service;
    gatt_128_service_cache_t *peer_128_service;
    gatt_char_cache_t *peer_character;
    gatt_128_char_cache_t *peer_128_character;
    gatt_desc_cache_t *peer_descriptor;
    gatt_128_desc_cache_t *peer_128_descriptor;
} gatt_client_cache_t;

typedef struct
{
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    /// Pairing done successfully or prev bonded
    uint8_t device_paired: 1;
    /// Device paired but may be not bonded due to bonding_type is non bonding or LE legacy pairing LTK not distributed
    uint8_t device_bonded: 1;
    uint8_t secure_pairing: 1;
    uint8_t bonded_with_num_compare: 1;
    uint8_t bonded_with_passkey_entry: 1;
    uint8_t bonded_with_oob_method: 1;
    uint8_t peer_irk_distributed: 1;
    uint8_t peer_csrk_distributed: 1;
    uint8_t enc_key_size;
    const void *smp_context;
} gap_bond_sec_t;

typedef struct
{
    /// @see gap_mic_len_e
    uint8_t mic_length;
    /// @see gap_eks_en_type_e
    uint8_t key_schedule_enable;
    /// @see gap_eks_dbg_flag_e
    uint8_t key_schedule_dbg_flag;
} gap_ext_sec_t;

typedef struct
{
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    /// Pairing done successfully or prev bonded
    uint8_t device_paired: 1;
    /// Device paired but may be not bonded due to bonding_type is non bonding or LE legacy pairing LTK not distributed
    uint8_t device_bonded: 1;
    uint8_t secure_pairing: 1;
    uint8_t bonded_with_num_compare: 1;
    uint8_t bonded_with_passkey_entry: 1;
    uint8_t bonded_with_oob_method: 1;
    uint8_t peer_irk_distributed: 1;
    uint8_t peer_csrk_distributed: 1;
    uint8_t peer_irk[GAP_KEY_LEN];
    uint8_t peer_csrk[GAP_KEY_LEN];
    uint8_t ltk[GAP_KEY_LEN];
    uint8_t local_ltk[GAP_KEY_LEN];
    uint8_t rand[GAP_RAND_LEN];
    uint8_t local_rand[GAP_RAND_LEN];
    uint8_t ediv[GAP_EDIV_LEN];
    uint8_t local_ediv[GAP_EDIV_LEN];
    uint8_t enc_key_size;
} gap_bond_data_t;

typedef struct
{
    uint32_t is_opened: 1;
    uint32_t is_central: 1;
    uint32_t conn_ready: 1;
    uint32_t encrypted: 1;
    uint32_t directed: 1;
    uint32_t conn_from_rs: 1;
    uint32_t new_link_key_notified: 1;
    uint32_t smp_pairing_ongoing: 1;
    uint32_t smp_encrypt_ongoing: 1;
    uint32_t auth_mitm_protection: 1;
    uint32_t reconn_eatt_after_enc: 1;
    uint32_t att_tx_sec_block: 1;
    uint32_t att_rx_sec_block: 1;
    uint32_t peer_pairing_is_bonding: 1;
    uint32_t local_pairing_is_bonding: 1;
    uint32_t peer_pairing_support_ct2: 1;
    uint32_t local_pairing_support_ct2: 1;
    uint32_t set_use_passkey_entry: 1;
    uint32_t set_use_oob_method: 1;
    uint32_t peer_legacy_ltk_received: 1;
    uint32_t peer_legacy_ediv_rand_received: 1;
    uint32_t peer_irk_received: 1;
    uint32_t peer_ia_received: 1;
    uint32_t peer_bt_supp_eatt_fc_mode: 1;
    uint32_t peer_bt_supp_fixed_smp_cid: 1;
    uint32_t ble_gen_link_key_wait_report: 1;
    uint32_t bredr_gen_ltk_wait_report: 1;
    uint32_t bredr_smp_wait_read_key_size: 1;
    uint32_t update_conn_param_wait_cfm: 1;
    uint32_t transient_app_key_used: 1;
} __attribute__((packed)) gap_conn_flag_t;

typedef struct
{
    uint16_t central_addr_reso_support: 1;
    uint16_t only_use_rpa_after_bonding: 1;
    uint16_t gatt_client_supp_robust_caching: 1;
    uint16_t gatt_client_supp_eatt_bearer: 1;
    uint16_t gatt_client_supp_recv_multi_notify: 1;
    uint16_t gatt_server_supp_eatt_bearer: 1;
    uint16_t gatt_server_has_service_changed_char: 1;
    uint16_t gatt_server_has_database_hash_char: 1;
    uint16_t gatt_service_change_unaware: 1;
    uint32_t le_feat_page_0[GAP_FEAT_PAGE_0_NUM_U32];
    uint32_t le_feat_page_1[GAP_FEAT_PAGE_1_NUM_U32];
    uint8_t service_database_hash[GAP_KEY_LEN];
    struct co_list_node srvc_list;
} gap_peer_info_t;

/**
 * IRK can be assigned, or randomly generated by the device during manufacturing, or some other method could
 * be used. CSRK is used to sign data in a connection. A device that has received CSRK can verify signatures
 * generated by the distributing device. CSRK can be assigned or randomly generated by the device during
 * manufacturing, or some other method could be used.
 *
 * LE legacy pairing generation of LTK, EDIV and Rand, new values of LTK, EDIV, and Rand shall be generated
 * each time they are distributed. The generated LTK size shall not be longer then the negotiated encryption
 * key size, so its size may need to be shortened.
 *
 */
typedef struct
{
    uint16_t conn_interval_1_25ms; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t peripheral_latency; // num of subrated conn events, 0x00 to 0x1F3 (499)
    uint16_t superv_timeout_10ms; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
    uint16_t central_clock_accuracy; // only valid on Peripheral, on Central shall be set to 0x00
    uint16_t subrate_factor; // 0x01 to 0x01F4, subrate factor applied to the specified underlying conn interval
    uint16_t conn_continuation_number; // 0x00 to 0x01F3, num of underlying conn events to remain active after a packet contain a LL PDU with non-zero length is sent or received
} gap_conn_timing_t;

typedef struct
{
    uint16_t conn_interval_125us; // 0x03 to 0x7D00 * 125us, 375us to 4s
} gap_conn_rate_t;

typedef struct
{
    /// TX PHY @see gap_le_phy_t
    uint8_t tx_phy;
    /// RX PHY @see gap_le_phy_t
    uint8_t rx_phy;
} gap_conn_phy_t;

typedef struct
{
    uint16_t conn_interval_min_1_25ms;  // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t conn_interval_max_1_25ms;  // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t max_peripheral_latency;    // 0x00 to 0x01F3, max peripheral latency in units of subrated conn intervals
    uint16_t superv_timeout_10ms;       // default 5s, 0x0A to 0x0C80 * 10ms, 100ms to 32s
    uint16_t min_ce_length_slots;       // default 0, min len of connection event, 0x00 to 0xFFFF * 0.625ms
    uint16_t max_ce_length_slots;       // default 8, max len of connection event, 0x00 to 0xFFFF * 0.625ms
} gap_conn_timing_config_t;

struct gap_conn_item_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
} gap_conn_param_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    uint16_t mtu;
} gap_conn_mtu_exchanged_t;

typedef gap_conn_mtu_exchanged_t gap_conn_mtu_exc_req_t;

typedef gap_conn_param_t gap_conn_opened_t;

typedef gap_conn_param_t gap_conn_closed_t;

typedef struct
{
    uint8_t error_code;
    uint8_t role; // 0 central, 1 perpherial
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
} gap_conn_failed_t;

typedef struct
{
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    const gatt_server_cache_t *srv_cache;
    const gatt_client_cache_t *cli_cache;
} gap_conn_cache_ind_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    const uint8_t *ltk;
} gap_conn_encrypted_t;

typedef struct
{
    /// From hci_ev_le_ltk_request last two params
    uint8_t rand[GAP_RAND_LEN];
    uint8_t ediv[GAP_EDIV_LEN];
    /// Below are only valid when as input param
    /// Type of key provided @see gap_enc_key_type_e
    uint8_t key_type;
    /// 0x00 means no using hdt related cmd @see gap_mic_len_e
    uint8_t hdt_mic_length;
    /// Encryption type for hdt @see gap_enc_type_e
    uint8_t encryption_type;
} gap_ltk_enc_info_t;

typedef struct
{
    // Secure Debug securet key for Debug mode only
    const uint8_t *local_dbg_sec_key;
    // Peer Public key X and Y, len @see GAP_PUB_KEY_LEN
    const uint8_t *peer_pub_key_x;
    const uint8_t *peer_pub_key_y;
} gap_ecdh_gen_dhkey_t;

typedef struct
{
    gap_user_confirm_type_t type;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    union
    {
        uint32_t numeric_confirm_value; // 6 digits
        uint32_t display_passkey; // 6 digits
        gap_ltk_enc_info_t ltk_req;
        gap_ecdh_gen_dhkey_t dhkey_req;
    } data;
} gap_user_confirm_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    gap_request_params_t params_req;
} gap_conn_update_req_t;

typedef gap_conn_param_t gap_conn_param_update_t;

typedef gap_conn_param_t gap_conn_subrate_change_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    bool phy_update; // false indicate host read
    gap_le_phy_t tx_phy;
    gap_le_phy_t rx_phy;
} gap_conn_phy_update_t;

typedef struct
{
    gap_le_tx_power_type_t type;
    union
    {
        struct
        {
            int8_t min_tx_power; // -127dBm to 20dBm
            int8_t max_tx_power; // -127dBm to 20dBm
        } range;
        struct
        {
            uint8_t adv_handle;
            int8_t curr_tx_power;
        } adv;
        struct
        {
            uint16_t connhdl;
            gap_le_detail_phy_t phy;
            int8_t curr_tx_power; // -127dBm to 20dBm
            bool is_at_min_level;
            bool is_at_max_level;
            int8_t delta; // 0x7F change is not available or is out of range, 0xXX zero unchanged, positive increased, negative decreased
            int8_t max_tx_power; // -127dBm to 20dBm, or 0x7F GAP_UNKNOWN_TX_POWER
        } local;
        struct
        {
            uint16_t connhdl;
            gap_le_detail_phy_t phy;
            int8_t curr_tx_power; // -127dBm to 20dBm
            bool is_at_min_level;
            bool is_at_max_level;
            int8_t delta; // 0x7F change is not available or is out of range, 0xXX zero unchanged, positive increased, negative decreased
        } remote;
    } u;
} gap_le_tx_power_param_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    gap_le_tx_power_param_t param;
} gap_le_tx_power_report_t;

typedef struct
{
    gap_key_dist_type_t key_type;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    const uint8_t *recv_key;
    bt_addr_type_t recv_ia_type;
    bt_bdaddr_t recv_ia_addr;
    uint8_t enc_key_size;
    bool link_key_generated_but_still_wait_peer_ia;
    struct gap_conn_item_t *conn;
} gap_recv_key_dist_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    const gap_key_material_t *key_material;
} gap_recv_key_material_t;

typedef struct
{
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    uint8_t auth_req;
    bool local_request;
} gap_recv_sec_request_t;

typedef struct
{
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    gap_pairing_pdu_e pdu_type;
    smp_requirements_t requirements;
} gap_recv_smp_requirements_t;

typedef struct
{
    uint8_t err_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
} gap_smp_pairing_cmp_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    uint8_t initiator; // @see HCI_LE_FS_UPD_INITIATOR_LOCAL_HOST
    uint16_t frame_space_us; // Range: 0x0000 to 0x2710
    uint8_t phy_bit; // @see gap_phy_bit_t
    uint16_t spacing_types_bit; // @see gap_spacing_types_bit_e
} gap_frame_space_update_t;

typedef struct
{
    bt_status_t error_code;
} gap_init_started_t;

typedef struct
{
    bt_status_t error_code;
} gap_init_stopped_t;

typedef struct
{
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    /// @see enum gap_monitored_advertisers_condition
    uint8_t condition;
} gap_monitored_report_t;

typedef struct
{
    uint16_t le_limited_discoverable_mode: 1;
    uint16_t le_general_discoverable_mode: 1;
    uint16_t simu_bredr_support: 1;
    uint16_t srvc_16_uuid_cmpl: 1;
    uint16_t srvc_128_uuid_cmpl: 1;
    uint16_t device_name_cmpl: 1;
    uint16_t has_le_features: 1;
    uint16_t has_manufacturer_data: 1;
    uint16_t has_tx_power_level: 1;
    uint16_t has_periph_prefer_conn_interval: 1;
    uint16_t has_le_role: 1;
    uint16_t has_le_supp_features: 1;
} gap_dt_flags_t;

typedef struct
{
    uint8_t has_oob_flags: 1;
    uint8_t oob_data_present: 1;
    uint8_t le_host_support: 1;
    uint8_t is_random_address: 1;
} gap_dt_oob_flags_t;

typedef struct
{
    uint8_t uuid_le[GATT_UUID_LEN_128BITS];
} __attribute__((packed)) gap_uuid_128_t;

typedef struct
{
    gap_dt_flags_t flags;
    uint16_t device_apperance; // valid when non-zero
    uint32_t adv_interval_slots; // >= 40.96s <<advertising interval - long>> data type shall be used
    uint8_t le_role; // 0x00 periph, 0x01 central, 0x02 both and periph preferred for conn, 0x03 both and central preferred for conn
    uint8_t num_srvc_16_uuids;
    uint8_t num_srvc_128_uuids;
    uint8_t num_public_target_addr;
    uint8_t num_random_target_addr;
    uint8_t device_name_len;
    uint8_t big_info_data_len;
    int8_t tx_power_level;
    bt_addr_type_t le_addr_type;
    gap_dt_oob_flags_t smp_oob_flags;
    uint16_t manufacturer_company_id;
    const uint8_t *manufacturer_data;
    const uint16_t *srvc_16_uuid_le;
    const gap_uuid_128_t *srvc_128_uuid;
    const uint8_t *device_name;
    uint32_t le_feat_page_0[GAP_FEAT_PAGE_0_NUM_U32];
    gap_conn_interval_t periph_prefer_conn_interval; // valid when interval_min is not 0xffff
    bt_bdaddr_t *le_bdaddr;
    bt_bdaddr_t *public_target_addr;
    bt_bdaddr_t *random_target_addr;
    const uint8_t *chm_indication;
    const uint8_t *ascs_srvc_data;
    // Broadcast Audio Announcement: Broadcast ID
    const uint8_t *broadcast_id;
    // Basic Audio Announcement: BASE
    struct basic_audio_annoucement
    {
        uint8_t length;
        const uint8_t *base;
    } base_info;
    // Public Broadcast Announcement: PBA
    struct public_broadcast_annoucement
    {
        uint8_t length;
        const uint8_t *pba;
    } pba_info;
    // Broadcast Name
    struct broadcast_name
    {
        uint8_t length;
        const uint8_t *bc_name;
    } broadcast_name;
    const uint8_t *smp_tk;
    const uint8_t *big_info;
    const uint8_t *broadcast_code;
    const uint8_t *rsi; // resolvable set identifier - 6 bytes
} gap_dt_parsed_t;

typedef struct
{
    uint16_t extended_adv: 1;
    uint16_t legacy_pdu: 1;
    uint16_t connectable: 1;
    uint16_t scannable: 1;
    uint16_t directed: 1;
    uint16_t scan_rsp: 1;
    uint16_t cmpl_adv_data: 1;
    uint16_t incmpl_adv_data: 1;
    uint16_t has_more_data: 1;
    uint16_t peer_anonymous: 1;
    uint16_t direct_unresolv_addr: 1;
    uint16_t primary_phy: 2;
    uint16_t secondary_phy: 2;
} gap_adv_flags_t;

typedef struct
{
    gap_adv_flags_t adv;
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    bt_addr_type_t direct_addr_type;
    bt_bdaddr_t direct_addr; // TargetA or Public IA or Random IA
    const uint8_t *data;
    uint8_t data_length;
    uint8_t adv_set_id;
    uint16_t sync_handle;
    uint16_t pa_interval;
    int8_t tx_power;
    int8_t rssi;
    uint16_t pa_event_counter;
    uint8_t subevent;
    uint8_t response_slot; // 0x00 to 0xFF, the response slot the data was received in
    bool aux_sync_subevent_ind_not_transmitted;
    bool fail_rx_aux_sync_subevent_rsp;
    bool fail_rx_aux_sync_subevent_ind;
    gap_le_cte_type_t cte_type; // 0x00 to 0x02, 0xFF no cte
    gap_phy_opt_prefer_t primary_coding;
    gap_phy_opt_prefer_t secondary_coding;
} gap_adv_report_t;

typedef struct
{
    bt_status_t error_code;
} gap_scan_started_t;

typedef struct
{
    bt_status_t error_code;
} gap_scan_stopped_t;

typedef gap_scan_started_t gap_scan_set_param_t;

typedef struct
{
    uint16_t sync_handle; // 0x0000 to 0x0EFE, sync_handle identifying the pa train
    uint8_t num_bis; // 0x01 to 0x1F, value of the Num_BIS subfield of the BIGInfo field
    uint8_t nse; // 0x01 to 0x1F, value of the NSE subfield of the BIGInfo field
    uint16_t iso_interval; // iso_interval subfield of the BIGInfo field
    uint8_t bn; // 0x01 to 0x07, BN subfield of the BIGInfo field
    uint8_t pto; // 0x00 to 0x0F, pre-transmission offset, PTO subfield of the BIGInfo field
    uint8_t irc; // 0x01 to 0x0F, IRC subfield of the BIGInfo field
    uint16_t max_pdu; // 0x01 to 0xFB, max_pdu subfiled of the BIGInfo
    uint32_t sdu_interval; // sdu_interval subfield of the BIGInfo field
    uint16_t max_sdu; // 0x01 to 0x0FFF, max_sdu subfield of the BIGInfo
    gap_le_phy_t big_phy; // 0x01 the BIG is transmitted on the LE 1M PHY, 0x02 LE 2M, 0x03 LE Coded
    uint8_t framed; // 0x00 unframed 0x01 framed
    uint8_t encrypted; // 0x00 BIG carries unencrypted data, 0x01 BIG carries encrypted data
} gap_big_info_adv_report_t;

typedef struct
{
    uint8_t adv_handle;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
} gap_adv_scan_req_t;

typedef struct
{
    uint8_t adv_handle;
    bt_status_t error_code;
} gap_pa_enabled_t;

typedef struct
{
    uint8_t adv_handle;
    bt_status_t error_code;
} gap_pa_disabled_t;

typedef struct
{
    uint8_t adv_handle;
    uint8_t subevent_start; // 0x00 to 0x7F, the first subevent that data is requested for
    uint8_t subevent_data_count; // 0x01 to 0x80, num of subevents that data is requested for
} gap_pa_subevent_data_req_t;

typedef gap_adv_report_t gap_pa_response_report_t;

typedef struct
{
    uint8_t adv_handle;
    bt_status_t error_code;
} gap_adv_created_t;

typedef struct
{
    uint8_t adv_handle;
    bt_status_t error_code;
} gap_adv_started_t;

typedef struct
{
    uint8_t adv_handle;
    bt_status_t error_code;
} gap_adv_stopped_t;

typedef struct
{
    uint8_t adv_handle;
    uint8_t data_type;
    bt_status_t error_code;
} gap_adv_set_data_t;

typedef struct
{
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    const gap_bond_data_t *data;
} gap_conn_le_bond_data_t;

typedef struct
{
    uint8_t lmp_version;
    uint16_t company_id;
    uint16_t lmp_subversion;
} gap_le_version_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    const gap_le_version_t *version_info;
} gap_le_remote_version_t;

typedef gap_conn_param_t gap_conn_rate_change_t;

typedef struct
{
    // Bit Mask List of the supported LE features page 0
    uint32_t le_features[GAP_FEAT_PAGE_0_NUM_U32];
} gap_le_feat_page_0_t;

typedef struct
{
    // The number of the highest-numbered page of the supported LE features that
    // contains at least one bit set to 1. Ranges 0x00 to 0x0A
    uint8_t max_valid_pages;
    // Bit Mask List of the supported LE features, GAP_FEAT_PAGE_MAX_SIZE_U8 octets.
    uint8_t le_features[GAP_FEAT_PAGE_MAX_SIZE_U8];
} gap_le_all_feat_pages_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    const gap_le_feat_page_0_t *feat_page_0;
    bool feat_page_all_received;
    const gap_le_all_feat_pages_t *feat_page_all;
} gap_le_remote_features_t;

typedef struct
{
    // Data length info
    uint16_t max_tx_octets;
    uint16_t max_tx_time;
    uint16_t max_rx_octets;
    uint16_t max_rx_time;
    // PHYS info: 0x00 ALL GFSK PHYS, 0x01 LE HDT PHY
    uint8_t phys;
} gap_le_data_length_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    // Data length info
    const gap_le_data_length_t *info;
} gap_le_data_len_update_t;

typedef struct
{
    uint8_t error_code;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    struct gap_conn_item_t *conn;
    // TX Data packet size info
    uint16_t suggest_tx_pkt_size;
} gap_le_suggest_tx_size_t;

typedef union
{
    void *param_ptr;
    /// GAP Advertising Event report params
    gap_adv_created_t *adv_created;
    gap_adv_started_t *adv_started;
    gap_adv_stopped_t *adv_stopped;
    gap_adv_set_data_t *adv_set_data;
    gap_adv_scan_req_t *scan_req;
    gap_pa_enabled_t *pa_enabled;
    gap_pa_disabled_t *pa_disable;
    gap_pa_subevent_data_req_t *pa_subevent_data_req;
    gap_pa_response_report_t *pa_response_report;
    /// GAP Initiating Event report params
    gap_scan_started_t *init_scan_started;
    gap_scan_stopped_t *init_scan_stopped;
    gap_adv_report_t *init_adv_report;
    gap_monitored_report_t *init_adv_monitored;
    gap_scan_set_param_t *init_scan_set_param;
    gap_init_started_t *init_started;
    gap_init_stopped_t *init_stopped;
    /// GAP Connection Event report params
    gap_conn_opened_t *conn_opened;
    gap_conn_closed_t *conn_closed;
    gap_conn_failed_t *conn_failed;
    gap_conn_cache_ind_t *conn_cache;
    gap_conn_mtu_exchanged_t *mtu_exchanged;
    gap_user_confirm_t *user_confirm;
    gap_conn_encrypted_t *encrypted;
    gap_recv_key_dist_t *recv_key_dist;
    gap_conn_update_req_t *update_req;
    gap_conn_param_update_t *params_update;
    gap_conn_subrate_change_t *subrate_change;
    gap_conn_phy_update_t *phy_update;
    gap_le_tx_power_report_t *tx_power;
    gap_recv_key_material_t *recv_key_material;
    gap_recv_sec_request_t *recv_security_req;
    gap_recv_smp_requirements_t *smp_requirements;
    gap_smp_pairing_cmp_t *smp_pairing_cmp;
    gap_frame_space_update_t *frame_space_update;
    gap_conn_mtu_exc_req_t *mtu_exchange_req;
    gap_conn_le_bond_data_t *recv_bond_data;
    gap_le_remote_version_t *le_remote_version;
    gap_conn_rate_change_t *conn_rate_change;
    gap_le_remote_features_t *le_remote_features;
    gap_le_data_len_update_t *le_data_len_update;
    gap_le_suggest_tx_size_t *suggest_tx_size;
} gap_conn_callback_param_t;

typedef int (*gap_conn_callback_t)(uintptr_t connhdl, gap_conn_event_t event, gap_conn_callback_param_t param);

typedef struct gap_conn_item_t
{
    hci_conn_type_t conn_type;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_bdaddr_t own_addr;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    uint16_t sync_handle; // PAwR central role: sync_handle
    bt_bdaddr_t peer_rpa;
    uint8_t ctkd_enc_key_size;
    uint8_t error_code;
    bt_bdaddr_t own_rpa;
    uint8_t adv_handle; // peripheral role: conn from adv_handle
    gap_conn_flag_t conn_flag;
    gap_sec_level_t sec_level;
    gap_conn_timing_t timing;
    gap_conn_callback_t conn_callback;
    gap_peer_info_t peer;
    gap_bond_sec_t sec;
    void *smp_conn;
    void *bap_callback;
    uint8_t *tmp_key;
    gap_conn_rate_t rate;
    gap_ext_sec_t *ext_sec;
    gap_conn_phy_t phy;
} gap_conn_item_t;

typedef struct
{
    const uint8_t *ltk;
    uint8_t enc_key_size;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    bool ltk_generated_but_still_wait_peer_kdist;
    const gap_conn_item_t *bredr_conn;
} gap_recv_derived_ltk_t;

typedef struct
{
    uint8_t err_code;
    uint8_t add_item: 1;
    uint8_t remove_item: 1;
    uint8_t clear_item: 1;
    uint8_t enable_monitor: 1;
    uint8_t disable_monitor: 1;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
} gap_adv_monitored_op_t;

typedef struct
{
    uint8_t err_code;
} gap_decision_instruct_t;

typedef struct
{
    const bt_bdaddr_t *p_host_rpa;
    void *priv;
} gap_host_rpa_generated_t;

typedef struct
{
    /// BTGATT connected ot disconnected
    bool prf_is_connected;
    uint8_t reason;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_bdaddr_t peer_addr;
    const gap_conn_item_t *bredr_conn;
    uint16_t mtu_size;
} gap_btgatt_prf_state_t;

typedef struct
{
    uint8_t con_idx;
    uint16_t connhdl;
    bt_bdaddr_t peer_addr;
    const gap_conn_item_t *bredr_conn;
} gap_bt_sec_info_req_t;

typedef struct
{
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    const gap_conn_item_t *conn;
    smp_key_dist_t key_dist_req;
} gap_smp_key_dist_req_t;

typedef struct
{
    gap_key_dist_type_t key_type;
    uint8_t con_idx;
    uint16_t connhdl;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    const uint8_t *recv_key;
    bt_addr_type_t recv_ia_type;
    bt_bdaddr_t recv_ia_addr;
    const gap_conn_item_t *bredr_conn;
} gap_recv_bredr_key_dist_t;

typedef gap_recv_smp_requirements_t gap_recv_bredr_smp_req_t;

typedef struct
{
    /// 0x03 to 0x3C * 125us, 375 µs to 7.5 ms
    uint8_t min_conn_intv_125us_supp; // 0x03 to 0x3C * 125us, 375 µs to 7.5 ms
    /// Number of Group Interval supp
    uint8_t num_supp_groups;
    /// Group Interval supp groups, can be zero
    struct
    {
        uint16_t group_125us_min; // Minimum supported connection interval in this group, 0x0003 to 0x7D00
        uint16_t group_125us_max; // Minimum supported connection interval in this group, 0x0003 to 0x7D00
        uint16_t group_125us_stride; // The Connection Interval resolution of this group, 0x0001 to 0x7D00
    } grp[1];
} gap_min_supp_conn_intvl_t;

typedef union
{
    /// Local features pages number 0
    gap_le_feat_page_0_t le_feat_page_0;
    /// All local features pages
    gap_le_all_feat_pages_t le_all_feat_pages;
    /// Min supported connection interval
    gap_min_supp_conn_intvl_t min_supp_conn_intvl;
    /// Max rx payload count
    uint8_t max_rx_pld_per_pkt;
    /// EKS debug mode @see gap_eks_debug_mode_e
    uint8_t eks_debug_mode;
} gap_features_u;

typedef struct
{
    uint8_t err_code;
    /// Features type
    gap_feat_type_e type;
    /// Features, may be NULL when error occured
    const gap_features_u *feats;
} gap_controller_feats_t;

typedef union
{
    void *param_ptr;
    gap_le_tx_power_param_t *tx_power;
    gap_recv_derived_ltk_t *recv_derived_ltk;
    gap_adv_monitored_op_t *adv_monitored_op;
    gap_decision_instruct_t *decision_instrut;
    gap_host_rpa_generated_t *rpa_generated;
    gap_btgatt_prf_state_t *btgatt_prf_state;
    gap_bt_sec_info_req_t *bt_sec_info_req;
    gap_smp_key_dist_req_t *smp_key_dist_req;
    gap_controller_feats_t *controller_feats;
    gap_recv_bredr_key_dist_t *recv_bredr_key_dist;
    gap_recv_bredr_smp_req_t *recv_bredr_smp_req;
} gap_global_event_param_t;

typedef int (*gap_global_callback_t)(uintptr_t priv, gap_global_event_t event, gap_global_event_param_t param);

typedef bool (*gap_conn_foreach_func_t)(gap_conn_item_t *conn, void *priv);

typedef struct
{
    /// L2CAP configurations
    uint8_t smp_over_br_edr: 1;
    uint8_t gatt_over_br_edr: 1;
    uint8_t eatt_over_br_edr: 1;
    /// Stack Address resolution
    uint8_t address_reso_support: 1;
    /// Stack use random address
    uint8_t use_random_identity_address: 1;
    /// Disable GATT Cache collecation for connection
    uint8_t disable_gatt_collect_cache: 1;
    /// ECDH Calculation all in host
    uint8_t smp_ecdh_calc_by_host : 1;
    /// Limit of max adv interval, default is 4 seconds.
    /// Unit: 0.625ms, 4s=4000ms=6400(0x1900)*0.625ms
    uint32_t max_adv_interval_limit;
    /// GATT configurations @see gatt_config_t
    /// Max length of ATT Read blob rsp recv value
    uint16_t read_blob_value_len_max;
    /// Max size of ATT prep write req recv queue
    uint16_t recv_prep_wr_q_size_max;
    /// Max size of Notify GATT procedure queue
    uint16_t gatt_ntf_cmd_q_size_max;
} gap_config_t;

typedef struct
{
    uint8_t pkx[GAP_PUB_KEY_LEN];
    uint8_t pky[GAP_PUB_KEY_LEN];
    uint8_t rand[GAP_KEY_LEN];
    uint8_t confirm[GAP_KEY_LEN];
} gap_smp_oob_auth_data_t;

typedef struct
{
    uint8_t length;
    uint8_t ad_type;
} __attribute__((packed)) gap_dt_head_t;

typedef struct
{
    struct pp_buff *ppb;
} gap_dt_buf_t;

typedef struct
{
    // Resolvable Tag present
    bool resolvable_tag_present;
    // Decision Data length
    uint8_t decision_data_len;
    // Decision Data
    uint8_t decision_data[GAP_DECISION_DATA_MAX_LEN];
} gap_decision_t;

typedef struct
{
    gap_dt_head_t head;
    uint8_t randomizer_le[5];
} __attribute__((packed)) gap_enc_data_t;

typedef void (*gap_key_callback_t)(void *priv, int error_code, const uint8_t *key);
typedef void (*gap_dt_encrypt_callback_t)(void *priv, int error_code, const gap_enc_data_t *encrypted_data);

typedef struct
{
    bt_bdaddr_t peer_addr;
    bt_addr_type_t peer_type;
    uint8_t user: 7;
    uint8_t is_inuse: 1;
} gap_filter_item_t;

typedef gap_conn_callback_param_t gap_adv_callback_param_t;

typedef int (*gap_adv_callback_t)(uintptr_t adv, gap_adv_event_t event, gap_adv_callback_param_t param);

typedef struct
{
    /**
     * Recommended advertising interval for user initiated connectable modes:
     *      connectable undirected mode
     *      limited discoverable and connectable undirected mode
     *      general discoverable and connectable undirected mode
     *      connectable directed low duty cycle mode
     */
    uint32_t min_adv_fast_interval_slot; // LE 1M PHY
    uint32_t max_adv_fast_interval_slot; // LE 1M PHY
    uint32_t min_adv_fast_interval_coded_slot; // LE Coded PHY
    uint32_t max_adv_fast_interval_coded_slot; // LE Coded PHY
    /**
     * Recommended advertising interval for user initiated non-connectable modes:
     *      non-discoverable mode
     *      non-connectable mode
     *      limited discoverable mode
     *      general discoverable mode
     * Note: When advertising interval values of less than 100ms are used for
     * non-connectable or scannable undirected advertising in environments where
     * the advertiser can interfere with other devices, it is recommended that
     * steps be taken to minimize the interference. For example, the advertising
     * might be alternately enabled for only a few seconds and disabled for
     * several minutes.
     */
    uint32_t min_adv_slow_interval_slot; // LE 1M PHY
    uint32_t max_adv_slow_interval_slot; // LE 1M PHY
    uint32_t min_adv_slow_interval_coded_slot; // LE Coded PHY
    uint32_t max_adv_slow_interval_coded_slot; // LE Coded PHY
    /**
     * Recommended advertising interval for background advertising other then Directed Connectable High Duty Mode:
     */
    uint32_t min_adv_bg_interval_slot; // LE 1M PHY
    uint32_t max_adv_bg_interval_slot; // LE 1M PHY
    uint32_t min_adv_bg_interval_coded_slot; // LE Coded PHY
    uint32_t max_adv_bg_interval_coded_slot; // LE Coded PHY
} gap_adv_timing_t;

typedef struct
{
    bool force_start;
    bool connectable;
    bool scannable;
    bool directed_adv;
    bool anonymous_adv;
    bool high_duty_directed_adv; // <= 3.75ms adv interval
    bool use_legacy_pdu;
    bool include_tx_power_data; // include TxPower in the ext header of at least one adv pdu
    bool use_decisions_pdu; // Use decision PDUs when advertising
    bool include_adva_in_decisions; // Include AdvA in the extended header of all decision PDUs
    bool include_adi_in_decisions; // Include ADI in the extended header of all decision PDUs
    bool own_addr_use_rpa;
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    gap_adv_policy_t policy;
    bool use_custom_local_addr;
    bool use_fake_btc_rpa_when_no_irk_exist;
    bt_bdaddr_t custom_local_addr;
    uint8_t adv_set_id;
    bool fast_advertising;
    bool continue_advertising;
    bool start_bg_advertising;
    bool has_prefer_adv_tx_power;
    bool has_custom_adv_timing;
    bool enable_scan_req_notify;
    int8_t adv_tx_power;
    uint8_t activity_priority;
    uint8_t adv_channel_map;
    uint8_t secondary_adv_max_skip;
    gap_le_phy_t primary_adv_phy;
    gap_phy_opt_prefer_t primary_coded_phy_prefer;
    gap_le_phy_t secondary_adv_phy;
    gap_phy_opt_prefer_t secondary_coded_phy_prefer;
    gap_adv_timing_t adv_timing;
    gap_dt_buf_t adv_data;
    gap_dt_buf_t scan_rsp_data;
    gap_decision_t decision_data;
    uint16_t duration_10ms;
    uint8_t max_ext_adv_evts;
} gap_adv_param_t;

typedef struct gap_pa_sync_establish_t gap_pa_sync_establish_t;
typedef struct gap_pa_sync_terminated_t gap_pa_sync_terminated_t;

typedef union
{
    void *param_ptr;
    gap_scan_started_t *scan_started;
    gap_scan_stopped_t *scan_stopped;
    gap_adv_report_t *adv_report;
    gap_monitored_report_t *adv_monitored_report;
    gap_scan_set_param_t *scan_set_param;
} gap_scan_callback_param_t;

typedef int (*gap_scan_callback_t)(uintptr_t scan, gap_scan_event_t event, gap_scan_callback_param_t param);

typedef struct
{
    // user initiated discovery or connection establishment
    uint16_t fg_scan_interval_slot;             // default 30ms~60ms    LE 1M PHY
    uint16_t fg_scan_window_slot;               // default 30ms         LE 1M PHY
    uint16_t fg_scan_interval_coded_slot;       // default 90ms~180ms   LE Coded PHY
    uint16_t fg_scan_window_coded_slot;         // default 90ms         LE Coded PHY
    uint16_t fg_slow_scan_interval_slot;        // default 30ms~60ms    LE 1M PHY
    uint16_t fg_slow_scan_window_slot;          // default 30ms         LE 1M PHY
    uint16_t fg_slow_scan_interval_coded_slot;  // default 90ms~180ms   LE Coded PHY
    uint16_t fg_slow_scan_window_coded_slot;    // default 90ms         LE Coded PHY
    uint32_t fg_scan_proc_timeout_ms;           // default 30.72s
    // background discovery or connection establishment
    uint16_t bg_scan_interval_slot;             // default 1.28s        LE 1M PHY
    uint16_t bg_scan_window_slot;               // default 11.25ms      LE 1M PHY
    uint16_t bg_scan_interval_coded_slot;       // default 3.84s        LE Coded PHY
    uint16_t bg_scan_window_coded_slot;         // default 33.75ms      LE Coded PHY
    // slow discovery or connection establishment
    uint16_t bg_slow_scan_interval_slot;        // default 2.56s        LE 1M PHY
    uint16_t bg_slow_scan_window_slot;          // default 22.5ms       LE 1M PHY
    uint16_t bg_slow_scan_interval_coded_slot;  // default 7.68s        LE Coded PHY
    uint16_t bg_slow_scan_window_coded_slot;    // default 67.5ms       LE Coded PHY
} gap_scan_timing_t;

typedef struct
{
    bt_addr_type_t own_addr_type;
    /// @see gap_scanning_filter_policy
    uint8_t filter_policy;
    bool active_scan;
    bool filter_duplicated;
    bool slow_scan;
    bool continue_scanning;
    bool has_custom_scan_timing;
    bool dont_auto_start;
    bool legacy;
    uint8_t phys;
    gap_scan_timing_t scan_timing;
    uint16_t duration_10ms; // 0x01 to 0xFFFF * 10ms, 10ms to 655.35s (655350ms)
} gap_scan_param_t;

typedef gap_conn_callback_param_t gap_init_callback_param_t;

typedef int (*gap_init_callback_t)(uintptr_t init, gap_init_event_t event, gap_init_callback_param_t param);

typedef struct
{
    uint16_t min_initial_conn_interval_1_25ms;  // default 30~50ms  LE 1M PHY
    uint16_t max_initial_conn_interval_1_25ms;  // default 30~50ms  LE 1M PHY
    uint16_t min_initial_conn_interval_coded;   // default 90~150ms LE Coded PHY
    uint16_t max_initial_conn_interval_coded;   // default 90~150ms LE Coded PHY
    uint16_t initial_superv_timeout_10ms;       // 100ms to 32s
    uint16_t initial_min_ce_length_slots;       // min len of connection event, 0x00 to 0xFFFF * 0.625ms
    uint16_t initial_max_ce_length_slots;       // max len of connection event, 0x00 to 0xFFFF * 0.625ms
    uint32_t init_proc_timeout_ms;              // default 30.72s, bap 30s
} gap_init_timing_t;

typedef struct
{
    bt_addr_type_t own_addr_type;
    bt_addr_type_t peer_type;
    bt_bdaddr_t peer_addr;
    /// @see gap_initiator_filter_policy
    uint8_t filter_policy;
    bool continue_initiating;
    uint8_t initiating_phys;
    bool has_custom_scan_timing;
    bool has_custom_init_timing;
    gap_scan_timing_t scan_timing; // initiator use scan_timing to do initiating scan
    gap_init_timing_t init_timing; // init_timing is the initial ble connection parameers
} gap_init_param_t;

typedef struct
{
    // Use mask to filter arbitary data
    uint8_t arbitary_mask[GAP_DECISION_DATA_MAX_LEN];
    // Match target pass check
    uint8_t arbitary_target[GAP_DECISION_DATA_MAX_LEN];
} gap_decision_arbitary_check_t;

typedef struct
{
    // Min RSSI in dbm
    int8_t rssi_min_dbm;
    // Max RSSI in dbm
    int8_t rssi_max_dbm;
    // octets 2 - 15 RFU
} gap_decision_rssi_check_t;

typedef struct
{
    // Check mode
    uint8_t check;
    // 0 for Public 1 for random
    bt_addr_type_t addr_type_1;
    // Address 1
    bt_bdaddr_t address_1;
    // 0 for Public 1 for random
    bt_addr_type_t addr_type_2;
    // Address 2
    bt_bdaddr_t address_2;
    // octets 15 RFU
} gap_decision_adva_check_t;

typedef struct
{
    // Min Path Loss in dbm
    uint8_t loss_min_db;
    // Max Path Loss in dbm
    uint8_t loss_max_db;
    // octets 2 - 15 RFU
} gap_decision_passloss_check_t;

typedef struct
{
    // Event type of adv mode @see gap_adv_event_types_bit
    uint8_t event_type;
    // octets 1- 15 RFU
} gap_decision_advmode_check_t;

typedef struct
{
    // Start of group tests
    bool test_grp_start;
    // Test Flags @see gap_decision_instuct_flags
    uint8_t test_flags;
    // Test Field
    uint8_t test_fields;
    // Test_Parameters
    uint8_t test_params[GAP_KEY_LEN];
} gap_decision_test_t;

typedef struct
{
    uint8_t num_subevents; // 0x00 to 0x80
    uint8_t subevent_interval_1_25ms; // 0x06 to 0xFF * 1.25ms (7.5ms to 318.75ms)
    uint8_t response_slot_delay_1_25ms; // 0x00 no response slots, 0xXX 0x01 to 0xFE * 1.25ms (1.25ms to 317.5ms) time between the adv packet in a subevent and the 1st response slot
    uint8_t response_slot_spacing_0_125ms; // 0x00 no response slots, 0xXX 0x02 to 0xFF * 0x125ms (0x25ms to 31.875ms) time between response slots
    uint8_t num_response_slots; // 0x00 no response slots, 0xXX 0x01 to 0xFF num of subevent response slots
} gap_pa_subevent_param_t;

typedef struct
{
    uint8_t subevent; // 0x00 to 0x7F subevent index
    uint8_t response_slot_start; // the first response slot to be used in the subevent
    uint8_t response_slot_count; // num of response slots to be used
    uint8_t subevent_data_len; // 0 to 251
    const uint8_t *subevent_data; // ad type formatted subevent data
} gap_pa_subevent_data_t;

typedef struct gap_pa_sync_establish_t
{
    bt_status_t error_code;
    uint16_t pa_sync_hdl;
    bool is_over_past;
    uint16_t acl_conn_hdl;
    uint16_t service_data;
    uint8_t adv_sid;
    uint8_t adv_addr_type; // 0x00 public 0x01 random 0x02 public identity 0x03 random static identity
    bt_bdaddr_t adv_addr;
    uint8_t adv_phy; // 0x01 le 1m, 0x02 le 2m, 0x03 le coded
    uint16_t pa_interval_1_25ms; // 0x06 to 0xFFFF * 1.25ms (7.5ms to 81.9s)
    uint8_t adv_clock_accuracy; // 0x00 to 0x07 500ppm to 20ppm
    uint8_t num_subevents; // 0x00 no subevents, 0x01 to 0x80 num of subevents
    uint8_t subevent_interval_1_25ms; // 0x00 no subevents, 0x06 to 0xFF * 1.25ms (7.5ms to 318.75ms)
    uint8_t response_slot_delay_1_25ms; // 0x00 no response slots, 0x01 to 0xFE * 1.25ms (1.25ms to 317.6ms)
    uint8_t response_slot_spacing_0_125ms; // 0x00 no response slots, 0x02 to 0xFF * 0.125ms (0.25ms to 31.875ms)
} gap_pa_sync_establish_t;

typedef struct gap_pa_sync_terminated_t
{
    uint16_t pa_sync_hdl;
    uint8_t reason;
} gap_pa_sync_terminated_t;

typedef struct gap_pa_sync_started_t
{
    bt_status_t error_code;
    uint8_t adv_sid;
    uint8_t adv_addr_type; // 0x00 public 0x01 random 0x02 public identity 0x03 random static identity
    bt_bdaddr_t adv_addr;
} gap_pa_sync_started_t;

typedef struct gap_past_param_set_cmpl_t
{
    bt_status_t error_code;
    // PAST param set to which connection
    // GAP_INVALID_CONN_HANDLE means default
    uint16_t connhdl;
    // PAST param mode value
    uint8_t mode;
} gap_past_param_set_cmpl_t;

typedef union
{
    void *param_ptr;
    const gap_pa_sync_establish_t *pa_sync_estb;
    const gap_pa_sync_terminated_t *pa_sync_term;
    const gap_adv_report_t *per_adv_report;
    const gap_big_info_adv_report_t *big_info_report;
    const gap_pa_sync_started_t *pa_sync_started;
    const gap_past_param_set_cmpl_t *past_param_set;
} gap_pa_sync_callback_param_t;

typedef int (*gap_pa_sync_callback_t)(uintptr_t pa_sync_hdl, gap_pa_sync_event_t event, gap_pa_sync_callback_param_t param);

typedef struct
{
    uint8_t options;
    uint8_t adv_set_id;
    bt_addr_type_t adv_addr_type;
    bt_bdaddr_t adv_addr;
    uint16_t skip;
    uint16_t sync_timeout_10ms;
    uint8_t sync_cte_type;
} gap_pa_sync_param_t;

typedef struct
{
    uint8_t response_subevent; // 0x00 to 0x7F identify the subevent of PAwR train to response
    uint8_t response_slot; // 0x00 to 0xFF identify the response slot of the PAwR train
    uint8_t response_data_len; // 0 to 251
    const uint8_t *response_data; // ad type formatted response data
} gap_pa_response_data_t;

typedef struct
{
    uint8_t status;
    uint16_t conn_handle;
    uint8_t role; // 0x00 Central, 0x01 Peripheral
    uint8_t peer_addr_type; // 0x00 public, 0x01 random, 0x02 public ia, 0x03 random ia
    bt_bdaddr_t peer_addr;
    uint8_t local_rpa[GAP_ADDR_LEN]; // only valid own_addr_type 0x02 0x03 and non-zero local IRK, otherwise shall return all zeros
    uint8_t peer_rpa[GAP_ADDR_LEN]; // only valid when peer_addr_type is 0x02 or 0x03, for other peer_addr_type shall set all zeros
    uint16_t conn_interval; // 0x06 to 0x0C80 * 1.25ms, 7.5ms to 4000ms
    uint16_t peripheral_latency; // peripheral latency in num of subrated conn events, 0x00 to 0x01F3 (499)
    uint16_t superv_timeout; // 0x0A to 0x0C80 * 10ms, 100ms to 32s
    uint8_t central_clock_accuracy; // 0x00 500, 0x01 250, 0x02 150, 0x03 100, 0x04 75, 0x05 50, 0x06 30, 0x07 20ppm, only valid on Peripheral, on Central shall be set to 0x00
} __attribute__((packed)) gap_le_switch_link_setup_t;

typedef struct
{
    /// Index of resolving list: Identity Address
    ble_bdaddr_t peer_ia;
    /// Value of resolving list: IRK
    uint8_t peer_irk[GAP_KEY_LEN];
} gap_resolving_item_t;

typedef struct
{
    /// Address resolution enabled
    uint8_t addr_reso_en: 1;
    /// Scan enabled
    uint8_t scanning: 1;
    /// Initiating enabled
    uint8_t initiating: 1;
    /// Current LE ACL count
    uint8_t le_acl_cnt;
    /// Current BT ACL count
    uint8_t bt_acl_cnt;
    /// Current Filter list size
    uint8_t filter_list_size;
    /// Current Resolving list size
    uint8_t resolv_list_size;
    /// Advertising set info
    struct
    {
        /// Advertising enabled
        bool advertising;
        /// Advertising handle
        uint8_t adv_hdl;
        /// Advertising Set ID
        uint8_t adv_sid;
        /// Advertising properties
        uint16_t adv_prop;
    } adv_set_info[GAP_MAX_ADV_ACTIVITY + 1];
} gap_state_info_t;

typedef struct gap_le_channel_map
{
    /// LE Channel bitmap, 37 bits valid
    uint8_t channel_map[5];
} gap_le_chn_map_t;

#ifdef __cplusplus
extern "C" {
#endif

/**
 * FUNCTIONS DECLARATIONS
 *
 *
 */

/**
 * @brief Construct connection bitfield
 *
 * @param[in] con_idx  Connection local index
 *
 * @return uint32_t    Connection bitfield
 */
uint32_t gap_conn_bf(uint8_t con_idx);

/**
 * @brief Construct unreal connection handle
 *
 * @param[in] con_idx  Connection local index
 *
 * @return uint16_t    Connection handle
 */
uint16_t gap_get_conn_hdl(uint8_t con_idx);

/**
 * @brief Get connection handle by identity address
 *
 * @param peer_type address type
 * @param peer_addr address
 * @return uint16_t Connection handle
 */
uint16_t gap_get_connhdl_by_identity_address(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr);

/**
 * @brief gap module init api
 *
 * @param[in] cfg      gap init configurations
 * @param[in] global_callback
 *                     gap global event callbacks
 *
 * @return bt_status_t Return status of gap init
 */
bt_status_t gap_init(const gap_config_t *cfg, gap_global_callback_t global_callback);

/**
 * @brief gap module deinit api
 *
 * @param[in] void
 */
void gap_deinit(void);

/**
 * @brief Get gap configurations
 *
 *
 * @return gap_config_t
 *                    gap configurations
 */
gap_config_t gap_get_config(void);

/**
 * @brief Check gap module stack ready or not for some reason
 *
 *
 * @return bool      Stack is read or not for some reason
 */
bool gap_stack_is_ready(void);

/**
 * @brief Foreach all exist connection with a handler and priv
 *
 * @param[in] func     Iterator handler
 * @param[in] priv     Priv provided by upper
 *
 * @return int         Iterator status when everything is done
 */
int gap_conn_foreach(gap_conn_foreach_func_t func, void *priv);

/**
 * @brief Get current gap connection item count
 *
 *
 * @return uint8_t     Gap connection item count
 */
uint8_t gap_count_ble_connections(void);

/**
 * @brief Get gap module state info
 *
 * @param[in] p_info_get
 *                     Get gap state info
 *
 */
void gap_get_local_state_info(gap_state_info_t *p_info_get);

/**
 * @brief Get gap module used local le name pointer
 *
 * @param[in] len      Gap module used local le name length
 *
 * @return const char* Gap module used local le name pointer
 */
const char *gap_local_le_name(uint8_t *len);

/**
 * @brief Get gap module used bt address in hci
 *
 *
 * @return const bt_bdaddr_t*
 *                     BDAddress pointer
 */
const bt_bdaddr_t *gap_hci_bt_address(void);

/**
 * @brief Get gap module used ble address in hci
 *
 *
 * @return const bt_bdaddr_t*
 *                     BDAddress pointer
 */
const bt_bdaddr_t *gap_hci_le_address(void);

/**
 * @brief Get gap module used public bt address
 *
 *
 * @return const bt_bdaddr_t*
 *                     BDAddress pointer
 */
const bt_bdaddr_t *gap_public_identity_address(void);

/**
 * @brief Get gap module used public ble address
 *
 *
 * @return const bt_bdaddr_t*
 *                     BDAddress pointer
 */
const bt_bdaddr_t *gap_random_identity_address(void);

/**
 * @brief Get local used indentity address according to own type
 *
 * @param[in] own_addr_type
 *                     Own address type used to get different type of address
 *
 * @return ble_bdaddr_t
 *                     ble address
 *
 */
ble_bdaddr_t gap_local_identity_address(bt_addr_type_t own_addr_type);

/**
 * @brief Set controller used public address
 *
 * @param[in] public_addr
 *                     public address
 * @param[in] is_ble   Set ble or bt public address
 *
 * @return bt_status_t Set successfully or failed due to some reason
 */
bt_status_t gap_set_public_address(const bt_bdaddr_t *public_addr, bool is_ble);

/**
 * @brief Set controller used bt public address
 *
 * @param[in] public_addr
 *                     public address
 *
 * @return bt_status_t Set successfully or failed due to some reason
 */
bt_status_t gap_set_bt_public_address(const bt_bdaddr_t *public_addr);

/**
 * @brief Set controller used ble public address
 *
 * @param[in] public_addr
 *                     public address
 *
 * @return bt_status_t Set successfully or failed due to some reason
 */
bt_status_t gap_set_le_public_address(const bt_bdaddr_t *public_addr);

/**
 * @brief Set controller used ble random address
 *
 * @param[in] bdaddr   random address
 *
 * @return bt_status_t Set successfully or failed due to some reason
 */
bt_status_t gap_set_le_random_address(const bt_bdaddr_t *bdaddr);

/**
 * @brief Get connection peer solved address by resolving list
 *
 * @param[in] connhdl  Connection handle
 *
 * @return ble_bdaddr_t
 *                     ble address resolved by resolving list
 */
ble_bdaddr_t gap_get_peer_solved_address(uint16_t connhdl);

/**
 * @brief Set le tx power according to connection handle
 *
 * @param[in] connhdl  Connection handle
 * @param[in] tx_pwr   TX power in dbm
 *
 * @note use this cmd need to synchronize tx gear with controller
 *       could refer to bt_drv_rfconfig.c "bt_drv_rf_sdk_init" which
 *       gears are preset controller will choose the closest gear
 *
 * @return bt_status_t Set successfully or failed due to some reason
 */
bt_status_t gap_set_le_tx_pwr(uint16_t connhdl, int8_t tx_pwr);

/**
 * @brief Get default connection parameters example
 *
 *
 * @return gap_conn_timing_config_t
 *                     Connection parameters structure
 */
gap_conn_timing_config_t gap_default_conn_timing(void);

/**
 * @brief Control directly send error response to peer when gatt perm error occurs
 *
 * @param[in] send_sec_error_rsp
 *                     Directly send err rsp or trigger local auth start
 *
 */
void gap_set_send_sec_error_rsp_directly(uint8_t send_sec_error_rsp);

/**
 * @brief Control directly trigger local auth start or just report to upper when gatt perm error received
 *
 * @param[in] report_sec_error
 *                     Report sec err to upper or trigger local auth start
 *
 */
void gap_set_report_sec_error_directly(uint8_t report_sec_error);

/**
 * @brief Resolve a rpa address
 *
 * @param[in] rpa      RPA that need to be resolved
 * @param[in] resolving_list_len
 *                     The length of resolving list that are used to resolve the @see rpa
 * @param[in] list     Resolving list that are used to resolve the @see rpa
 * @param[in] cmpl     RPA resolved or failed complete event with some record related to list
 * @param[in] priv     Context upper provided and return with @see cmpl
 *
 * @return bt_status_t Resolve start successfully or not for some reason
 */
bt_status_t gap_resolve_rpa(const bt_bdaddr_t *rpa, uint8_t resolving_list_len, const gap_resolving_item_t *list,
                            void (*cmpl)(void *priv, const gap_resolving_item_t *resolved), void *priv);

/**
 * @brief Generate a local host RPA
 *
 * @param[in] key_128_bits  128 bits key
 * @param[in] priv          Context upper provided and return with @see gap_host_rpa_generated_t
 *
 * @return bt_status_t Generate local host RPA successfully or not for some reason
 */
bt_status_t gap_generate_local_host_rpa(const uint8_t *key_128_bits, void *priv);

/**
 * @brief Terminate a connection with some reason
 *
 * @param[in] connhdl  Connection handle
 * @param[in] reason   Terminate reason to peer
 *
 * @return bt_status_t Start termination successfully or not for some reason
 */
bt_status_t gap_terminate_connection(uint16_t connhdl, uint8_t reason);

/**
 * @brief Terminate all ble connections
 *
 *
 * @return bt_status_t Start termination successfully or not for some reason
 */
bt_status_t gap_terminate_all_ble_connection(void);

/**
 * @brief Update connection paramters
 *
 * @param[in] connhdl  Connection handle
 * @param[in] conn_params
 *                     Connection parameters want to update to in request
 *
 * @return bt_status_t Start connection update successfully or not for some reason
 */
bt_status_t gap_update_le_conn_parameters(uint16_t connhdl, const gap_update_params_t *conn_params);

/**
 * @brief Response to a connection update paramters request
 *
 * @param[in] connhdl  Connection handle
 * @param[in] conn_params
 *                     Connection parameters want to update to in rsp
 * @param[in] accept   Accept or not
 *
 * @return bt_status_t Send response successfully or not for some reason
 */
bt_status_t gap_accept_le_conn_parameters(uint16_t connhdl, const gap_accept_params_t *conn_params, bool accept);

/**
 * @brief Set connection subrate default paramters
 *
 * @param[in] subrate_params
 *                     Subrate default paramters
 *
 * @return bt_status_t Set default parameters successfully or not for some reason
 */
bt_status_t gap_set_default_subrate(const gap_subrate_params_t *subrate_params);

/**
 * @brief Update connection subrate paramters
 *
 * @param[in] connhdl  Connection handle
 * @param[in] subrate_params
 *                     Subrate paramters want to update to
 *
 * @return bt_status_t Start subrate parameters update successfully or not for some reason
 */
bt_status_t gap_update_subrate_parameters(uint16_t connhdl, const gap_subrate_params_t *subrate_params);

/**
 * @brief Update frame space parameters
 *
 * @param[in] connhdl  Connection handle
 * @param[in] frame_space
 *                     Frame space parameters want to update to
 *
 * @return bt_status_t Start frame space parameters update successfully or not for some reason
 */
bt_status_t gap_update_frame_space_parameters(uint16_t connhdl, const gap_frame_space_param_t *frame_space);

/**
 * @brief Set default connection rate parameters
 *
 * @param[in] params   Connection rate parameters
 *
 * @return bt_status_t Set default parameters successfully or not for some reason
 */
bt_status_t gap_set_default_rate_parameters(const gap_conn_rate_params_t *params);

/**
 * @brief Update connection rate parameters
 *
 * @param[in] connhdl  Connection handle
 * @param[in] params   Connection rate parameters
 *
 * @return bt_status_t Set connection rate parameters successfully or not for some reason
 */
bt_status_t gap_update_conn_rate_parameters(uint16_t connhdl, const gap_conn_rate_params_t *params);

/**
 * @brief Write le suggested default data length
 *
 * @param[in] max_tx_octets
 *                     Max tx data length in octets host suggested when controller start transmission
 * @param[in] max_tx_time_us
 *                     Max tx data time in us host suggested when controller start transmission
 * @param[in] phys     0x00 ALL GFSK PHYS, 0x01 LE HDT PHY
 *
 * @return bt_status_t Write le suggested default tx data length successfully or not for some reason
 */
bt_status_t gap_write_le_suggested_default_data_length(uint16_t max_tx_octets,
                                                       uint16_t max_tx_time_us, uint8_t phys);

/**
 * @brief Write le tx data length
 *
 * @param[in] connhdl  Connection handle
 * @param[in] max_tx_octets
 *                     Max tx data length in octets host set when controller start transmission
 * @param[in] max_tx_time_us
 *                     Max tx data time in us host set when controller start transmission
 * @param[in] phys     0x00 ALL GFSK PHYS, 0x01 LE HDT PHY
 *
 * @return bt_status_t Write le tx data length successfully or not for some reason
 */
bt_status_t gap_set_le_data_length(uint16_t connhdl, uint16_t max_tx_octets,
                                   uint16_t max_tx_time_us, uint8_t phys);

/**
 * @brief Read current connection used phy value
 *
 * @param[in] connhdl  Connection handle
 *
 * @return bt_status_t Read current used connection phy successfully or not for some reason
 */
bt_status_t gap_read_le_conn_phy(uint16_t connhdl);

/**
 * @brief Set default LE connection phy when connection is established
 *
 * @param[in] tx_phy_bits
 *                     TX phy bits
 * @param[in] rx_phy_bits
 *                     RX phy bits
 *
 * @return bt_status_t Set le default phy successfully or not for some reason
 */
bt_status_t gap_set_le_default_phy(uint8_t tx_phy_bits, uint8_t rx_phy_bits);

/**
 * @brief Set LE connection phy when connection exist
 *
 * @param[in] connhdl  Connection handle
 * @param[in] tx_phy_bits
 *                     TX phy bits
 * @param[in] rx_phy_bits
 *                     RX phy bits
 * @param[in] coded_prefer
 *                     Phy Rates prefer @see gap_phy_opt_prefer_t
 *
 * @return bt_status_t Set le connection phy successfully or not for some reason
 */
bt_status_t gap_set_le_conn_phy(uint16_t connhdl, uint8_t tx_phy_bits, uint8_t rx_phy_bits,
                                uint16_t phy_rate_prefer);

/**
 * @brief Filter out local supported le phy bits
 *
 * @param[in] phy_bits Input phy bits need to be filtered @see gap_phy_bit_t
 *
 * @return uint8_t     Output local supported le phy bits
 */
uint8_t gap_filter_le_local_supported_phy(uint8_t phy_bits);

/**
 * @brief Set HDT parameters for specific connection
 *
 * @param[in] connhdl  Connection handle
 * @param[in] mic_len  MIC length preferred, valid 0x01 and 0x02
 * @param[in] pref_pkt_fmt
 *                     Preferred packet format, @see gap_hdt_pkt_fmt_e
 * @param[in] prf_acl_rates
 *                     Preferred ACL rates bitfield @see gap_phy_rates_bf
 *
 * @return bt_status_t Set HDT connection parameters successfully or not for some reason
 */
bt_status_t gap_set_hdt_default_parameters(gap_mic_len_e mic_len, uint8_t pref_pkt_fmt, uint16_t prf_acl_rates);

/**
 * @brief Set HDT parameters test for specific connection
 *
 * @param[in] connhdl  Connection handle
 * @param[in] mic_length
 *                    MIC length preferred, valid 0x01 and 0x02
 * @param[in] pkt_fmt Packet format supported @see gap_hdt_pkt_fmt_e
 * @param[in] blocks_per_pld
 *                    Blocks per payload, 0 to 16
 * @param[in] tx_rate_bf
 *                    Transsmision rate bit @see gap_phy_rates_bf
 *
 * @return bt_status_t Set HDT connection parameters test successfully or not for some reason
 */
bt_status_t gap_set_hdt_parameters_test(uint16_t connhdl, uint8_t mic_length, gap_hdt_pkt_fmt_e pkt_fmt,
                                        uint8_t blocks_per_pld, uint16_t tx_rate_bf);

/**
 * @brief Set HDT link security params for specific connection
 *
 * @param[in] connhdl  Connection handle
 * @param[in] hdt_mic_length
 *                     @see gap_mic_len_e
 * @param[in] encryption_type
 *                     gap_enc_type_e
 *
 * @return bt_status_t status
 */
bt_status_t gap_set_hdt_security_level(uint16_t connhdl, uint8_t hdt_mic_length, uint8_t encryption_type);

/**
 * @brief Read current connection peer version info
 *
 * @param[in] connhdl  Connection handle
 *
 * @return bt_status_t Read peer version cmd send status
 */
bt_status_t gap_read_remote_version_info(uint16_t connhdl);

/**
 * @brief Send raw value hci cmd
 *
 * @param[in] cmd_opcode
 *                     HCI cmd code with OCF OGF concat
 * @param[in] cmd_len  HCI cmd length only count cmd data payload
 * @param[in] data_little_endian
 *                     HCI cmd data payload in little endian
 * @param[in] cmd_cb   HCI cmd complete or
 * @param[in] priv     Context upper provided and return with cmpl
 *
 * @return bt_status_t Send successfully or failed
 */
bt_status_t gap_send_raw_hci_cmd(uint16_t cmd_opcode, uint16_t cmd_len, const uint8_t *data_little_endian,
                                 hci_cmd_evt_func_t cmd_cb, void *priv);

/**
 * @brief Send raw value hci cmd with extra data
 *
 * @param[in] cmd_opcode
 *                     HCI cmd code with OCF OGF concat
 * @param[in] cmd_len  HCI cmd length only count cmd data payload
 * @param[in] data_le  HCI cmd data payload in little endian
 * @param[in] cmd_cb   HCI cmd complete or
 * @param[in] priv     Context upper provided and return with cmpl
 * @param[in] cont     Continue data that will return with cmp evt
 * @param[in] cmpl     Complete data that will return with cmp evt
 *
 * @return bt_status_t Send raw hci cmd status
 */
bt_status_t gap_send_raw_hci_cmd_extra(uint16_t cmd_opcode, uint16_t cmd_len, const uint8_t *data_le,
                                       hci_cmd_evt_func_t cmd_cb, void *priv, void *cont, void *cmpl);

/**
 * @brief Read le tx power range
 *
 *
 * @return bt_status_t Read le tx power range successfully or not for some reason
 */
bt_status_t gap_read_le_tx_power_range(void);

/**
 * @brief Read legacy adv tx power
 *
 *
 * @return bt_status_t Read legacy adv tx power successfully or not for some reason
 */
bt_status_t gap_read_legacy_adv_tx_power(void);

/**
 * @brief Read adv tx power according to adv handle
 *
 * @param[in] adv_handle
 *                     Adv handle that need to be read tx power
 *
 * @return bt_status_t Read adv tx power successfully or not for some reason
 */
bt_status_t gap_read_le_adv_tx_power(uint8_t adv_handle);

/**
 * @brief Read connection local tx power with specified phy
 *
 * @param[in] connhdl  Connection handle
 * @param[in] phy      Phy value
 *
 * @return bt_status_t Read connection local tx power successfully or not for some reason
 */
bt_status_t gap_read_conn_local_tx_power(uint16_t connhdl, gap_le_detail_phy_t phy);

/**
 * @brief Read connection remote tx power with specified phy
 *
 * @param[in] connhdl  Connection handle
 * @param[in] phy      Phy value
 *
 * @return bt_status_t Read connection remote tx power successfully or not for some reason
 */
bt_status_t gap_read_conn_remote_tx_power(uint16_t connhdl, gap_le_detail_phy_t phy);

/**
 * @brief Control connection tx power report
 *
 * @param[in] connhdl  Connection handle
 * @param[in] local_enable
 *                     Local tx power report enable or disable
 * @param[in] remote_enable
 *                     Reamote tx power report enable or disable
 *
 * @return bt_status_t Control connection tx power report successfully or not for some reason
 */
bt_status_t gap_set_conn_tx_power_report(uint16_t connhdl, bool local_enable, bool remote_enable);

/*
 * Features
 *
*/

/**
 * @brief Gap get local le features that has been read after gap init
 *
 *
 * @return uint32_t    GAP features
 */
uint32_t gap_local_le_features(void);

/**
 * @brief Gap get local le high features that has been read after gap init
 *
 *
 * @return uint32_t    GAP high features
 */
uint32_t gap_local_le_high_features(void);

/**
 * @brief Control le host supported features
 *
 * @param[in] bit_number
 *                     Feature bit number
 * @param[in] enable   Enable or disable
 *
 * @return bt_status_t Control le host feature successfully or not for some reason
 */
bt_status_t gap_set_le_host_feature_support(uint16_t bit_number, bool enable);

/**
 * Security
 *
 */

/**
 * @brief Get gap module used local irk
 *
 *
 * @return const uint8_t*
 *                     IRK value pointer
 */
const uint8_t *gap_get_local_irk(void);

/**
 * @brief Set gap module used local irk
 *
 * @param[in] p_irk    IRK value pointer
 *
 */
void gap_set_local_irk(const uint8_t *p_irk);

/**
 * @brief Get gap module used local csrk
 *
 *
 * @return const uint8_t*
 *                     CSRK pointer
 */
const uint8_t *gap_get_local_csrk(void);

/**
 * @brief Set gap module used local csrk
 *
 * @param[in] p_csrk   CSRK value pointer
 *
 */
void gap_set_local_csrk(const uint8_t *p_csrk);

/**
 * @brief Set bredr connection security info
 *
 * @param[in] connhdl  BREDR connection handle
 * @param[in] link_key BREDR connection linkkey
 * @param[in] key_type BREDR connection linkkey type
 *
 * @return bt_status_t Update security info status
 */
bt_status_t gap_bredr_security_info_update(uint16_t connhdl, const uint8_t *link_key, uint8_t key_type);

/**
 * @brief Set ble connection security info
 *
 * @param[in] connhdl  BLE connection handle
 * @param[in] sec_info BLE security info
 *
 * @return bt_status_t Update security info status
 */
bt_status_t gap_ble_security_info_update(uint16_t connhdl, const gap_bond_data_t *sec_info);

/**
 * @brief Set connection security level
 *
 * @param[in] connhdl  Connection handle
 * @param[in] sec_level
 *                     Security level requirements for this link
 *
 * @return bt_status_t Set Security level status
 */
bt_status_t gap_set_security_level(uint16_t connhdl, gap_link_sec_level_t sec_level);

/**
 * @brief Set connection Data sign level
 *
 * @param[in] connhdl  Connection handle
 * @param[in] data_sign_level
 *                     Data sign level requirements for this link
 *
 * @return bt_status_t Set Data sign level status
 */
bt_status_t gap_set_data_sign_security(uint16_t connhdl, gap_data_sign_level_t data_sign_level);

/**
 * @brief Set connection transient encryption level
 *
 * @param[in] connhdl  Connection handle
 * @param[in] transinet_enc_level
 *                     Transient encryption level requirements for this link
 *
 * @return bt_status_t Set transient encryption level status
 */
bt_status_t gap_set_transient_enc_level(uint16_t connhdl, gap_transient_sec_level_t transinet_enc_level);

/**
 * @brief Set connection key strength
 *
 * @param[in] connhdl  Connection handle
 * @param[in] key_size Key size requirements for this connection
 *
 * @return bt_status_t Set connection key strength status
 */
bt_status_t gap_set_key_strength(uint16_t connhdl, uint8_t key_size);

/**
 * @brief Set connection accepted smp pairing method
 *
 * @param[in] connhdl  Connection handle
 * @param[in] accept_method
 *                     @see gap_sec_accept_method_t
 *
 * @return bt_status_t Set connection accepted smp pairing method status
 */
bt_status_t gap_set_accepted_pairing_method(uint16_t connhdl, uint8_t accept_method);

/**
 * @brief Start block att tx rx by secure reason
 *
 * @param[in] connhdl  Connection handle
 * @param[in] att_tx   Block att tx data
 * @param[in] att_rx   Block att rx data
 *
 * @return bt_status_t Block att tx rx status
 */
bt_status_t gap_block_att_tx_rx_by_secure(uint16_t connhdl, bool att_tx, bool att_rx);

/**
 * @brief Start unblock att tx rx by secure reason
 *
 * @param[in] connhdl  Connection handle
 * @param[in] att_tx   Unblock att tx
 * @param[in] att_rx   Unblock att rx
 *
 * @return bt_status_t Unblock att tx rx status
 */
bt_status_t gap_unblock_att_tx_rx_by_secure(uint16_t connhdl, bool att_tx, bool att_rx);

/**
 * @brief Send a response to mtu exchange request
 *
 * @param[in] connhdl  Connection handle
 * @param[in] pref_mtu_size
 *                     Preferred MTU size
 *
 * @return bt_status_t Send mtu exechange response out status
 */
bt_status_t gap_send_mtu_exchange_rsp(uint16_t connhdl, uint16_t pref_mtu_size);

/**
 * @brief Send pairing request and fill smp pairing request
 *
 * @param[in] connhdl  Connection handle
 * @param[in] p_req    @see smp_requirements_t
 *
 * @return bt_status_t Send smp pairing request successfully or not for some reason
 */
bt_status_t gap_send_pairing_request(uint16_t connhdl, const smp_requirements_t *p_req);

/**
 * @brief Send scurity request and fill auth request value
 *
 * @param[in] connhdl  Connection handle
 * @param[in] auth_req @see SMP_AUTH_BONDING_MASK around
 *
 * @return bt_status_t Send smp pairing request successfully or not for some reason
 */
bt_status_t gap_send_security_request(uint16_t connhdl, uint8_t auth_req);

/**
 * @brief Enable connection encryption using enc data and ltk in central role
 *
 * @param[in] connhdl  Connection handle
 * @param[in] p_enc_data
 *                     @see gap_ltk_enc_info_t
 * @param[in] p_ltk    LTK used for connection encryption
 *
 * @return bt_status_t Enable connection encryption successfully or not for some reason
 */
bt_status_t gap_start_enable_encryption(uint16_t connhdl, const gap_ltk_enc_info_t *p_enc_data, const uint8_t *p_ltk);

/**
 * @brief Read encryption key schedule debug mode @see gap_eks_debug_mode_e
 *
 * @return bt_status_t Read encryption key schedule successfully or not for some reason
 */
bt_status_t gap_read_enc_key_schedule_debug_mode(void);

/**
 * @brief Write encryption key schedule debug mode
 *
 * @param[in] debug_mode
 *                     @see gap_eks_debug_mode_e
 *
 * @return bt_status_t Write encryption key schedule successfully or not for some reason
 */
bt_status_t gap_write_enc_key_schedule_debug_mode(uint8_t debug_mode);

/**
 * @brief Set passkey entry method when start smp
 *
 * @param[in] connhdl  Connection handle
 * @param[in] passkey_entry
 *                     Use passkey entry smp method or not for some reason
 *
 * @return bt_status_t Set passkey entry method status
 */
bt_status_t gap_set_use_passkey_entry_method(uint16_t connhdl, bool passkey_entry);

/**
 * @brief Control aes encrypt using controller or host
 *
 * @param[in] enable   Enable using host or disable using controller
 *
 * @return bt_status_t Control aes encrypt usage status
 */
bt_status_t gap_use_aes_encrypt_by_host_enable(bool enable);

/**
 * @brief Control using random identity address
 *
 * @param[in] enable   Enable using random identity address
 *
 * @return bt_status_t Control using random identity address status
 */
bt_status_t gap_use_random_identity_address_enable(bool enable);

/**
 * @brief Upper confirm numeric compare or not for some reason confirm
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer address type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] user_confirmed
 *                     Upper confirmed or not for some reason
 *
 * @return bt_status_t Input upper nc confirm status
 */
bt_status_t gap_input_numeric_confirm(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr, bool user_confirmed);

/**
 * @brief Input host generated public key
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] pubkey   Public key value
 * @param[in] len      Length of Public key value
 *
 * @return bt_status_t Input host generated public key status
 */
bt_status_t gap_input_host_generated_pubkey(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr,
                                            const uint8_t *pubkey, uint8_t len);

/**
 * @brief Input host generated dhkey
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer address type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] dhkey    DHKey value
 * @param[in] len      Length of DHKey value
 *
 * @return bt_status_t Input host generated dhkey status
 */
bt_status_t gap_input_host_generated_dhkey(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr,
                                           const uint8_t *dhkey, uint8_t len);

/**
 * @brief Upper reply to ltk request
 *
 * @param[in] connhdl  Connection handle
 * @param[in] negative_reply
 *                     Negative or positive reply to ltk request
 * @param[in] p_key_reply
 *                     The key used for positive reply,which type of key @see key_type
 * @param[in] key_type Key type @see gap_enc_key_type_e
 *
 * @return bt_status_t Reply to ltk request status
 */
bt_status_t gap_reply_peer_ltk_request(uint16_t connhdl, bool negative_reply, const uint8_t *p_key_reply, uint8_t key_type);

/**
 * @brief Upper reply to pairing request
 *
 * @param[in] connhdl  Connection handle
 * @param[in] require  SMP pairing requirements
 * @param[in] err_code Pairing failed reason if not accept pairing request, zero means accept with no error
 *
 * @return bt_status_t Reply to pairing request status
 */
bt_status_t gap_reply_peer_pairing_request(uint16_t connhdl, const smp_requirements_t *require, smp_error_code_t err_code);

/**
 * @brief Upper synchronous reply the ID Key and Signature Key info request
 *
 * @param[in] connhdl  Connection handle
 * @param[in] ia       IA info
 * @param[in] irk      IRK info
 * @param[in] csrk     CSRK info
 *
 * @return bt_status_t Reply to ID Key info request status
 */
bt_status_t gap_reply_pairing_keys_request(uint16_t connhdl, const ble_bdaddr_t *ia, const uint8_t *irk, const uint8_t *csrk);

/**
 * @brief Upper input 6 digit passkey value
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer address type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] passkey  Passkey value only 6 digit value valid
 *
 * @return bt_status_t Reply to 6 digit passkey request status
 */
bt_status_t gap_input_6_digit_passkey(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr, uint32_t passkey);

/**
 * @brief Upper input Legacy TermKey value from oob
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer address type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] tk       TermKey
 *
 * @return bt_status_t Reply to TK request status
 */
bt_status_t gap_input_oob_legacy_tk(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr, const uint8_t *tk);

/**
 * @brief Upper input local used auth data from oob
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer address type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] data     OOB auth data local used
 *
 * @return bt_status_t Reply to local used oob auth data request status
 */
bt_status_t gap_input_local_oob_auth_data(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr,
                                          const gap_smp_oob_auth_data_t *data);

/**
 * @brief Upper input peer used auth data from oob
 *
 * @param[in] peer_type_or_connhdl
 *                     Peer address type or connection handle
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] data     OOB auth data peer used
 *
 * @return bt_status_t Reply to peer used oob auth data request status
 */
bt_status_t gap_input_peer_oob_auth_data(uint16_t peer_type_or_connhdl, const bt_bdaddr_t *peer_addr,
                                         const gap_smp_oob_auth_data_t *data);

/**
 * Data types for AdvData, ScanRsp, ACAD, OOB, EIR
 *
 */

/**
 * @brief Start using key material value to encrypt some data and callback with func
 *
 * @param[in] key      Key used to start encryption
 * @param[in] data     Data used to be encrypted
 * @param[in] len      Data length used to be encrypted
 * @param[in] func     A func callback when encryption is completed
 * @param[in] priv     Context upper provided and return with func
 *
 * @return bool        Start encryption successfully or not for some reason
 */
bool gap_dt_start_encrypt_data(const gap_key_material_t *key, const uint8_t *data, uint16_t len,
                               gap_dt_encrypt_callback_t func, void *priv);

/**
 * @brief Start using key material value to decrypt some data and callback with func
 *
 * @param[in] key      Key used to start decryption
 * @param[in] p        Data used to be encrypted
 * @param[in] func     A func callback when decryption is completed
 * @param[in] priv     Context upper provided and return with func
 *
 * @return bool        Start decryption successfully or not for some reason
 */
bool gap_dt_start_decrypt_data(const gap_key_material_t *key, const gap_enc_data_t *p, gap_key_callback_t func,
                               void *priv);

/**
 * @brief Check and parse data in length-type-value with specific length and return with parsed
 *
 * @param[in] p_data_ltv
 *                     Data in ltv structure
 * @param[in] ltv_data_length
 *                     Length of data in ltv
 * @param[in] parsed   Parsed result
 *
 * @return bt_status_t Parsed successfully or failed
 */
bt_status_t gap_dt_parse_ltv_data_types(const uint8_t *p_data_ltv, uint8_t ltv_data_length, gap_dt_parsed_t *parsed);

/**
 * @brief Add specified data type and data and formated in ltv structure to buf
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] type     Source data type @see GAP_DT_FLAGS
 * @param[in] data     Source data
 * @param[in] len      Length of source data
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_dt_add_data_type(gap_dt_buf_t *buf, uint8_t type, const uint8_t *data, uint16_t len);

/**
 * @brief Add raw data in ltv structure format to buf with no extra operation
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] data     Source data in ltv format
 * @param[in] len      Length of source data in ltv format
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_dt_add_raw_data(gap_dt_buf_t *buf, const uint8_t *data, uint16_t len);

/**
 * @brief A demonstration code to add the ad flag field of adv @see GAP_DT_FLAGS
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] discoverable
 *                     Discoverable bit @see GAP_FLAGS_LE_GENERAL_DISCOVERABLE_MODE
 * @param[in] simu_bredr_support
 *                     @see GAP_FLAGS_SIMU_LE_BREDR_TO_SAME_DEVICE
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_dt_add_flags(gap_dt_buf_t *buf, uint8_t discoverable, bool simu_bredr_support);

/**
 * @brief A demonstration code to add the local name field of adv @see GAP_DT_SHORT_LOCAL_NAME
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] use_legacy_pdu
 *                     Check whether adv data is much longer to add this name string
 * @param[in] cust_le_name
 *                     Custom specified name string
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_dt_add_local_le_name(gap_dt_buf_t *buf, bool use_legacy_pdu, const char *cust_le_name);

/**
 * @brief A demonstration code to add the tx power field of adv @see GAP_DT_TX_POWER_LEVEL
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] tx_power_level
 *                     TX power level
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_dt_add_tx_power(gap_dt_buf_t *buf, uint8_t tx_power_level);

/**
 * @brief A demonstration code to add the 16 bits service data field of adv @see GAP_DT_SERVICE_DATA_16BIT_UUID
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] service_uuid
 *                     The service uuid that service data belong to
 * @param[in] data     Service data
 * @param[in] len      Length of service data
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_dt_add_service_data(gap_dt_buf_t *buf, uint16_t service_uuid, const uint8_t *data, uint8_t len);

/**
 * @brief A demonstration code to add the service 16 bits uuid list field of adv @see GAP_DT_SRVC_UUID_16_CMPL_LIST
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] uuid     16 bits uuid list
 * @param[in] count    List size of 16 bits uuid list
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_set_le_service_16_uuid(gap_dt_buf_t *buf, const uint16_t *uuid, uint16_t count);

/**
 * @brief A demonstration code to add the service 128 bits uuid list field of adv @see GAP_DT_SRVC_UUID_128_CMPL_LIST
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] uuid_le  128 bits uuid in little endian list
 * @param[in] count    List size of 128 bits uuid in little endian list
 *
 * @return bool        Add to buf successfully or not for some reason, failed with invalid param or OOM
 */
bool gap_set_le_service_128_uuid(gap_dt_buf_t *buf, const gap_uuid_128_t *uuid_le, uint16_t count);

/**
 * @brief Check whether the buf is empty
 *
 * @param[in] buf      Buf to check
 *
 * @return bool        Empty or not for some reason
 */
bool gap_dt_buf_is_empty(const gap_dt_buf_t *buf);

/**
 * @brief Get the complete data of buf at the beginning
 *
 * @param[in] buf      Buf to get total buf pointer
 *
 * @return const uint8_t*
 *                     The complete data pointer of buf at the beginning
 */
const uint8_t *gap_dt_buf_data(const gap_dt_buf_t *buf);

/**
 * @brief Get the length of complete data of buf
 *
 * @param[in] buf      Buf to get total buf length
 *
 * @return uint16_t    The length of complete data of buf
 */
uint16_t gap_dt_buf_len(const gap_dt_buf_t *buf);

/**
 * @brief Clear all data that hasbeen added to the buf
 *
 * @param[in] buf      Buf all data has been added into
 *
 */
void gap_dt_buf_clear(gap_dt_buf_t *buf);

/**
 * @brief Find the data start of specified data type in buf
 *
 * @param[in] buf      Destination buf to be added
 * @param[in] ad_type  Data type first priority matched
 * @param[in] ad_type_2
 *                     Data type second priority matched
 *
 * @return const gap_dt_head_t*
 *                     Data start head that has been matched
 */
const gap_dt_head_t *gap_dt_buf_find_type(const gap_dt_buf_t *buf, uint8_t ad_type, uint8_t ad_type_2);

/**
 * Filter Accept List
 *
 */

/**
 * @brief Add filter accept list item
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 *
 * @return bt_status_t Add item status
 */
bt_status_t gap_filter_list_add(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr);

/**
 * @brief Add filter accept list items for which user
 *
 * @param[in] user     Filter accept list used for which user
 * @param[in] addr_list
 *                     Filter accept list used address list
 * @param[in] count    The list size of filter accept list used address list
 *
 * @return bt_status_t Add user item status
 */
bt_status_t gap_filter_list_add_user_item(uint8_t user, const ble_bdaddr_t *addr_list, uint16_t count);

/**
 * @brief Add 0xFF type filter accept list item, means that devices sending anonymous advertisements can be accept
 *
 *
 * @return bt_status_t Add anonymous item status
 */
bt_status_t gap_filter_list_add_anonymous(void);

/**
 * @brief Remove filter accept list item
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 *
 * @return bt_status_t Remove item status
 */
bt_status_t gap_filter_list_remove(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr);

/**
 * @brief Remove all items belonged to which user
 *
 * @param[in] user     Filter accept list used for which user
 *
 * @return bt_status_t Remove all items belonged to user status
 */
bt_status_t gap_filter_list_remove_user_item(uint8_t user);

/**
 * @brief Remove anonymous filter accept list item
 *
 *
 * @return bt_status_t Remove anonymous filter accept list item status
 */
bt_status_t gap_filter_list_remove_anonymous(void);

/**
 * @brief Remove filter accept list item by index
 *
 * @param[in] index    Filter accept list item index
 *
 * @return bt_status_t Remove filter accept list item by index status
 */
bt_status_t gap_filter_list_remove_by_index(uint32_t index);

/**
 * @brief Clear all filter accept list items
 *
 *
 * @return bt_status_t Clear all filter accept list items successfully or not for some reason
 */
bt_status_t gap_filter_list_clear(void);

/**
 * @brief Set items in raw device structures format
 *
 * @param[in] items    Items in raw device structures format
 * @param[in] count    Number of items
 *
 * @return bt_status_t Set items status
 */
bt_status_t gap_filter_list_set_devices(const gap_filter_item_t *items, uint16_t count);

/**
 * @brief Check is there any items belonged to which user
 *
 * @param[in] user     Filter accept list used for which user
 *
 * @return bool        Exist or not for some reason
 */
bool gap_filter_list_user_item_exist(uint8_t user);

/**
 * @brief Get current filter list items number
 *
 *
 * @return uint8_t     The number of items added
 */
uint8_t gap_filter_list_curr_size(void);

/**
 * @brief Get current filter accept list max size
 *
 *
 * @return uint8_t     Size of max filter accept list size
 */
uint8_t gap_filter_list_max_size(void);

/**
 * Resolving List
 *
 */

/**
 * @brief Add device to resolving list, set device mode if it is device privacy mode
 *        and disable address resolution if enabled and restore after add list complete
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] peer_irk Peer device ITK
 * @param[in] device_privacy_mode
 *                     Use device privacy mode
 * @param[in] check_addr_reso_switch
 *                     Check address resolution state and auto disable and enable control
 *                     Now leave it as false, we can stop all related adv no matter addr reso
 *
 * @return bt_status_t Add device to resolving list status
 */
bt_status_t gap_resolving_list_add(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr, const uint8_t *peer_irk,
                                   bool device_privacy_mode, bool check_addr_reso_switch);

/**
 * @brief Add device to resolving list, set device mode if it is device privacy mode
 *        and disable address resolution if enabled and restore if needed after add list complete
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] peer_irk Peer device ITK
 * @param[in] local_irk
 *                     Local used IRK
 * @param[in] device_privacy_mode
 *                     Use device privacy mode
 * @param[in] check_addr_reso_switch
 *                     Check address resolution state and auto disable and enable control
 *                     Now leave it as false, we can stop all related adv no matter addr reso
 *
 * @return bt_status_t Add device to resolving list status
 */
bt_status_t gap_resolving_list_add_item(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr, const uint8_t *peer_irk,
                                        const uint8_t *local_irk, bool device_privacy_mode, bool check_addr_reso_switch);

/**
 * @brief Remove device from resolving list and disable address resolution if enabled
 *        and restore if needed after add list complete
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] check_addr_reso_switch
 *                     Check address resolution state and auto disable and enable control
 *                     Now leave it as false, we can stop all related adv no matter addr reso
 *
 * @return bt_status_t Remove device from resolving list status
 */
bt_status_t gap_resolving_list_remove(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr,
                                      bool check_addr_reso_switch);

/**
 * @brief Control address resolution in controller (Do not turn it on/off unless necessary after off/on)
 *
 * @param[in] enable   Enable or disable
 *
 * @return bt_status_t Enable or disable address resolution in controller status
 */
bt_status_t gap_address_resolution_enable(bool enable);

/**
 * @brief Clear all resolving list items
 *
 * @param[in] check_addr_reso_switch
 *                     Check address resolution state and auto disable and enable control
 *                     Now leave it as false, we can stop all related adv no matter addr reso
 *
 * @return bt_status_t Clear all resolving list items status
 */
bt_status_t gap_resolving_list_clear(bool check_addr_reso_switch);

/**
 * @brief Set resolving list item device to network privacy mode
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] auto_disable_reso_first
 *                     Disable address resolution first if needed
 *                     Now leave it as false, we can stop all related adv no matter addr reso
 * @param[in] set_addr_reso_enable
 *                     Set address resolution enable after all things done
 *
 * @return bt_status_t Set device network privacy mode status
 */
bt_status_t gap_set_network_privacy_mode(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr,
                                         bool auto_disable_reso_first, bool set_addr_reso_enable);

/**
 * @brief Set resolving list item device to device privacy mode
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] auto_disable_reso_first
 *                     Disable address resolution first if needed
 *                     Now leave it as false, we can stop all related adv no matter addr reso
 * @param[in] set_addr_reso_enable
 *                     Set address resolution enable after all things done
 *
 * @return bt_status_t Set device privacy mode status
 */
bt_status_t gap_set_device_privacy_mode(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr,
                                        bool auto_disable_reso_first, bool set_addr_reso_enable);

/**
 * @brief Set all devices network privacy mode in resolving list
 *
 *
 * @return bt_status_t Set all devices network privacy mode status
 */
bt_status_t gap_set_all_network_privacy_mode(void);

/**
 * @brief Set all devices device privacy mode in resolving list
 *
 *
 * @return bt_status_t Set all devices device privacy mode status
 */
bt_status_t gap_set_all_device_privacy_mode(void);

/**
 * @brief Read connection peer used rpa
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] cmd_cb   Read complete and callback using cmd_cb
 * @param[in] priv     Context upper provided and return with cmd_cb
 *
 * @return bt_status_t Read peer rpa cmd send successfully or not for some reason
 */
bt_status_t gap_read_peer_rpa(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr, hci_cmd_evt_func_t cmd_cb,
                              void *priv);

/**
 * @brief Read local adv used rpa when using resolving list item to generate with locak IRK
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] cmd_cb   Read complete and callback using cmd_cb
 * @param[in] priv     Context upper provided and return with cmd_cb
 *
 * @return bt_status_t Read local rpa cmd send successfully or not for some reason
 */
bt_status_t gap_read_local_rpa(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr, hci_cmd_evt_func_t cmd_cb,
                               void *priv);

/**
 * @brief Set local used RPA renew timeout
 *
 * @param[in] timeout_sec
 *                     Local used RPA renew timer timeout in seconds
 *
 * @return bt_status_t Set RPA renew timeout status
 */
bt_status_t gap_set_rpa_timeout(uint16_t timeout_sec);

/**
 * @brief Get address resolution enable state
 *
 *
 * @return bool        Enabled or disabled
 */
bool gap_address_reso_is_enabled(void);

/**
 * @brief Check whether to refresh adv after address reso is enabled
 *        Sometime we use this to check and avoid extra adv enable operation from upper
 *
 *
 * @return bool        Address resolution control is under process and need to refresh after all thing done
 */
bool gap_is_refresh_adv_after_addr_reso_enable(void);

/**
 * @brief Get current resolving list items number
 *
 *
 * @return uint8_t     Current resolving list items number
 */
uint8_t gap_resolving_list_curr_size(void);

/**
 * @brief Get max resolving list items size
 *
 *
 * @return uint8_t     Max resolving list items size
 */
uint8_t gap_resolving_list_max_size(void);

/**
 * Monitored Advertisers
 *
 *
 */
/**
 * @brief Add a monitored advertiser to list
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 * @param[in] low_rssi_timeout_s
 *                     Timeout report when advertiser's rssi is under rssi_threshold_low_dbm
 * @param[in] rssi_threshold_low_dbm
 *                     Low threshold RSSI in dbm, device's rssi is lower than it monitored
 * @param[in] rssi_threshold_high_dbm
 *                     High threshold RSSI in dbm, device's rssi is higher than it monitored
 *
 * @return bt_status_t Add monitored advertiser into list status
 */
bt_status_t gap_adv_monitored_list_add(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr,
                                       uint8_t low_rssi_timeout_s,
                                       int8_t rssi_threshold_low_dbm, int8_t rssi_threshold_high_dbm);

/**
 * @brief Remove a monitored advertiser from list
 *
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 *
 * @return bt_status_t Remove a monitored advertiser from list successfully or not for some reason
 */
bt_status_t gap_adv_monitored_list_remove(bt_addr_type_t peer_type, const bt_bdaddr_t *peer_addr);

/**
 * @brief Clear all monitored advertisers in list
 *
 *
 * @return bt_status_t Clear all successfully or not for some reason
 */
bt_status_t gap_adv_monitored_list_clear_all(void);

/**
 * @brief Control monitoring advertisers in list
 *
 * @param[in] enable   Enable or disable monitoring
 *
 * @return bt_status_t Control status
 */
bt_status_t gap_enable_monitoring_advertisers(bool enable);

/**
 * @brief Get current monitored advertisers list size
 *
 *
 * @return uint8_t     Current monitored advertisers list size
 */
uint8_t gap_adv_monitored_list_curr_size(void);

/**
 * @brief Get max monitored advertisers list size
 *
 *
 * @return uint8_t     Max monitored advertisers list size
 */
uint8_t gap_adv_monitored_list_max_size(void);

/**
 * BLE Advertising
 *
 */

/**
 * @brief Set adv parameters and return with allocated adv hdl
 *
 * @param[in] param    Adv parameters
 * @param[in] cb       Adv callabck when adv and connection event is generated and report with
 *
 * @return uint8_t     Adv hdl allocated
 */
uint8_t gap_create_advertising_set(const gap_adv_param_t *param, gap_adv_callback_t cb);

/**
 * @brief Set specified adv hdl adv's parameters
 *
 * @param[in] adv_handle
 *                      Adv hdl specified which adv set to operate
 * @param[in] param     Adv parameters
 * @param[in] cb        Adv callabck when adv and connection event is generated and report with
 *
 ** @return bt_status_t Set adv parameters successfully or not for some reason
 */
bt_status_t gap_set_advertising(uint8_t adv_handle, const gap_adv_param_t *param, gap_adv_callback_t cb);

/**
 * @brief Update specified adv hdl adv's parameters
 *
 * @param[in] adv_handle
 *                      Adv hdl specified which adv set to operate
 * @param[in] param     Adv parameters
 * @param[in] cb        Adv callabck when adv and connection event is generated and report with
 *
 ** @return bt_status_t Refresh adv parameters successfully or not for some reason
 */
bt_status_t gap_refresh_advertising(uint8_t adv_handle, const gap_adv_param_t *param, gap_adv_callback_t cb);

/**
 * @brief Get specified adv's adv_sid value
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 *
 * @return uint8_t     adv sid if adv is exist or @see GAP_INVALID_ADV_SET_ID
 */
uint8_t gap_adv_get_adv_set_id(uint8_t adv_handle);

/**
 * @brief Set specified adv's random address if we use host specified random address
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] random   Random BDAddress
 *
 * @return bt_status_t Set adv ramdon address successfully or not for some reason
 */
bt_status_t gap_set_adv_random_address(uint8_t adv_handle, const bt_bdaddr_t *random);

/**
 * @brief Set adv data unchanged but adv DID is changed to update air pdu data
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 *
 * @return bt_status_t Set adv data unchanged status
 */
bt_status_t gap_set_adv_data_unchanged(uint8_t adv_handle); // unchanged data, just update the Advertising DID

/**
 * @brief Set specified adv hdl adv's complete advertising data
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] data     Advertising data in complete provided
 * @param[in] len      Length of advertising data
 *
 * @return bt_status_t Set adv data status
 */
bt_status_t gap_set_adv_data(uint8_t adv_handle, const uint8_t *data, uint16_t len);

/**
 * @brief Set specified adv hdl adv's complete scan response data
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] data     Scan response data in complete provided
 * @param[in] len      Length of scan response data
 *
 * @return bt_status_t Set scan rsp data status
 */
bt_status_t gap_set_scan_rsp_data(uint8_t adv_handle, const uint8_t *data, uint16_t len);

/**
 * @brief Set specified adv hdl adv's advertising data using data operation
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] op       Data operation
 * @param[in] data     Advertising data
 * @param[in] len      Length of advertising data
 *
 * @return bt_status_t Set adv data with op status
 */
bt_status_t gap_set_ext_adv_data(uint8_t adv_handle, gap_adv_data_op_t op, const uint8_t *data, uint16_t len);

/**
 * @brief Set specified adv hdl adv's scan response data using data operation
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] op       Data operation
 * @param[in] data     Scan response data
 * @param[in] len      Length of scan response data
 *
 * @return bt_status_t Set scan rsp data with op status
 */
bt_status_t gap_set_ext_scan_rsp_data(uint8_t adv_handle, gap_adv_data_op_t op, const uint8_t *data, uint16_t len);

/**
 * @brief Enable advertising
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] duration_10ms
 *                     Adv last duration in 10 ms
 * @param[in] max_ext_adv_events
 *                     Max advertising event number to sent out before duration is expired
 *
 * @return bt_status_t Enable adv successfully or not for some reason
 */
bt_status_t gap_set_ext_adv_enable(uint8_t adv_handle, uint16_t duration_10ms, uint8_t max_ext_adv_events);

/**
 * @brief Set ext adv decision data in decision PDU
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] resolvable_tag_present
 *                     Resolvable tag present in decision data or other data present
 * @param[in] arbitary_data
 *                     Resolvable tag or other data
 * @param[in] arbitary_data_len
 *                     Resolvable tag in 6 octets or other data length
 *
 * @return bt_status_t Set adv decision data successfully or not for some reason
 */
bt_status_t gap_set_ext_adv_decision_data(uint8_t adv_handle, bool resolvable_tag_present,
                                          const uint8_t *arbitary_data, uint16_t arbitary_data_len);

/**
 * @brief Enable advertising @see gap_set_ext_adv_enable
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] duration_10ms
 *                     Adv last duration in 10 ms
 * @param[in] max_ext_adv_evts
 *                     Max advertising event number to sent out before duration is expired
 *
 * @return bt_status_t Enable adv successfully or not for some reason
 */
bt_status_t gap_enable_advertising(uint8_t adv_handle, uint16_t duration_10ms, uint8_t max_ext_adv_evts);

/**
 * @brief Disable advertising and remove adv set is needed
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] remove_adv_set
 *                     whether it is necessary to remove adv set
 * @param[in] who      Disable by who
 *
 * @return bt_status_t Disable adv successfully or not for some reason
 */
bt_status_t gap_disable_advertising(uint8_t adv_handle, bool remove_adv_set, gap_who_disable_adv_t who);

/**
 * @brief Set flag to update adv's rpa when adv data or scan rsp data changed
 *
 * @param[in] adv_handle
 *                     Adv hdl specified which adv set to operate
 * @param[in] adv_data_change
 *                     Advertising data when changed update rpa
 * @param[in] scan_rsp_change
 *                     Scan response data when changed update rpa
 *
 * @return bt_status_t Set rpa update flag successfully or not for some reason
 */
bt_status_t gap_update_advertising_rpa_when(uint8_t adv_handle, bool adv_data_change, bool scan_rsp_change);

/**
 * @brief Get default advertising timing example
 *
 *
 * @return gap_adv_timing_t
 *                     Advertising timing
 */
gap_adv_timing_t gap_default_adv_timing(void);

/**
 * BLE Scanning
 *
 */

/**
 * @brief Start or set scanning with specified parameters and event callback
 *
 * @param[in] param    Scanning parameters with auto start option
 * @param[in] cb       Event callbacks
 *
 * @return bt_status_t Start scanning successfully or not for some reason
 */
bt_status_t gap_start_scanning(const gap_scan_param_t *param, gap_scan_callback_t cb);

/**
 * @brief Start or set 'bg' scanning with specified parameters and event callback
 *
 * @param[in] param    Scanning parameters with auto start option
 * @param[in] cb       Event callbacks
 *
 * @return bt_status_t Start scanning successfully or not for some reason
 */
bt_status_t gap_start_background_scanning(const gap_scan_param_t *param, gap_scan_callback_t cb);

/**
 * @brief Set scanning with specified parameters and event callback
 *
 * @param[in] param    Scanning parameters
 * @param[in] cb       Event callbacks
 *
 * @return bt_status_t Start scanning successfully or not for some reason
 */
bt_status_t gap_set_scanning_parameters(const gap_scan_param_t *param, gap_scan_callback_t cb);

/**
 * @brief Enable scanning with filter policy, duration in ms and period in ms
 *
 * @param[in] filter_duplicates
 *                     Filter duplicated advertising pdu
 * @param[in] duration_10ms
 *                     Scanning last duration in every period in ms
 *                     If duration_10ms == 0, scan is last until upper disable it
 * @param[in] period_1_28s
 *                     Scanning period in ms, should be period_1_28s * 1280 >= duration_10ms * 10
 *                     Ignored when duration_10ms == 0
 *
 * @return bt_status_t Set scanning enable successfully or not for some reason
 */
bt_status_t gap_set_ext_scan_enable(gap_dup_filter_op_t filter_duplicates, uint16_t duration_10ms, uint16_t period_1_28s);

/**
 * @brief Enable scanning with filter policy, duration in ms
 *
 * @param[in] filter_duplicates
 *                       Filter duplicated advertising pdu
 * @param[in] duration_10ms
 *                       Scanning is expired when duration in 10 ms is arrived
 *
 * @return bt_status_t Enable an durations_10ms scanning last successfully or not for some reason
 */
bt_status_t gap_enable_scanning(bool filter_duplicates, uint16_t duration_10ms);

/**
 * @brief Disable scanning
 *
 *
 * @return bt_status_t Disable scanning successfully or not for some reason
 */
bt_status_t gap_disable_scanning(void);

/**
 * @brief Get default scannning timing example
 *
 *
 * @return gap_scan_timing_t
 *                       Default scanning timing
 */
gap_scan_timing_t gap_default_scan_timing(void);

/**
 * BLE Initiating
 *
 */
/**
 * @brief Start initiating using specified parameters and event callback
 *
 * @param[in] param    Initiating parameters
 * @param[in] cb       Event callback
 *
 * @return bt_status_t Start initiating successfully or not for some reason
 */
bt_status_t gap_start_initiating(const gap_init_param_t *param, gap_init_callback_t cb);

/**
 * @brief Start extended initiating using specified parameters and event callback
 *
 * @param[in] param    Initiating parameters
 * @param[in] peer_is_lea
 *                     If peer_is_lea == true, will trigger SMP pairing after connection established
 * @param[in] cb       Event callback
 *
 * @return bt_status_t Start initiating successfully or not for some reason
 */
bt_status_t gap_start_ext_initiating(const gap_init_param_t *param, bool peer_is_lea, gap_init_callback_t cb);

/**
 * @brief Cancel an initiating
 *
 *
 * @return bt_status_t Cancel an initiating successfully or not for some reason
 */
bt_status_t gap_cancel_initiating(void);

/**
 * @brief Cancel all pending initiating and cancel initiating pending in controller
 *
 * @param[in] also_cancel_curr_initiating
 *                     Cancel initiating pending in controller
 *
 * @return bt_status_t Cancel all pending initiating successfully or not for some reason
 */
bt_status_t gap_cancel_all_pend_initiating(bool also_cancel_curr_initiating);

/**
 * @brief Get default initiating timing example
 *
 *
 * @return gap_init_timing_t
 *                     Default initiating timing
 */
gap_init_timing_t gap_default_init_timing(void);

/**
 * Set Decision Instructions
 *
 *
 */
/**
 * @brief Set decision instructions tests to start decision test and report event
 *
 * @param[in] num_tests
 *                     Number of decision instructions tests
 * @param[in] tests    Decision instructions tests
 *
 * @return bt_status_t Set decision instructions tests successfully or not for some reason
 */
bt_status_t gap_set_decision_instructions(uint8_t num_tests, const gap_decision_test_t *tests);

/**
 * PA Source - Advertiser
 *
 */

/**
 * @brief Set periodic advertising parameters
 *
 * @param[in] adv_handle
 *                     PA related advertising handle
 * @param[in] pa_interval_1_25ms
 *                     PA interval in 1.25ms
 * @param[in] include_tx_power
 *                     Include TX power in pdu
 * @param[in] param    PA parameters
 *
 * @return bt_status_t Set PA parameters successfully or not for some reason
 */
bt_status_t gap_set_pa_parameters(uint8_t adv_handle, uint16_t pa_interval_1_25ms, bool include_tx_power,
                                  const gap_pa_subevent_param_t *param);

/**
 * @brief Set periodic advertising data
 *
 * @param[in] adv_handle
 *                     PA related advertising handle
 * @param[in] op       PA data with operation
 * @param[in] pa_data  PA data
 * @param[in] data_len Length of pa data
 *
 * @return bt_status_t Set PA data with op successfully or not for some reason
 */
bt_status_t gap_set_pa_data(uint8_t adv_handle, gap_adv_data_op_t op, const uint8_t *pa_data, uint16_t data_len);

/**
 * @brief Control periodic advertising enable state
 *
 * @param[in] adv_handle
 *                     PA related advertising handle
 * @param[in] enable   Enable or disable
 * @param[in] include_adi_field
 *                     Enable PA with ADI included
 *
 * @return bt_status_t Control periodic advertising successfully or not for some reason
 */
bt_status_t gap_set_pa_enable(uint8_t adv_handle, bool enable, bool include_adi_field);

/**
 * @brief Set periodic advertising subevent data
 *
 * @param[in] adv_handle
 *                     PA related advertising handle
 * @param[in] num_subevents_with_data
 *                     Number of PA subevent with data
 * @param[in] data     Every subevent data for num_subevents_with_data subevent
 *
 * @return bt_status_t Set periodic advertising subevent data successfully or not for some reason
 */
bt_status_t gap_set_pa_subevent_data(uint8_t adv_handle, uint8_t num_subevents_with_data,
                                     const gap_pa_subevent_data_t *data);

/**
 * @brief Start periodic advertising with response initiating
 *
 * @param[in] adv_handle
 *                     PA related advertising handle
 * @param[in] subevent Specified subevent
 * @param[in] peer_type
 *                     Peer address type
 * @param[in] peer_addr
 *                     Peer BDAddress
 *
 * @return bt_status_t Start PAwR initiating success
 */
bt_status_t gap_advertiser_start_pawr_initiating(uint8_t adv_handle, uint8_t subevent, bt_addr_type_t peer_type,
                                                 const bt_bdaddr_t *peer_addr);

/**
 * PA Sink - Self Create Sync
 *
 */
/**
 * @brief Add PA train to pa list
 *
 * @param[in] adv_addr_type
 *                     PA related address type
 * @param[in] adv_addr PA related BDAddress
 * @param[in] adv_set_id
 *                     PA related adv set ID
 *
 * @return bt_status_t Add PA train to pa list successfully or not
 */
bt_status_t gap_pa_list_add(bt_addr_type_t adv_addr_type, const bt_bdaddr_t *adv_addr, uint8_t adv_set_id);

/**
 * @brief Remove PA train from pa list
 *
 * @param[in] adv_addr_type
 *                     PA related address type
 * @param[in] adv_addr PA related BDAddress
 * @param[in] adv_set_id
 *                     PA related adv set ID
 *
 * @return bt_status_t Remove PA train from pa list successfully or not for some reason
 */
bt_status_t gap_pa_list_remove(bt_addr_type_t adv_addr_type, const bt_bdaddr_t *adv_addr, uint8_t adv_set_id);

/**
 * @brief Clear all PA train from list
 *
 *
 * @return bt_status_t Clear all successfully or not for some reason
 */
bt_status_t gap_pa_list_clear(void);

/**
 * @brief Get PA train list max size
 *
 *
 * @return uint8_t     Max pa list size
 */
uint8_t gap_pa_list_max_size(void);

/**
 * @brief Create PA sync with parameters and event callback
 *
 * @param[in] p_param  PA create sync parameters
 * @param[in] p_cb     Event callback
 *
 * @return bt_status_t PA create sync status
 */
bt_status_t gap_pa_create_sync(const gap_pa_sync_param_t *p_param, const gap_pa_sync_callback_t p_cb);

/**
 * @brief Cancel PA create sync
 *
 *
 * @return bt_status_t Cancel PA create sync send successfully or not for some reason
 */
bt_status_t gap_pa_create_sync_cancel(void);

/**
 * @brief Terminate PA sync
 *
 * @param[in] pa_sync_hdl
 *                     PA sync handle from PA sync established event or PAST
 *
 * @return bt_status_t Terminate PA sync send successfully or not for some reason
 */
bt_status_t gap_pa_terminate_sync(uint16_t pa_sync_hdl);

/**
 * @brief Control PA related event report policy
 *
 * @param[in] pa_sync_hdl
 *                     PA sync handle from PA sync established event or PAST
 * @param[in] enable   Enable or disable data report
 * @param[in] filter_duplicated
 *                     Filter Duplicated enable or disable
 *
 * @return bt_status_t Control PA receive status
 */
bt_status_t gap_set_pa_receive_enable(uint16_t pa_sync_hdl, bool enable, bool filter_duplicated);

/**
 * @brief Set PAwR train subevent to sync with
 *
 * @param[in] pa_sync_hdl
 *                     PA sync handle from PA sync established event or PAST
 * @param[in] include_tx_power
 *                     TX power included
 * @param[in] num_subevents_to_sync
 *                     Number of subevents to sync with
 * @param[in] subevent Subevents to sync with
 *
 * @return bt_status_t Set PAwR train subevent to sync with status
 */
bt_status_t gap_set_pa_sync_subevent(uint16_t pa_sync_hdl, bool include_tx_power, uint8_t num_subevents_to_sync,
                                     const uint8_t *subevent);

/**
 * @brief Set PA response data for subevent specified
 *
 * @param[in] pa_sync_hdl
 *                     PA sync handle from PA sync established event or PAST
 * @param[in] pa_event_counter
 *                     PA event counter
 * @param[in] subevent Subevent specified
 * @param[in] data     PA response data
 *
 * @return bt_status_t Set PA response data successfully or not for some reason
 */
bt_status_t gap_set_pa_response_data(uint16_t pa_sync_hdl, uint16_t pa_event_counter, uint8_t subevent,
                                     const gap_pa_response_data_t *data);

/**
 * PA Sink - Sync from PAST
 *
 */

/**
 * @brief Start PA sync transfer to specified connection local index
 *
 * @param[in] con_idx  Connection local index
 * @param[in] service_data
 *                     Service data from local to peer with PAST event report
 * @param[in] pa_sync_hdl
 *                     PAST operate on PA sync handle
 *
 * @return bt_status_t Start PAST successfully or not for some reason
 */
bt_status_t gap_pa_sync_transfer(uint8_t con_idx, uint16_t service_data, uint16_t pa_sync_hdl);

/**
 * @brief Start PA sync transfer to specified connection local index with local PA related adv set handle
 *
 * @param[in] con_idx  Connection local index
 * @param[in] service_data
 *                     Service data from local to peer with PAST event report
 * @param[in] adv_handle
 *                     Local PA related adv set handle
 *
 * @return bt_status_t Start PAST successfully or not for some reason
 */
bt_status_t gap_pa_set_info_transfer(uint8_t con_idx, uint16_t service_data, uint8_t adv_handle);

/**
 * @brief Register PAST event received event and PA event callback
 *
 * @param[in] p_cb     PA event callback
 *
 * @return bt_status_t Register successfully or not for some reason
 */
bt_status_t gap_register_past_received_callback(const gap_pa_sync_callback_t p_cb);

/**
 * @brief Set PAST paramterser when received PAST event for specified connection
 *
 * @param[in] con_idx  Connection local index
 * @param[in] mode     PAST mode
 * @param[in] skip     Number of consecutive periodic advertising packets
 *                     that the receiver may skip
 * @param[in] sync_to_10ms
 *                     Maximum permitted time between successful receives in 10ms
 * @param[in] cte_type Whether to only synchronize to periodic advertising
 *                     with certain types of Constant Tone Extension
 *
 * @return bt_status_t Set PAST receive parameters status
 */
bt_status_t gap_set_past_parameters(uint8_t con_idx, uint8_t mode, uint16_t skip, uint16_t sync_to_10ms,
                                    uint8_t cte_type);

/**
 * @brief Set default PAST paramterser when received PAST event
 *
 * @param[in] mode     PAST mode
 * @param[in] skip     Number of consecutive periodic advertising packets
 *                     that the receiver may skip
 * @param[in] sync_to_10ms
 *                     Maximum permitted time between successful receives in 10ms
 * @param[in] cte_type Whether to only synchronize to periodic advertising
 *                     with certain types of Constant Tone Extension
 *
 * @return bt_status_t Set default PAST receive parameters status
 */
bt_status_t gap_set_default_past_parameters(uint8_t mode, uint16_t skip, uint16_t sync_to_10ms, uint8_t cte_type);

/**
 * @brief Set LE Host Channel Classification (Channel 0 ~ Channel 36).
 *
 * @param[in] channel_map
 *                     5-octet LE channel classification bitmap. @see gap_le_chn_map_t
 *                     Bit value '1' indicates the channel is unkown, '0' is bad.
 *
 * @return bt_status_t Set LE Host Channel Classification status
 */
bt_status_t gap_set_host_channel_classification(gap_le_chn_map_t chn_map);

/**
 * LE seemless
 *
 *
 */

/**
 * @brief Get gap procedure pending state
 *
 * @param[in] connhdl  Connection handle
 *
 * @return bool        Pending or not for some reason
 */
bool gap_is_any_procedure_pending(uint16_t connhdl);

/**
 * @brief LE seemless switch link setup complete api to allocated hci connection
 *
 * @param[in] p        Connection setup paramters @see gap_le_switch_link_setup_t
 * @param[in] own_addr_type
 *                     Own address type
 * @param[in] own_addr Own address
 * @param[in] cb       Connection event callback
 *
 * @return bt_status_t Setup connection successfully or not for some reason
 */
bt_status_t gap_le_switch_link_setup_complete(const gap_le_switch_link_setup_t *p,
                                              bt_addr_type_t own_addr_type, const bt_bdaddr_t *own_addr,
                                              gap_adv_callback_t cb);

/**
 * @brief LE seemless switch context save for gap module
 *
 * @param[in] connhdl  Connection handle
 * @param[in] buf      Destination buf for context save
 * @param[in] buf_len  Destination buf left length for context save
 *
 * @return uint32      Used length for context save done
 */
uint32_t gap_save_ctx(uint16_t connhdl, uint8_t *buf, uint32_t buf_len);

/**
 * @brief LE seemless switch context restore for gap module
 *
 * @param[in] connhdl  Connection handle
 * @param[in] buf      Source buf start for context restore
 * @param[in] buf_len  Source buf left length for context restore
 *
 * @return uint32      Used length for context restore done
 */
uint32_t gap_restore_ctx(uint16_t connhdl, uint8_t *buf, uint32_t buf_len);

#ifdef __cplusplus
}
#endif
#endif /* __BT_GAP_SERVICE_H__ */
