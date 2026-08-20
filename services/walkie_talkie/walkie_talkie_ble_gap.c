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

#include "bt_drv_reg_op.h"
#include "walkie_talkie_config.h"
#include "walkie_talkie_ble_gap.h"
#include "factory_section.h"
#include "walkie_talkie_trans_audio_buff.h"
#include "walkie_talkie.h"
#include "walkie_talkie_build_network.h"
#include "walkie_talkie_route.h"
#include "walkie_talkie_adaptive_param.h"
#include "walkie_talkie_group.h"
#include "walkie_talkie_ticks.h"
#include "walkie_talkie_ble_gapm_param.h"
#include "bluetooth_ble_api.h"

#define WALKIE_LOG_T "W-T-G"

#define ADDR_IS_SAME(arrr1, arrr2) ((arrr1[0]==arrr2[0]) && (arrr1[1]==arrr2[1]) && (arrr1[2]==arrr2[2]) \
                                     &&(arrr1[3]==arrr2[3])&&(arrr1[4]==arrr2[4])&&(arrr1[5]==arrr2[5]))
#define ADDR_IS_EMPTY(arrr) (!(arrr[0] || arrr[1] || arrr[2] || arrr[3] || arrr[4] || arrr[5]))
#define WALKIE_ADV_DATA_MAX     0xE5
#define WALKIE_EXT_T            0x30
#define WALKIE_INVALID_RSSI     0x7F
#define BIG_HDL_TO_ACTV_IDX(BIG_HDL)      (BIG_HDL + 1)
#define ACTV_IDX_TO_BIG_HDL(ACTV_IDX)      (ACTV_IDX - 1)

enum WALKIE_ACTV_STATE
{
    ACTV_STATE_IDLE = 0,
    ACTV_STATE_STARTING,
    ACTV_STATE_STARTED,
    ACTV_STATE_STOPING,
};

//ADV Process Information
typedef struct walkie_rssi
{
    int8_t rssi_max;
    int8_t rssi_min;
    int8_t rssi_average;
    uint8_t rssi_count;
    int32_t rssi_sum;
} walkie_adv_rssi_t;

//ADV Process Information
typedef struct walkie_adv_para
{
    // walkie adv active handle
    uint8_t actv_idx;
    // walkie adv active is enable
    bool    actv_enable;
    // set this flag to restart per adv for conflict
    bool    adv_restart_flag;
    // send max ADV number
    uint8_t max_adv_evt;
    // send ADV duration
    uint16_t duration;
    // creat ADV para
    struct walkie_gapm_activity_create_adv_cmd_param para;
} walkie_adv_para_t;

//ADV Process Information
typedef struct walkie_extend_device_info_t
{
    uint8_t addr[WALKIE_BD_ADDR_LEN];
    walkie_adv_rssi_t rssi;
} walkie_extend_device_info_t;


//ADV Process Information
typedef struct walkie_periodic_sync_para
{
    uint8_t device_count;
    struct
    {
        uint8_t state;
        // walkie adv active handle
        uint8_t actv_idx;
        // walkie adv active is enable
        bool    actv_enable;
        // walkie adv addr
        uint8_t addr[WALKIE_BD_ADDR_LEN];
        // previous packet number
        uint8_t prev_pack_num;
        // packet start flg
        bool    pk_start_flg;
        // peer rssi
        walkie_adv_rssi_t rssi;
        // num of recv packet
        uint16_t recv_pack_num;
        // num of expect recv packet
        uint16_t except_pack_num;
        //
        uint8_t conflict_event_count;
        //
        uint8_t reporting_count;
        //
        uint8_t wt_per_sync_count;
    } device_info[WALKIE_DEVICE_MAX];
    // creat ADV para
    walkie_gapm_per_sync_param_t para;
} walkie_periodic_sync_para_t;

//SCAN Process Information
typedef struct walkie_scan_para
{
    // walkie adv active handle
    uint8_t actv_idx;
    // walkie scan active is enable
    uint8_t actv_enable;
    // previous packet number
    uint8_t prev_pack_num;
    // packet start flg
    bool    pk_start_flg;
    /// the address of the device being listened to
    uint8_t rev_device[WALKIE_BD_ADDR_LEN];
    // creat scan para
    struct walkie_gapm_scan_param para;

    uint8_t lifter_dev_num;
    walkie_extend_device_info_t lifter_dev_list[WALKIE_DEVICE_MAX];

    int8_t rssi;
} walkie_scan_para_t;

typedef struct walkie_addr_list
{
    uint8_t addr_num;
    walkie_gap_bdaddr_t addr_list[WALKIE_DEVICE_MAX];
    WALKIE_GAP_STATUS gap_status;
} walkie_addr_list_t;

typedef struct walkie_data_header
{
    uint8_t  data_len;
    uint8_t  data_type;
    uint8_t  pacet_num;
    uint8_t  pacet_type;
} walkie_data_header_t;

static walkie_addr_list_t walkie_addr = {0};
static walkie_ble_gap_event_cb walkie_event_cb = NULL;
static WALKIE_ADV_TYPE_E audio_adv_type = WALKIE_GAP_PER_ADV;
static uint8_t* wt_local_ble_addr = NULL;

extern void bt_drv_reg_op_wt_pa_data_len_set(uint16_t length);

const uint8_t* walkie_get_local_ble_addr()
{
    return factory_section_get_ble_address();
}

void walkie_set_audio_streaming_adv_type(WALKIE_ADV_TYPE_E adv_type)
{
    audio_adv_type = adv_type;
}

WALKIE_ADV_TYPE_E walkie_get_audio_streaming_adv_type()
{
    return audio_adv_type;
}

//ble host walkie adv function
static walkie_adv_para_t walkie_adv_info =
{
    .actv_idx     = 0xFF,
    .actv_enable  = false,
    .max_adv_evt  = 0,
    .duration     = 0,
    .para = {
        .own_addr_type = BLE_STATIC_ADDR,
        .type = WALKIE_GAPM_ADV_TYPE_EXTENDED,
        .adv_param.prop = WALKIE_GAPM_ADV_PROP_NON_CONN_NON_SCAN_MASK,// GAPM_ADV_PROP_DIR_CONN_MASK
        .adv_param.disc_mode = WALKIE_GAPM_ADV_MODE_GEN_DISC,
        .adv_param.with_flags = false,
        .adv_param.max_tx_pwr = 12,
        .adv_param.filter_pol = WALKIE_GAP_ADV_ALLOW_SCAN_ANY_CON_ANY,
        .adv_param.peer_addr.addr_type = BLE_STATIC_ADDR,
        .adv_param.peer_addr.addr = {0},
        .adv_param.local_addr.addr = {0},
        .adv_param.prim_cfg.adv_intv_min = WALKIE_EXT_T,
        .adv_param.prim_cfg.adv_intv_max = WALKIE_EXT_T,
        .adv_param.prim_cfg.chnl_map = 0x07,
#ifdef __CODEC_PHY_EN__
        .adv_param.prim_cfg.phy = WALKIE_GAP_PHY_CODED,
#else
        .adv_param.prim_cfg.phy = WALKIE_GAP_PHY_1MBPS,
#endif
        .second_cfg.max_skip = 0,
#ifdef __CODEC_PHY_EN__
        .second_cfg.phy = WALKIE_GAP_PHY_CODED,
#else
        .second_cfg.phy = WALKIE_GAP_PHY_1MBPS,
#endif
        .second_cfg.adv_sid = 0,
        .period_cfg.interval_min = WALKIE_PER_T,
        .period_cfg.interval_max = WALKIE_PER_T,
        .switching_pattern_len = 0,
        .cte_cfg = {0},
    },
};

static void walkie_adv_disenable()
{
    bes_ble_walkie_stop_activity(walkie_adv_info.actv_idx);
}

static void walkie_adv_delete()
{
    // Prepare the GAPM_ACTIVITY_STOP_CMD message
    bes_ble_walkie_delete_activity(walkie_adv_info.actv_idx);

    //clear adv_info
    walkie_adv_info.actv_idx = 0xFF;
}

static void walkie_set_adv_data(uint8_t operation, const WALKIE_DATA_TYPE_E packet_type,
                                        const uint8_t *adv_data, uint8_t data_len)
{
    static uint8_t ea_pack_num = 1;
    static uint8_t pa_pack_num = 1;
    walkie_data_header_t data_header;

    if (((WALKIE_ADV_DATA_MAX < data_len)&&(operation == WALKIE_GAPM_SET_ADV_DATA))||
       ((WALKIE_PER_ADV_DATA_MAX - sizeof(walkie_data_header_t) < data_len)&&(operation == WALKIE_GAPM_SET_PERIOD_ADV_DATA)))
    {
        TRACE(0, "%s: %s: data len error! max=%d, len=%d",
              WALKIE_LOG_T,__FUNCTION__, WALKIE_ADV_DATA_MAX, data_len);
        return;
    }

    data_header.data_len   = (sizeof(walkie_data_header_t) - 1 + data_len)&0xFF;
    data_header.data_type  = WALKIE_GAP_AD_TYPE_WALKIE;
    data_header.pacet_type = packet_type;
    if(packet_type != WALKIE_GAP_DATA_INVALIE)
    {
        if(operation == WALKIE_GAPM_SET_ADV_DATA)
        {
            if(packet_type == WALKIE_GAP_DATA_START)
            {
                ea_pack_num = 1;
            }
            data_header.pacet_num  = ea_pack_num;
            ea_pack_num++;
        }
        else if(operation == WALKIE_GAPM_SET_PERIOD_ADV_DATA)
        {
            if(packet_type == WALKIE_GAP_DATA_START)
            {
                pa_pack_num = 1;
            }
            data_header.pacet_num  = pa_pack_num;
            pa_pack_num++;
        }
    }
    else
    {
        data_header.pacet_num = 1;
    }

    uint8_t buff[255] = {0};
    memcpy(buff,&data_header, sizeof(walkie_data_header_t));
    memcpy(buff + sizeof(walkie_data_header_t), adv_data, data_len);
    bes_ble_walkie_set_adv_data_cmd(operation, walkie_adv_info.actv_idx, buff, data_len + sizeof(walkie_data_header_t));
}

static walkie_periodic_sync_para_t walkie_per_info =
{
    .para = {
        .skip = 0,
        .sync_to = 100,
        .type = WALKIE_GAPM_PER_SYNC_TYPE_GENERAL,
        .conidx = 0,
        .adv_addr = {
            .addr = {0},
            .addr_type = 0,
            .adv_sid = 0,
        },
        .report_en_bf = WALKIE_GAPM_REPORT_ADV_EN_BIT,
        .cte_type = 0,
    },
};

static void walkie_periodic_sync_disenable(uint8_t actv_idx)
{
    // Prepare the GAPM_ACTIVITY_STOP_CMD message
    bes_ble_walkie_stop_activity(actv_idx);
}

static void walkie_periodic_sync_delete(uint8_t actv_idx)
{
    // Prepare the GAPM_ACTIVITY_STOP_CMD message
    bes_ble_walkie_delete_activity(actv_idx);
}

//ble host walkie scan function
static walkie_scan_para_t walkie_scan_info =
{
    .actv_idx = 0xFF,
    .actv_enable = false,
    .prev_pack_num = 0,
    .pk_start_flg = 0,
    .rev_device = {0},
    .para = {
        .type = WALKIE_GAPM_SCAN_TYPE_OBSERVER,
#ifdef __CODEC_PHY_EN__
        .prop = WALKIE_GAPM_SCAN_PROP_PHY_CODED_BIT,
#else
        .prop = WALKIE_GAPM_SCAN_PROP_PHY_1M_BIT,
#endif
        .dup_filt_pol = WALKIE_GAPM_DUP_FILT_DIS,
        .rsvd         = 0,
        .scan_param_1m.scan_intv = 50,
        .scan_param_1m.scan_wd =50,
#ifdef __CODEC_PHY_EN__
        .scan_param_coded.scan_intv = 50,
        .scan_param_coded.scan_wd = 50,
#else
        .scan_param_coded.scan_intv = 0,
        .scan_param_coded.scan_wd = 0,
#endif
        .duration = 0,
        .period = 0,
    },
    .rssi = -125,
};

static void walkie_scan_disenable(uint8_t active_idx)
{
    // Prepare the GAPM_ACTIVITY_STOP_CMD message
    bes_ble_walkie_stop_activity(active_idx);
}

static void walkie_clear_link()
{
    static uint8_t protect_count = 0;
    uint8_t res = 0;
    if(walkie_addr.gap_status == WALKIE_GAP_DEL_ALL_LINK)
    {
        if(protect_count == 0)
        {
            for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
            {
                if (walkie_per_info.device_info[i].actv_enable == true)
                {
                    protect_count++;
                }
            }
            protect_count = (protect_count + 2) * 2 + 1;
        }
        if(protect_count == 1)
        {
            protect_count = 0;
            walkie_addr.gap_status = WALKIE_GAP_NO_STATUS;
            TRACE(0, "W-T-GAP:clear all link failure");
            res = 1;
            walkie_event_cb(WALKIE_GAP_STOP_ALL_SYNC, &res);
            return ;
        }
        protect_count--;

        for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            if (walkie_per_info.device_info[i].actv_idx != 0)
            {
                if(walkie_per_info.device_info[i].state == ACTV_STATE_STARTED)
                {
                    walkie_per_sync_stop(walkie_per_info.device_info[i].actv_idx);
                }
                else if(walkie_per_info.device_info[i].state == ACTV_STATE_STARTING)
                {
                    walkie_periodic_sync_delete(walkie_per_info.device_info[i].actv_idx);
                }
                else
                {
                    TRACE(0, "W-T-G: cur actv invaild %d", walkie_per_info.device_info[i].actv_idx);
                }
                return ;
            }
        }

        if(walkie_scan_info.actv_enable)
        {
            walkie_scan_stop();
            return ;
        }
        if(walkie_adv_info.actv_enable)
        {
            walkie_adv_stop();
            return;
        }

        walkie_addr.gap_status = WALKIE_GAP_NO_STATUS;
        walkie_addr.addr_num = 0;
        walkie_event_cb(WALKIE_GAP_STOP_ALL_SYNC, &res);
        protect_count = 0;
    }
}


static void walkie_gapm_update_device_rssi(walkie_adv_rssi_t *rssi_info, int8_t rssi_value)
{
    if ((!rssi_info) || (rssi_value == WALKIE_INVALID_RSSI))
    {
        return;
    }

    if (rssi_info->rssi_count == 0xFF)
    {
        rssi_info->rssi_count =0;
        rssi_info->rssi_sum   = 0;
        rssi_info->rssi_max   = 0;
        rssi_info->rssi_min   = 0;
    }

    if ((!rssi_info->rssi_max) || (rssi_value > rssi_info->rssi_max))
    {
        rssi_info->rssi_max = rssi_value;
    }
    if ((!rssi_info->rssi_min) || (rssi_value < rssi_info->rssi_min))
    {
        rssi_info->rssi_min = rssi_value;
    }

    rssi_info->rssi_sum += rssi_value;
    rssi_info->rssi_count++;
}

uint8_t walkie_gapm_get_device_quality_strength_info(WALKIE_GAP_ADV_RSSI_TYPE type, uint16_t exp_seq, walkie_gap_device_quality_strength_t *get_info)
{
    uint8_t device_num=0;
    uint8_t store_dev_num = 0;
    uint8_t *dev_addr = NULL;
    walkie_adv_rssi_t *dev_rssi = NULL;

    if (!get_info)
    {
        return device_num;
    }

    if (type == WALKIE_GAP_ADV_RSSI_EA)
    {
        store_dev_num = walkie_scan_info.lifter_dev_num;
    }
    else
    {
        store_dev_num = walkie_per_info.device_count;
    }

    if(!store_dev_num)
    {
        return device_num;
    }

    for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        dev_addr = NULL;
        dev_rssi = NULL;
        if (type == WALKIE_GAP_ADV_RSSI_EA)
        {
            dev_addr = walkie_scan_info.lifter_dev_list[i].addr;
            dev_rssi = &walkie_scan_info.lifter_dev_list[i].rssi;
        }
        else
        {
            if (walkie_per_info.device_info[i].state == ACTV_STATE_STARTED)
            {
                dev_addr = walkie_per_info.device_info[i].addr;
                dev_rssi = &walkie_per_info.device_info[i].rssi;
            }
        }

        if (dev_addr && dev_rssi)
        {
            get_info[device_num].addr[0] = dev_addr[0];
            get_info[device_num].addr[1] = dev_addr[1];
            get_info[device_num].addr[2] = dev_addr[2];
            get_info[device_num].addr[3] = dev_addr[3];
            get_info[device_num].addr[4] = dev_addr[4];
            get_info[device_num].addr[5] = dev_addr[5];

            if (type == WALKIE_GAP_ADV_RSSI_PA)
            {
                if (dev_rssi->rssi_count > 2)
                {
                    get_info[device_num].strength = (dev_rssi->rssi_sum - dev_rssi->rssi_max - dev_rssi->rssi_min)/(dev_rssi->rssi_count-2);
                    if (dev_rssi->rssi_average != WALKIE_INVALID_STRENGTH)
                    {
                        get_info[device_num].strength = (get_info[device_num].strength + dev_rssi->rssi_average)/2;
                    }
                }
                else
                {
                    get_info[device_num].strength = WALKIE_INVALID_STRENGTH; // default min rssi
                }
            }
            else
            {
                if (dev_rssi->rssi_count > 0)
                {
                    get_info[device_num].strength = dev_rssi->rssi_sum/dev_rssi->rssi_count;
                    if (dev_rssi->rssi_average != WALKIE_INVALID_STRENGTH)
                    {
                        get_info[device_num].strength = (get_info[device_num].strength + dev_rssi->rssi_average)/2;
                    }
                }
                else
                {
                    get_info[device_num].strength = WALKIE_INVALID_STRENGTH; // default min rssi
                }
            }
            dev_rssi->rssi_average = get_info[device_num].strength;

            if ((type == WALKIE_GAP_ADV_RSSI_PA) && (exp_seq))
            {
                get_info[device_num].quality = (dev_rssi->rssi_count*100)/exp_seq;
                if (get_info[device_num].quality > 100)
                {
                    get_info[device_num].quality = 100;
                }
                get_info[device_num].actv_idx = walkie_per_info.device_info[i].actv_idx;
                get_info[device_num].update_count = walkie_per_info.device_info[i].reporting_count;
                walkie_per_info.device_info[i].reporting_count++;
                if(get_info[device_num].update_count >= WALKIE_ROUTE_UPDATE_COUNT)
                {
                    walkie_per_info.device_info[i].reporting_count = 0;
                }
            }
            else
            {
                get_info[device_num].quality = 0;
            }
            if(type == WALKIE_GAP_ADV_RSSI_EA)
            {
                TRACE(0, "W-T-EA:dev=%d,s=%d,c=%d", i, get_info[device_num].strength, dev_rssi->rssi_count);
            }
            dev_rssi->rssi_count = 0;
            dev_rssi->rssi_sum   = 0;
            dev_rssi->rssi_max   = 0;
            dev_rssi->rssi_min   = 0;

            device_num++;

            if (device_num == store_dev_num)
            {
                break;
            }
        }
    }

    return device_num;
}


int walkie_cmp_evt_handler(    uint8_t  operation, uint16_t status, uint8_t   actv_idx)
{
    if(status!=0 || (operation!= WALKIE_GAPM_SET_PERIOD_ADV_DATA && operation!= WALKIE_GAPM_SET_ADV_DATA))
    {
        TRACE(0, "%s: %s status=%x, oper=%x, actv_idx=%x", WALKIE_LOG_T,__FUNCTION__,
                                status, operation, actv_idx);
    }

    switch(operation)
    {
    case WALKIE_GAPM_CREATE_ADV_ACTIVITY:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            //walkie_adv_info.actv_idx = param->actv_idx;
            if (actv_idx == 1)
            { // create 2 adv idx, actv_idx= 1 is interval 20ms ,for 6 deivce, act_idx=2 is interval 40 ms
                walkie_adv_info.para.period_cfg.interval_min = WALKIE_PER_T_1;
                walkie_adv_info.para.period_cfg.interval_max = WALKIE_PER_T_1;
                bes_ble_walkie_adv_creat((uint8_t *)&walkie_adv_info.para);
            }else if (actv_idx == 2)
            {
                walkie_adv_info.para.type = WALKIE_GAPM_ADV_TYPE_EXTENDED;
                walkie_adv_info.para.adv_param.prim_cfg.adv_intv_min = WALKIE_EXT_T_1;
                walkie_adv_info.para.adv_param.prim_cfg.adv_intv_max = WALKIE_EXT_T_1;
                bes_ble_walkie_adv_creat((uint8_t *)&walkie_adv_info.para);
            }else if (actv_idx == 3)
            {
                // create adv idx is only EXT adv use for build
                walkie_adv_info.actv_idx = 3;
                walkie_adv_info.para.type = WALKIE_GAPM_ADV_TYPE_PERIODIC;
                walkie_adv_info.para.adv_param.prim_cfg.adv_intv_min = WALKIE_PER_EXT_T;
                walkie_adv_info.para.adv_param.prim_cfg.adv_intv_max = WALKIE_PER_EXT_T;
            }
        }
        break;
    case WALKIE_GAPM_CREATE_SCAN_ACTIVITY:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            walkie_scan_info.actv_idx = actv_idx;
        }
        break;
    case WALKIE_GAPM_CREATE_PERIOD_SYNC_ACTIVITY:
    {
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            walkie_gap_data_t gap_data = {0};
            for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
            {
                if (walkie_per_info.device_info[i].actv_enable && (walkie_per_info.device_info[i].state == ACTV_STATE_STARTING))
                {
                    walkie_per_info.device_info[i].actv_idx = actv_idx;
                    memcpy(walkie_per_info.para.adv_addr.addr, walkie_per_info.device_info[i].addr, WALKIE_BD_ADDR_LEN);
                    break;
                }
            }
            gap_data.addr = walkie_per_info.para.adv_addr.addr;
            gap_data.actv_idx = actv_idx;

            walkie_event_cb(WALKIE_GAP_PER_ACTV_CREATE, &gap_data);
            bes_ble_walkie_periodic_sync_enable(actv_idx, (uint8_t *)&walkie_per_info.para);
        }
    }
    break;
    case WALKIE_GAPM_START_ACTIVITY:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            if ((actv_idx == walkie_adv_info.actv_idx) && (!walkie_adv_info.duration))
            {
                walkie_adv_info.actv_enable = true;
            }
            else if (actv_idx == walkie_scan_info.actv_idx)
            {
                walkie_scan_info.actv_enable = true;
            }
        }
        break;
    case WALKIE_GAPM_STOP_ACTIVITY:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            if (actv_idx == walkie_adv_info.actv_idx)
            {
                walkie_adv_info.actv_enable = false;
                if (walkie_adv_info.duration)
                {
                    walkie_set_adv_data(WALKIE_GAPM_SET_ADV_DATA, WALKIE_GAP_DATA_END, NULL, 0);
                }
                if (walkie_adv_info.adv_restart_flag)
                {
                    wt_ticks_set_hwtimer_start_check(true);
                    walkie_adv_info.adv_restart_flag = false;
                }
                else
                {
                    walkie_clear_link();
                }
            }
            else if (actv_idx == walkie_scan_info.actv_idx)
            {
                walkie_scan_info.actv_enable = false;
                walkie_clear_link();
            }
            else
            {
                for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
                {
                    if (walkie_per_info.device_info[i].actv_idx == actv_idx)
                    {
                        walkie_per_info.device_info[i].state = ACTV_STATE_STOPING;
                        walkie_per_info.device_info[i].pk_start_flg = false;
                        walkie_periodic_sync_delete(actv_idx);
                        break;
                    }
                }
            }
            if (walkie_adv_info.actv_enable == false && walkie_scan_info.actv_enable == false)
            {
                walkie_event_cb(WALKIE_GAP_WAIT_WRITE_WL, NULL);
            }
        }
        else
        {
            walkie_clear_link();
        }
        break;
    case WALKIE_GAPM_DELETE_ACTIVITY:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            if ((actv_idx != walkie_adv_info.actv_idx) && (actv_idx != walkie_scan_info.actv_idx))
            {
                for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
                {
                    if (walkie_per_info.device_info[i].actv_idx == actv_idx)
                    {
                        walkie_event_cb(WALKIE_GAP_PER_SYNC_STOPED, &walkie_per_info.device_info[i].actv_idx);
                        walkie_per_info.device_info[i].actv_enable = false;
                        walkie_per_info.device_info[i].state = ACTV_STATE_IDLE;
                        memset(&walkie_per_info.device_info[i], 0, sizeof(walkie_per_info.device_info[i]));
                        walkie_per_info.device_info[i].rssi.rssi_average = WALKIE_INVALID_STRENGTH;
                        break;
                    }
                }
            }
            walkie_clear_link();
        }
        else
        {
            if(walkie_addr.gap_status == WALKIE_GAP_DEL_ALL_LINK)
            {
                walkie_periodic_sync_delete(actv_idx);
            }
        }
        break;
    case WALKIE_GAPM_SET_ADV_DATA:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            if ((walkie_adv_info.para.type == WALKIE_GAPM_ADV_TYPE_PERIODIC) && (!walkie_adv_info.actv_enable) 
                && (walkie_adv_info.actv_idx != 3))
            {//actv_idx 3 is a EXT adv use for build networks
                walkie_set_adv_data(WALKIE_GAPM_SET_PERIOD_ADV_DATA, WALKIE_GAP_DATA_INVALIE, NULL, 0);
                break;
            }else if (walkie_adv_info.actv_idx == 3)
            {
                if (!walkie_adv_info.actv_enable && walkie_addr.gap_status == WALKIE_GAP_NO_STATUS)
                {
                    bes_ble_walkie_adv_enable(walkie_adv_info.duration, walkie_adv_info.max_adv_evt,walkie_adv_info.actv_idx);
                }
            }
        }
        if(walkie_adv_info.actv_idx == 3)
        {
            break;
        }
    // FALLTHROUGH
    case WALKIE_GAPM_SET_PERIOD_ADV_DATA:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            if (!walkie_adv_info.actv_enable && walkie_addr.gap_status == WALKIE_GAP_NO_STATUS)
            {
                bes_ble_walkie_adv_enable(walkie_adv_info.duration, walkie_adv_info.max_adv_evt, walkie_adv_info.actv_idx);
            }
        }
        break;
    case WALKIE_GAPM_SET_WL:
        if (status == WALKIE_GAP_ERR_NO_ERROR)
        {
            if (walkie_adv_info.para.type == WALKIE_GAPM_ADV_TYPE_PERIODIC)
            {
                bes_ble_walkie_set_device_list(WALKIE_GAPM_SET_PAL, (uint8_t *)&walkie_addr.addr_list[0], walkie_addr.addr_num);
            }
        }
        if (audio_adv_type == WALKIE_GAP_EXT_ADV && walkie_adv_info.para.type != WALKIE_GAPM_ADV_TYPE_PERIODIC)
        {
            walkie_event_cb(WALKIE_GAP_INIT_DONE, &status);
        }
        break;
    case WALKIE_GAPM_SET_PAL:
        if ((audio_adv_type == WALKIE_GAP_PER_ADV))
        {
            walkie_event_cb(WALKIE_GAP_INIT_DONE, &status);
        }
        break;
    default:
        break;
    }

    return WALKIE_KE_MSG_CONSUMED;
}

int walkie_activity_stopped_ind_handler(uint8_t actv_idx)
{
    if ((actv_idx != walkie_adv_info.actv_idx)
          && (actv_idx != walkie_scan_info.actv_idx))
    {
       for(int i = 0; i < WALKIE_DEVICE_MAX; i++)
       {
            if(walkie_per_info.device_info[i].actv_idx == actv_idx)
            {
                if ((walkie_per_info.device_info[i].state >= ACTV_STATE_STARTED) && (walkie_per_info.device_count > 0))
                {
                    walkie_per_info.device_count--;
                }
                walkie_per_info.device_info[i].state = ACTV_STATE_STOPING;
                walkie_per_info.device_info[i].pk_start_flg = false;
                walkie_event_cb(WALKIE_GAP_PER_SYNC_LOST, &walkie_per_info.device_info[i].actv_idx);
                bes_ble_walkie_delete_activity(actv_idx);
                break;
            }
        }
    }

    return (WALKIE_KE_MSG_CONSUMED);
}

static bool walkie_gapm_adv_report_filter(WALKIE_ADV_TYPE_E repot_type, uint8_t actv_idx,
        uint8_t *addr, walkie_data_header_t *header)
{
    bool *start_flg = NULL;
    uint8_t *prev_num = NULL;
    uint8_t *rev_addr = NULL;
    uint16_t *recv_pack_num = NULL;
    uint16_t *expect_pack_num = NULL;


    // Get filter condition data based on report type
    if (repot_type == WALKIE_GAP_EXT_ADV)
    {
        if (actv_idx == walkie_scan_info.actv_idx)
        {
            start_flg = &walkie_scan_info.pk_start_flg;
            prev_num = &walkie_scan_info.prev_pack_num;
            rev_addr = walkie_scan_info.rev_device;
        }
    }
    else
    {
        for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            if (walkie_per_info.device_info[i].actv_idx == actv_idx)
            {
                start_flg = &walkie_per_info.device_info[i].pk_start_flg;
                prev_num = &walkie_per_info.device_info[i].prev_pack_num;
                recv_pack_num = &walkie_per_info.device_info[i].recv_pack_num;
                expect_pack_num = &walkie_per_info.device_info[i].except_pack_num;
                break;
            }
        }
    }
    if (start_flg == NULL)
    {
        TRACE(0, "%s:recv error actv index %d, type=%d", WALKIE_LOG_T, actv_idx, repot_type);
        return false;
    }
    // Receive packets must start with start packets
    if ((*start_flg) || ((!*start_flg) && \
                         ((header->pacet_type == WALKIE_GAP_DATA_START)||(header->pacet_type == WALKIE_GAP_DATA_AUDIO) || \
                          (header->pacet_type == WALKIE_GAP_DATA_CUSTOM)||(header->pacet_type == WALKIE_GAP_DATA_MUTE))))
    {
        // Half-duplex mode only accepts data from one device,
        // preventing data from other devices from being inserted
        if (repot_type == WALKIE_GAP_EXT_ADV)
        {
            if (!ADDR_IS_EMPTY(rev_addr) && memcmp(addr, rev_addr, WALKIE_BD_ADDR_LEN))
            {
                return false;
            }
        }
        if (!*start_flg)
        {
            *prev_num = header->pacet_num;
            *recv_pack_num = 1;
            *expect_pack_num = 1;
            *start_flg = true;
            return true;
        }else{
            // filter duplicate packets
            if (*prev_num != header->pacet_num)
            {
                if (actv_idx != walkie_scan_info.actv_idx)
                {
                    *recv_pack_num += 1;
                    if (*prev_num < header->pacet_num)
                    {
                        *expect_pack_num += header->pacet_num - *prev_num;
                    }
                    else
                    {
                        *expect_pack_num += 0xFF - *prev_num + header->pacet_num;
                    }
                    uint8_t sn_error = 0;
                    if (header->pacet_num!=0)
                    {
                        sn_error = (*prev_num)&&(!(*prev_num == header->pacet_num-1));
                    }
                    else
                    {
                        sn_error = (*prev_num)&&(*prev_num!=0xFF);
                    }
                    if (sn_error)
                    {
                        TRACE(3,"W-T-DATA:recv per adv act_idx=%d sn_error=%d sn=%d,last_sn=%d,",actv_idx,sn_error,header->pacet_num,*prev_num);
                    }
                }

                *prev_num = header->pacet_num;
                if (header->pacet_type == WALKIE_GAP_DATA_START)
                {
                    // Receive start packet to save parameters
                    if(repot_type == WALKIE_GAP_EXT_ADV)
                    {
                        memcpy(rev_addr, addr, WALKIE_BD_ADDR_LEN);
                    }
                }
                else if (header->pacet_type == WALKIE_GAP_DATA_END)
                {
                    // Receive the end packet to clear the parameters
                    if (repot_type == WALKIE_GAP_EXT_ADV)
                    {
                        memset(rev_addr, 0, WALKIE_BD_ADDR_LEN);
                    }
                }
                return true;
            }
        }
    }

    return false;
}

static void walkie_gapm_audio_data_handler(uint8_t *data , uint8_t actv_idx, uint8_t *addr, uint8_t length)
{
    walkie_route_path_info_t audio_route_path = {0};
    uint8_t my_ctrl = wt_white_list_get_ctrl_header();
    bool is_contain_mute = false;
    uint8_t send_node_short_addr = wt_white_list_get_short_addr_by_addr(addr);
    for (uint16_t offset = sizeof(walkie_data_header_t); offset< length;)
    {
        uint8_t count = 0;
        uint8_t* buff = data + offset;
        uint8_t first_frame_rt = (buff[count] & 0xf0) >> 4;
        uint8_t ctrl = buff[count++] & 0x0f;
        uint16_t group_id = 0;
#ifdef WT_ROUTE_ENABLE
        uint8_t route_header_len = 0;
        uint16_t dest = 0;
#endif
        uint8_t audio_sn = 0;
        uint8_t audio_data_len = 0;
        uint8_t *audio_data_ptr = NULL;
        uint8_t res = 0;
        first_frame_rt = (first_frame_rt == 0) ? 0xFF : first_frame_rt ;
        if (ctrl & WT_CTRL_GROUP_BIT)
        {
            group_id = ((*(buff + count)) << 8) | (*(buff + count + 1));
            count += 2;
#if (WALKIE_CTRL_DEBUG_ENABLE)
            TRACE(0, "W-T-DATA:group_id:%04x, curgroup id: %04x, actv idx:%d", group_id, wt_network_get_status()->group_id, param->actv_idx);
#endif
            if ((my_ctrl & WT_CTRL_GROUP_BIT ) && wt_group_check(group_id))
            {
                res |= 0x01;
            }
            else
            {
                res &= ~0x01;
            }
        }
#ifdef WT_ROUTE_ENABLE
        if (ctrl & WT_CTRL_ROUTE_BIT)
        {
            uint32_t route_path_result = 0;
            route_header_len = buff[count++];
            if (my_ctrl & WT_CTRL_ROUTE_BIT)
            {
                // TODO:
                walkie_route_path_info_init(&audio_route_path, &buff[count], route_header_len);
                if(audio_route_path.origin_addr >= WALKIE_DEVICE_MAX)
                {
                    TRACE(0, "W-T-DATA:recv error src_id:%x drop it", audio_route_path.origin_addr);
                    return ;
                }
                if(audio_route_path.origin_addr == send_node_short_addr)
                {
                    is_contain_mute = true;
                }
                route_path_result = walkie_route_get_dest_by_route_path(&audio_route_path);
                if ((route_path_result & 0x01) == 0x01)
                {
                    //trans address save data
                    if (audio_route_path.hop < WALKIE_ROUTE_HOP_MAX_COUNT)
                    {
                        res |= 0x10;
                        dest = (uint16_t)(route_path_result>>16);
                    }
                }
                if ((route_path_result & 0x10) == 0x10)
                {
                    res |= 0x01;
                }
                else
                {
                    res &= ~0x01;
                }
#if (WALKIE_ROUTE_DEBUG_ENABLE)
                TRACE(0, "W-T-DATA:ori:%x, hop:%x ,count:%d ,dst%d", audio_route_path.origin_addr, audio_route_path.hop, count,dest);
                DUMP8("%02x ", audio_route_path.group_addrs, audio_route_path.nums);
#endif
            }
            count += route_header_len;
        }
#endif
        if ((ctrl == my_ctrl && my_ctrl == WT_CTRL_PUBLIC_BIT ) || ctrl == 0)
        {
            res |= 0x01;
        }

        audio_sn = ((walkie_data_header_t *)data)->pacet_num;

        audio_data_len = buff[count++];
        audio_data_ptr = &buff[count];
        count += audio_data_len;

        if (res & 0x01)
        {
            walkie_gap_data_t audio_data = {0};
            audio_data.actv_idx = actv_idx;
            audio_data.pacet_num = audio_sn;
            audio_data.data_len  = audio_data_len;
            audio_data.data      = audio_data_ptr;
            audio_data.audio_src_id = audio_route_path.origin_addr;
            audio_data.first_frame_rt = first_frame_rt;
#ifdef WT_ROUTE_ENABLE
            audio_data.res       = res;
            audio_data.route_dest = dest;
            audio_data.group_id   = group_id;
            audio_data.ctrl_header = ctrl;
            audio_data.hop        = audio_route_path.hop;
#endif
            walkie_event_cb(WALKIE_GAP_AUDIO_DATA, &audio_data);
        }
#ifdef WT_ROUTE_ENABLE
        if (res & 0x10)
        {
            wt_media_route_header_t route_header = {0};
            route_header.audio_src_id = audio_route_path.origin_addr;
            route_header.audio_sn = audio_sn;
            route_header.res       = res;
            route_header.route_dest = dest;
            route_header.group_id   = group_id;
            route_header.ctrl_header = ctrl;
            route_header.hop        = audio_route_path.hop;
            wt_audio_forward_audio_data_on_receive(audio_data_ptr, audio_data_len, &route_header);
        }
#endif
        offset += count;
        //DUMP8("%02x ", buff + offset, count);
    }
    if(is_contain_mute)
    {
        walkie_gap_data_t audio_data = {0};
        audio_data.data = &send_node_short_addr;
        walkie_event_cb(WALKIE_GAP_MUTE_DATA, &audio_data);
    }
}

static int walkie_adv_report_handler(uint8_t *data , uint8_t actv_idx, uint8_t *addr, int8_t rssi, uint8_t length)
{
    bool report_data_flag = false;
    walkie_data_header_t *data_header = (walkie_data_header_t *)data;

    if (!walkie_event_cb)
    {
        return WALKIE_KE_MSG_CONSUMED;
    }

    if (data_header->data_type != WALKIE_GAP_AD_TYPE_WALKIE)
    {
        return WALKIE_KE_MSG_CONSUMED;
    }

    walkie_gap_data_t audio_data = {0};
    audio_data.actv_idx  = actv_idx;
    if(actv_idx == walkie_scan_info.actv_idx)
    {
        audio_data.addr      = addr;
        if (data_header->pacet_type == WALKIE_GAP_DATA_DEV_INFO)
        {
            if (wt_network_get_status()->network_status == WALKIE_TALKIE_BUILDING && (rssi < walkie_scan_info.rssi && walkie_scan_info.rssi != WALKIE_INVALID_RSSI))
            {
                TRACE(0,"[%s %d]%d  %d",__func__,__LINE__,rssi,walkie_scan_info.rssi);
                return WALKIE_KE_MSG_CONSUMED;
            }
            report_data_flag = true;
        }
        else
        {
            report_data_flag = walkie_gapm_adv_report_filter(WALKIE_GAP_EXT_ADV,actv_idx,
                               addr, data_header);
        }

        for (int i = 0; i < walkie_scan_info.lifter_dev_num; i++)
        {
            if (ADDR_IS_SAME(addr, walkie_scan_info.lifter_dev_list[i].addr))
            {
                walkie_gapm_update_device_rssi(&walkie_scan_info.lifter_dev_list[i].rssi, rssi);
                break;
            }
        }
    }
    else
    {
        for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            if (walkie_per_info.device_info[i].actv_idx == actv_idx)
            {
                audio_data.addr =  walkie_per_info.device_info[i].addr;
                walkie_gapm_update_device_rssi(&walkie_per_info.device_info[i].rssi, rssi);
                break;
            }
        }
        report_data_flag = walkie_gapm_adv_report_filter(WALKIE_GAP_PER_ADV, actv_idx,
                           addr, data_header);
    }

    if (report_data_flag)
    {
        audio_data.actv_idx  = actv_idx;
        audio_data.rssi      = rssi;
        audio_data.pacet_num = data_header->pacet_num;
        audio_data.data_len  = length - sizeof(walkie_data_header_t);
        audio_data.data      = data + sizeof(walkie_data_header_t);

        if (data_header->pacet_type == WALKIE_GAP_DATA_DEV_INFO)
        {
            walkie_event_cb(WALKIE_GAP_FIND_DEV, &audio_data);
        }
        else if (data_header->pacet_type == WALKIE_GAP_DATA_CUSTOM)
        {
            walkie_event_cb(WALKIE_GAP_CUSTOM_DATA, &audio_data);
        }
        else if (data_header->pacet_type == WALKIE_GAP_DATA_START)
        {
            walkie_event_cb(WALKIE_GAP_START_DATA, &audio_data);
        }
        else if (data_header->pacet_type == WALKIE_GAP_DATA_END)
        {
            walkie_event_cb(WALKIE_GAP_END_DATA, &audio_data);
        }
        else if (data_header->pacet_type == WALKIE_GAP_DATA_AUDIO)
        {
            walkie_gapm_audio_data_handler(data, actv_idx, addr, length);
        }
        else if (data_header->pacet_type == WALKIE_GAP_DATA_MUTE)
        {
            walkie_event_cb(WALKIE_GAP_MUTE_DATA, &audio_data);
        }
    }
    return WALKIE_KE_MSG_CONSUMED;
}

int walkie_per_sync_established_handler(uint8_t actv_idx)
{
	walkie_event_cb(WALKIE_GAP_PER_SYNC_EST, &actv_idx);
    for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (walkie_per_info.device_info[i].actv_idx == actv_idx)
        {
            walkie_per_info.device_count++;
            walkie_per_info.device_info[i].state = ACTV_STATE_STARTED;
            walkie_per_info.device_info[i].rssi.rssi_average = WALKIE_INVALID_STRENGTH;
            break;
        }
    }
    return WALKIE_KE_MSG_CONSUMED;
}

void walkie_talkie_conflict_cb(uint8_t* pbuf, uint32_t length)
{
    hci_dbg_walkie_talkie_conflict_evt *conflict_evt = (hci_dbg_walkie_talkie_conflict_evt *)pbuf;
    walkie_talkie_conflict_t conflict_param = {0};
    uint8_t actv_idx = conflict_evt->sync_hdl - 1;/*act_idx 1 scan,2 adv, per sync start from 3*/
    if (conflict_evt->opcode  == HCI_DBG_WALKIE_TALKIE_CONFLICT_EVT_SUBCODE)
    {
        for (size_t i = 0; i < WALKIE_DEVICE_MAX; i++)
        {
            if (walkie_per_info.device_info[i].actv_idx == actv_idx)
            {
                walkie_per_info.device_info[i].conflict_event_count += 1;
                conflict_param.actv_idx = actv_idx;
                conflict_param.conflict_event_count = walkie_per_info.device_info[i].conflict_event_count;
                walkie_event_cb(WALKIE_CONFLICT_EVENT, (void *)&conflict_param);
                break;
            }
        }
    }
}

bes_if_walie_gap_cb_func_t walkie_gap_cb_func =
{
    .cmp_evt_handler = walkie_cmp_evt_handler,
    .adv_handler = walkie_adv_report_handler,
    .stop_ind = walkie_activity_stopped_ind_handler,
    .per_sync_est_evt = walkie_per_sync_established_handler,
};

void walkie_ble_gap_init(WALKIE_ADV_TYPE_E adv_type, walkie_ble_gap_event_cb event_cb)
{
    TRACE(3, "%s:%s:adv type = %d, start", WALKIE_LOG_T,__func__,adv_type);
    walkie_event_cb = event_cb;

    bes_ble_walkie_ble_gapm_task_init(&walkie_gap_cb_func);
    wt_local_ble_addr = factory_section_get_ble_address();
    ASSERT(wt_local_ble_addr,"Local Address Err!");
    TRACE(0,"W-T-G:Local Address:");
    DUMP8("%02x ",wt_local_ble_addr, 6);

    bes_ble_walkie_scan_creat(BLE_STATIC_ADDR);

    if (adv_type == WALKIE_GAP_PER_ADV)
    {
        walkie_adv_info.para.type = WALKIE_GAPM_ADV_TYPE_PERIODIC;
        walkie_adv_info.para.adv_param.prim_cfg.adv_intv_min = WALKIE_PER_EXT_T;
        walkie_adv_info.para.adv_param.prim_cfg.adv_intv_max = WALKIE_PER_EXT_T;
    }
    else
    {
        walkie_adv_info.para.type = WALKIE_GAPM_ADV_TYPE_EXTENDED;
        walkie_adv_info.para.adv_param.prim_cfg.adv_intv_min = WALKIE_EXT_T;
        walkie_adv_info.para.adv_param.prim_cfg.adv_intv_max = WALKIE_EXT_T;
    }
    bes_ble_walkie_adv_creat((uint8_t *)&walkie_adv_info.para);

    // bes_bt_register_hci_vendor_event_callback(walkie_talkie_conflict_cb);
    TRACE(0, "%s:%s,para.type = %d, end!", WALKIE_LOG_T, __FUNCTION__, walkie_adv_info.para.type);
}

void walkie_ble_gap_deinit(void)
{
    TRACE(0, "[%s]%s: start", WALKIE_LOG_T, __FUNCTION__);
    if (walkie_adv_info.actv_idx != 0xFF)
    {
        walkie_adv_delete();
    }
}

void walkie_ble_gap_reinit(void)
{
     bes_ble_walkie_adv_creat((uint8_t *)&walkie_adv_info.para);
}

void walkie_adv_start(uint8_t *def_dev_info_data, uint8_t data_len)
{
    if (walkie_adv_info.actv_idx == 0xFF)
    {
        TRACE(0, "%s:%s: adv actv_idx invalid!!!", WALKIE_LOG_T,__FUNCTION__);
        return;
    }

    walkie_adv_info.duration = 0;
    if (walkie_adv_info.para.type == WALKIE_GAPM_ADV_TYPE_PERIODIC)
    {
        walkie_set_adv_data(WALKIE_GAPM_SET_ADV_DATA, WALKIE_GAP_DATA_DEV_INFO, def_dev_info_data, data_len);
    }
    else
    {
        walkie_set_adv_data(WALKIE_GAPM_SET_ADV_DATA, WALKIE_GAP_DATA_START, NULL, 0);
    }

    TRACE(0, "%s: %s,send data len %d ok", WALKIE_LOG_T,__func__, data_len);
}


void walkie_select_optimal_adv_activity(const walkie_gap_adaptive_param_t *param)
{
    walkie_adv_info.actv_idx = param->actv_idx;
    if (param->max_mtu_size)
    {
        bt_drv_reg_op_wt_pa_data_len_set(param->max_mtu_size);
    }
}

void walkie_adv_start_type(WALKIE_DATA_TYPE_E type, uint8_t *def_dev_info_data, uint8_t data_len)
{
    if (walkie_adv_info.actv_idx == 0xFF)
    {
        TRACE(0, "%s:%s: adv actv_idx invalid!!!", WALKIE_LOG_T,__FUNCTION__);
        return;
    }

    walkie_adv_info.duration = 0;
    walkie_set_adv_data(WALKIE_GAPM_SET_ADV_DATA, type, def_dev_info_data, data_len);

    TRACE(0, "%s: %s,send data len %d ok", WALKIE_LOG_T,__func__, data_len);
}

void walkie_adv_stop(void)
{
    if (walkie_adv_info.actv_idx == 0xFF)
    {
        TRACE(0, "%s:%s: adv actv_idx invalid!!!", WALKIE_LOG_T, __FUNCTION__);
        return;
    }

    TRACE(0, "%s:%s",WALKIE_LOG_T, __FUNCTION__ );
    if (walkie_adv_info.actv_enable == true)
    {
        if (walkie_adv_info.para.type != WALKIE_GAPM_ADV_TYPE_PERIODIC)
        {
            walkie_adv_info.duration = 50;
        }
        walkie_adv_disenable();
    }
}

void walkie_set_adv_restart_flag(bool flag)
{
    walkie_adv_info.adv_restart_flag = flag;
}

void walkie_send_data(WALKIE_DATA_TYPE_E packet_type,uint8_t *p_data, uint16_t data_len)
{
    uint8_t adv_type = WALKIE_GAPM_SET_ADV_DATA;

    if (walkie_adv_info.actv_idx == 0xFF)
    {
        TRACE(0, "%s:%s,adv actv_idx invalid!!!", WALKIE_LOG_T,__FUNCTION__);
        return;
    }

    if (walkie_adv_info.actv_enable == false)
    {
        TRACE(0, "%s:%s,adv is disenable, not send data!!!",WALKIE_LOG_T,__FUNCTION__);
        return;
    }

    if ((walkie_adv_info.para.type == WALKIE_GAPM_ADV_TYPE_PERIODIC) && (packet_type != WALKIE_GAP_DATA_DEV_INFO))
    {
        adv_type = WALKIE_GAPM_SET_PERIOD_ADV_DATA;
    }

    walkie_set_adv_data(adv_type, packet_type, p_data, data_len);
    //TRACE(0, "%s: %s,send data: adv type %d, packet type %d ok", WALKIE_LOG_T,__FUNCTION__, adv_type, packet_type);
}

void walkie_update_adv_prim_cfg(uint32_t adv_intv_min,uint32_t adv_intv_max)
{
    walkie_adv_info.para.adv_param.prim_cfg.adv_intv_min = adv_intv_min;
    walkie_adv_info.para.adv_param.prim_cfg.adv_intv_max = adv_intv_max;
    TRACE(0, "%s:interval min = %d, max = %d",WALKIE_LOG_T, walkie_adv_info.para.adv_param.prim_cfg.adv_intv_min,
          walkie_adv_info.para.adv_param.prim_cfg.adv_intv_max);
}

void walkie_update_adv_period_cfg(uint16_t interval_min,uint16_t interval_max)
{
    walkie_adv_info.para.period_cfg.interval_min = interval_min;
    walkie_adv_info.para.period_cfg.interval_max = interval_max;
    TRACE(0, "%s:interval min = %d, max = %d",WALKIE_LOG_T, walkie_adv_info.para.period_cfg.interval_min,
          walkie_adv_info.para.period_cfg.interval_max);
}

void walkie_scan_start()
{
    walkie_scan_para_t* p_wt_scan_info = &walkie_scan_info;

    if (p_wt_scan_info->actv_idx == 0xFF)
    {
        TRACE(0, "%s:%s, scan actv_idx invalid!!!", WALKIE_LOG_T,__FUNCTION__);
        return;
    }

    TRACE(0, "%s:%s", WALKIE_LOG_T,__func__);
    if (p_wt_scan_info->actv_enable == false)
    {
        bes_ble_walkie_scan_enable(p_wt_scan_info->actv_idx,(uint8_t *)&p_wt_scan_info->para);
    }
}

void walkie_scan_stop()
{
    walkie_scan_para_t* p_wt_scan_param = &walkie_scan_info;

    if (p_wt_scan_param->actv_idx == 0xFF)
    {
        TRACE(0, "[%s]%s: scan actv_idx invalid!!!", WALKIE_LOG_T,__FUNCTION__);
        return;
    }

    TRACE(0, "%s:%s", WALKIE_LOG_T,__func__);
    if (p_wt_scan_param->actv_enable == true)
    {
        walkie_scan_disenable(p_wt_scan_param->actv_idx);
    }
}

void walkie_update_scan_param_1m(uint16_t scan_intv,uint16_t scan_wd)
{
    walkie_scan_info.para.scan_param_1m.scan_intv = scan_intv;
    walkie_scan_info.para.scan_param_1m.scan_wd = scan_wd;
    TRACE(0, "%s:scan interval = %d scan window = %d",WALKIE_LOG_T, walkie_scan_info.para.scan_param_1m.scan_intv,
          walkie_scan_info.para.scan_param_1m.scan_wd);
}

void walkie_per_sync_status_check(void)
{
    for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (walkie_per_info.device_info[i].actv_enable)
        {
            if (walkie_per_info.device_info[i].state == ACTV_STATE_STARTING)
            {
                walkie_per_info.device_info[i].wt_per_sync_count++;
                if (walkie_per_info.device_info[i].wt_per_sync_count>=5)
                {
                    TRACE(0, "%s:syncing timeout stop per sync!", WALKIE_LOG_T);
                    DUMP8("%02x ", walkie_per_info.device_info[i].addr, WALKIE_BD_ADDR_LEN);
                    walkie_per_sync_stop(walkie_per_info.device_info[i].actv_idx);
                    walkie_per_info.device_info[i].wt_per_sync_count = 0;
                }
            }
            if (walkie_per_info.device_info[i].state == ACTV_STATE_STOPING)
            {
                walkie_per_info.device_info[i].wt_per_sync_count++;
                if (walkie_per_info.device_info[i].wt_per_sync_count>=5)
                {
                    TRACE(0, "%s:sync stop fail delete act_idx!", WALKIE_LOG_T);
                    DUMP8("%02x ", walkie_per_info.device_info[i].addr, WALKIE_BD_ADDR_LEN);
                    walkie_periodic_sync_delete(walkie_per_info.device_info[i].actv_idx);
                    walkie_per_info.device_info[i].wt_per_sync_count = 0;
                }
            }
        }
    }
}

bool walkie_per_sync_start(const uint8_t *addr)
{
    bool ret = false;

    TRACE(0, "%s:per_sync_start", WALKIE_LOG_T);
    for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (walkie_per_info.device_info[i].actv_enable)
        {
            if (walkie_per_info.device_info[i].state < ACTV_STATE_STARTED)
            {
                TRACE(0, "%s:Other syncs are being created!", WALKIE_LOG_T);
                return ret;
            }

            if (ADDR_IS_SAME(addr, walkie_per_info.device_info[i].addr))
            {
                TRACE(0, "%s:The device has been synchronized!", WALKIE_LOG_T);
                DUMP8("%02x ", addr, WALKIE_BD_ADDR_LEN);
                return ret;
            }
        }
    }

    bes_ble_walkie_periodic_sync_create(BLE_STATIC_ADDR);

    for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (walkie_per_info.device_info[i].actv_enable == false)
        {
            walkie_per_info.device_info[i].actv_enable = true;
            walkie_per_info.device_info[i].state = ACTV_STATE_STARTING;
            memcpy(walkie_per_info.device_info[i].addr, addr, WALKIE_BD_ADDR_LEN);
            break;
        }
    }
    return true;
}

void walkie_per_sync_stop(uint8_t actv_idx)
{
    for (int i = 0; i < WALKIE_DEVICE_MAX; i++)
    {
        if (walkie_per_info.device_info[i].actv_idx == actv_idx)
        {
            walkie_periodic_sync_disenable(actv_idx);
            break;
        }
    }
}

int walkie_add_device_to_list(const walkie_bdaddr_t *bdaddr, uint8_t size)
{
    if (!bdaddr || !size)
    {
        TRACE(0, "%s: %s,bdaddr=%p, size=%d!",WALKIE_LOG_T, __FUNCTION__, bdaddr, size);
        return -1;
    }

    if ((walkie_addr.addr_num + size) > WALKIE_DEVICE_MAX)
    {
        TRACE(0, "[%s][ERROR]%s: list is full, max_num=%d, addr_num=%d, size=%d",
              __FUNCTION__, WALKIE_LOG_T, WALKIE_DEVICE_MAX, walkie_addr.addr_num, size);
        return -1;
    }

    if (walkie_scan_info.actv_enable || walkie_adv_info.actv_enable)
    {
        TRACE(0, "[%s][ERROR]%s: act is enable not set addr list, scan_en=%d, adv_en=%d", __FUNCTION__, WALKIE_LOG_T,
              walkie_adv_info.actv_enable, walkie_scan_info.actv_enable);
        return -1;
    }

    memcpy(&walkie_addr.addr_list[walkie_addr.addr_num], bdaddr, sizeof(walkie_gap_bdaddr_t)*size);
    walkie_addr.addr_num += size;

    //set white list
    bes_ble_walkie_set_device_list(WALKIE_GAPM_SET_WL, (uint8_t *)&walkie_addr.addr_list[0], walkie_addr.addr_num);

    TRACE(0, "%s: %s num=%d!", WALKIE_LOG_T,__FUNCTION__, walkie_addr.addr_num);
    return 0;
}

void walkie_clear_device_list(void)
{
    memset(&walkie_addr, 0, sizeof(walkie_addr));
    bes_ble_walkie_set_device_list(WALKIE_GAPM_SET_WL, (uint8_t *)&walkie_addr.addr_list[0], walkie_addr.addr_num);
    TRACE(0, "[%s][%d]%s: num=%d!", __FUNCTION__, __LINE__, WALKIE_LOG_T, walkie_addr.addr_num);
    walkie_addr.addr_num = 0;
}

uint8_t walkie_get_current_per_interval()
{
    if (walkie_adv_info.actv_idx == 2)
    {
        return WALKIE_PER_T_1;
    }
    else
    {
        return WALKIE_PER_T;
    }
}

void walkie_ble_gap_del_link(WALKIE_GAP_STATUS flag)
{
    walkie_addr.gap_status = flag;
    walkie_clear_link();
}

void walkie_set_scan_rssi(int8_t rssi)
{
    if (rssi > -127 && rssi < 20)
    {
        walkie_scan_info.rssi = rssi ;
    }
    else
    {
        TRACE(0, "rssi is invalid %d",rssi);
    }
}

void walkie_set_scan_type(uint8_t type)
{
    if (type <= 5)
    {
        TRACE(1,"scan cur type:%d next type %d",walkie_scan_info.para.type, type);
        walkie_scan_info.para.type = type;
    }
    else
    {
        TRACE(0, "type is invalid");
    }
}

void walkie_stop_pa(uint8_t actv_idx)
{
    walkie_periodic_sync_disenable(actv_idx);
}

bool walkie_get_scan_status()
{
    return walkie_scan_info.actv_enable;
}

bool walkie_get_adv_status()
{
    return walkie_adv_info.actv_enable;
}

void walkie_set_adv_coded_params(int coded, int per_interval, int ext_interval)
{
}
