/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __WALKIE_TALKIE_BLE_GAPM_PARAM_H__
#define __WALKIE_TALKIE_BLE_GAPM_PARAM_H__

#define WALKIE_BD_ADDR_LEN       (6)

/// Non connectable non scannable advertising
#define WALKIE_GAPM_ADV_PROP_NON_CONN_NON_SCAN_MASK   0

/// Mode in general discoverable
#define WALKIE_GAPM_ADV_MODE_GEN_DISC                 1

///Allow both scan and connection requests from anyone
#define WALKIE_GAP_ADV_ALLOW_SCAN_ANY_CON_ANY	      0

#define WALKIE_GAP_AD_TYPE_WALKIE                     0xFD

/// Do not use periodic advertiser list for synchronization. Use advertiser information provided
#define WALKIE_GAPM_PER_SYNC_TYPE_GENERAL             0

/// Periodic advertising reports reception enabled
#define WALKIE_GAPM_REPORT_ADV_EN_BIT                 0x01

/// Scanning Types /// Observer
#define WALKIE_GAPM_SCAN_TYPE_OBSERVER                2

/// Disable filtering of duplicated packets
#define WALKIE_GAPM_DUP_FILT_DIS                      0

#define WALKIE_GAP_ERR_NO_ERROR                       0

///consumed, msg and ext are freed by the kernel
#define WALKIE_KE_MSG_CONSUMED                        0

/// Type of advertising that can be created
enum walkie_gapm_adv_type
{
    /// Legacy advertising
    WALKIE_GAPM_ADV_TYPE_LEGACY = 0,
    /// Extended advertising
    WALKIE_GAPM_ADV_TYPE_EXTENDED,
    /// Periodic advertising
    WALKIE_GAPM_ADV_TYPE_PERIODIC,
};

enum walkie_gap_phy_val
{
    /// LE 1M PHY (TX or RX)
    WALKIE_GAP_PHY_1MBPS        = 1,
    /// LE 2M PHY (TX or RX)
    WALKIE_GAP_PHY_2MBPS        = 2,
    /// LE Coded PHY (RX Only)
    WALKIE_GAP_PHY_CODED        = 3,
};

enum walkie_gapm_scan_prop
{
    /// Scan advertisement on the LE 1M PHY
    WALKIE_GAPM_SCAN_PROP_PHY_1M_BIT       = (1 << 0),
    /// Scan advertisement on the LE Coded PHY
    WALKIE_GAPM_SCAN_PROP_PHY_CODED_BIT    = (1 << 1),
};

typedef struct walkie_gap_addr
{
    /// BD Address of device
    uint8_t addr[WALKIE_BD_ADDR_LEN];
} walkie_gap_addr_t;

/// Address information about a device address
/*@TRACE*/
typedef struct walkie_gap_bdaddr
{
    /// BD Address of device
    uint8_t addr[WALKIE_BD_ADDR_LEN];
    /// Address type of the device 0=public/1=private random
    uint8_t addr_type;
} walkie_gap_bdaddr_t;

/// Configuration for constant tone extension
/*@TRACE*/
typedef struct walkie_gapm_adv_cte_cfg
{
    /// CTE count (number of CTEs to transmit in each periodic advertising interval, range 0x01 to 0x10)
    /// 0 to disable CTE transmission
    uint8_t     count;
    /// CTE type (0: AOA | 1: AOD-1us | 2: AOD-2us) (see enum #gap_cte_type)
    uint8_t     type;
    /// CTE length (in 8us unit)
    uint8_t     length;
} walkie_gapm_adv_cte_cfg_t;


/// Configuration for advertising on secondary channel
/*@TRACE*/
typedef struct walkie_gapm_adv_second_cfg
{
    /// Maximum number of advertising events the controller can skip before sending the
    /// AUX_ADV_IND packets. 0 means that AUX_ADV_IND PDUs shall be sent prior each
    /// advertising events
    uint8_t max_skip;
    /// Indicate on which PHY secondary advertising has to be performed (see enum #gapm_phy_type)
    uint8_t phy;
    /// Advertising SID
    uint8_t adv_sid;
} walkie_gapm_adv_second_cfg_t;

/// Configuration for periodic advertising
/*@TRACE*/
typedef struct walkie_gapm_adv_period_cfg
{
    /// Minimum periodic advertising interval (in unit of 1.25ms). Must be greater than 20ms
    uint16_t    interval_min;
    /// Maximum periodic advertising interval (in unit of 1.25ms). Must be greater than 20ms
    uint16_t    interval_max;
} walkie_gapm_adv_period_cfg_t;

typedef struct walkie_gapm_adv_prim_cfg
{
    /// Minimum advertising interval (in unit of 625us). Must be greater than 20ms
    uint32_t adv_intv_min;
    /// Maximum advertising interval (in unit of 625us). Must be greater than 20ms
    uint32_t adv_intv_max;
    /// Bit field indicating the channel mapping
    uint8_t chnl_map;
    /// Indicate on which PHY primary advertising has to be performed (see enum #gapm_phy_type)
    /// Note that LE 2M PHY is not allowed and that legacy advertising only support LE 1M PHY
    uint8_t phy;
} walkie_gapm_adv_prim_cfg_t;

typedef struct walkie_gapm_adv_create_param
{
    /// Bit field value provided advertising properties
    /// (see enum #gapm_leg_adv_prop, see enum #gapm_ext_adv_prop and see enum #gapm_per_adv_prop for bit signification)
    uint16_t             prop;
    /// Discovery mode (see enum #gapm_adv_disc_mode)
    uint8_t              disc_mode;
    /// The flag Indicates whether the ADV contains AD Type flags
    uint8_t              with_flags;
    /// Maximum power level at which the advertising packets have to be transmitted
    /// (between -127 and 126 dBm)
    int8_t               max_tx_pwr;
    /// Advertising filtering policy (see enum #gap_adv_filter_policy)
    uint8_t              filter_pol;
    /// Local address configuration
    walkie_gap_addr_t           local_addr;
    /// Peer address configuration (only used in case of directed advertising)
    walkie_gap_bdaddr_t         peer_addr;
    /// Configuration for primary advertising
    walkie_gapm_adv_prim_cfg_t  prim_cfg;
}walkie_gapm_adv_create_param_t;

struct walkie_gapm_activity_create_adv_cmd_param
{
    /// Requested operation type (see enum #gapm_operation)
    ///  - #GAPM_CREATE_ADV_ACTIVITY: Create advertising activity
    uint8_t                 operation;
    /// Own address type (see enum #gapm_own_addr)
    uint8_t                 own_addr_type;
    /// Advertising type (see enum #gapm_adv_type)
    uint8_t                 type;
    /// Advertising parameters (optional, shall be present only if operation is GAPM_CREATE_ADV_ACTIVITY)
    walkie_gapm_adv_create_param_t adv_param;
    /// Configuration for secondary advertising (valid only if advertising type is
    /// GAPM_ADV_TYPE_EXTENDED or GAPM_ADV_TYPE_PERIODIC)
    walkie_gapm_adv_second_cfg_t   second_cfg;
    /// Configuration for periodic advertising (valid only if advertising type is
    /// GAPM_ADV_TYPE_PERIODIC)
    walkie_gapm_adv_period_cfg_t   period_cfg;
    /// Configuration for  constant tone extension (valid only if advertising type is
    /// GAPM_ADV_TYPE_PERIODIC)
    walkie_gapm_adv_cte_cfg_t      cte_cfg;
    /// Length of switching pattern (number of antenna IDs in the pattern)
    uint8_t                 switching_pattern_len;
    /// Antenna IDs
    uint8_t                 antenna_id[__ARRAY_EMPTY];
};

/// Periodic advertising address information
/*@TRACE*/
typedef struct walkie_gap_per_adv_bdaddr
{
    /// BD Address of device
    uint8_t addr[6];
    /// Address type of the device 0=public/1=private random
    uint8_t addr_type;
    /// Advertising SID
    uint8_t adv_sid;
} walkie_gap_per_adv_bdaddr_t;

typedef struct walkie_gapm_per_sync_param
{
    /// Number of periodic advertising that can be skipped after a successful reception Maximum authorized
    /// value is 499
    uint16_t             skip;
    /// Synchronization timeout for the periodic advertising (in unit of 10ms between 100ms and 163.84s)
    uint16_t             sync_to;
    /// Periodic synchronization type (see enum #gapm_per_sync_type)
    uint8_t              type;
    /// Connection index used for periodic sync info reception (only valid for GAPM_PER_SYNC_TYPE_PAST)
    uint8_t              conidx;
    /// Address of advertiser with which synchronization has to be established (used only if use_pal is false)
    walkie_gap_per_adv_bdaddr_t adv_addr;
    /// bit field that contains list of reports that are enabled or not (see enum #gapm_report_en_bf)
    uint8_t              report_en_bf;
    /// Type of Constant Tone Extension device should sync on (see enum #gapm_sync_cte_type).
    uint8_t              cte_type;
} walkie_gapm_per_sync_param_t;

/// Scan Window operation parameters
/*@TRACE*/
typedef struct walkie_gapm_scan_wd_op_param
{
    /// Scan interval (N * 0.625 ms)
    uint16_t scan_intv;
    /// Scan window (N * 0.625 ms)
    uint16_t scan_wd;
} walkie_gapm_scan_wd_op_param_t;

typedef struct walkie_gapm_scan_param
{
    /// Type of scanning to be started (see enum #gapm_scan_type)
    uint8_t type;
    /// Properties for the scan procedure (see enum #gapm_scan_prop for bit signification)
    uint8_t prop;
    /// Duplicate packet filtering policy
    uint8_t dup_filt_pol;
    /// Reserved for future use
    uint8_t rsvd;
    /// Scan window opening parameters for LE 1M PHY
    walkie_gapm_scan_wd_op_param_t scan_param_1m;
    /// Scan window opening parameters for LE Coded PHY
    walkie_gapm_scan_wd_op_param_t scan_param_coded;
    /// Scan duration (in unit of 10ms). 0 means that the controller will scan continuously until
    /// reception of a stop command from the application
    uint16_t duration;
    /// Scan period (in unit of 1.28s). Time interval betweem two consequent starts of a scan duration
    /// by the controller. 0 means that the scan procedure is not periodic
    uint16_t period;
} walkie_gapm_scan_param_t;

enum walkie_gapm_operation
{
    /// Set content of white list
    WALKIE_GAPM_SET_WL                                    = 0x53,
    /// Set content of periodic advertiser list
    WALKIE_GAPM_SET_PAL                                   = 0x55,

    /* Air Operations                                   */
    /* ************************************************ */
    /// Create advertising activity
    WALKIE_GAPM_CREATE_ADV_ACTIVITY                       = 0x60,
    /// Create scanning activity
    WALKIE_GAPM_CREATE_SCAN_ACTIVITY                      = 0x61,
    /// Create periodic synchronization activity
    WALKIE_GAPM_CREATE_PERIOD_SYNC_ACTIVITY               = 0x63,
    /// Start an activity
    WALKIE_GAPM_START_ACTIVITY                            = 0x64,
    /// Stop an activity
    WALKIE_GAPM_STOP_ACTIVITY                             = 0x65,
    /// Delete an activity
    WALKIE_GAPM_DELETE_ACTIVITY                           = 0x67,
    /// Set advertising data
    WALKIE_GAPM_SET_ADV_DATA                              = 0x69,
    /// Set periodic advertising data
    WALKIE_GAPM_SET_PERIOD_ADV_DATA                       = 0x6B,
};

#endif /*_WALKIE_TALKIE_BLE_GAP_H__*/
