/***************************************************************************
 *
 * Copyright (c) 2015-2026 BES Technic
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
#ifndef __CHANNEL_SOUNDING_TYPES_H__
#define __CHANNEL_SOUNDING_TYPES_H__

#include "bt_common_define.h"
#include "bt_stack_status.h"


#ifdef __cplusplus
extern "C" {
#endif


typedef struct lv_item
{
    uint16_t len;
    uint8_t *p_val;
} lv_item_t;

typedef struct ltv_item
{
    uint16_t len;
    uint8_t type;
    uint8_t *p_val;
} ltv_item_t;

#define LV_ITEM_GEN(_len, _pval)            { .len = (_len), .p_val = (uint8_t *)(_pval) }

#define LV_ITEM_TYPE_UNKNOWN                (0xFF)
#define LTV_ITEM_GEN(_len, _type, _pval)    { .len = (_len), .type = (_type), .p_val = (uint8_t *)(_pval)}

#define CS_BYTE_BIT_NUM         (8)

#define CS_STEP_MODE_TYPE_NUM   (4)

#define CS_INVALID_CONN_HDL     (0xFFFF)
#define CS_IUT_TEST_CONN_HDL    (0x0FFF)    // connection handle used for cs test

#define CS_MAX_CONFIG_NUM       (4)
#define CS_MAX_CONFIG_ID        (CS_MAX_CONFIG_NUM - 1)
#define CS_INVALID_CONFIG_ID    (0xFF)

#define CS_MAX_ANTENNA_PATH_NUM (4)

#define CS_INVALID_SLOT_ID      (0xFF)
#define CS_MAX_CONN_SLOT_NUM    (BLE_CONNECTION_MAX)


enum cs_gap_evt
{
    /// Indicate that CS is connected
    CS_GAP_EVT_LE_ENCRYPTED,
    CS_GAP_EVT_LE_UNENCRYPTED,
    CS_GAP_EVT_LE_DISCONNECTED,
};


 /* >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> Channel Sounding Support Capability >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> */

typedef union cs_roles_supp
{
    uint8_t mask;
    struct {
        uint8_t initiator_supp : 1; // bit-0
        uint8_t reflector_supp : 1; // bit-1
    } bit_field;
} cs_roles_supp_t;

typedef union cs_modes_supp
{
    uint8_t mask;
    struct {
        uint8_t mode3_supp : 1; // bit-0
    } bit_field;
} cs_modes_supp_t;

typedef union cs_rtt_capability
{
    uint8_t mask;
    struct {
        uint8_t aa_only_n : 1; // bit-0. If set to 1, then the value reflected in the RTT_AA_Only_N field refers to the 10 ns time-of-flight precision requirement. Otherwise, the RTT_AA_Only_N field refers to the 150 ns time-of-flight precision requirement. If the RTT_AA_Only_N field is set to 0, then the bit shall be ignored.
        uint8_t sounding_n : 1; // bit-1. If set to 1, then the value reflected in the RTT_Sounding_N field refers to the 10 ns time-of-flight precision requirement. Otherwise, the RTT_Sounding_N field refers to the 150 ns time-of-flight precision requirement. If the RTT_Sounding_N field is set to 0, then the bit shall be ignored.
        uint8_t random_sequence_n : 1; // bit-2. If set to 1, then the value reflected in the RTT_Random_Sequence_N field refers to the 10 ns time-of-flight precision requirement. Otherwise, the RTT_Random_Sequence_N field refers to the 150 ns time-of-flight precision requirement. If the RTT_Random_Sequence_N field is set to 0, then the bit shall be ignored.
    } bit_field;
} cs_rtt_capability_t;

typedef union cs_nadm_capability
{
    uint16_t mask;
    struct {
        uint16_t phase_based_nadm : 1; // bit-0. Support for Phase-based Normalized Attack Detector Metric when a CS_SYNC with sounding sequence is received.
        uint16_t amplitude_based_nadm : 1; // bit-1. Support for Amplitude-based Normalized Attack Detector Metric when a CS_SYNC with sounding sequence is received.
    } bit_field;
} cs_nadm_capability_t;

typedef union cs_sync_phys_supp
{
    uint8_t mask;
    struct {
        uint8_t le_2m_phy : 1; // bit-9
        uint8_t le_2m_2bt_phy : 1; // bit-1
    } bit_field;
} cs_sync_phys_supp_t;

typedef union cs_subfeatures_supp
{
    uint16_t mask;
    struct {
        uint16_t reflector_mode_0_fae_0 : 1; // CS with a Frequency Actuation Error of zero relative to mode-0 transmissions in the reflector role.
        uint16_t csa_3c : 1; // CS Channel Selection Algorithm #3c
        uint16_t rtt_ss_pbr : 1; // CS phase-based ranging from an RTT sounding sequence
    } bit_field;
} cs_subfeatures_supp_t;

typedef union cs_t_ip_times_supp
{
    uint16_t mask;
    struct {
        uint16_t t_10_us : 1; // bit-0
        uint16_t t_20_us : 1; // bit-1
        uint16_t t_30_us : 1; // bit-2
        uint16_t t_40_us : 1; // bit-3
        uint16_t t_50_us : 1; // bit-4
        uint16_t t_60_us : 1; // bit-5
        uint16_t t_80_us : 1; // bit-6
    } bit_field;
} cs_t_ip_times_supp_t;

typedef union cs_t_fcs_times_supp
{
    uint16_t mask;
    struct {
        uint16_t t_15_us : 1; // bit-0
        uint16_t t_20_us : 1; // bit-1
        uint16_t t_30_us : 1; // bit-2
        uint16_t t_40_us : 1; // bit-3
        uint16_t t_50_us : 1; // bit-4
        uint16_t t_60_us : 1; // bit-5
        uint16_t t_80_us : 1; // bit-6
        uint16_t t_100_us : 1; // bit-7
        uint16_t t_120_us : 1; // bit-8
    } bit_field;
} cs_t_fcs_times_supp_t;

typedef union cs_t_pm_times_supp
{
    uint16_t mask;
    struct {
        uint16_t t_10_us : 1; // bit-0
        uint16_t t_20_us : 1; // bit-1
    } bit_field;
} cs_t_pm_time_supp_t;

typedef union cs_tx_snr_capability
{
    uint8_t mask;
    struct {
        uint8_t tx_snr_18_db : 1; // bit-0
        uint8_t tx_snr_21_db : 1; // bit-1
        uint8_t tx_snr_24_db : 1; // bit-2
        uint8_t tx_snr_27_db : 1; // bit-3
        uint8_t tx_snr_30_db : 1; // bit-4
    } bit_field;
} cs_tx_snr_capability_t;

typedef struct cs_supp_capas
{
    uint8_t num_config_supp; // 0x01~0x04. Number of CS configurations supported per connection
    uint16_t max_cnsv_proc_supp; // 0x0000: Support for both a fixed number of consecutive CS procedures and for an indefinite number of CS procedures until termination; 0x0001 to 0xFFFF: Maximum number of consecutive CS procedures supported.
    uint8_t num_antennas_supp; // 0x01~0x04. Number of antennae supported.
    uint8_t max_antenna_paths_supp; // 0x01~0x04. Maximum number of antenna paths supported.
    cs_roles_supp_t roles_supp;
    cs_modes_supp_t modes_supp;
    cs_rtt_capability_t rtt_capability;
    uint8_t rtt_aa_only_n; // 0x00: RTT AA-only not supported; 0x01~0xFF: Number of CS_SYNC exchanges needed to satisfy the precision requirements.
    uint8_t rtt_sounding_n; // 0x00: RTT Sounding not supported; 0x01~0xFF: Number of CS_SYNC exchanges needed to satisfy the precision requirements.
    uint8_t rtt_random_payload_n; // 0x00: RTT Random Sequence not supported; 0x01~0xFF: Number of CS_SYNC exchanges needed to satisfy the precision requirements.
    cs_nadm_capability_t nadm_sounding_capability;
    cs_nadm_capability_t nadm_random_capability;
    cs_sync_phys_supp_t cs_sync_phys_supp;
    cs_subfeatures_supp_t subfeatures_supp;
    cs_t_ip_times_supp_t t_ip1_times_supp;
    cs_t_ip_times_supp_t t_ip2_times_supp;
    cs_t_fcs_times_supp_t t_fcs_times_supp;
    cs_t_pm_time_supp_t t_pm_times_supp;
    uint8_t t_sw_time_supp; // 0x00, 0x01, 0x02, 0x04, or 0x0A. Time in microseconds for the antenna switch period of the CS tones.
    cs_tx_snr_capability_t tx_snr_capability;
} cs_supp_capas_t;
/* <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< Channel Sounding Support Capability <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< */


/* ====== ====== ====== ====== ====== ====== ****** ****** ****** ****** ****** ****** ====== ====== ====== ====== ====== ======  */


#define CS_ROLE_INITIATOR_MASK  CO_BIT_MASK(0)
#define CS_ROLE_REFLECTOR_MASK  CO_BIT_MASK(1)

typedef enum cs_sync_antenna_selection
{
    CS_SYNC_ANTENNA_SELECTION_1                 = 0x01,
    CS_SYNC_ANTENNA_SELECTION_2,
    CS_SYNC_ANTENNA_SELECTION_3,
    CS_SYNC_ANTENNA_SELECTION_4,
    CS_SYNC_ANTENNA_SELECTION_ALL               = 0xFE, /** Antennas to be used, in repetive order from 0x01 to 0x04, for CS_SYNC packets by the local controller */
    CS_SYNC_ANTENNA_SELECTION_NO_RECOMMENDATION = 0xFF, /** Host does not have a CS sync antenna selection recommendation */
} cs_sync_antenna_selection_t;

typedef struct cs_default_settings
{
    uint8_t role_enable;
    uint8_t cs_sync_antenna_selection;
    uint8_t max_tx_power;
} cs_default_settings_t;

#define CS_CHANNEL_NUM          (72)
typedef struct cs_fae_table
{
    uint8_t fae_table[CS_CHANNEL_NUM];
} cs_fae_table_t;


/* ====== ====== ====== ====== ====== ====== ****** ****** ****** ****** ****** ****** ====== ====== ====== ====== ====== ======  */


/* >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> Channel Sounding Procedure Configuration >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> */

typedef enum cs_config_context
{
    CS_CONFIG_CONTEXT_LOCAL_ONLY = 0x00, // write CS configuration in local controller only
    CS_CONFIG_CONTEXT_BOTH_SIDES = 0x01, // write CS configuration in both local and remote controller using Channel Sounding Configuration procedure
} cs_config_context_t;

typedef enum cs_step_mode
{
    CS_STEP_MODE_0 = 0x00,
    CS_STEP_MODE_1 = 0x01,
    CS_STEP_MODE_2 = 0x02,
    CS_STEP_MODE_3 = 0x03,
    CS_STEP_MODE_UNUSED = 0xFF, // only meaningful for sub_mode_type
} cs_step_mode_t;

typedef enum cs_role
{
    CS_ROLE_INITIATOR = 0x00,
    CS_ROLE_REFLECTOR = 0x01,
} cs_role_t;

typedef enum cs_rtt_type
{
    CS_RTT_TYPE_AA_ONLY = 0x00, // RTT Access Address Only
    CS_RTT_TYPE_32_SS = 0x01, // RTT with 32-bit Sounding Sequence
    CS_RTT_TYPE_96_SS = 0x02, // RTT with 96-bit Sounding Sequence
    CS_RTT_TYPE_32_RS = 0x03, // RTT with 32-bit Random Sequence
    CS_RTT_TYPE_64_RS = 0x04, // RTT with 64-bit Random Sequence
    CS_RTT_TYPE_96_RS = 0x05, // RTT with 96-bit Random Sequence
    CS_RTT_TYPE_128_RS = 0x06, // RTT with 128-bit Random Sequence
} cs_rtt_type_t;

typedef enum cs_sync_phy
{
    CS_SYNC_PHY_LE_1M = 0x01,
    CS_SYNC_PHY_LE_2M = 0x02,
    CS_SYNC_PHY_LE_2M_BT = 0x03,
} cs_sync_phy_t;

#define CS_CHANNEL_MAP_BIT_NUM  (80)
#define CS_CHANNEL_MAP_SIZE     (10) // CS_CHANNEL_MAP_BIT_NUM / CS_BYTE_BIT_NUM

typedef struct cs_channel_map
{
    uint8_t map[CS_CHANNEL_MAP_SIZE];
} cs_channel_map_t;

typedef enum cs_channel_selection
{
    CS_CHANNEL_SELECTION_ALGORITHM_3B = 0x00,
    CS_CHANNEL_SELECTION_ALGORITHM_3C = 0x01,
} cs_channel_selection_type_t;

typedef enum cs_ch3c_shape
{
    CS_CH3C_HAT_SHAPE = 0x00, // Use Hat shape for user-specified channel sequence.
    CS_CH3C_X_SHAPE = 0x01, // Use X shape for user-specified channel sequence.
} cs_ch3c_shape_t;

typedef struct cs_config
{
    uint8_t main_mode_type; /** `cs_step_mode_t`. */
    uint8_t sub_mode_type; /** `cs_step_mode_t`. */
    uint8_t min_main_mode_steps; // Minimum number of CS main mode steps to be executed before a submode step is executed. Range: 0x02~0xFF.
    uint8_t max_main_mode_steps; // Maximum number of CS main mode steps to be executed before a submode step is executed. Range: 0x02~0xFF.
    uint8_t main_mode_repetition; // Number of main mode steps taken from the end of the last CS subevent to be repeated at the beginning of the current CS subevent directly after the last mode-0 step of that event. Range: 0x00~0x03.
    uint8_t mode_0_steps; // Number of CS mode-0 steps to be included at the beginning of each CS subevent. Range: 0x01~0x03.
    uint8_t role; /** `cs_role_t`. */
    uint8_t rtt_type; /** `cs_rtt_type_t`. */
    uint8_t cs_sync_phy; /** `cs_sync_phy_t`. */
    uint8_t channel_map[CS_CHANNEL_MAP_SIZE];
    uint8_t channel_map_repetition; // The number of times the Channel_Map field will be cycled through for non-mode-0 steps within a CS procedure. Range: 0x01~0xFF.
    uint8_t channel_selection_type; /** `cs_channel_selection_type_t`. Channel Selection Algorithm used for non-mode-0 CS steps. */
    uint8_t ch3c_shape; /** `cs_ch3c_shape_t`. Shape that will be used for user-specified channel sequence for Channel Selection Algorithm #3c. */
    uint8_t ch3c_jump; // Number of channels skipped in each rising and falling sequence. Range: 0x02~0x08.
} cs_config_t;

typedef struct cs_t_times
{
    uint8_t t_ip1_time;
    uint8_t t_ip2_time;
    uint8_t t_fcs_time;
    uint8_t t_pm_time;
} cs_t_times_t;

typedef enum cs_config_action
{
    CS_CONFIG_ACTION_REMOVED = 0x00,
    CS_CONFIG_ACTION_CREATED = 0x01,
} cs_config_action_t;
/* <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< Channel Sounding Procedure Configuration <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< */


/* ====== ====== ====== ====== ====== ====== ****** ****** ****** ****** ****** ****** ====== ====== ====== ====== ====== ======  */


/* >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> Channel Sounding Procedure Parameters >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> */

typedef enum cs_proc_state
{
    CS_PROCEDURE_STATE_DISABLED = 0x00,
    CS_PROCEDURE_STATE_ENABLED  = 0x01,
} cs_proc_state_t;

typedef enum cs_set_proc_phy
{
    CS_SET_PROC_PHY_LE_1M = 0x01,
    CS_SET_PROC_PHY_LE_2M = 0x02,
    CS_SET_PROC_PHY_LE_CODED_S8 = 0x03,
    CS_SET_PROC_PHY_LE_CODED_S2 = 0x04,
} cs_set_proc_phy_t;

typedef union cs_preferred_peer_antenna
{
    uint8_t mask;
    struct {
        uint8_t order_1st : 1; // bit-0
        uint8_t order_2nd : 1; // bit-1
        uint8_t order_3rd : 1; // bit-2
        uint8_t order_4th : 1; // bit-3
    } bit_field;
} cs_preferred_peer_antenna_t;

typedef enum cs_snr_control
{
    CS_SNR_CONTROL_18dB = 0x00, // SNR control adjustment of 18 dB.
    CS_SNR_CONTROL_21dB = 0x01, // SNR control adjustment of 21 dB.
    CS_SNR_CONTROL_24dB = 0x02, // SNR control adjustment of 24 dB.
    CS_SNR_CONTROL_27dB = 0x03, // SNR control adjustment of 27 dB.
    CS_SNR_CONTROL_30dB = 0x04, // SNR control adjustment of 30 dB.
    CS_SNR_CONTROL_NOT_USE = 0xFF, // SNR control is not to be applied.
} cs_snr_control_t;

typedef struct cs_params_settings
{
    uint16_t max_proc_len; // Maximum duration for each CS procedure. `Ranging`: 0x0001 to 0xFFFF. `Time` = N x 0.625 ms. `Time ranging`: 0.625 ms to 40.959375 s
    uint16_t min_proc_interval; // Minimum number of connection events between consecutive CS procedures. `Range`: 0x0001 to 0xFFFF
    uint16_t max_proc_interval; // Maximum number of connection events between consecutive CS procedures. `Range`: 0x0001 to 0xFFFF
    uint16_t max_proc_count; // `0x0000`: CS procedures to continue until disabled. `CS_PROC_COUNT_CONTINUE_UNTIL_DISABLED`; `0xXXXX`:  Maximum number of CS procedures to be scheduled
    uint32_t min_subevent_len; // Minimum suggested duration for each CS subevent in microseconds. `Range`: 1250 μs to 4 s, i.e. 0x000004E2 ~ 0x003D0900
    uint32_t max_subevent_len; // Maximum suggested duration for each CS subevent in microseconds. `Range`: 1250 μs to 4 s, i.e. 0x000004E2 ~ 0x003D0900
    uint8_t tone_antenna_config_selection; // Antenna Configuration Index. `Range`: 0x00 ~ 0x07.
    uint8_t phy; // `cs_set_proc_phy_t`. `0xXX`: Transmit power delta, in signed dB, to indicate the recommended difference between the remote device’s power level for the CS tones and RTT packets and the existing power level for the PHY indicated by the PHY parameter. `0x80`:  Host does not have a recommendation for transmit power delta. `CS_PROC_TX_POWER_DELTA_NO_RECOMMENDATION`
    uint8_t tx_power_delta; // the recommended difference between the remote device’s power level for the CS tones and CS_SYNC packets
    uint8_t preferred_peer_antenna; /** Preferred peer-ordered antenna elements to be used by the remote device for the antenna configuration denoted by the Tone_Antenna_Config_Selection parameter. The number of bits set in this field shall be greater than or equal to the number of antenna elements denoted by the Tone_Antenna_Config_Selection parameter. */
    uint8_t snr_control_initiator; // `cs_snr_control_t`. SNR control adjustment for the CS_SYNC transmissions of the initiator
    uint8_t snr_control_reflector; // `cs_snr_control_t`. SNR control adjustment for the CS_SYNC transmissions of the reflector
} cs_params_settings_t; /** Parameters used to configure procedure. */

typedef struct cs_proc_params
{
    uint8_t config_id;
    uint8_t state; /** 0x00: CS procedures are disabled. 0x01: CS procedures are enabled. Other fields shall be ignored if CS Procedure is disabled. */
    uint8_t tone_antenna_config_selection; /** 0x00 ~ 0x07: Antenna Configuration Index. */
    uint8_t selected_tx_power; /** -127 ~ 20: Transmit power level used for CS procedure. 0x7F: Transmit power level is unavailable. */
    uint32_t subevent_len; /** 1250 us ~ 4 s: Duration for each CS subevent in microseconds. */
    uint8_t subevents_per_evt; /** 0x01~0x20: Number of CS subevents anchored off the same ACL connection event. */
    uint16_t subevent_interval; /** Units: 0.625 ms. Time between consecutive CS subevents anchored off the same ACL connection event. */
    uint16_t event_interval; /** Number of ACL connection events between consecutive CS event anchor point. */
    uint16_t proc_interval; /** Number of ACL connection events between consecutive CS procedure anchor point. */
    uint16_t proc_count; /** 0x0001 ~ 0xFFFF: Maximum duration for each CS procedure. 0x00: CS procedures to continue until disabled. */
    uint16_t max_proc_len; /** Maximum duration for each CS procedure. Time: N * 0.625 ms. Time range: 0.625 ms ~ 40.959375 s. */
} cs_proc_params_t; /** Procedure parameters received after procedure enabled. */

typedef struct cs_sub_res
{
    struct {
        uint16_t start_acl_conn_evt_counter; // Starting ACL connection event counter for the results reported in the event.
        uint16_t proc_count; // CS procedure count since completion of the Channel Sounding Security Start procedure.
        uint16_t freq_compensation; // Frequency compensation value in units of 0.01 ppm (15-bit signed integer). Units: 0.01ppm
        uint8_t reference_power_level; // range: -127 ~ 20, unit: dBm. 0x7F: Reference power level is not applicable.
        uint8_t proc_done_status; // 0x0 = All results complete for the CS procedure. 0x1 = Partial results with more to follow for the CS procedure. 0xF = All subsequent CS procedures aborted.
        uint8_t subevent_done_status; // 0x0 = All results complete for the CS subevent.  0x1 = Partial results with more to follow for the CS subevent. 0xF = Current CS subevent aborted.
        uint8_t abort_reason; // bit0-3: Indicates the abort reason when Procedure_Done_Status is set to 0xF, otherwise the default value is set to zero. bit4-7: Indicates the abort reason when Subevent_Done_Status is set to 0xF, otherwise the default value is set to zero.
        uint8_t num_antenna_paths;
        uint8_t num_steps_reported;
    } header;
    uint16_t steps_len; /** Total length of all subevent steps */
    uint8_t steps_data[];
} cs_sub_res_t;
/* <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< Channel Sounding Procedure Parameters <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< */


/* ====== ====== ====== ====== ====== ====== ****** ****** ****** ****** ****** ****** ====== ====== ====== ====== ====== ======  */


/* >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> Channel Sounding Subevent Result >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> */

#define CS_PROCEDURE_STATUS_DONE_ALL        (0x00) // all results complete for the CS procedure
#define CS_PROCEDURE_STATUS_DONE_PARTIAL    (0x01) // partial results with more to follow for the CS procedure
#define CS_PROCEDURE_STATUS_DONE_ABORT      (0x0F) // all subsequent CS procedure aborted

#define CS_SUBEVENT_STATUS_DONE_ALL         (0x00) // all results complete for the CS subevent
#define CS_SUBEVENT_STATUS_DONE_PARTIAL     (0x01) // partial results with more to follow for the CS subevent
#define CS_SUBEVENT_STATUS_DONE_ABORT       (0x0F) // all subsequent CS subevent aborted

#define CS_PROCEDURE_ABORT_NONE             (0x00) // procedure with no abort
#define CS_PROCEDURE_ABORT_L_R_REQ          (0x01) // procedure abort because of Local host or Remote request
#define CS_PROCEDURE_ABORT_FCM_LESS_THAN_15 (0x02) // procedure abort because of Filtered Channel Map (FCM) has less than 15 channels
#define CS_PROCEDURE_ABORT_CMUI_PASSED      (0x03) // procedure abort because of the Channel Map Update Instant (CMUI) has passed
#define CS_PROCEDURE_ABORT_UNSPECIFIED      (0x0F) // procedure abort because of unspecified reasons

#define CS_SUBEVENT_ABORT_NONE              (0x00) // subevent with no abort
#define CS_SUBEVENT_ABORT_L_R_REQ           (0x01) // subevent abort because of Local host or Remote request
#define CS_SUBEVENT_ABORT_NO_CS_SYNC_RECV   (0x02) // subevent abort because of No CS Sync (mode-0) received
#define CS_SUBEVENT_ABORT_SC_LR             (0x03) // subevent abort because of Scheduling Conflicts or Limited Resources
#define CS_SUBEVENT_ABORT_UNSPECIFIED       (0x0F) // subevent abort because of unspecified reasons
/* <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< Channel Sounding Subevent Result <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< */


/* ====== ====== ====== ====== ====== ====== ****** ****** ****** ****** ****** ****** ====== ====== ====== ====== ====== ======  */


/* >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> Channel Sounding IUT (Implementation Under Test) >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> >>>>>> */

#define CS_IUT_SET_TRANSMIT_POWER_LEVEL_MIN (0x7E)
#define CS_IUT_SET_TRANSMIT_POWER_LEVEL_MAX (0x7F)

#define CS_IUT_TEST_SYNC_USER_PAYLOAD_SIZE (16)

typedef enum cs_iut_t_ip_time
{
    CS_IUT_T_IP_TIME_0x0A = 0x0A,
    CS_IUT_T_IP_TIME_0x14 = 0x14,
    CS_IUT_T_IP_TIME_0x1E = 0x1E,
    CS_IUT_T_IP_TIME_0x28 = 0x28,
    CS_IUT_T_IP_TIME_0x32 = 0x32,
    CS_IUT_T_IP_TIME_0x3C = 0x3C,
    CS_IUT_T_IP_TIME_0x50 = 0x50,
    CS_IUT_T_IP_TIME_0x91 = 0x91,
} cs_iut_t_ip_time_t;

typedef enum cs_iut_t_fcs_time
{
    CS_IUT_T_FCS_TIME_0x0F = 0x0F,
    CS_IUT_T_FCS_TIME_0x14 = 0x14,
    CS_IUT_T_FCS_TIME_0x1E = 0x1E,
    CS_IUT_T_FCS_TIME_0x28 = 0x28,
    CS_IUT_T_FCS_TIME_0x32 = 0x32,
    CS_IUT_T_FCS_TIME_0x3C = 0x3C,
    CS_IUT_T_FCS_TIME_0x50 = 0x50,
    CS_IUT_T_FCS_TIME_0x64 = 0x64,
    CS_IUT_T_FCS_TIME_0x78 = 0x78,
    CS_IUT_T_FCS_TIME_0x96 = 0x96,
} cs_iut_t_fcs_time_t;

typedef enum cs_iut_t_pm_time
{
    CS_IUT_T_PM_TIME_0x0A = 0x0A,
    CS_IUT_T_PM_TIME_0x14 = 0x14,
    CS_IUT_T_PM_TIME_0x28 = 0x28,
} cs_iut_t_pm_time_t;

typedef enum cs_iut_t_sw_time
{
    CS_IUT_T_SW_TIME_0x00 = 0x00,
    CS_IUT_T_SW_TIME_0x01 = 0x01,
    CS_IUT_T_SW_TIME_0x02 = 0x02,
    CS_IUT_T_SW_TIME_0x04 = 0x04,
    CS_IUT_T_SW_TIME_0x0A = 0x0A,
} cs_iut_t_sw_time_t;

typedef enum cs_iut_ss_mark_value
{
    CS_IUT_SS_MARK_VALUE_0 = 0x00, /** Use pattern '0011' (in transmission order) as the sounding sequence marker */
    CS_IUT_SS_MARK_VALUE_1 = 0x01, /** Use pattern '1100' (in transmission order) as the sounding sequence marker */
    CS_IUT_SS_MARK_VALUE_2 = 0x02, /** Loop through pattern '0011' and '1100' (in transmission order) */
} cs_iut_ss_mark_value_t;

typedef enum cs_iut_sync_payload_pattern
{
    CS_IUT_SYNC_PAYLOAD_PATTERN_0 = 0x00, /** PRBS9 sequence '11111111100000111101...' (in transmission order). */
    CS_IUT_SYNC_PAYLOAD_PATTERN_1 = 0x01, /** Repeated ‘11110000’ sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_2 = 0x02, /** Repeated ‘10101010’ sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_3 = 0x03, /** PRBS15 sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_4 = 0x04, /** Repeated ‘11111111’ sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_5 = 0x05, /** Repeated ‘00000000’ sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_6 = 0x06, /** Repeated ‘00001111’ sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_7 = 0x07, /** Repeated ‘01010101’ sequence */
    CS_IUT_SYNC_PAYLOAD_PATTERN_USER = 0x80, /** Use CS_SYNC_User_Payload */
} cs_iut_sync_payload_pattern_t;

typedef struct cs_iut_test_settings
{
    uint8_t main_mode; /** `cs_step_mode_t` */
    uint8_t sub_mode; /** `cs_step_mode_t` */
    uint8_t main_mode_repetition;
    uint8_t mode_0_steps_num;
    uint8_t role; /** `cs_role_t` */
    uint8_t rtt_type; /** `cs_rtt_type_t` */
    uint8_t cs_sync_phy; /** `cs_sync_phy_t` */
    uint8_t cs_sync_antenna_selection;
    uint32_t subevent_len;  // unit: us
    uint16_t subevent_interval; // unit: ms
    uint8_t max_num_subevents;
    uint8_t transmit_power_level; // Set transmitter to the specified or nearest transmit power level. Range: -127 to +20. Units: dBm. 0x7E: Set transmitter to minimum transmit power level. 0x7F: Set transmitter to maximum transmit power level
    uint8_t t_ip1_time; /** `cs_iut_t_ip_time_t`. Interlude time in microseconds between the CS_SYNC packets used in mode-0 and mode-1 steps. */
    uint8_t t_ip2_time; /** `cs_iut_t_ip_time_t`. Interlude time in microseconds between the CS tones. */
    uint8_t t_fcs_time; /** `cs_iut_t_fcs_time_t`. Time in microseconds for frequency change. */
    uint8_t t_pm_time; /** `cs_iut_t_pm_time_t`. Time in microseconds for the phase measurement period of the CS tones. */
    uint8_t t_sw_time; /** `cs_iut_t_sw_time_t`. Time in microseconds for the antenna switch period of the CS tones. */
    uint8_t tone_antenna_config_selection; // 0x00~0x07. Antenna Configuration Index used during antenna switching during the tone phases of CS steps.
    uint8_t snr_control_initiator; /** `cs_snr_control_t`. */
    uint8_t snr_control_reflector; /** `cs_snr_control_t`. */
    uint16_t drbg_nonce; // The DRBG_Nonce value determines octets 14 and 15 of the initial value of the DRBG nonce.
    uint8_t channel_map_repetition; // 0x01~0xFF: The number of times the channels indicated by the Channel_Map or the Channel field in the Override_Parameters_Data parameter is cycled through for non-mode‑0 steps within a CS procedure.
    uint16_t override_config; // indicates which CS parameters are not derived from the DRBG but determined from the Override_Parameters_Data parameter in this command.
    union
    {
        struct
        {
            uint8_t num_channels;
            uint8_t *p_channels; /** `num_channels` bytes */
        } set;
        struct
        {
            uint8_t channel_map[CS_CHANNEL_MAP_SIZE];
            uint8_t channel_selection_type; /** `cs_channel_selection_type_t`. */
            uint8_t ch3c_shape; /** `cs_ch3c_shape_t`. Shape that will be used for user-specified channel sequence for Channel Selection Algorithm #3c. */
            uint8_t ch3c_jump; /** Number of channels skipped in each rising and falling sequence. Range: 0x02~0x08. */
        } not_set;
    } opd_b0; /** Override Parameter Data Bit-0 */
    struct
    {
        uint8_t main_mode_steps;
    } opd_b2; /** Override Parameter Data Bit-2 */
    struct
    {
        uint8_t t_pm_tone_ext;
    } opd_b3; /** Override Parameter Data Bit-3 */
    struct
    {
        uint8_t tone_antenna_permutation;
    } opd_b4; /** Override Parameter Data Bit-4 */
    struct
    {
        uint32_t cs_sync_aa_initiator;
        uint32_t cs_sync_aa_reflector;
    } opd_b5; /** Override Parameter Data Bit-5 */
    struct
    {
        uint8_t ss_marker1_position; /** Range: 0~63. Bit number where the first marker in the sounding sequence starts. The bit number shall be between 0 and 28 when RTT_Type indicates a 32-bit sounding sequence. */
        uint8_t ss_marker2_position; /** Range: 67~92. Bit number where the second marker in the sounding sequence starts. The bit number shall be between 67 and 92 when RTT_Type indicates a 96-bit sounding sequence. 0xFF: Sounding sequence or second marker is not present. */
    } opd_b6; /** Override Parameter Data Bit-6 */
    struct
    {
        uint8_t ss_marker_value; /** `cs_iut_ss_mark_value_t`. Sounding Sequence Marker Value */
    } opd_b7; /** Override Parameter Data Bit-7 */
    struct
    {
        uint8_t cs_sync_payload_pattern; /** `cs_iut_sync_payload_pattern_t`. */
        uint8_t cs_sync_user_payload[CS_IUT_TEST_SYNC_USER_PAYLOAD_SIZE]; /** Payload for CS_SYNC packets. The least significant bit corresponds to the most significant bit of the CS Payload. When the sequence is less than 16 octets, the least significant octets shall be padded with zeros accordingly. */
    } opd_b8; /** Override Parameter Data Bit-8 */
} cs_iut_test_settings_t;

#define CS_IUT_TEST_OVERRIDE_CONFIG_BIT_NUM (11) /** bit-0 ~ bit-10 meaningful (except bit-1) */
/* <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< Channel Sounding IUT (Implementation Under Test) <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< <<<<<< */



typedef struct cs_configure
{
    enum {
        CS_CONFIGURE_READ_LOCAL_CAPAS,
        CS_CONFIGURE_READ_REMOTE_CAPAS,
        CS_CONFIGURE_CACHE_REMOTE_CAPAS,
        CS_CONFIGURE_SECURITY_ENABLE,
        CS_CONFIGURE_SET_DEFAULT_SETTINGS,
        CS_CONFIGURE_READ_REMOTE_FAE_TABLE,
        CS_CONFIGURE_CACHE_REMOTE_FAE_TABLE,
        CS_CONFIGURE_CREATE_CONFIG,
        CS_CONFIGURE_REMOVE_CONFIG,
        CS_CONFIGURE_SET_CHANNEL_CLASSIFICATION,
        CS_CONFIGURE_SET_PROC_PARAMS,
        CS_CONFIGURE_PROC_ENABLE,
        CS_CONFIGURE_TEST_START,
        CS_CONFIGURE_TEST_END,
    } type;

    uint16_t connhdl; /** Connection Handle if operation with specific connection. `CS_IUT_TEST_CONN_HDL` if configure IUT. Otherwise `CS_INVALID_CONN_HDL`.  */
    uint8_t status; /** Configure Result. 0 if no error, otherwise error */

    union {
        struct
        {
            cs_supp_capas_t *p_capas; /** Will be NULL if read failed. */
        } read_local_capas;
        struct
        {
            cs_supp_capas_t *p_capas; /** Will be NULL if read failed. */
        } read_remote_capas;
        struct
        {
            cs_supp_capas_t *p_capas; /** Will be the capability to be cached. (Will not be NULL.) */
        } cache_remote_capas;
        struct
        {
            // Nothing
        } security_enable;
        struct
        {
            cs_default_settings_t *p_settings; /** Will be the default setting to be set. (Will not be NULL.) */
        } set_default_settings;
        struct
        {
            cs_fae_table_t *p_fae_table; /** Will be NULL if read failed. */
        } read_remote_fae_table;
        struct
        {
            cs_fae_table_t *p_fae_table; /** Will be the fae table to be cached. (Will not be NULL.) */
        } cache_remote_fae_table;
        struct
        {
            uint8_t config_id; /** Config Id specified originally. */
            cs_config_t *p_config; /** Will be the config to be created. */
            cs_t_times_t *p_t_times; /** Will be NULL if create failed. */
        } create_config;
        struct
        {
            uint8_t config_id; /** Config Id specified originally. */
        } remove_config;
        struct
        {
            cs_channel_map_t *p_map; /** Will be the channel classification to be set. */
        } set_channel_classification;
        struct
        {
            uint8_t config_id; /** Config Id specified originally. */
            cs_params_settings_t *p_settings; /** Procedure parameters to be set. (Will not be NULL.) */
        } set_proc_params;
        struct
        {
            cs_proc_params_t *p_params; /** Procedure parameters received after procedure enabled or disabled. Will be NULL if enable failed or disable. */
        } proc_enable;
        struct
        {
            cs_iut_test_settings_t *p_settings;
        } test_start;
        struct
        {
            // Nothing
        } test_end;
    }; /** The upper should ===never=== free any pointer of these parameters. */
} cs_configure_t;

#define CS_PROCEDURE_IS_DONE(proc_done_status) \
    ((proc_done_status == CS_PROCEDURE_STATUS_DONE_ALL) || (proc_done_status == CS_PROCEDURE_STATUS_DONE_ABORT))

#define CS_PROCEDURE_IS_ABORTED(proc_done_status) \
    (proc_done_status == CS_PROCEDURE_STATUS_DONE_ABORT)

#define CS_SUCCESS  (0)
#define CS_FAILED   (1)

#ifdef __cplusplus
}
#endif

#endif  /* __CS_SERVICE_H__ */
