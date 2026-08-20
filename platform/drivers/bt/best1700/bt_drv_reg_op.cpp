/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
//Common
#include <string.h>
#include <besbt_string.h>
#include "hal_chipid.h"
#include "hal_intersys.h"
#include "math.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_internal.h"
#include "bt_drv_interface.h"
#include "bt_drv.h"
#include "hal_iomux.h"

#ifdef __BT_RAMRUN_NEW__
#ifdef __ANT_DRIVER_SUPPORT__
#include "bt_drv_ant_ramrun_symbol_1700.h"
#else
#include "bt_drv_ramrun_symbol_1700.h"
#endif // __ANT_DRIVER_SUPPORT__
#else
#include "bt_patch_1700_t0.h"
#include "bt_drv_symbol_1700_t0.h"
#endif // __BT_RAMRUN_NEW__

//CHIP related
#include "bt_drv_1700_internal.h"
#include "bt_1700_reg_map.h"
#include "bt_drv_1700_config.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)

/***************************************************************************
*
*Warning: Prohibit reading and writing EM memory in Bluetooth drivers
*
*****************************************************************************/
#ifndef MCU_WAKEUP_BT_V2
#error Warning 1502p only support MCU_WAKEUP_BT_V2
#endif // MCU_WAKEUP_BT_V2

static uint32_t reg_op_clk_enb = 0;
static volatile uint8_t bt_sleep_lock_cnt = 0;

#define BT_DRV_REG_OP_FORCE_WAKE_ENB()  do{\
                                            uint32_t op_clk_lock = int_lock(); \
                                            uint32_t local_enb = reg_op_clk_enb; \
                                            bool need_en_wait_rsp = false; \
                                            if (local_enb == 0){ \
                                                bt_intersys_oper_btcore(WAKEUP_BT_USER_DRV, MSG_WAKEUP_BT_AND_DIS_SLP); \
                                                need_en_wait_rsp = true; \
                                            } \
                                            reg_op_clk_enb++; \
                                            int_unlock(op_clk_lock); \
                                            if (need_en_wait_rsp){ \
                                                bt_intersys_oper_wait_bt_response(); \
                                            } \

#define BT_DRV_REG_OP_FORCE_WAKE_DIB()      op_clk_lock = int_lock(); \
                                            uint32_t local_dsb = --reg_op_clk_enb; \
                                            bool need_dsb_wait_rsp = false; \
                                            if (local_dsb == 0){ \
                                                bt_intersys_oper_btcore(WAKEUP_BT_USER_DRV ,MSG_WAKEUP_BT_AND_EN_SLP); \
                                                need_dsb_wait_rsp = true; \
                                            } \
                                            int_unlock(op_clk_lock); \
                                            if (need_dsb_wait_rsp){ \
                                                bt_intersys_oper_wait_bt_response(); \
                                            } \
                                        }while(0);

#define BT_DRV_REG_OP_CLK_ENB()         BT_DRV_REG_OP_FORCE_WAKE_ENB()
#define BT_DRV_REG_OP_CLK_TRY_ENB()     BT_DRV_REG_OP_FORCE_WAKE_ENB()
#define BT_DRV_REG_OP_CLK_DIB()         BT_DRV_REG_OP_FORCE_WAKE_DIB()

struct dbg_set_txpwr_mode_cmd
{
    uint8_t     enable;
    //1: -6dbm, 2:-12dbm
    uint8_t     factor;
    uint8_t     bt_or_ble;//bt_or_ble  0: bt 1:ble
    uint8_t     link_id;
};

// define the base_address structure
struct patch_address
{
    uint32_t bt_ram_start_addr;
    uint32_t sens2bt_en_addr;
    uint32_t hci_fc_env_addr;
    uint32_t ld_acl_env_addr;
    uint32_t bt_util_buf_env_addr;
    uint32_t ble_util_buf_env_addr;
    uint32_t ld_bes_bt_env_addr;
    uint32_t lc_state_addr;
    uint32_t rx_monitor_addr;
    uint32_t lc_sco_env_addr;
    uint32_t rwip_env_addr;
    uint32_t ble_rx_monitor_addr;
#ifdef __DEBUG_FIX_RX_GAIN_CNTL__
    uint32_t rf_rx_gain_fixed_tbl_addr;
#endif
    uint32_t dbg_bt_common_setting_addr;
    uint32_t dbg_bt_common_setting_t2_addr;
    uint32_t dbg_bt_sche_setting_addr;
    uint32_t dbg_bt_ibrt_setting_addr;
    uint32_t dbg_bt_hw_feat_setting_addr;
    uint32_t hci_dbg_set_sw_rssi_addr;
    uint32_t workmode_patch_version_addr;
    uint32_t rf_rx_gain_ths_tbl_le_addr;
    uint32_t pcm_need_start_flag_addr;
    uint32_t rf_rx_gain_ths_tbl_le_2m_addr;
    uint32_t ecc_rx_monitor_addr;
    uint32_t rf_rx_gain_ths_tbl_ecc_addr;
    uint32_t rx_record_addr;
#ifdef __NEW_SWAGC_MODE__
    uint32_t rf_rx_gain_ths_tbl_3m_addr;
    uint32_t rx_monitor_3m_rxgain_addr;
#endif
    uint32_t lld_bis_env_addr;
    uint32_t lld_big_env_addr;
    uint32_t lld_cis_env_addr;
    uint32_t lld_cig_env_addr;
    uint32_t master_con_support_le_audio_addr;
    uint32_t lld_con_env_addr;
#ifdef BT_COEX_SUPPORT
    uint32_t coex_cfg_addr;
#endif
};

// define the struct_offset structure
// that will make the current struct offset into a single structure
struct patch_offet
{
    uint16_t off_rr_in_laet_ld_val;
    uint16_t off_lsbo_in_laet_ld_val;
    uint16_t off_tp_in_laet_ld_val;
    uint16_t off_lsco_in_laet_ld_val;
    uint16_t off_r1_in_laet_ld_val;
    uint16_t off_arf_in_bubet_bt_val;
    uint16_t off_atf_in_bubet_bt_val;
    uint16_t off_atf_in_bubet_ble_val;
    uint16_t off_mpl_in_dbssc_dbg_val;
    uint16_t off_asiim_in_dbssc_dbg_val;
    uint16_t off_aiiinm_in_dbssc_dbg_val;
    uint16_t off_tl_in_dbcsc_dbg_val;
    uint16_t off_li_in_lbbet_ld_val;
    uint16_t off_ares_in_dbisc_dbg_val;
    uint16_t off_issd_in_dbisc_dbg_val;
    uint16_t off_li_in_lset_lc_val;
    uint16_t off_te_in_lsnpt_lc_val;
    uint16_t off_mpt_in_lsnpt_lc_val;
    uint16_t off_am_in_lsnpt_lc_val;

#ifdef __NEW_SWAGC_MODE__
    uint16_t off_bsse_in_dbhfsc_dbg_val;
#endif

    uint16_t off_lsse_in_dbhfsc_dbg_val;
    uint16_t off_lc_in_ret_rwip_val;
    uint16_t off_h_in_ret_rwip_0_val;
    uint16_t off_h_in_ret_rwip_1_val;
    uint16_t off_lust_in_ret_rwip_val;
    uint16_t off_gh_in_lce_lld_val;
    uint16_t off_ah_in_lce_lld_0_val;
    uint16_t off_ah_in_lce_lld_1_val;
    uint16_t off_ii_in_lce_lld_val;
    uint16_t off_gh_in_lbe_lld_val;
    uint16_t off_ah_in_lbe_lld_0_val;
    uint16_t off_ah_in_lbe_lld_1_val;
    uint16_t off_ii_in_lbe_lld_val;
    uint16_t off_cti_in_laet_ld_val;
    uint16_t off_tpl_in_lcet_lld_val;
#ifdef BT_COEX_SUPPORT
    uint16_t off_sli_in_hdcc_hci;
    uint16_t off_te_in_hdcc_hci;
#endif
    uint16_t off_dcm_in_dbcst_dbg_val;
};

//define static structure, initialized with all 0
static struct patch_address btc_symbol_addr={};
static struct patch_offet btc_symbol_offset={};

void bt_drv_reg_op_global_symbols_init(void)
{
    btc_symbol_addr.bt_ram_start_addr = BT_RAM_BASE;
#ifndef __BT_RAMRUN_NEW__
    enum HAL_CHIP_METAL_ID_T metal_id = hal_get_chip_metal_id();
    if (metal_id >= HAL_CHIP_METAL_ID_0)
    {
#ifdef __NEW_SWAGC_MODE__
        btc_symbol_addr.rf_rx_gain_ths_tbl_3m_addr = RF_RX_GAIN_THS_TBL_BT_3M_T0_ADDR;
        btc_symbol_addr.rx_monitor_3m_rxgain_addr = RX_MONITOR_3M_RXGAIN_T0_ADDR;
        btc_symbol_offset.off_bsse_in_dbhfsc_dbg_val = OFF_BSSE_IN_DBHFSC_DBG_T0;
#endif /* __NEW_SWAGC_MODE__ */
        btc_symbol_offset.off_lsse_in_dbhfsc_dbg_val = OFF_LSSE_IN_DBHFSC_DBG_T0;
        btc_symbol_addr.workmode_patch_version_addr = WORKMODE_PATCH_VERSION_1700_T0_ADDR;
        btc_symbol_addr.rf_rx_gain_ths_tbl_ecc_addr = RF_RX_GAIN_THS_TBL_ECC_T0_ADDR;
        btc_symbol_addr.hci_fc_env_addr = HCI_FC_ENV_T0_ADDR;
        btc_symbol_addr.ld_acl_env_addr = LD_ACL_ENV_T0_ADDR;
        btc_symbol_addr.bt_util_buf_env_addr = BT_UTIL_BUF_ENV_T0_ADDR;
        btc_symbol_addr.ble_util_buf_env_addr = BLE_UTIL_BUF_ENV_T0_ADDR;
        btc_symbol_addr.lc_state_addr = LC_STATE_T0_ADDR;
        btc_symbol_addr.rx_monitor_addr = RX_MONITOR_T0_ADDR;
        btc_symbol_addr.lc_sco_env_addr = LC_SCO_ENV_T0_ADDR;
        btc_symbol_addr.rwip_env_addr = RWIP_ENV_T0_ADDR;
        btc_symbol_addr.ble_rx_monitor_addr = BLE_RX_MONITOR_T0_ADDR;
        btc_symbol_addr.ld_bes_bt_env_addr = LD_BES_BT_ENV_T0_ADDR;
#ifdef __DEBUG_FIX_RX_GAIN_CNTL__
        btc_symbol_addr.rf_rx_gain_fixed_tbl_addr = RF_RX_GAIN_FIXED_TBL_T0_ADDR;
#endif /* __DEBUG_FIX_RX_GAIN_CNTL__ */
        btc_symbol_addr.dbg_bt_common_setting_addr = DBG_BT_COMMON_SETTING_T0_ADDR;
        btc_symbol_addr.dbg_bt_sche_setting_addr = DBG_BT_SCHE_SETTING_T0_ADDR;
        btc_symbol_addr.dbg_bt_ibrt_setting_addr = DBG_BT_IBRT_SETTING_T0_ADDR;
        btc_symbol_addr.dbg_bt_hw_feat_setting_addr = DBG_BT_HW_FEAT_SETTING_T0_ADDR;
        btc_symbol_addr.hci_dbg_set_sw_rssi_addr = HCI_DBG_SET_SW_RSSI_T0_ADDR;
        btc_symbol_addr.rf_rx_gain_ths_tbl_le_addr = RF_RX_GAIN_THS_TBL_LE_T0_ADDR;
        btc_symbol_addr.rf_rx_gain_ths_tbl_le_2m_addr = RF_RX_GAIN_THS_TBL_LE_2M_T0_ADDR;
        btc_symbol_addr.pcm_need_start_flag_addr = PCM_NEED_START_FLAG_T0_ADDR;
        btc_symbol_addr.ecc_rx_monitor_addr = ECC_RX_MONITOR_T0_ADDR;
        btc_symbol_addr.lld_bis_env_addr = LLD_BIS_ENV_T0_ADDR;
        btc_symbol_addr.lld_big_env_addr = LLD_BIG_ENV_T0_ADDR;
        btc_symbol_addr.lld_cis_env_addr = LLD_CIS_ENV_T0_ADDR;
        btc_symbol_addr.lld_cig_env_addr = LLD_CIG_ENV_T0_ADDR;
        btc_symbol_addr.sens2bt_en_addr = SENS2BT_EN_T0_ADDR;
        btc_symbol_addr.lld_con_env_addr = LLD_CON_ENV_T0_ADDR;
        //BT ROM T0 struct offset
        btc_symbol_offset.off_rr_in_laet_ld_val = OFF_RR_IN_LAET_LD_T0;
        btc_symbol_offset.off_lsbo_in_laet_ld_val = OFF_LSBO_IN_LAET_LD_T0;
        btc_symbol_offset.off_tp_in_laet_ld_val = OFF_TP_IN_LAET_LD_T0;
        btc_symbol_offset.off_lsco_in_laet_ld_val = OFF_LSCO_IN_LAET_LD_T0;
        btc_symbol_offset.off_r1_in_laet_ld_val = OFF_R1_IN_LAET_LD_T0;
        btc_symbol_offset.off_arf_in_bubet_bt_val = OFF_ARF_IN_BUBET_BT_T0;
        btc_symbol_offset.off_atf_in_bubet_bt_val = OFF_ATF_IN_BUBET_BT_T0;
        btc_symbol_offset.off_atf_in_bubet_ble_val = OFF_ATF_IN_BUBET_BLE_T0;
        btc_symbol_offset.off_mpl_in_dbssc_dbg_val = OFF_MPL_IN_DBSSC_DBG_T0;
        btc_symbol_offset.off_asiim_in_dbssc_dbg_val = OFF_ASIIM_IN_DBSSC_DBG_T0;
        btc_symbol_offset.off_aiiinm_in_dbssc_dbg_val = OFF_AIIINM_IN_DBSSC_DBG_T0;
        btc_symbol_offset.off_tl_in_dbcsc_dbg_val = OFF_TL_IN_DBCSC_DBG_T0;
        btc_symbol_offset.off_li_in_lbbet_ld_val = OFF_LI_IN_LBBET_LD_T0;
        btc_symbol_offset.off_ares_in_dbisc_dbg_val = OFF_ARES_IN_DBISC_DBG_T0;
        btc_symbol_offset.off_issd_in_dbisc_dbg_val = OFF_ISSD_IN_DBISC_DBG_T0;
        btc_symbol_offset.off_li_in_lset_lc_val = OFF_LI_IN_LSET_LC_T0;
        btc_symbol_offset.off_te_in_lsnpt_lc_val = OFF_TE_IN_LSNPT_LC_T0;
        btc_symbol_offset.off_mpt_in_lsnpt_lc_val = OFF_MPT_IN_LSNPT_LC_T0;
        btc_symbol_offset.off_am_in_lsnpt_lc_val = OFF_AM_IN_LSNPT_LC_T0;
        btc_symbol_offset.off_lc_in_ret_rwip_val = OFF_LC_IN_RET_RWIP_T0;
        btc_symbol_offset.off_h_in_ret_rwip_0_val = OFF_H_IN_RET_RWIP_0_T0;
        btc_symbol_offset.off_h_in_ret_rwip_1_val = OFF_H_IN_RET_RWIP_1_T0;
        btc_symbol_offset.off_lust_in_ret_rwip_val = OFF_LUST_IN_RET_RWIP_T0;
        btc_symbol_offset.off_gh_in_lce_lld_val = OFF_GH_IN_LCE_LLD_T0;
        btc_symbol_offset.off_ah_in_lce_lld_0_val = OFF_AH_IN_LCE_LLD_0_T0;
        btc_symbol_offset.off_ah_in_lce_lld_1_val = OFF_AH_IN_LCE_LLD_1_T0;
        btc_symbol_offset.off_ii_in_lce_lld_val = OFF_II_IN_LCE_LLD_T0;
        btc_symbol_offset.off_gh_in_lbe_lld_val = OFF_GH_IN_LBE_LLD_T0;
        btc_symbol_offset.off_ah_in_lbe_lld_0_val = OFF_AH_IN_LBE_LLD_0_T0;
        btc_symbol_offset.off_ah_in_lbe_lld_1_val = OFF_AH_IN_LBE_LLD_1_T0;
        btc_symbol_offset.off_ii_in_lbe_lld_val = OFF_II_IN_LBE_LLD_T0;
        btc_symbol_offset.off_cti_in_laet_ld_val = OFF_CTI_IN_LAET_LD_T0;
        btc_symbol_offset.off_tpl_in_lcet_lld_val = OFF_TPL_IN_LCET_LLD_T0;
    }
#else /* __BT_RAMRUN_NEW__ */
#ifdef __NEW_SWAGC_MODE__
    btc_symbol_addr.rf_rx_gain_ths_tbl_3m_addr = RF_RX_GAIN_THS_TBL_BT_3M_ADDR;
    btc_symbol_addr.rx_monitor_3m_rxgain_addr = RX_MONITOR_3M_RXGAIN_ADDR;
    btc_symbol_offset.off_bsse_in_dbhfsc_dbg_val = OFF_BSSE_IN_DBHFSC_DBG;
#endif /* __NEW_SWAGC_MODE__ */
    btc_symbol_offset.off_lsse_in_dbhfsc_dbg_val = OFF_LSSE_IN_DBHFSC_DBG;
    btc_symbol_addr.hci_fc_env_addr = HCI_FC_ENV_ADDR;
    btc_symbol_addr.ld_acl_env_addr = LD_ACL_ENV_ADDR;
    btc_symbol_addr.bt_util_buf_env_addr = BT_UTIL_BUF_ENV_ADDR;
    btc_symbol_addr.ble_util_buf_env_addr = BLE_UTIL_BUF_ENV_ADDR;
    btc_symbol_addr.lc_state_addr = LC_STATE_ADDR;
    btc_symbol_addr.rx_monitor_addr = RX_MONITOR_ADDR;
    btc_symbol_addr.lc_sco_env_addr = LC_SCO_ENV_ADDR;
    btc_symbol_addr.rwip_env_addr = RWIP_ENV_ADDR;
    btc_symbol_addr.ble_rx_monitor_addr = BLE_RX_MONITOR_ADDR;
#ifndef __ANT_DRIVER_SUPPORT__
    btc_symbol_addr.ld_bes_bt_env_addr = LD_BES_BT_ENV_ADDR;
    btc_symbol_addr.rf_rx_gain_ths_tbl_le_2m_addr = RF_RX_GAIN_THS_TBL_LE_2M_ADDR;
    btc_symbol_addr.rx_record_addr = RX_RECORD_ADDR;
    btc_symbol_addr.ecc_rx_monitor_addr = ECC_RX_MONITOR_ADDR;
    btc_symbol_addr.rf_rx_gain_ths_tbl_ecc_addr = RF_RX_GAIN_THS_TBL_ECC_ADDR;
#endif /* __ANT_DRIVER_SUPPORT__ */
#ifdef __DEBUG_FIX_RX_GAIN_CNTL__
    btc_symbol_addr.rf_rx_gain_fixed_tbl_addr = RF_RX_GAIN_FIXED_TBL_ADDR;
#endif /* __DEBUG_FIX_RX_GAIN_CNTL__ */
    btc_symbol_addr.dbg_bt_common_setting_addr = DBG_BT_COMMON_SETTING_ADDR;
    btc_symbol_addr.dbg_bt_common_setting_t2_addr = DBG_BT_COMMON_SETTING_T2_ADDR;
    btc_symbol_addr.dbg_bt_sche_setting_addr = DBG_BT_SCHE_SETTING_ADDR;
    btc_symbol_addr.dbg_bt_ibrt_setting_addr = DBG_BT_IBRT_SETTING_ADDR;
    btc_symbol_addr.dbg_bt_hw_feat_setting_addr = DBG_BT_HW_FEAT_SETTING_ADDR;
    btc_symbol_addr.hci_dbg_set_sw_rssi_addr = HCI_DBG_SET_SW_RSSI_ADDR;
    btc_symbol_addr.rf_rx_gain_ths_tbl_le_addr = RF_RX_GAIN_THS_TBL_LE_ADDR;
    btc_symbol_addr.pcm_need_start_flag_addr = PCM_NEED_START_FLAG_ADDR;
    btc_symbol_addr.lld_bis_env_addr = LLD_BIS_ENV_ADDR;
    btc_symbol_addr.lld_big_env_addr = LLD_BIG_ENV_ADDR;
    btc_symbol_addr.lld_cis_env_addr = LLD_CIS_ENV_ADDR;
    btc_symbol_addr.lld_cig_env_addr = LLD_CIG_ENV_ADDR;
    btc_symbol_addr.sens2bt_en_addr = SENS2BT_EN_ADDR;
    btc_symbol_addr.master_con_support_le_audio_addr = MASTER_CON_SUPPORT_LE_AUDIO_ADDR;
    btc_symbol_addr.lld_con_env_addr = LLD_CON_ENV_ADDR;
#ifdef BT_COEX_SUPPORT
    btc_symbol_addr.coex_cfg_addr = HCI_DBG_COEX_CFG_ADDR;
#endif /* BT_COEX_SUPPORT */

    //BT RAMRUN struct offset init
    btc_symbol_offset.off_rr_in_laet_ld_val = OFF_RR_IN_LAET_LD;
    btc_symbol_offset.off_lsbo_in_laet_ld_val = OFF_LSBO_IN_LAET_LD;
    btc_symbol_offset.off_tp_in_laet_ld_val = OFF_TP_IN_LAET_LD;
    btc_symbol_offset.off_lsco_in_laet_ld_val = OFF_LSCO_IN_LAET_LD;
    btc_symbol_offset.off_r1_in_laet_ld_val = OFF_R1_IN_LAET_LD;
    btc_symbol_offset.off_arf_in_bubet_bt_val = OFF_ARF_IN_BUBET_BT;
    btc_symbol_offset.off_atf_in_bubet_bt_val = OFF_ATF_IN_BUBET_BT;
    btc_symbol_offset.off_atf_in_bubet_ble_val = OFF_ATF_IN_BUBET_BLE;
    btc_symbol_offset.off_mpl_in_dbssc_dbg_val = OFF_MPL_IN_DBSSC_DBG;
    btc_symbol_offset.off_asiim_in_dbssc_dbg_val = OFF_ASIIM_IN_DBSSC_DBG;
    btc_symbol_offset.off_aiiinm_in_dbssc_dbg_val = OFF_AIIINM_IN_DBSSC_DBG;
    btc_symbol_offset.off_tl_in_dbcsc_dbg_val = OFF_TL_IN_DBCSC_DBG;
#ifndef __ANT_DRIVER_SUPPORT__
    btc_symbol_offset.off_li_in_lbbet_ld_val = OFF_LI_IN_LBBET_LD;
#endif /* __ANT_DRIVER_SUPPORT__ */
    btc_symbol_offset.off_ares_in_dbisc_dbg_val = OFF_ARES_IN_DBISC_DBG;
    btc_symbol_offset.off_issd_in_dbisc_dbg_val = OFF_ISSD_IN_DBISC_DBG;
    btc_symbol_offset.off_li_in_lset_lc_val = OFF_LI_IN_LSET_LC;
    btc_symbol_offset.off_te_in_lsnpt_lc_val = OFF_TE_IN_LSNPT_LC;
    btc_symbol_offset.off_mpt_in_lsnpt_lc_val = OFF_MPT_IN_LSNPT_LC;
    btc_symbol_offset.off_am_in_lsnpt_lc_val = OFF_AM_IN_LSNPT_LC;
    btc_symbol_offset.off_lc_in_ret_rwip_val = OFF_LC_IN_RET_RWIP;
    btc_symbol_offset.off_h_in_ret_rwip_0_val = OFF_H_IN_RET_RWIP_0;
    btc_symbol_offset.off_h_in_ret_rwip_1_val = OFF_H_IN_RET_RWIP_1;
    btc_symbol_offset.off_lust_in_ret_rwip_val = OFF_LUST_IN_RET_RWIP;
    btc_symbol_offset.off_gh_in_lce_lld_val = OFF_GH_IN_LCE_LLD;
    btc_symbol_offset.off_ah_in_lce_lld_0_val = OFF_H_IN_LCE_LLD_0;
    btc_symbol_offset.off_ah_in_lce_lld_1_val = OFF_H_IN_LCE_LLD_1;
    btc_symbol_offset.off_ii_in_lce_lld_val = OFF_II_IN_LCE_LLD;
    btc_symbol_offset.off_gh_in_lbe_lld_val = OFF_GH_IN_LBE_LLD;
    btc_symbol_offset.off_ah_in_lbe_lld_0_val = OFF_H_IN_LBE_LLD_0;
    btc_symbol_offset.off_ah_in_lbe_lld_1_val = OFF_H_IN_LBE_LLD_1;
    btc_symbol_offset.off_ii_in_lbe_lld_val = OFF_H_IN_LBE_LLD_1;
    btc_symbol_offset.off_cti_in_laet_ld_val = OFF_CTI_IN_LAET_LD;
    btc_symbol_offset.off_tpl_in_lcet_lld_val = OFF_TPL_IN_LCET_LLD;
#ifdef BT_COEX_SUPPORT
    btc_symbol_offset.off_sli_in_hdcc_hci = OFF_SLI_IN_HDCC_HCI;
    btc_symbol_offset.off_te_in_hdcc_hci = OFF_TE_IN_HDCC_HCI;
#endif /* BT_COEX_SUPPORT */
    btc_symbol_offset.off_dcm_in_dbcst_dbg_val = OFF_DCM_IN_DBCST_DBG;
#endif /* __BT_RAMRUN_NEW__ */
}

void bt_drv_reg_op_enable_3wire_tports(void)
{
#ifdef __BT_3WIRE_TPORTS__
    BT_DRV_REG_OP_CLK_ENB();

    hal_iomux_bt_3wire_tports_init();
    btdrv_delay(10); //10ms
    ///enable 3wire tports
    BTDIGITAL_REG_SET_FIELD(0x6d040c78,0x1,29,1);//tports en

    BT_DRV_REG_OP_CLK_DIB();
#endif
}



void bt_drv_reg_op_hci_vender_ibrt_ll_monitor(uint8_t* ptr, uint16_t* p_sum_err,uint16_t* p_rx_total)
{
    const char * const monitor_str[METRIC_TYPE_MAX] =
    {
        "TX DM1",
        "TX DH1",
        "TX DM3",
        "TX DH3",
        "TX DM5",
        "TX DH5",
        "TX 2DH1",
        "TX 3DH1",
        "TX 2DH3",
        "TX 3DH3",
        "TX 2DH5",
        "TX 3DH5",  //11

        "RX DM1",
        "RX DH1",
        "RX DM3",
        "RX DH3",
        "RX DM5",
        "RX DH5",
        "RX 2DH1",
        "RX 3DH1",
        "RX 2DH3",
        "RX 3DH3",
        "RX 2DH5",
        "RX 3DH5",  //23
        "hec err",
        "crc err",
        "fec err",
        "gard err",
        "ecc ok",  //28

        "rf_cnt",
        "sco_err_rxtype",
        "tx_suc_cnt",
        "tx_cnt",
        "sco_pld_err",
        "buff err",
        "rx_seq_err", //35
        "fa_no_sync",
        "RX 2EV3",
        "sco_no_sync",
    };

    uint32_t *p = ( uint32_t * )ptr;
    uint32_t sum_err = 0;
    uint32_t rx_tx_data_sum = 0;

    //BT_DRV_TRACE(0,"ibrt_ui_log:ll_monitor");

    for (uint8_t i = 0; i < METRIC_TYPE_MAX; i++)
    {
        if (*p)
        {
            if((i>= 0 && i<=29)||(i==35)||(i==37))
            {
                rx_tx_data_sum += *p;
            }

            if((i > 23) && (i < 29))
            {
                sum_err += *p;
            }
            BT_DRV_TRACE(2,"%s %d", monitor_str[i], *p);
        }
        p++;
    }
    *p_sum_err = sum_err;
    *p_rx_total = rx_tx_data_sum;
}

int bt_drv_reg_op_currentfreeaclbuf_get(void)
{
    int nRet = 0;

#ifdef BT_INFO_CHECKER
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    //ACL packert number of host set - ACL number of controller has been send to host
    //hci_fc_env.host_set.acl_pkt_nb - hci_fc_env.cntr.acl_pkt_sent
    if(btc_symbol_addr.hci_fc_env_addr != 0)
    {
        nRet = (*(volatile uint16_t *)(btc_symbol_addr.hci_fc_env_addr+0x2) - *(volatile uint16_t *)(btc_symbol_addr.hci_fc_env_addr+0xa));//acl_pkt_nb - acl_pkt_sent
    }
    else
    {
        nRet = 0;
    }
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
#endif
    return nRet;
}


int bt_drv_reg_op_acl_chnmap(uint16_t hciHandle, uint8_t *chnmap, uint8_t chnmap_len)
{
    return -1;
}

void bt_drv_reg_op_bt_info_checker(void)
{
#ifdef BT_INFO_CHECKER
    uint32_t *rx_buf_ptr=NULL;
    uint32_t *tx_buf_ptr=NULL;
    uint8_t rx_free_buf_count=0;
    uint8_t tx_free_buf_count=0;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.bt_util_buf_env_addr)
    {
        //acl_rx_free off:0x14
        //acl_tx_free off:0x28
        rx_buf_ptr = (uint32_t *)(btc_symbol_addr.bt_util_buf_env_addr+btc_symbol_offset.off_arf_in_bubet_bt_val); //bt_util_buf_env.acl_rx_free
        tx_buf_ptr = (uint32_t *)(btc_symbol_addr.bt_util_buf_env_addr+btc_symbol_offset.off_atf_in_bubet_bt_val); //bt_util_buf_env.acl_tx_free
    }

    while(rx_buf_ptr && *rx_buf_ptr)
    {
        rx_free_buf_count++;
        rx_buf_ptr = (uint32_t *)(*rx_buf_ptr);
    }

    BT_DRV_TRACE(3,"BT_REG_OP:acl_rx_free ctrl rxbuff %d, host free %d", \
                 rx_free_buf_count, \
                 bt_drv_reg_op_currentfreeaclbuf_get());

    //check tx buff
    while(tx_buf_ptr && *tx_buf_ptr)
    {
        tx_free_buf_count++;
        tx_buf_ptr = (uint32_t *)(*tx_buf_ptr);
    }

    BT_DRV_TRACE(2,"BT_REG_OP:acl_tx_free ctrl txbuff %d", \
                 tx_free_buf_count);

    if(btc_symbol_addr.lc_state_addr != 0)
    {
        BT_DRV_TRACE(1,"BT_REG_OP:LC_STATE=0x%x",*(uint32_t *)btc_symbol_addr.lc_state_addr);
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
#endif
}

uint8_t bt_drv_reg_op_get_controller_tx_free_buffer(void)
{
    uint32_t *tx_buf_ptr=NULL;
    uint8_t tx_free_buf_count = 0;

    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.bt_util_buf_env_addr)
    {
        //acl_tx_free off:0x28
        tx_buf_ptr = (uint32_t *)(btc_symbol_addr.bt_util_buf_env_addr+btc_symbol_offset.off_atf_in_bubet_bt_val); //bt_util_buf_env.acl_tx_free
    }
    else
    {
        BT_DRV_TRACE(1, "BT_REG_OP:please fix %s", __func__);
        tx_free_buf_count = 0;
        goto exit;
    }

    //check tx buff
    while(tx_buf_ptr && *tx_buf_ptr)
    {
        tx_free_buf_count++;
        tx_buf_ptr = (uint32_t *)(*tx_buf_ptr);
    }

exit:
    BT_DRV_REG_OP_CLK_DIB();

    return tx_free_buf_count;
}

void bt_drv_reg_op_controller_state_checker(void)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.lc_state_addr != 0)
    {
        BT_DRV_TRACE(1,"BT_REG_OP: LC_STATE=0x%x",*(uint32_t *)btc_symbol_addr.lc_state_addr);
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}


void bt_drv_reg_op_crash_dump(void)
{
    BT_DRV_REG_OP_CLK_TRY_ENB();

    uint8_t *bt_dump_mem_start = (uint8_t*)btc_symbol_addr.bt_ram_start_addr;
    uint32_t bt_dump_len_max = BT_SRAM_SIZE;

    uint8_t *em_dump_area_2_start = (uint8_t*)EM_BASE_ADDR;
    uint32_t em_area_2_len_max = EM_SIZE;
    uint8_t metal_id = hal_get_chip_metal_id();
    BT_DRV_TRACE(1,"BTC 1700: metal id=%d", metal_id);

    #ifdef __BT_RAMRUN_NEW__
    BT_DRV_TRACE(1,"BT ramrun %s", BT_CONTROLLER_COMMIT_ID);
    BT_DRV_TRACE(1,"BT ramrun %s", BT_CONTROLLER_COMMIT_DATE);
    #else
    if (btc_symbol_addr.workmode_patch_version_addr)
    {
        BT_DRV_TRACE(1,"BT_REG_OP:BT 1700: metal id=%d,patch version=%08x", hal_get_chip_metal_id(), BTDIGITAL_REG(btc_symbol_addr.workmode_patch_version_addr));
    }
    #endif
    //first move R3 to R9, lost R9
    BT_DRV_TRACE(1,"BT controller BusFault_Handler:\nREG:[PC] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_PC));
    BT_DRV_TRACE(1,"REG:[LR] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE));
    BT_DRV_TRACE(1,"REG:[R0] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +160));
    BT_DRV_TRACE(1,"REG:[R1] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +164));
    BT_DRV_TRACE(1,"REG:[R2] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +168));
    BT_DRV_TRACE(1,"REG:[R3] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +172));
    BT_DRV_TRACE(1,"REG:[R4] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +4));
    BT_DRV_TRACE(1,"REG:[R5] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +8));
    BT_DRV_TRACE(1,"REG:[R6] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +12));
    BT_DRV_TRACE(1,"REG:[R7] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +16));
    BT_DRV_TRACE(1,"REG:[R8] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +20));
    hal_sys_timer_delay(MS_TO_TICKS(100));

    //BT_DRV_TRACE(1,"REG:[R9] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +24));
    BT_DRV_TRACE(1,"REG:[sl] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +28));
    BT_DRV_TRACE(1,"REG:[fp] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +32));
    BT_DRV_TRACE(1,"REG:[ip] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +36));
    BT_DRV_TRACE(1,"REG:[SP,#0] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +40));
    BT_DRV_TRACE(1,"REG:[SP,#4] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +44));
    BT_DRV_TRACE(1,"REG:[SP,#8] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +48));
    BT_DRV_TRACE(1,"REG:[SP,#12] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +52));
    BT_DRV_TRACE(1,"REG:[SP,#16] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +56));
    BT_DRV_TRACE(1,"REG:[SP,#20] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +60));
    BT_DRV_TRACE(1,"REG:[SP,#24] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +64));
    BT_DRV_TRACE(1,"REG:[SP,#28] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +68));
    hal_sys_timer_delay(MS_TO_TICKS(100));

    BT_DRV_TRACE(1,"REG:[SP,#32] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +72));
    BT_DRV_TRACE(1,"REG:[SP,#36] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +76));
    BT_DRV_TRACE(1,"REG:[SP,#40] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +80));
    BT_DRV_TRACE(1,"REG:[SP,#44] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +84));
    BT_DRV_TRACE(1,"REG:[SP,#48] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +88));
    BT_DRV_TRACE(1,"REG:[SP,#52] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +92));
    BT_DRV_TRACE(1,"REG:[SP,#56] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +96));
    BT_DRV_TRACE(1,"REG:[SP,#60] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +100));
    BT_DRV_TRACE(1,"REG:[SP,#64] = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +104));
    BT_DRV_TRACE(1,"REG:SP = 0x%08x",  BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +108));
    BT_DRV_TRACE(1,"REG:MSP = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +112));
    BT_DRV_TRACE(1,"REG:PSP = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +116));
    BT_DRV_TRACE(1,"REG:CFSR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +120));
    BT_DRV_TRACE(1,"REG:BFAR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +124));
    BT_DRV_TRACE(1,"REG:HFSR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +128));
    BT_DRV_TRACE(1,"REG:ICSR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +132));
    BT_DRV_TRACE(1,"REG:AIRCR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +136));
    BT_DRV_TRACE(1,"REG:SCR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +140));
    BT_DRV_TRACE(1,"REG:CCR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +144));
    BT_DRV_TRACE(1,"REG:SHCSR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +148));
    BT_DRV_TRACE(1,"REG:AFSR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +152));
    BT_DRV_TRACE(1,"REG:MMFAR = 0x%08x", BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE +156));
    hal_sys_timer_delay(MS_TO_TICKS(100));

    BT_DRV_TRACE(1,"REG:IP_ERRORTYPESTAT: 0x%x",BTDIGITAL_REG(BT_ERRORTYPESTAT_ADDR));
    BT_DRV_TRACE(1,"REG:IP_BLE_ERRORTYPESTAT: 0x%x",BTDIGITAL_REG(BLE_ERRORTYPESTAT_ADDR));
    BT_DRV_TRACE(1,"REG:BT_CURRENTRXDESCPTR: 0x%x",BTDIGITAL_REG(BT_CURRENTRXDESCPTR_ADDR));

    BT_DRV_TRACE(1,"CONTROLLER RAM BASE:0x%08x",(uint32_t)bt_dump_mem_start);

    btdrv_dump_mem(bt_dump_mem_start, bt_dump_len_max, BT_SUB_SYS_TYPE);

    btdrv_dump_mem(em_dump_area_2_start, em_area_2_len_max, BT_EM_AREA_2_TYPE);

    BT_DRV_TRACE(0,"BT crash dump complete!");

    BT_DRV_REG_OP_CLK_DIB();
}

bool bt_drv_reg_op_read_rssi_in_dbm(uint16_t connHandle,rx_agc_t* rx_val)
{
    bool ret = false;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if (connHandle == 0xFFFF)
    {
        goto exit;
    }

    do{
        uint8_t idx = btdrv_conhdl_to_linkid(connHandle);
        /// Accumulated RSSI (to compute an average value)
        //  int16_t rssi_acc = 0;
        /// Counter of received packets used in RSSI average
        //     uint8_t rssi_avg_cnt = 1;
        rx_agc_t * rx_monitor_env = NULL;
        uint32_t acl_par_ptr = 0;
        uint32_t rssi_record_ptr=0;

        if (!btdrv_is_link_index_valid(idx))
        {
            goto exit;
        }

        if(btc_symbol_addr.ld_acl_env_addr)
        {
            acl_par_ptr = *(uint32_t *)(btc_symbol_addr.ld_acl_env_addr+idx*4);
            if(acl_par_ptr)
                rssi_record_ptr = acl_par_ptr+btc_symbol_offset.off_rr_in_laet_ld_val;
        }

        //rx_monitor
        if(btc_symbol_addr.rx_monitor_addr)
        {
            rx_monitor_env = (rx_agc_t*)btc_symbol_addr.rx_monitor_addr;
        }

        if(rssi_record_ptr != 0 && rx_monitor_env)
        {
            ret = true;
            // BT_DRV_TRACE(1,"addr=%x,rssi=%d",rssi_record_ptr,*(int8 *)rssi_record_ptr);
#ifdef __NEW_SWAGC_MODE__
            if(bt_drv_reg_op_bt_sync_swagc_en_get())
            {
                rx_val->rssi = *(int8_t *)rssi_record_ptr; // work mode NEW_SYNC_SWAGC_MODE
            }
            else
            {
                rx_val->rssi = rx_monitor_env[idx].rssi; //idle mode OLD_SWAGC_MODE
            }
#else
            rx_val->rssi = rx_monitor_env[idx].rssi;
#endif
            rx_val->rxgain = rx_monitor_env[idx].rxgain;
        }
    }while(0);

exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

    return ret;
}

bool bt_drv_reg_op_read_ble_rssi_in_dbm(uint16_t connHandle,rx_agc_t* rx_val)
{
    bool ret = false;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if (connHandle == 0xFFFF)
    {
        goto exit;
    }

    do{
        uint8_t idx = connHandle;
        /// Accumulated RSSI (to compute an average value)
        int16_t rssi_acc = 0;
        /// Counter of received packets used in RSSI average
        uint8_t rssi_avg_cnt = 1;
        rx_agc_t * rx_monitor_env = NULL;
        if(idx >= MAX_NB_ACTIVE_ACL)
        {
            goto exit;
        }

        //rx_monitor

        if(btc_symbol_addr.ble_rx_monitor_addr)
        {
            rx_monitor_env = (rx_agc_t*)btc_symbol_addr.ble_rx_monitor_addr;
        }

        if(rx_monitor_env != NULL)
        {
            ret = true;

            for(int i=0; i< rssi_avg_cnt; i++)
            {
                rssi_acc += rx_monitor_env[idx].rssi;
            }
            rx_val->rssi = rssi_acc / rssi_avg_cnt;
            rx_val->rxgain = rx_monitor_env[idx].rxgain;
        }
    }while(0);

exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

    return ret;
}

uint16_t bt_drv_reg_op_bitoff_getf(int elt_idx)
{
    uint16_t bitoff = 0;
    uint32_t acl_evt_ptr = 0x0;

    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ld_acl_env_addr)
    {
        acl_evt_ptr = *(uint32_t *)(btc_symbol_addr.ld_acl_env_addr+elt_idx*4);
    }

    if (acl_evt_ptr != 0)
    {
        //last_sync_bit_off = acl_evt_ptr + 0xbe;
        bitoff = *(uint16_t *)(acl_evt_ptr + btc_symbol_offset.off_lsbo_in_laet_ld_val);
    }
    else
    {
        BT_DRV_TRACE(1,"BT_REG_OP:ERROR LINK ID FOR RD bitoff %x", elt_idx);
    }
    BT_DRV_REG_OP_CLK_DIB();

    return bitoff;
}

void bt_drv_reg_op_set_tpoll(uint8_t linkid,uint16_t poll_interval)
{
    uint32_t acl_evt_ptr = 0x0;
    uint32_t poll_addr;
    if(linkid >= MAX_NB_ACTIVE_ACL)
    {
        BT_DRV_TRACE(1,"BT_REG_OP:ERROR LINK ID FOR TPOLL %x", linkid);
        return;
    }
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ld_acl_env_addr)
    {
        acl_evt_ptr = *(uint32_t *)(btc_symbol_addr.ld_acl_env_addr+linkid*4);
    }

    if (acl_evt_ptr != 0)
    {
        //tpoll off:0xE0
        poll_addr = acl_evt_ptr + btc_symbol_offset.off_tp_in_laet_ld_val;
        *(uint16_t *)poll_addr = poll_interval;
    }
    else
    {
        BT_DRV_TRACE(1,"BT_REG_OP:ERROR LINK ID FOR TPOLL %x", linkid);
    }
    BT_DRV_REG_OP_CLK_DIB();
}

uint16_t bt_drv_reg_op_get_tpoll(uint8_t linkid)
{
    uint32_t acl_evt_ptr = 0x0;
    uint32_t poll_addr;
    uint16_t poll_interval = 0;

    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ld_acl_env_addr)
    {
        acl_evt_ptr = *(uint32_t *)(btc_symbol_addr.ld_acl_env_addr+linkid*4);
    }

    if (acl_evt_ptr != 0)
    {
        //tpoll off:0xE0
        poll_addr = acl_evt_ptr + btc_symbol_offset.off_tp_in_laet_ld_val;
        poll_interval = *(uint16_t *)poll_addr;
    }
    BT_DRV_REG_OP_CLK_DIB();

    return poll_interval;
}

void bt_drv_reg_op_set_music_link(uint8_t link_id)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.dbg_bt_sche_setting_addr)
    {
        *(volatile uint8_t *)(btc_symbol_addr.dbg_bt_sche_setting_addr+btc_symbol_offset.off_mpl_in_dbssc_dbg_val) = link_id;
        BT_DRV_TRACE(1,"%s:%d", __func__, link_id);
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_music_link_config(uint16_t active_link,uint8_t active_role,uint16_t inactive_link,uint8_t inactive_role)
{
    BT_DRV_TRACE(4,"BT_REG_OP:bt_drv_reg_op_music_link_config %x %d %x %d",active_link,active_role,inactive_link,inactive_role);
    BT_DRV_REG_OP_CLK_ENB();
    if (active_role == 0) //MASTER
    {
        bt_drv_reg_op_set_tpoll(active_link-0x80, 0x10);
        if (inactive_role == 0)
        {
            bt_drv_reg_op_set_tpoll(inactive_link-0x80, 0x40);
        }
    }
    else
    {
        bt_drv_reg_op_set_music_link(active_link-0x80);
        if (inactive_role == 0)
        {
            bt_drv_reg_op_set_tpoll(inactive_link-0x80, 0x40);
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}

bool bt_drv_reg_op_check_bt_controller_state(void)
{
    bool ret=true;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    uint32_t reg_data = BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE);
    if((reg_data ==0x42) ||(reg_data==0))
    {
        ret = true;
    }
    else
    {
        ret = false;
    }
    if (false == ret)
    {
        BT_DRV_TRACE(1,"controller dead!!! data=%x",reg_data);
    }
    reg_data = BTDIGITAL_REG(BT_ERRORTYPESTAT_ADDR);
    if((reg_data&(~0x40)) !=0)
    {
        ret = false;
        BT_DRV_TRACE(1,"controller dead!!! BT_ERRORTYPESTAT=%x",reg_data);
    }
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

    return ret;
}

void bt_drv_reg_op_piconet_clk_offset_get(uint16_t connHandle, int32_t *clock_offset, uint16_t *bit_offset)
{
    uint8_t index = 0;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    if (connHandle)
    {
        index = btdrv_conhdl_to_linkid(connHandle);

        if (btdrv_is_link_index_valid(index))
        {
            *bit_offset = bt_drv_reg_op_bitoff_getf(index);
            *clock_offset = bt_drv_reg_op_get_clkoffset(index);
        }
        else
        {
            *bit_offset = 0;
            *clock_offset = 0;
        }
    }
    else
    {
        *bit_offset = 0;
        *clock_offset = 0;
    }
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

uint8_t dma_tc_used_index = 0;
uint8_t gpio_tc_used_index = 0;
#define DMA_TC_MAX_CNT  4
#define GPIO_TC_MAX_CNT  4
void bt_drv_reg_op_enable_dma_dma_tc(uint8_t adma_ch_remap)
{
    uint32_t val = 0;
    uint8_t i = 0;
    uint32_t lock;

    BT_DRV_REG_OP_CLK_ENB();
    lock = int_lock();
    if(dma_tc_used_index >= DMA_TC_MAX_CNT)
    {
        TRACE(0,"enable_dma_tc err more than max ch");
        goto exit;
    }
    val = BTDIGITAL_REG(BT_CAP_SEL_ADDR);
    for(i = 0; i < DMA_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x1F)==(uint32_t)(adma_ch_remap))
        {
            TRACE(1,"enable_dma_tc err ch already enabled adma ch %d",adma_ch_remap);
            goto exit;
        }
    }
    for(i = 0; i < DMA_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x1F)==0)
            break;
    }
    if(i >= DMA_TC_MAX_CNT)
    {
        TRACE(0,"enable_dma_tc err cannot find unused ch");
        goto exit;
    }
    dma_tc_used_index++;
    BTDIGITAL_REG_SET_FIELD(BT_CAP_SEL_ADDR,1,31,1);//reg_trig_enable
    BTDIGITAL_REG_SET_FIELD(BT_CAP_SEL_ADDR,0x1F,(i*8),(adma_ch_remap));//reg_trig_selx
    BTDIGITAL_REG_SET_FIELD(BT_BES_TOG_CNTL_ADDR,1,(i+4),1);//cap mode
    TRACE(2,"enable_dma_tc succ sel reg 0x%x/%x,toggle reg 0x%x",val,BTDIGITAL_REG(BT_CAP_SEL_ADDR),BTDIGITAL_REG(BT_BES_TOG_CNTL_ADDR));
exit:
    int_unlock(lock);
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_enable_gpio_dma_tc(uint8_t adma_ch_remap)
{
    uint32_t val = 0;
    uint8_t i = 0;
    uint32_t lock;

    BT_DRV_REG_OP_CLK_ENB();
    lock = int_lock();
    if(gpio_tc_used_index >= GPIO_TC_MAX_CNT)
    {
        TRACE(0,"enable_gpio_dma_tc err more than max ch");
        goto exit;
    }
    val = BTDIGITAL_REG(BT_CAP_GPIO_SEL_ADDR);
    for(i = 0; i < GPIO_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x7F)==(uint32_t)(adma_ch_remap))
        {
            // int_unlock(lock);
            TRACE(1,"enable_gpio_dma_tc err ch already enabled adma ch %d",adma_ch_remap);
            goto exit;
        }
    }
    for(i = 0; i < GPIO_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x7F)==0)
            break;
    }
    if(i >= GPIO_TC_MAX_CNT)
    {
        //int_unlock(lock);
        TRACE(0,"enable_gpio_dma_tc err cannot find unused ch");
        goto exit;
    }
    gpio_tc_used_index++;
    BTDIGITAL_REG_SET_FIELD(BT_CAP_SEL_ADDR,1,31,1);//reg_trig_enable
    BTDIGITAL_REG_SET_FIELD(BT_CAP_GPIO_SEL_ADDR,0x7F,(i*8),(adma_ch_remap));//reg_trig_selx
    BTDIGITAL_REG_SET_FIELD(BT_BES_TOG_CNTL_ADDR,1,(i+4),1);//cap mode
    TRACE(2,"enable_dma_tc succ sel reg 0x%x/%x,toggle reg 0x%x",val,BTDIGITAL_REG(BT_CAP_GPIO_SEL_ADDR),BTDIGITAL_REG(BT_BES_TOG_CNTL_ADDR));
exit:
    int_unlock(lock);
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_enable_dma_tc(uint8_t adma_ch, uint32_t dma_base)
{
    bool gpio_cap = false;
    uint8_t adma_ch_remap = 0;
    switch(dma_base)
    {
        case BTH_AUDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+34;
            gpio_cap = true;
            break;
        case BTH_GPDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+28;
            gpio_cap = true;
            break;
        case SYS_DMA0_BASE:
            adma_ch_remap = (adma_ch&0xF)+1;
            break;
        case SYS_DMA1_BASE:
            adma_ch_remap = (adma_ch&0xF)+7;
            break;
        case SYS_DMA2_BASE:
            adma_ch_remap = (adma_ch&0xF)+13;
            break;
        case SYS_XDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+19;
            break;
        default:
            TRACE(0,"enable_dma_tc err invalid base addr");
            return;
    }
    if(gpio_cap == true)
    {
        bt_drv_reg_op_enable_gpio_dma_tc(adma_ch_remap);
    }
    else
    {
        bt_drv_reg_op_enable_dma_dma_tc(adma_ch_remap);
    }
}

void bt_drv_reg_op_disable_dma_dma_tc(uint8_t adma_ch_remap)
{
    uint32_t val = 0;
    uint8_t i = 0;
    uint32_t lock;

    BT_DRV_REG_OP_CLK_ENB();
    lock = int_lock();
    if(dma_tc_used_index == 0)
    {
        TRACE(0,"disable_dma_tc err no ch enabled");
        goto exit;
    }
    val = BTDIGITAL_REG(BT_CAP_SEL_ADDR);
    for(i = 0; i < DMA_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x1F)==(uint32_t)(adma_ch_remap))
            break;
    }
    if(i >= DMA_TC_MAX_CNT)
    {
        TRACE(0,"disable_dma_tc err cannot find same ch id to disable");
        goto exit;
    }
    dma_tc_used_index--;
    BTDIGITAL_REG_SET_FIELD(BT_CAP_SEL_ADDR,0x1F,(i*8),0);//reg_trig_selx
    BTDIGITAL_REG_SET_FIELD(BT_BES_TOG_CNTL_ADDR,1,(i+4),0);//cap mode
    BT_DRV_TRACE(2,"disable_dma_tc succ sel reg 0x%x/%x,used %d",val,BTDIGITAL_REG(BT_CAP_SEL_ADDR),dma_tc_used_index);
exit:
    int_unlock(lock);
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_disable_gpio_dma_tc(uint8_t adma_ch_remap)
{
    uint32_t val = 0;
    uint8_t i = 0;
    uint32_t lock;

    BT_DRV_REG_OP_CLK_ENB();
    lock = int_lock();
    if(gpio_tc_used_index == 0)
    {
        TRACE(0,"disable_gpio_dma_tc err no ch enabled");
        goto exit;
    }
    val = BTDIGITAL_REG(BT_CAP_GPIO_SEL_ADDR);
    for(i = 0; i < GPIO_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x7F)==(uint32_t)(adma_ch_remap))
            break;
    }
    if(i >= GPIO_TC_MAX_CNT)
    {
        TRACE(0,"disable_gpio_dma_tc err cannot find same ch id to disable");
        goto exit;
    }
    gpio_tc_used_index--;
    BTDIGITAL_REG_SET_FIELD(BT_CAP_GPIO_SEL_ADDR,0x7F,(i*8),0);//reg_trig_selx
    BTDIGITAL_REG_SET_FIELD(BT_BES_TOG_CNTL_ADDR,1,(i+4),0);//cap mode
    BT_DRV_TRACE(2,"disable_gpio_dma_tc succ sel reg 0x%x/%x,used %d",val,BTDIGITAL_REG(BT_CAP_GPIO_SEL_ADDR),gpio_tc_used_index);
exit:
    int_unlock(lock);
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_disable_dma_tc(uint8_t adma_ch, uint32_t dma_base)
{
    bool gpio_cap = false;
    uint8_t adma_ch_remap = 0;
    switch(dma_base)
    {
        case BTH_AUDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+34;
            gpio_cap = true;
            break;
        case BTH_GPDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+28;
            gpio_cap = true;
            break;
        case SYS_DMA0_BASE:
            adma_ch_remap = (adma_ch&0xF)+1;
            break;
        case SYS_DMA1_BASE:
            adma_ch_remap = (adma_ch&0xF)+7;
            break;
        case SYS_DMA2_BASE:
            adma_ch_remap = (adma_ch&0xF)+13;
            break;
        case SYS_XDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+19;
            break;
        default:
            TRACE(0,"disable_dma_tc err invalid base addr");
            return;
    }
    if(gpio_cap == true)
    {
        bt_drv_reg_op_disable_gpio_dma_tc(adma_ch_remap);
    }
    else
    {
        bt_drv_reg_op_disable_dma_dma_tc(adma_ch_remap);
    }
}

void bt_drv_reg_op_dma_tc_clkcnt_get(uint32_t *btclk, uint16_t *btcnt)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    *btclk = BTDIGITAL_REG(BT_REG_CLKNCNT_CAP4_REG_ADDR);
    *btcnt = (BTDIGITAL_REG(BT_BES_FINECNT_CAP4_REG_ADDR) & 0x3ff);
    BT_DRV_TRACE(2, "dma tc clk,cnt %d,%d", *btclk, *btcnt);
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

void bt_drv_reg_op_dma_dma_tc_clkcnt_get_by_ch(uint32_t *btclk, uint16_t *btcnt, uint8_t adma_ch_remap)
{
    uint32_t val = 0;
    uint8_t i = 0;
    uint32_t cap_reg_base = BT_REG_CLKNCNT_CAP4_REG_ADDR;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    val = BTDIGITAL_REG(BT_CAP_SEL_ADDR);
    for(i = 0; i < DMA_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x1F)==(uint32_t)(adma_ch_remap))
            break;
    }
    if(i >= DMA_TC_MAX_CNT)
    {
        TRACE(0,"get_dma_tc err cannot find same ch id, not enabled?");
        goto exit;
        return;
    }

    *btclk = BTDIGITAL_REG(cap_reg_base+8*i);
    *btcnt = (BTDIGITAL_REG(cap_reg_base+4+8*i) & 0x3ff);
exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

}

void bt_drv_reg_op_gpio_dma_tc_clkcnt_get_by_ch(uint32_t *btclk, uint16_t *btcnt, uint8_t adma_ch_remap)
{
    uint32_t val = 0;
    uint8_t i = 0;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    val = BTDIGITAL_REG(BT_CAP_GPIO_SEL_ADDR);
    for(i = 0; i < GPIO_TC_MAX_CNT; i++)
    {
        if((val>>(i*8)&0x7F)==(uint32_t)(adma_ch_remap))
            break;
    }
    if(i >= GPIO_TC_MAX_CNT)
    {
        TRACE(0,"get_dma_tc err cannot find same ch id, not enabled?");
        goto exit;
        return;
    }
    switch(i)
    {
        case 0:
            *btclk = BTDIGITAL_REG(BT_REG_CLKNCNT_CAP0_REG_ADDR);
            *btcnt = (BTDIGITAL_REG(BT_BES_FINECNT_CAP0_REG_ADDR) & 0x3ff);
            break;
        case 1:
            *btclk = BTDIGITAL_REG(BT_REG_CLKNCNT_CAP1_REG_ADDR);
            *btcnt = (BTDIGITAL_REG(BT_BES_FINECNT_CAP1_REG_ADDR) & 0x3ff);
            break;
        case 2:
            *btclk = BTDIGITAL_REG(BT_REG_CLKNCNT_CAP2_REG_ADDR);
            *btcnt = (BTDIGITAL_REG(BT_BES_FINECNT_CAP2_REG_ADDR) & 0x3ff);
            break;
        case 3:
            *btclk = BTDIGITAL_REG(BT_REG_CLKNCNT_CAP3_REG_ADDR);
            *btcnt = (BTDIGITAL_REG(BT_BES_FINECNT_CAP3_REG_ADDR) & 0x3ff);
            break;
        default:
            break;
    }

exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

}

void bt_drv_reg_op_dma_tc_clkcnt_get_by_ch(uint32_t *btclk, uint16_t *btcnt, uint8_t adma_ch, uint32_t dma_base)
{
    bool gpio_cap = false;
    uint8_t adma_ch_remap = 0;
    switch(dma_base)
    {
        case BTH_AUDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+34;
            gpio_cap = true;
            break;
        case BTH_GPDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+28;
            gpio_cap = true;
            break;
        case SYS_DMA0_BASE:
            adma_ch_remap = (adma_ch&0xF)+1;
            break;
        case SYS_DMA1_BASE:
            adma_ch_remap = (adma_ch&0xF)+7;
            break;
        case SYS_DMA2_BASE:
            adma_ch_remap = (adma_ch&0xF)+13;
            break;
        case SYS_XDMA_BASE:
            adma_ch_remap = (adma_ch&0xF)+19;
            break;
        default:
            TRACE(0,"get_dma_tc err invalid base addr");
            return;
    }
    if(gpio_cap == true)
    {
        bt_drv_reg_op_gpio_dma_tc_clkcnt_get_by_ch(btclk, btcnt, adma_ch_remap);
    }
    else
    {
        bt_drv_reg_op_dma_dma_tc_clkcnt_get_by_ch(btclk, btcnt, adma_ch_remap);
    }
}

const uint8_t msbc_mute_patten[]=
{
    0x01,0x38,
    0xad, 0x0,  0x0,  0xc5, 0x0,  0x0, 0x0, 0x0,
    0x77, 0x6d, 0xb6, 0xdd, 0xdb, 0x6d, 0xb7,
    0x76, 0xdb, 0x6d, 0xdd, 0xb6, 0xdb, 0x77,
    0x6d, 0xb6, 0xdd, 0xdb, 0x6d, 0xb7, 0x76,
    0xdb, 0x6d, 0xdd, 0xb6, 0xdb, 0x77, 0x6d,
    0xb6, 0xdd, 0xdb, 0x6d, 0xb7, 0x76, 0xdb,
    0x6d, 0xdd, 0xb6, 0xdb, 0x77, 0x6d, 0xb6,
    0xdd, 0xdb, 0x6d, 0xb7, 0x76, 0xdb, 0x6c,
    0x00
};

//only this function write BTC EM
#define SCO_TX_FIFO_BASE (EM_BASE_ADDR)

#if defined(CVSD_BYPASS)
#define SCO_TX_MUTE_PATTERN (0x5555)
#else
#define SCO_TX_MUTE_PATTERN (0x0000)
#endif

void bt_drv_reg_op_sco_txfifo_reset(uint16_t codec_id)
{
    BT_DRV_REG_OP_CLK_ENB();
    uint32_t reg_val = BTDIGITAL_REG(BT_E_SCOCURRENTTXPTR_ADDR);
    uint32_t reg_offset0, reg_offset1;
    uint16_t *patten_p = (uint16_t *)msbc_mute_patten;
    BT_DRV_TRACE(2,"BT_REG_OP sco reset=%x", reg_val);

    reg_offset0 = (reg_val & 0x3fff)<<(2+EM_SHIFT_EXT);
    reg_offset1 = ((reg_val >> 16) & 0x3fff)<<(2+EM_SHIFT_EXT);

    if(reg_offset0 == 0 || reg_offset1 == 0)
    {
        goto exit;
    }

    if (codec_id == 2)
    {
        for (uint8_t i=0; i<60; i+=2)
        {
            BTDIGITAL_BT_EM(SCO_TX_FIFO_BASE+reg_offset0+i) = *patten_p;
            BTDIGITAL_BT_EM(SCO_TX_FIFO_BASE+reg_offset1+i) = *patten_p;
            patten_p++;
        }
    }
    else
    {
        for (uint8_t i=0; i<120; i+=2)
        {
            BTDIGITAL_BT_EM(SCO_TX_FIFO_BASE+reg_offset0+i) = SCO_TX_MUTE_PATTERN;
            BTDIGITAL_BT_EM(SCO_TX_FIFO_BASE+reg_offset1+i) = SCO_TX_MUTE_PATTERN;
        }
    }
exit:
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_set_private_tws_poll_interval(uint16_t poll_interval, uint16_t poll_interval_in_sco)
{
    //interval_ibrt_estab=poll_interval/2 and interval must be odd
    if (poll_interval != 0xffff)
    {
        ASSERT_ERR((poll_interval % 4 == 0));
    }

    BT_DRV_REG_OP_CLK_ENB();
    uint32_t interval_addr = 0;
    uint32_t interval_insco_addr = 0;

    if(btc_symbol_addr.dbg_bt_sche_setting_addr != 0)
    {
        interval_insco_addr =  btc_symbol_addr.dbg_bt_sche_setting_addr;
        interval_addr = (btc_symbol_addr.dbg_bt_sche_setting_addr + btc_symbol_offset.off_aiiinm_in_dbssc_dbg_val);

        do{
            if(BT_DRIVER_GET_U16_REG_VAL(interval_addr) != poll_interval && poll_interval!=0xffff)
            {
                BT_DRIVER_PUT_U16_REG_VAL(interval_addr, poll_interval);
                BT_DRV_TRACE(2,"BT_REG_OP:Set private tws interval,acl interv=%d", poll_interval);
            }
            if(BT_DRIVER_GET_U16_REG_VAL(interval_insco_addr) != poll_interval_in_sco && poll_interval_in_sco!=0xffff)
            {
                BT_DRIVER_PUT_U16_REG_VAL(interval_insco_addr, poll_interval_in_sco);

                BT_DRV_TRACE(2," acl interv insco =%d", poll_interval_in_sco);
           }
        }while(0);
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_set_tws_link_duration(uint8_t slot_num)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    //dbg_setting address
    uint32_t op_addr = 0;

    if(btc_symbol_addr.dbg_bt_sche_setting_addr)
    {
        op_addr = btc_symbol_addr.dbg_bt_sche_setting_addr;
    }

    if(op_addr != 0 && slot_num != 0xff)
    {
        *(volatile uint8_t *)(op_addr+btc_symbol_offset.off_asiim_in_dbssc_dbg_val) = slot_num;//acl_slot_in_snoop_mode
        BT_DRV_TRACE(1,"BT_REG_OP:Set private tws link duration,val=%d",slot_num);
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}


void bt_drv_reg_op_write_private_public_key(uint8_t* private_key,uint8_t* public_key)
{
}

void bt_drv_reg_op_for_test_mode_disable(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.dbg_bt_common_setting_addr)
    {
        *(volatile uint8_t *)(btc_symbol_addr.dbg_bt_common_setting_addr+btc_symbol_offset.off_tl_in_dbcsc_dbg_val) = 0;////dbg_trace_level set 0
    }
    BT_DRV_REG_OP_CLK_DIB();
}

uint16_t bt_drv_reg_op_get_ibrt_sco_hdl(uint16_t acl_hdl)
{
    // FIXME
    return acl_hdl|0x100;
}

bool bt_drv_is_support_dual_sco(void)
{
    return true;
}

bool bt_drv_is_support_hci_set_tws_link(void)
{
    return true;
}

bool bt_drv_is_support_hci_config_multi_ibrt_sche(void)
{
    bool ret = false;

    uint32_t btc_version = bt_drv_get_btc_sw_version();
    if (btc_version >= IBRT_MULTI_SCH_HCI_SUPPORT_VERSION)
    {
        ret = true;
    }

    return ret;
}

bool bt_drv_is_support_hci_enable_btpcm(void)
{
    return true;
}

void bt_drv_reg_op_set_tws_link_id(uint8_t link_id)
{
    BT_DRV_TRACE(1,"set tws link id =%x",link_id);
    ASSERT(link_id <MAX_NB_ACTIVE_ACL || link_id == 0xff,"BT_REG_OP:error tws link id set");
    uint32_t tws_link_id_addr = 0;

    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ld_bes_bt_env_addr != 0)
    {
        tws_link_id_addr = btc_symbol_addr.ld_bes_bt_env_addr + btc_symbol_offset.off_li_in_lbbet_ld_val;
    }

    if(tws_link_id_addr != 0)
    {
        if(link_id == 0xff)
        {
            link_id = MAX_NB_ACTIVE_ACL;
        }
        *(uint8_t *)tws_link_id_addr = link_id;
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_ble_sup_timeout_set(uint16_t ble_conhdl, uint16_t sup_to)
{
}

void bt_drv_reg_op_force_set_sniff_att(uint16_t conhdle)
{
//sniff Timeout BUG has been fixed
}

void bt_drv_reg_op_fa_gain_direct_set(uint8_t gain_idx)
{
}

uint8_t bt_drv_reg_op_fa_gain_direct_get(void)
{
    return 0;
}

#ifdef __DEBUG_FIX_RX_GAIN_CNTL__
struct rx_gain_fixed_t
{
    uint8_t     enable;//enable or disable
    uint8_t     bt_or_ble;//0:bt 1:ble
    uint8_t     cs_id;//link id
    uint8_t     gain_idx;//gain index
};

void bt_drv_reg_op_dgb_link_gain_ctrl_set(uint16_t connHandle, uint8_t bt_ble_mode, uint8_t gain_idx, uint8_t enable)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_fixed_tbl_addr != 0)
    {
        //struct rx_gain_fixed_t RF_RX_GAIN_FIXED_TBL[HOST_GAIN_TBL_MAX];
        struct rx_gain_fixed_t *rx_gain_fixed_p = (struct rx_gain_fixed_t *)btc_symbol_addr.rf_rx_gain_fixed_tbl_addr;
        uint8_t cs_id = btdrv_conhdl_to_linkid(connHandle);

        if (btdrv_is_link_index_valid(cs_id))
        {
            for (uint8_t i=0; i<MAX_NB_ACTIVE_ACL; i++)
            {
                if ((rx_gain_fixed_p->cs_id == cs_id) &&
                    (rx_gain_fixed_p->bt_or_ble == bt_ble_mode))
                {
                    rx_gain_fixed_p->enable    = enable;
                    rx_gain_fixed_p->bt_or_ble = bt_ble_mode;
                    rx_gain_fixed_p->gain_idx = gain_idx;
                    BT_DRV_TRACE(5,"BT_REG_OP:%s hdl:%x/%x mode:%d idx:%d", __func__, connHandle, cs_id, rx_gain_fixed_p->bt_or_ble, gain_idx);
                }
                rx_gain_fixed_p++;
            }
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}


void bt_drv_reg_op_dgb_link_gain_ctrl_clear(uint16_t connHandle, uint8_t bt_ble_mode)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_fixed_tbl_addr != 0)
    {
        //struct rx_gain_fixed_t RF_RX_GAIN_FIXED_TBL[HOST_GAIN_TBL_MAX];
        struct rx_gain_fixed_t *rx_gain_fixed_p = (struct rx_gain_fixed_t *)btc_symbol_addr.rf_rx_gain_fixed_tbl_addr;
        uint8_t cs_id = btdrv_conhdl_to_linkid(connHandle);

        if (btdrv_is_link_index_valid(cs_id))
        {
            for (uint8_t i=0; i<MAX_NB_ACTIVE_ACL; i++)
            {
                if ((rx_gain_fixed_p->cs_id == cs_id) &&
                    (rx_gain_fixed_p->bt_or_ble == bt_ble_mode))
                {
                    rx_gain_fixed_p->enable    = 0;
                    rx_gain_fixed_p->bt_or_ble = bt_ble_mode;
                    rx_gain_fixed_p->gain_idx = 0;
                }
                rx_gain_fixed_p++;
            }
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}


void bt_drv_reg_op_dgb_link_gain_ctrl_init(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_fixed_tbl_addr != 0)
    {
        //struct rx_gain_fixed_t RF_RX_GAIN_FIXED_TBL[HOST_GAIN_TBL_MAX];
        struct rx_gain_fixed_t *rx_gain_fixed_p = (struct rx_gain_fixed_t *)btc_symbol_addr.rf_rx_gain_fixed_tbl_addr;

        for (uint8_t i=0; i<MAX_NB_ACTIVE_ACL; i++)
        {
            rx_gain_fixed_p->cs_id = i;
            rx_gain_fixed_p++;
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_rx_gain_fix(uint16_t connHandle, uint8_t bt_ble_mode, uint8_t gain_idx, uint8_t enable, uint8_t table_idx)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_fixed_tbl_addr != 0)
    {
        //struct rx_gain_fixed_t RF_RX_GAIN_FIXED_TBL[HOST_GAIN_TBL_MAX];
        struct rx_gain_fixed_t *rx_gain_fixed_p = (struct rx_gain_fixed_t *)btc_symbol_addr.rf_rx_gain_fixed_tbl_addr;
        uint8_t cs_id;

        if(bt_ble_mode == 0)//bt
        {
            cs_id = btdrv_conhdl_to_linkid(connHandle);
        }
        else if(bt_ble_mode == 1)//ble
        {
            cs_id = connHandle;
        }
        else
        {
            BT_DRV_TRACE(1,"BT_REG_OP:%s:fix gain fail",__func__);
            goto exit;
        }

        if(table_idx < MAX_NB_ACTIVE_ACL)
        {
            rx_gain_fixed_p[table_idx].enable = enable;
            rx_gain_fixed_p[table_idx].bt_or_ble = bt_ble_mode;
            rx_gain_fixed_p[table_idx].cs_id = cs_id;
            rx_gain_fixed_p[table_idx].gain_idx = gain_idx;
        }
    }
exit:
    BT_DRV_REG_OP_CLK_DIB();
}
#endif

void bt_drv_reg_op_set_ibrt_reject_sniff_req(bool en)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    uint8_t *accept_remote_enter_sniff_ptr = NULL;
    uint32_t sniff_policy_addr = 0;

    if (btc_symbol_addr.dbg_bt_ibrt_setting_addr == 0)
    {
        BT_DRV_TRACE(1, "BT_REG_OP:set reject sniff req %d, please fix it", en);
        goto exit;
    }

    sniff_policy_addr = btc_symbol_addr.dbg_bt_ibrt_setting_addr + btc_symbol_offset.off_ares_in_dbisc_dbg_val;

    if(BT_DRIVER_GET_U8_REG_VAL(sniff_policy_addr) == en)
    {
        BT_DRV_TRACE(1, "BT_REG_OP:set reject sniff req %d", en);

        accept_remote_enter_sniff_ptr = (uint8_t *)(sniff_policy_addr);

        *accept_remote_enter_sniff_ptr = en ? 0 : 1;
    }
exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

void bt_drv_reg_op_set_ibrt_second_sco_decision(uint8_t value)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    uint8_t *ibrt_second_sco_decision_ptr = NULL;

    if (btc_symbol_addr.dbg_bt_ibrt_setting_addr == 0)
    {
        BT_DRV_TRACE(1, "BT_REG_OP:set ibrt second sco decision %d, please fix it", value);
        goto exit;
    }

    ibrt_second_sco_decision_ptr = (uint8_t *)(btc_symbol_addr.dbg_bt_ibrt_setting_addr + btc_symbol_offset.off_issd_in_dbisc_dbg_val);

    *ibrt_second_sco_decision_ptr = value;

exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

uint8_t bt_drv_reg_op_get_sync_id_by_conhdl(uint16_t conhdl)
{
    uint8_t sco_link_id = MAX_NUM_SCO_LINKS;
    uint32_t p_link_params_addr = 0;
    uint32_t link_id_addr = 0;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    uint8_t idx = btdrv_conhdl_to_linkid(conhdl);
    if (!btdrv_is_link_index_valid(idx))
    {
        goto exit;
    }

    if(btc_symbol_addr.lc_sco_env_addr != 0)
    {
        // Find the SCO link under negotiation
        for(uint8_t i = 0; i < MAX_NUM_SCO_LINKS ; i++)
        {
            p_link_params_addr = BT_DRIVER_GET_U32_REG_VAL(btc_symbol_addr.lc_sco_env_addr + i * 8);
            link_id_addr = p_link_params_addr + btc_symbol_offset.off_li_in_lset_lc_val;
            // Check if sco link ID is free
            if(p_link_params_addr != 0)
            {
                if(BT_DRIVER_GET_U16_REG_VAL(link_id_addr) == idx)
                {
                    sco_link_id = i;
                    break;
                }
            }
        }
    }
exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
    return sco_link_id;
}

uint8_t bt_drv_reg_op_get_sco_type(uint8_t sco_link_id)
{
    uint8_t t_esco = 0xff;
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.lc_sco_env_addr != 0)
    {
        uint32_t p_nego_params_addr = BT_DRIVER_GET_U32_REG_VAL(btc_symbol_addr.lc_sco_env_addr + 4 + sco_link_id * 8);
        if (sco_link_id >= 2 || p_nego_params_addr == 0)
        {
            goto exit;
        }
        ////m2s_pkt_type offset:57
        //sco_type = BT_DRIVER_GET_U8_REG_VAL(p_nego_params_addr + btc_symbol_offset.off_mpt_in_lsnpt_lc_val);
        //t_esco:
        t_esco = BT_DRIVER_GET_U8_REG_VAL(p_nego_params_addr + btc_symbol_offset.off_te_in_lsnpt_lc_val);

        BT_DRV_TRACE(1,"BT_REG_OP:Get nego t_esco =%d",t_esco);
    }

exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
    if(t_esco <= 6)
    {
        //host reject sco req
        return BT_AUDIO_SCO_PACKET_HV3;
    }

    return 0;
}

uint8_t bt_drv_reg_op_get_esco_nego_airmode(uint8_t sco_link_id)
{
    uint8_t airmode = 0xff;
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.lc_sco_env_addr != 0)
    {
        uint32_t p_nego_params_addr = BT_DRIVER_GET_U32_REG_VAL(btc_symbol_addr.lc_sco_env_addr + 4 + sco_link_id * 8);
        if (sco_link_id >= 2 || p_nego_params_addr == 0)
        {
            goto exit;
        }
        //air_mode off:5e
        airmode = BT_DRIVER_GET_U8_REG_VAL(p_nego_params_addr + btc_symbol_offset.off_am_in_lsnpt_lc_val);

        BT_DRV_TRACE(1,"BT_REG_OP:Get nego esco airmode=%d",airmode);
    }

exit:
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
    return airmode;
}

#if defined(PCM_FAST_MODE) && defined(PCM_PRIVATE_DATA_FLAG)
void bt_drv_reg_op_set_pcm_flag()
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    //config btpcm slot
    BTDIGITAL_REG_SET_FIELD(BT_BES_ENHPCM_CNTL_ADDR,0x1,0,1);
    BTDIGITAL_REG_SET_FIELD(BT_BES_ENHPCM_CNTL_ADDR,0x4,1,7);

    //config private data
    bt_bes_pcmcntl_pcm_enhmode_setf(1)
    bt_bes_pcmcntl_pcm_fastmode_setf(1)
    bt_bes_pcmcntl_pcm_esco_frame_num_setf(0x4b);

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}
#endif

uint8_t bt_drv_reg_op_get_controller_ble_tx_free_buffer(void)
{
    uint32_t *tx_buf_ptr=NULL;
    uint8_t tx_free_buf_count=0;
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.ble_util_buf_env_addr)
    {
        tx_buf_ptr = (uint32_t *)(btc_symbol_addr.ble_util_buf_env_addr+btc_symbol_offset.off_atf_in_bubet_ble_val); //ble_util_buf_env.acl_tx_free
    }
    else
    {
        BT_DRV_TRACE(1, "REG_OP: please fix %s", __func__);
        tx_free_buf_count =  0;
    }

    //check tx buff
    while(tx_buf_ptr && *tx_buf_ptr)
    {
        tx_free_buf_count++;
        tx_buf_ptr = (uint32_t *)(*tx_buf_ptr);
    }
    BT_DRV_REG_OP_CLK_DIB();

    return tx_free_buf_count;
}

#ifdef __NEW_SWAGC_MODE__
void bt_drv_reg_op_bt_sync_swagc_en_set(uint8_t en)
{
    BT_DRV_REG_OP_CLK_ENB();

    uint8_t *bt_sync_swagc_en = NULL;

    if (btc_symbol_addr.dbg_bt_hw_feat_setting_addr != 0)
    {
        bt_sync_swagc_en = (uint8_t *)(btc_symbol_addr.dbg_bt_hw_feat_setting_addr + btc_symbol_offset.off_bsse_in_dbhfsc_dbg_val);

        *bt_sync_swagc_en = en;
    }

    BT_DRV_REG_OP_CLK_DIB();
}

uint8_t bt_drv_reg_op_bt_sync_swagc_en_get(void)
{
    uint8_t *bt_sync_swagc_en = NULL;
    uint8_t ret = 0;
    BT_DRV_REG_OP_CLK_ENB();

    if (btc_symbol_addr.dbg_bt_hw_feat_setting_addr != 0)
    {
        bt_sync_swagc_en = (uint8_t *)(btc_symbol_addr.dbg_bt_hw_feat_setting_addr + btc_symbol_offset.off_bsse_in_dbhfsc_dbg_val);
    }

    if (bt_sync_swagc_en)
    {
        ret = *bt_sync_swagc_en;
    }

    BT_DRV_REG_OP_CLK_DIB();

    return ret;
}
#endif // __NEW_SWAGC_MODE__

#ifdef __BLE_NEW_SWAGC_MODE__
void bt_drv_reg_op_ble_sync_swagc_en_set(uint8_t en)
{
    BT_DRV_REG_OP_CLK_ENB();

    uint8_t *le_sync_swagc_en = NULL;

    if (btc_symbol_addr.dbg_bt_hw_feat_setting_addr != 0)
    {
        le_sync_swagc_en = (uint8_t *)(btc_symbol_addr.dbg_bt_hw_feat_setting_addr + btc_symbol_offset.off_lsse_in_dbhfsc_dbg_val);

        *le_sync_swagc_en = en;
    }

    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_ble_sync_agc_mode_set(uint8_t en)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    uint32_t lock = int_lock();
    if(en)
    {
        //open rf new sync agc mode
        bt_drv_rf_set_ble_sync_agc_enable(true);
        //open ble sync AGC process cbk
        bt_drv_reg_op_ble_sync_swagc_en_set(1);
    }
    else
    {
        //close rf new sync agc mode
        bt_drv_rf_set_ble_sync_agc_enable(false);
        //close ble sync AGC process cbk
        bt_drv_reg_op_ble_sync_swagc_en_set(0);

    }
    int_unlock(lock);
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}
#endif //__BLE_NEW_SWAGC_MODE__

#ifdef PCM_PRIVATE_DATA_FLAG
void bt_drv_reg_op_sco_pri_data_init()
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    BTDIGITAL_REG_WR(BT_BES_PCM_DF_REG1_ADDR,BTDIGITAL_REG(BT_BES_PCM_DF_REG1_ADDR)|=0x000000ff);
    BTDIGITAL_REG_WR(BT_BES_PCM_DF_REG_ADDR,BTDIGITAL_REG(BT_BES_PCM_DF_REG_ADDR)|=0x00ffffff);
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}
#endif

void bt_drv_reg_op_init_rssi_setting(void)
{
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.hci_dbg_set_sw_rssi_addr)
    {

        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+0) = 1; //sw_rssi_en
        *(uint32_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+4) = 80;  //link_agc_thd_mobile
        *(uint32_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+8) = 100;  //link_agc_thd_mobile_time
        *(uint32_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+12) = 5;  //link_agc_thd_tws
        *(uint32_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+16) = 352;  //link_agc_thd_tws_time
        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+20) = 3;  //rssi_mobile_step
        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+21) = 3;  //rssi_tws_step
        *(int8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+22) = -100;  //rssi_min_value_mobile
        *(int8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+23) = -100;  //rssi_min_value_tws
        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+24) = 0;  //ble_sw_rssi_en
        *(uint32_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+28) = 80;  //ble_link_agc_thd
        *(uint32_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+32) = 100;  //ble_link_agc_thd_time
        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+36) = 3;  //ble_rssi_step
        *(int8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+37) = -100;  //ble_rssidbm_min_value

        //NO UESD
        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+38) = 0;  //bt_no_sync_en by BTC
        *(int8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+39) = -90;  //bt_link_no_sync_rssi
        *(uint16_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+40) = 80;  //bt_link_no_snyc_thd
        *(uint16_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+42) = 200;  //bt_link_no_sync_timeout

        *(uint8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+44) = 1;  //ble_no_sync_en
        *(int8_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+45) = -90;  //ble_link_no_sync_rssi
        *(uint16_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+46) = 20;  //ble_link_no_snyc_thd
        *(uint16_t *)(btc_symbol_addr.hci_dbg_set_sw_rssi_addr+48) = 800;  //ble_link_no_sync_timeout
    }

    BT_DRV_REG_OP_CLK_DIB();
}

uint32_t bt_drv_us_2_lpcycles(uint32_t us,uint32_t lp_clk)
{
    uint64_t lpcycles;
    lpcycles = ((uint64_t)us*lp_clk)/1000000ll;
    return((uint32_t)lpcycles);
}

#ifdef __SW_TRIG__
uint16_t bt_drv_reg_op_rxbit_1us_get(uint16_t conhdl)
{
    uint8_t conidx;
    conidx = btdrv_conhdl_to_linkid(conhdl);
    uint16_t rxbit_1us = 0;
    uint32_t acl_evt_ptr = 0x0;

    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ld_acl_env_addr)
    {
        acl_evt_ptr = *(uint32_t *)(btc_symbol_addr.ld_acl_env_addr+conidx*4);
    }

    if (acl_evt_ptr != 0)
    {
        rxbit_1us = *(uint16_t *)(acl_evt_ptr + btc_symbol_offset.off_r1_in_laet_ld_val);//acl_par->rxbit_1us
        BT_DRV_TRACE(1,"[%s] rxbit_1us=%d\n",__func__,rxbit_1us);
    }
    else
    {
        BT_DRV_TRACE(1,"BT_REG_OP:ERROR LINK ID FOR RD rxbit_1us %x", conidx);
    }
    BT_DRV_REG_OP_CLK_DIB();

    return rxbit_1us;
}
#endif

void bt_drv_reg_op_set_btpcm_trig_flag(bool flag)
{
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.pcm_need_start_flag_addr != 0)
    {
        BT_DRV_TRACE(1,"Enable pcm %d", flag);
        BTDIGITAL_REG(btc_symbol_addr.pcm_need_start_flag_addr) = flag;
    }
    BT_DRV_REG_OP_CLK_DIB();
}


void bt_drv_reg_op_multi_ibrt_music_config(uint8_t* link_id, uint8_t* active, uint8_t num)
{
    BT_DRV_TRACE(1,"%s not support", __func__);
}

void bt_drv_reg_op_low_txpwr_set(uint8_t enable, uint8_t factor, uint8_t bt_or_ble, uint8_t link_id)
{
    struct dbg_set_txpwr_mode_cmd low_txpwr;

    if(bt_or_ble)
    {
        ASSERT_ERR(link_id < BLE_ACTIVITY_MAX);
    }
    else
    {
        ASSERT_ERR(link_id < MAX_NB_ACTIVE_ACL);
    }

    low_txpwr.enable = enable;
    low_txpwr.factor = factor;
    low_txpwr.bt_or_ble = bt_or_ble;
    low_txpwr.link_id  = link_id;

    btdrv_send_cmd(HCI_DBG_SET_TXPWR_MODE_CMD_OPCODE,sizeof(low_txpwr),(uint8_t *)&low_txpwr);
}

bool bt_drv_error_check_handler(void)
{
    bool ret = false;
    BT_DRV_REG_OP_CLK_ENB();
    if((BTDIGITAL_REG(BT_ERRORTYPESTAT_ADDR)&(~0x40)) !=0 ||
       (BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE) !=0 &&
        BTDIGITAL_REG(BT_CONTROLLER_CRASH_DUMP_ADDR_BASE) !=0x42))
    {
        BT_DRV_TRACE(1,"BT_DRV:digital assert,error code=0x%x", BTDIGITAL_REG(BT_ERRORTYPESTAT_ADDR));
        ret = true;
    }
    BT_DRV_REG_OP_CLK_DIB();
    return ret;
}

//factor=N/512
void btdrv_set_bdr_ble_txpower(uint8_t txpwr_idx, uint16_t n)
{
    BT_DRV_REG_OP_CLK_ENB();
    uint32_t reg_base = MODEM_BLE_TX_POWR_ADDR;
    uint32_t reg;

    do
    {
        if(txpwr_idx > 7)
        {
            BT_DRV_TRACE(1, "%s txpwr idx err:%d\n", __func__, txpwr_idx);
            break;
        }
        if(n > 1023)
        {
            BT_DRV_TRACE(1, "%s n err:%d\n", __func__, n);
            break;
        }
        reg = (txpwr_idx / 3) * 4 + reg_base;
        BTDIGITAL_REG_SET_FIELD(reg, 0x3ff, (txpwr_idx % 3) * 10, n);
    } while (0);

    BT_DRV_REG_OP_CLK_DIB();
}

//tx level 0~64
//default tx power 10db - 20*log(d0350344(9:0)/2^d0350340(3:0))
uint32_t btdrv_set_edr_txpower(uint8_t div, uint8_t power_level)
{
    uint32_t reg32 = 0;
    BT_DRV_REG_OP_CLK_ENB();
    if(power_level >= (uint8_t)pow(2,div)){
        power_level = (uint8_t)pow(2,div);
    }else if(power_level){
        power_level += 1;
    }
    reg32 = BTDIGITAL_REG(BESMDM_DPSK_DSG_DEN_ADDR);
    if((reg32 & 0xf) != div){
        reg32 &= ~0xf;
        reg32 |= div;
        BTDIGITAL_REG(BESMDM_DPSK_DSG_DEN_ADDR) = reg32;
    }

    reg32 = BTDIGITAL_REG(BESMDM_DPSK_DSG_NOM_ADDR);
    reg32 &=  ~0x3ff;
    reg32 |= power_level;
    BTDIGITAL_REG(BESMDM_DPSK_DSG_NOM_ADDR) = reg32;
    BT_DRV_REG_OP_CLK_DIB();
    return reg32;
 }

int btdrv_rf_get_bdr_power(void)
{
    int value = 0;
    BT_DRV_REG_OP_CLK_ENB();
    printf("BDR power: 0x%02x  0x%02x\n",BTDIGITAL_REG(BESMDM_GFSK_DSG_DEN_ADDR)>>4, BTDIGITAL_REG(BESMDM_GFSK_DSG_NOM_ADDR)%0x100 - 1);
    value = BTDIGITAL_REG(BESMDM_GFSK_DSG_NOM_ADDR)%0x100 - 1;
    BT_DRV_REG_OP_CLK_DIB();
    return value;
}

int btdrv_rf_get_edr_power(void)
{
    int value = 0;
    BT_DRV_REG_OP_CLK_ENB();
    printf("EDR power: 0x%02x  0x%02x\n",BTDIGITAL_REG(BESMDM_DPSK_DSG_DEN_ADDR), BTDIGITAL_REG(BESMDM_DPSK_DSG_NOM_ADDR) - 1);
    value = BTDIGITAL_REG(BESMDM_DPSK_DSG_NOM_ADDR) - 1;
    BT_DRV_REG_OP_CLK_DIB();
    return value;
}

int btdrv_rf_get_ble_power(void)
{
    int value = 0;
    BT_DRV_REG_OP_CLK_ENB();
    printf("BLE power: 0x%02x  0x%02x\n",BTDIGITAL_REG(BESMDM_GFSK_DSG_DEN_ADDR)>>4, BTDIGITAL_REG(BESMDM_GFSK_DSG_NOM_ADDR)%0x100 - 1);
    value = BTDIGITAL_REG(BESMDM_GFSK_DSG_NOM_ADDR)%0x100 - 1;
    BT_DRV_REG_OP_CLK_DIB()
    return value;
}

void bt_drv_i2v_disable_sleep_for_bt_access(void)
{
    uint32_t lock = int_lock();
    bool is_first_lock = false;
    int ret = 0;

    if (bt_sleep_lock_cnt == 0)
    {
        is_first_lock = true;
        ret = bt_intersys_oper_btcore(WAKEUP_BT_USER_TRIG, MSG_WAKEUP_BT_AND_DIS_SLP);
    }
    ++bt_sleep_lock_cnt;
    int_unlock(lock);

    if (is_first_lock)
    {
        bt_intersys_oper_wait_bt_response();
    }
    else
    {
        uint32_t retry_limit = in_isr() ? 100 : 3;

        while (hal_intersys_get_wakeup_flag() && (retry_limit-- > 0))
        {
            if (in_isr())
            {
                /* In ISR: Use short busy-waits to avoid blocking high-priority interrupts */
                hal_sys_timer_delay_us(10);
            }
            else
            {
                /* In Thread: Yield CPU to the RTOS scheduler to allow other tasks to run */
                osDelay(1);
            }
        }
    }

    BT_DRV_TRACE(0, "BT:sleep lock acquired, ret:%d cnt:%d ca:%p",
        ret, bt_sleep_lock_cnt, __builtin_return_address(0));
}

void bt_drv_i2v_enable_sleep_for_bt_access(void)
{
    uint32_t lock = int_lock();
    bool is_last_unlock = false;
    int ret = 0;

    if (bt_sleep_lock_cnt == 0)
    {
        int_unlock(lock);
        BT_DRV_TRACE(0, "BT:sleep lock release warning, already 0");
        return;
    }
    --bt_sleep_lock_cnt;
    if (bt_sleep_lock_cnt == 0)
    {
        is_last_unlock = true;
        ret = bt_intersys_oper_btcore(WAKEUP_BT_USER_TRIG, MSG_WAKEUP_BT_AND_EN_SLP);
    }
    int_unlock(lock);

    if (is_last_unlock)
    {
        bt_intersys_oper_wait_bt_response();
    }

    BT_DRV_TRACE(0, "BT:sleep lock released, ret:%d cnt:%d ca:%p",
        ret, bt_sleep_lock_cnt, __builtin_return_address(0));
}

void bt_drv_only_wakeup_btcore(void)
{
    bt_intersys_oper_btcore(WAKEUP_BT_USER_TRIG, MSG_ONLY_WAKEUP_BT);
    BT_DRV_TRACE(0, "BT:force wakeup");
}

void bt_drv_reg_op_trigger_controller_assert(void)
{
    ASSERT(0, "Trigger BTC crash on purpose!");
}

void bt_drv_reg_op_afh_assess_en(bool en)
{
#if defined(__AFH_ASSESS__)
    static bool en_back = false;
    if(en == en_back)
    {
        return;
    }
    en_back = en;

    BT_DRV_TRACE(1,"BT_REG_OP:set afh assess=%d",en);

    struct hci_dbg_set_afh_assess_params chas_config
    {
        .enable = 0,
        .length = 19,
        .policy = CHAS_POLICY_GOOD,
        .nb_chl_le = 0,
        .sch_prio_dft = 40,
        .nosync_timeout = 0,
        .fast_instant = 15,
        .rssi_diff_thd = 10,
        .rssi_max_para = 45,
        .gain_sw_thd = -65,
        .nb_chl_bt = 0,
        .blk_comparison_thd = 2,
        .blk_comparison_cnt = 6,
        .monitor_interval = 800,
        .tone_rssi_gap = 10,
        .smooth_beta_fast = 64,
        .smooth_beta_slow = 8,
        .evt_report_factor = 0,
        .tone_detect_factor = 2,
        .tone_min_rssi = -70,
    };

    if (en)
    {
        SETB(chas_config.enable, CHAS_ENABLE, 1);
        SETF(chas_config.enable, CHAS_VER, 3);
    }
    else
    {
        SETB(chas_config.enable, CHAS_ENABLE, 0);
    }

    btdrv_send_hci_cmd_bystack(HCI_DBG_AFH_ASSESS_CMD_OPCODE, (uint8_t *)&chas_config, sizeof(struct hci_dbg_set_afh_assess_params));
#endif
}

uint32_t bt_drv_lp_clk_get()
{
    uint32_t lp_clk = 0xFFFFFFFF;
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rwip_env_addr)
        lp_clk = BTDIGITAL_REG(btc_symbol_addr.rwip_env_addr+btc_symbol_offset.off_lc_in_ret_rwip_val);

    BT_DRV_REG_OP_CLK_DIB();
    return lp_clk;
}

void btdrv_reg_op_vco_test_start(uint8_t chnl)
{
    BT_DRV_REG_OP_CLK_ENB();
    bt_bes_testmode_set((chnl & 0x7f) | 0xa0000);
    btdrv_delay(10);
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_vco_test_stop(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    bt_bes_testmode_set(0);
    btdrv_delay(10);
    BT_DRV_REG_OP_CLK_DIB();
}

uint32_t btdrv_reg_op_syn_get_curr_ticks(void)
{
    uint32_t value;

    BT_DRV_REG_OP_CLK_ENB();
    value = BTDIGITAL_REG(BT_BES_CLK_REG1_ADDR) & 0x0fffffff;
    BT_DRV_REG_OP_CLK_DIB();
    return value;
}

uint32_t btdrv_reg_op_syn_get_cis_curr_time(void)
{
    uint32_t value;

    BT_DRV_REG_OP_CLK_ENB();
    value = bt_isocnt_freerun_get();
    BT_DRV_REG_OP_CLK_DIB();
    return value;
}

void btdrv_syn_clr_trigger(uint8_t trig_route)
{
    BT_DRV_REG_OP_CLK_ENB();
    BT_DRV_TRACE(2,"[%s] trig status=0x%x,trig_route=%x",__func__,bt_trig_cntl6_trig_on_flag_getf(),trig_route);
    bt_bes_cntl1_trig_on_flag_clr_setf(1<<trig_route);
    switch(trig_route)
    {
        case 0:
        {
            BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<4);
            break;
        }
        case 1:
        {
            BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<8);
            break;
        }
        case 2:
        {
            BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<9);
            break;
        }
        case 3:
        {
            BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<10);
            break;
        }
        case 4:
        {
            BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<18);
            break;
        }
        case 5:
        {
            BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<19);
            break;
        }
    }
    BT_DRV_TRACE(2,"[%s] [%x]=0x%x",__func__,BT_BES_CNTL1_ADDR,*(volatile uint32_t *)(BT_BES_CNTL1_ADDR));
    BT_DRV_REG_OP_CLK_DIB();
}

#ifdef __SW_TRIG__
void btdrv_reg_op_sw_trig_tg_finecnt_set(uint16_t tg_bitcnt, uint8_t trig_route)
{
    BT_DRV_REG_OP_CLK_ENB();
    switch(trig_route)
    {
        case 0:
        {
            //0xc98 bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] route0=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR), tg_bitcnt);
            break;
        }
        case 1:
        {
            //0xd0c bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] route1=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR), tg_bitcnt);
            break;
        }
        case 2:
        {
            //0xd14 bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] route2=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR), tg_bitcnt);
            break;
        }
        case 3:
        {
            //0xd1c bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] route3=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR), tg_bitcnt);
            break;
        }
        case 4:
        {
            //0xd84 bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] route4=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR), tg_bitcnt);
            break;
        }
        case 5:
        {
            //0xd8c bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] route5=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR), tg_bitcnt);
            break;
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}

uint16_t btdrv_reg_op_sw_trig_tg_finecnt_get(uint8_t trig_route)
{
    uint16_t finecnt = 0;
    BT_DRV_REG_OP_CLK_ENB();
    switch(trig_route)
    {
        case 0:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR) & 0x000003FF;
            break;
        }
        case 1:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) & 0x000003FF;
            break;
        }
        case 2:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) & 0x000003FF;
            break;
        }
        case 3:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) & 0x000003FF;
            break;
        }
        case 4:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR) & 0x000003FF;
            break;
        }
        case 5:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR) & 0x000003FF;
            break;
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_TRACE(1,"[%s] finecnt=%d\n",__func__,finecnt);
    return finecnt;
}

void btdrv_reg_op_sw_trig_tg_clkncnt_set(uint32_t num, uint8_t trig_route)
{
    BT_DRV_REG_OP_CLK_ENB();
    switch(trig_route)
    {
        case 0:
        {
            //0xc94 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] route0=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR), num);
            break;
        }
        case 1:
        {
            //0xd08 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] route1=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR), num);
            break;
        }
        case 2:
        {
            //0xd10 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] route2=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR), num);
            break;
        }
        case 3:
        {
            //0xd18 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] route3=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR), num);
            break;
        }
        case 4:
        {
            //0xd80 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT4_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT4_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] route4=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT4_ADDR), num);
            break;
        }
        case 5:
        {
            //0xd88 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT5_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT5_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] route5=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT5_ADDR), num);
            break;
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_sw_trig_en_set(uint8_t trig_route)
{
    BT_DRV_REG_OP_CLK_ENB();
    switch(trig_route)
    {
        case 0:
        {
            BTDIGITAL_REG(BT_BES_CNTLX_ADDR) |= 0x1;
            BT_DRV_TRACE(1,"[%s] c7c=0x%x, clkn=0x%x,finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_CNTLX_ADDR),BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR));
            break;
        }
        case 1:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR));
            break;
        }
        case 2:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR));
            break;
        }
        case 3:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR));
            break;
        }
        case 4:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT4_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR));
            break;
        }
        case 5:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT5_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR));
            break;
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_sw_trig_disable_set(uint8_t trig_route)
{
    BT_DRV_REG_OP_CLK_ENB();
    switch(trig_route)
    {
        case 0:
        {
            BTDIGITAL_REG(BT_BES_CNTLX_ADDR) &= ~0x1;
            BT_DRV_TRACE(1,"[%s] c7c=0x%x, clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_CNTLX_ADDR),BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR));
            break;
        }
        case 1:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR));
            break;
        }
        case 2:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR));
            break;
        }
        case 3:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR));
            break;
        }
        case 4:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT4_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT4_ADDR));
            break;
        }
        case 5:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] clkn=0x%x, finecnt=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT5_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT5_ADDR));
            break;
        }
    }
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_sw_trig_route_extra_set(uint8_t trig_route)
{
    BTDIGITAL_REG(BT_BES_SYNC_INTR_ADDR) |= (1<<31);
    BTDIGITAL_REG(BT_BES_TOG_CNTL_ADDR) &= ~(1<<9);
    BT_DRV_TRACE(1,"[%s] trig_route=%d d28=0x%x d70=0x%x\n",__func__,
                trig_route,BTDIGITAL_REG(BT_BES_SYNC_INTR_ADDR),BTDIGITAL_REG(BT_BES_TOG_CNTL_ADDR));
}

#endif

void btdrv_reg_op_syn_set_tg_ticks_master_role(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    BT_DRV_TRACE(2,"primary c84:%x,c7c:%x\n",*(volatile uint32_t *)(BT_TWSBTCLKREG_ADDR),*(volatile uint32_t *)(BT_BES_CNTLX_ADDR));
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_syn_set_tg_ticks_slave_role(uint32_t num)
{
    BT_DRV_REG_OP_CLK_ENB();
    BTDIGITAL_REG(BT_TWSBTCLKREG_ADDR) = (BTDIGITAL_REG(BT_TWSBTCLKREG_ADDR) & 0xf0000000) | (num & 0x0fffffff);
    BTDIGITAL_REG(BT_BES_CNTLX_ADDR) = (BTDIGITAL_REG(BT_BES_CNTLX_ADDR) & 0xffffe0ff) | (0x12<<8);//bit[12:8] trip_delay=18
    BTDIGITAL_REG(BT_BES_CNTLX_ADDR) |= (1<<15);//rxbit sel en
    BTDIGITAL_REG(BT_BES_CNTLX_ADDR) = (BTDIGITAL_REG(BT_BES_CNTLX_ADDR) & 0xfffffffe) | (0x1);
    BTDIGITAL_REG(BT_BES_CNTL1_ADDR) |= (1<<7);
    BT_DRV_TRACE(1,"secondary 0xc84:0x%x,c7c:0x%x,c08:0x%x\n",BTDIGITAL_REG(BT_TWSBTCLKREG_ADDR),BTDIGITAL_REG(BT_BES_CNTLX_ADDR),BTDIGITAL_REG(BT_BES_CNTL1_ADDR));
    BT_DRV_REG_OP_CLK_DIB();
}

uint32_t btdrv_reg_op_get_syn_trigger_codec_en(void)
{
    uint32_t value;
    BT_DRV_REG_OP_CLK_ENB();
    value = BTDIGITAL_REG(BT_BES_CNTLX_ADDR);
    BT_DRV_REG_OP_CLK_DIB();
    return value;
}

uint32_t btdrv_reg_op_get_trigger_ticks(void)
{
    uint32_t value;
    BT_DRV_REG_OP_CLK_ENB();
    value = BTDIGITAL_REG(BT_BES_CNTLX_ADDR);
    BT_DRV_REG_OP_CLK_DIB();
    return value;
}

void btdrv_reg_op_syn_set_tg_ticks_linkid(uint8_t link_id)
{
    BT_DRV_REG_OP_CLK_ENB();
    BTDIGITAL_REG_SET_FIELD(BT_BES_CNTLX_ADDR,0xF,16,(link_id+1));
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_enable_playback_triggler(uint8_t triggle_mode)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(triggle_mode == ACL_TRIGGLE_MODE)
    {
        BTDIGITAL_REG(BT_BES_CNTLX_ADDR) &= ~(1<<4|1<<3);
        BTDIGITAL_REG(BT_BES_CNTLX_ADDR) |= (1<<3);
    }
    else if(triggle_mode == SCO_TRIGGLE_MODE)
    {
        BTDIGITAL_REG(BT_BES_CNTLX_ADDR) &= ~(1<<4|1<<3);
        BTDIGITAL_REG(BT_BES_CNTLX_ADDR) |= (1<<4);
    }
    BT_DRV_TRACE(2,"[%s] c7c=%x",__func__,*(volatile uint32_t *)(BT_BES_CNTLX_ADDR));
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_play_trig_mode_set(uint8_t mode)
{
    BT_DRV_REG_OP_CLK_ENB();
    ///0xc7c bit[14:13] 00:hw trig, 01:sw trig, 1x:self trig
    BTDIGITAL_REG(BT_BES_CNTLX_ADDR) = (BTDIGITAL_REG(BT_BES_CNTLX_ADDR) & 0xFFFF9FFF) | (mode << 13);
    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_disable_playback_triggler(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    BTDIGITAL_REG(BT_BES_CNTLX_ADDR) &= ~(1<<4|1<<3);
    BT_DRV_TRACE(2,"[%s] c7c=%x\n",__func__,*(volatile uint32_t *)(BT_BES_CNTLX_ADDR));
    BT_DRV_REG_OP_CLK_DIB();
}

#ifdef __SW_TRIG__

uint16_t Tbit_M_ori_flag = 200;
#define RF_DELAY  18

#define ROUNDDOWN(x)   ((int)(x))
#define ROUNDUP(x)     ((int)(x) + ((x-(int)(x)) > 0 ? 1 : 0))
#define ROUND(x)       ((int)((x) + ((x) > 0 ? 0.5 : -0.5)))

static uint16_t btdrv_Tbit_M_h_get(uint32_t Tclk_M, int16_t Tbit_M_h_ori)
{
    uint16_t Tbit_M_h;
    Tbit_M_h = Tbit_M_h_ori;
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tbit_M_h);
    return Tbit_M_h;
}

static uint16_t btdrv_Tbit_M_get(uint32_t Tclk_M, uint16_t Tbit_M_h)
{
    uint16_t Tbit_M;
    if(Tbit_M_h % 2)///if Tbit_M_h is odd
    {
        Tbit_M = (uint16_t)ROUNDUP(Tbit_M_h/2) + 1;
    }
    else
    {
        Tbit_M = (uint16_t)ROUNDUP(Tbit_M_h/2);
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tbit_M);
    return Tbit_M;
}

int32_t bt_syn_get_clkoffset(uint16_t conhdl)
{
    int32_t offset;

    if(conhdl>=0x80)
        offset = bt_drv_reg_op_get_clkoffset(conhdl-0x80);
    else
        offset = 0;

    return offset;
}

int32_t btdrv_slotoff_get(uint16_t conhdl,int32_t clkoff)
{
    int32_t slotoff;

    if(clkoff < 0)
    {
        slotoff = -(int32_t)ROUNDDOWN((-clkoff)/2);
    }
    else
    {
        if(clkoff % 2)
        {
            slotoff = (int32_t)ROUNDUP(clkoff/2) + 1;
        }
        else
        {
            slotoff = (int32_t)ROUNDUP(clkoff/2);
        }
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,slotoff);
    return slotoff;
}

int16_t btdrv_bitoff_get(uint16_t rxbit_1us,int32_t clkoff)
{
    int16_t bitoff;

    bitoff = rxbit_1us - 68 - RF_DELAY;
    BT_DRV_TRACE(1,"[%s] bitoff=%d\n",__func__,bitoff);
    if((bitoff < 0) && (clkoff % 2))
    {
        bitoff += 624;
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,bitoff);
    return bitoff;
}


uint8_t btdrv_clk_adj_M_get(uint16_t Tbit_M,int16_t bitoff)
{
    uint8_t clk_adj_M;

    if(bitoff >= Tbit_M)
    {
        clk_adj_M = 1;
    }
    else
    {
        clk_adj_M = 0;
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,clk_adj_M);
    return clk_adj_M;
}

static uint8_t btdrv_clk_adj_S_get(uint8_t clk_adj_M,uint16_t Tbit_M,int16_t bitoff)
{
    uint8_t clk_adj_S;

    if(clk_adj_M > 0)
    {
        int16_t temp = (bitoff - Tbit_M)*2;
        if(temp > 624)
        {
            clk_adj_S = 1;
        }
        else
        {
            clk_adj_S = 0;
        }
    }
    else
    {
        clk_adj_S = 0;
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,clk_adj_S);
    return clk_adj_S;
}

static uint32_t btdrv_Tclk_S_get(uint32_t Tclk_M, uint8_t clk_adj_M,
                                uint8_t clk_adj_S, int32_t slotoff)
{
    uint32_t Tclk_S;
    Tclk_S = Tclk_M - slotoff*2 + clk_adj_M + clk_adj_S;
    Tclk_S &= 0x0fffffff;
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tclk_S);
    return Tclk_S;
}

static uint16_t btdrv_Tclk_S_h_get(uint8_t clk_adj_M,uint8_t clk_adj_S,
                                    uint16_t Tbit_M,int16_t bitoff)
{
    uint16_t Tclk_S_h;
    if(clk_adj_M == 0)
    {
        Tclk_S_h = (Tbit_M - bitoff)*2;
    }
    else
    {
        if(clk_adj_S == 1)
        {
            Tclk_S_h = (1248-(bitoff-Tbit_M)*2);
        }
        else
        {
            Tclk_S_h = (624-(bitoff-Tbit_M)*2);
        }
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tclk_S_h);
    return Tclk_S_h;
}

static void btdrv_sw_trig_slave_calculate_and_set(uint16_t conhdl, uint32_t Tclk_M, uint16_t Tbit_M_h_ori, uint8_t trig_route)
{
    uint16_t Tbit_M_h;
    uint16_t Tbit_M;
    uint16_t rxbit_1us;
    int16_t bitoff;
    int32_t clkoff;
    int32_t slotoff;
    uint8_t clk_adj_M;
    uint8_t clk_adj_S;
    uint32_t Tclk_S;
    uint32_t Tclk_S_h;

    Tbit_M_h = Tbit_M_ori_flag;
    Tbit_M = btdrv_Tbit_M_get(Tclk_M,Tbit_M_h);
    rxbit_1us = bt_drv_reg_op_rxbit_1us_get(conhdl);
    clkoff = bt_syn_get_clkoffset(conhdl);
    slotoff = btdrv_slotoff_get(conhdl,clkoff);
    bitoff = btdrv_bitoff_get(rxbit_1us,clkoff);
    clk_adj_M = btdrv_clk_adj_M_get(Tbit_M,bitoff);
    clk_adj_S = btdrv_clk_adj_S_get(clk_adj_M,Tbit_M,bitoff);
    Tclk_S = btdrv_Tclk_S_get(Tclk_M,clk_adj_M,clk_adj_S,slotoff);
    Tclk_S_h = btdrv_Tclk_S_h_get(clk_adj_M,clk_adj_S,Tbit_M,bitoff);

    btdrv_reg_op_sw_trig_tg_clkncnt_set(Tclk_S,trig_route);
    btdrv_reg_op_sw_trig_tg_finecnt_set(Tclk_S_h,trig_route);
    btdrv_sw_trig_en_set(trig_route);
    btdrv_reg_op_sw_trig_route_extra_set(trig_route);
}

void btdrv_sw_trig_master_set(uint32_t Tclk_M, uint16_t Tbit_M_h_ori, uint8_t trig_route)
{
    uint16_t Tbit_M_h;

    btdrv_reg_op_sw_trig_tg_clkncnt_set(Tclk_M,trig_route);
    Tbit_M_h = btdrv_Tbit_M_h_get(Tclk_M,Tbit_M_h_ori);
    btdrv_reg_op_sw_trig_tg_finecnt_set(Tbit_M_h,trig_route);
    btdrv_sw_trig_en_set(trig_route);
    btdrv_reg_op_sw_trig_route_extra_set(trig_route);
}
#endif

void bt_syn_cancel_tg_ticks(uint8_t trig_route)
{
#ifdef __SW_TRIG__
    btdrv_sw_trig_disable_set(trig_route);
#endif
}

static void btdrv_syn_set_tg_ticks(uint32_t num, uint8_t mode, uint16_t conhdl, uint8_t trig_route)
{
    BT_DRV_REG_OP_CLK_ENB();

    if (mode == BT_TRIG_MASTER_ROLE)
    {
#ifdef __SW_TRIG__
        BT_DRV_TRACE(1,"[%s] __SW_TRIG__ conhdl=0x%x num=%d trig_route=%d\n",__func__,conhdl,num,trig_route);
        btdrv_sw_trig_master_set(num, Tbit_M_ori_flag, trig_route);
#else
        btdrv_reg_op_syn_set_tg_ticks_master_role();
#endif
    }
    else
    {
#ifdef __SW_TRIG__
        BT_DRV_TRACE(1,"[%s] __SW_TRIG__ conhdl=0x%x num=%d trig_route=%d\n",__func__,conhdl,num,trig_route);
        btdrv_sw_trig_slave_calculate_and_set(conhdl, num, Tbit_M_ori_flag,trig_route);
#else
        btdrv_reg_op_syn_set_tg_ticks_slave_role(num);
#endif
    }

    BT_DRV_REG_OP_CLK_DIB();
}

// Can be used by master or slave
// Ref: Master bt clk
uint32_t bt_syn_get_curr_ticks(uint16_t conhdl)
{
    int32_t curr,offset;

    curr = btdrv_syn_get_curr_ticks();

    if (btdrv_is_link_index_valid(btdrv_conhdl_to_linkid(conhdl)))
        offset = bt_drv_reg_op_get_clkoffset(btdrv_conhdl_to_linkid(conhdl));
    else
        offset = 0;
//    BT_DRV_TRACE(4,"[%s] curr(%d) + offset(%d) = %d", __func__, curr , offset,curr + offset);
    return (curr + offset) & 0x0fffffff;
}
// Ref: Master bt clk
void bt_syn_set_tg_ticks(uint32_t val,uint16_t conhdl, uint8_t mode, uint8_t trig_route, bool no_link_trig)
{
    BT_DRV_REG_OP_CLK_ENB();

    int32_t offset;
    uint8_t link_id = btdrv_conhdl_to_linkid(conhdl);
    if(no_link_trig == false)
    {
        if(HCI_LINK_INDEX_INVALID == link_id)
        {
            BT_DRV_TRACE(3,"%s,ERR INVALID CONHDL 0x%x!! ca=%p",__func__,conhdl, __builtin_return_address(0));
            return;
        }
    }
    if (btdrv_is_link_index_valid(link_id))
    {
        offset = bt_drv_reg_op_get_clkoffset(link_id);
    }
    else
    {
        offset = 0;
    }

#if !defined(__SW_TRIG__)
    btdrv_reg_op_syn_set_tg_ticks_linkid(link_id);
#endif

    if ((mode == BT_TRIG_MASTER_ROLE) && (offset !=0))
    {
        BT_DRV_TRACE(0,"ERROR OFFSET !!");
    }

#if !defined(__SW_TRIG__)
    val = val>>1;
    val = val<<1;
    val += 1;
#endif

    bt_syn_cancel_tg_ticks(trig_route);
    BT_DRV_TRACE(4,"bt_syn_set_tg_ticks val:%d num:%d mode:%d conhdl:%02x", val, val - offset, mode, conhdl);
    btdrv_syn_set_tg_ticks(val, mode, conhdl, trig_route);
    bt_syn_trig_checker(conhdl);

    BT_DRV_REG_OP_CLK_DIB();
}

void bt_syn_ble_set_tg_ticks(uint32_t val,uint8_t trig_route)
{
#ifdef __SW_TRIG__
    BT_DRV_REG_OP_CLK_ENB();

    uint32_t clkncnt = 0;
    uint16_t finecnt = 0;

    btdrv_syn_clr_trigger(trig_route);
    btdrv_reg_op_bts_to_bt_time(val, &clkncnt, &finecnt);

    btdrv_reg_op_sw_trig_tg_clkncnt_set(clkncnt,trig_route);
    btdrv_reg_op_sw_trig_tg_finecnt_set(finecnt,trig_route);
    btdrv_sw_trig_en_set(trig_route);
    btdrv_reg_op_sw_trig_route_extra_set(trig_route);

    BT_DRV_REG_OP_CLK_DIB();
#endif
}

#ifdef PCM_FAST_MODE
void btdrv_reg_op_open_pcm_fast_mode_enable(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    BT_DRV_TRACE(0,"pcm fast mode %x,%x\n",BTDIGITAL_REG(BT_BES_PCMCNTL_ADDR),BTDIGITAL_REG(BT_PCMPHYSCNTL1_ADDR));
    uint8_t esco_len;
    uint32_t val = 0xf00000cf;
    BTDIGITAL_REG_GET_FIELD(BT_E_SCOTRCNTL_ADDR,0x3FF,4,esco_len);
    val |= ((esco_len-1)<<8 | 1<<15);
    BTDIGITAL_REG_WR(BT_BES_PCMCNTL_ADDR,val);
    BTDIGITAL_REG_SET_FIELD(BT_PCMPHYSCNTL1_ADDR, 0x1FF, 0, 8);
    BTDIGITAL_REG_SET_FIELD(BT_PCMPHYSCNTL1_ADDR, 1, 31, 0);
    BT_DRV_TRACE(0,"pcm fast mode config done %x,%x esco_len %d\n",BTDIGITAL_REG(BT_BES_PCMCNTL_ADDR),BTDIGITAL_REG(BT_PCMPHYSCNTL1_ADDR),esco_len);
    BT_DRV_REG_OP_CLK_DIB();
}
void btdrv_reg_op_open_pcm_fast_mode_disable(void)
{
}
#endif

#if defined(CVSD_BYPASS)
void btdrv_reg_op_cvsd_bypass_enable(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    BTDIGITAL_REG(BT_E_SCOMUTECNTL_0_ADDR) |= 0x5555;
    BTDIGITAL_REG(BT_E_SCOMUTECNTL_1_ADDR) |= 0x5555;
#ifdef PCM_PRIVATE_DATA_FLAG
    BTDIGITAL_REG_SET_FIELD(BT_E_SCOMUTECNTL_0_ADDR, 1, 23, 0);
    BTDIGITAL_REG_SET_FIELD(BT_E_SCOMUTECNTL_1_ADDR, 1, 23, 0);
#endif
    BTDIGITAL_REG(BT_AUDIOCNTL0_ADDR) &= ~(1<<7); //soft cvsd
    BTDIGITAL_REG(BT_AUDIOCNTL1_ADDR) &= ~(1<<7); //soft cvsd

    BT_DRV_REG_OP_CLK_DIB();
}

#endif

int8_t btdrv_reg_op_txpwr_idx_to_rssidbm(uint8_t txpwr_idx)
{
    if(txpwr_idx > BT_MAX_TX_PWR_IDX)
    {
        txpwr_idx = BT_MAX_TX_PWR_IDX;
    }

    return btdrv_ble_txpwr_conv_tbl[txpwr_idx];
}
extern struct btdrv_customer_rf_config_t btdrv_rf_customer_config;
int16_t bt_drv_get_bt_tx_power_in_dbm(uint8_t idx)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;
    int16_t txpwr_in_dbm = 0;
    switch(idx)
    {
        case TX_PWR_IDX_0:
            txpwr_in_dbm = cfg.bt_tx_idx0_pwr;
            break;
        case TX_PWR_IDX_1:
            txpwr_in_dbm = cfg.bt_tx_idx1_pwr;
            break;
        case TX_PWR_IDX_2:
            txpwr_in_dbm = cfg.bt_tx_idx2_pwr;
            break;
        case TX_PWR_IDX_3:
            txpwr_in_dbm = cfg.bt_tx_idx3_pwr;
            break;
        case TX_PWR_IDX_4:
            txpwr_in_dbm = cfg.bt_tx_idx4_pwr;
            break;
        case TX_PWR_IDX_5:
            txpwr_in_dbm = cfg.bt_tx_idx5_pwr;
            break;
        case TX_PWR_IDX_6:
            txpwr_in_dbm = cfg.bt_tx_idx6_pwr;
            break;
        case TX_PWR_IDX_7:
            txpwr_in_dbm = cfg.bt_tx_idx7_pwr;
            break;
        default:
            BT_DRV_TRACE(0,"%s, please write correct tx idx", __func__);
            break;
    }
    return txpwr_in_dbm;
}

int16_t bt_drv_get_ble_tx_power_in_dbm(uint8_t idx)
{
    struct btdrv_customer_rf_config_t cfg = btdrv_rf_customer_config;
    int16_t txpwr_in_dbm = 0;
    switch(idx)
    {
        case TX_PWR_IDX_0:
            txpwr_in_dbm = cfg.le_tx_idx0_pwr;
            break;
        case TX_PWR_IDX_1:
            txpwr_in_dbm = cfg.le_tx_idx1_pwr;
            break;
        case TX_PWR_IDX_2:
            txpwr_in_dbm = cfg.le_tx_idx2_pwr;
            break;
        case TX_PWR_IDX_3:
            txpwr_in_dbm = cfg.le_tx_idx3_pwr;
            break;
        case TX_PWR_IDX_4:
            txpwr_in_dbm = cfg.le_tx_idx4_pwr;
            break;
        case TX_PWR_IDX_5:
            txpwr_in_dbm = cfg.le_tx_idx5_pwr;
            break;
        case TX_PWR_IDX_6:
            txpwr_in_dbm = cfg.le_tx_idx6_pwr;
            break;
        case TX_PWR_IDX_7:
            txpwr_in_dbm = cfg.le_tx_idx7_pwr;
            break;
        default:
            BT_DRV_TRACE(0,"%s, please write correct tx idx", __func__);
            break;
    }
    return txpwr_in_dbm;
}


int8_t bt_drv_reg_op_get_bt_tx_pwr_dbm(uint16_t conhdl)
{
    int8_t tx_pwr_dbm = -127;
    uint32_t acl_evt_ptr = 0;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    uint8_t link_id = btdrv_conhdl_to_linkid(conhdl);
    uint8_t txpwr_idx = 1;

    if(btc_symbol_addr.ld_acl_env_addr && (link_id !=HCI_LINK_INDEX_INVALID))
    {
        acl_evt_ptr = BTDIGITAL_REG(btc_symbol_addr.ld_acl_env_addr + link_id*4);
    }

    if(acl_evt_ptr != 0)
    {
        txpwr_idx = *(uint8_t *)(acl_evt_ptr + btc_symbol_offset.off_cti_in_laet_ld_val);
    }

    if(txpwr_idx > BT_MAX_TX_PWR_IDX)
    {
        txpwr_idx = BT_MAX_TX_PWR_IDX;
    }

    tx_pwr_dbm = bt_drv_get_bt_tx_power_in_dbm(txpwr_idx);

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

    return tx_pwr_dbm;
}

int8_t bt_drv_reg_op_get_ble_tx_pwr_dbm(uint16_t ble_conhdl)
{
    int8_t tx_pwr_dbm = -127;
    uint32_t lld_con_evt_addr = 0;

    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    uint8_t txpwr_idx = 1;

    if(btc_symbol_addr.lld_con_env_addr)
    {
        lld_con_evt_addr = BTDIGITAL_REG(btc_symbol_addr.lld_con_env_addr + ble_conhdl*4);
    }

    if(lld_con_evt_addr != 0)
    {
        txpwr_idx = *(uint8_t *)(lld_con_evt_addr + btc_symbol_offset.off_tpl_in_lcet_lld_val);
    }

    if(txpwr_idx > BLE_MAX_TX_PWR_IDX)
    {
        txpwr_idx = BLE_MAX_TX_PWR_IDX;
    }

    tx_pwr_dbm = bt_drv_get_ble_tx_power_in_dbm(txpwr_idx);

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

    return tx_pwr_dbm;
}

void bt_drv_reg_op_ble_rx_gain_thr_tbl_set(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_ths_tbl_le_addr)
    {
        int sRet = 0;
        sRet = memcpy_s((uint8_t *)btc_symbol_addr.rf_rx_gain_ths_tbl_le_addr,
                            sizeof(btdrv_rxgain_ths_tbl_le),
                            btdrv_rxgain_ths_tbl_le,
                            sizeof(btdrv_rxgain_ths_tbl_le));
        if (sRet)
        {
            TRACE(1, "%s line:%d sRet:%d", __func__, __LINE__, sRet);
        }
    }

    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_ble_rx_gain_thr_tbl_2m_set(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_ths_tbl_le_2m_addr)
    {
        int sRet = 0;
        sRet = memcpy_s((uint8_t *)btc_symbol_addr.rf_rx_gain_ths_tbl_le_2m_addr,
                            sizeof(btdrv_rxgain_ths_tbl_le_2m),
                            btdrv_rxgain_ths_tbl_le_2m,
                            sizeof(btdrv_rxgain_ths_tbl_le_2m));
        if (sRet)
        {
            TRACE(1, "%s line:%d sRet:%d", __func__, __LINE__, sRet);
        }
    }

    BT_DRV_REG_OP_CLK_DIB();
}

void bt_drv_reg_op_ecc_rx_gain_thr_tbl_set(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.rf_rx_gain_ths_tbl_ecc_addr)
    {
        int sRet = 0;
        sRet = memcpy_s((uint8_t *)btc_symbol_addr.rf_rx_gain_ths_tbl_ecc_addr,
                            sizeof(btdrv_rxgain_ths_tbl_ecc),
                            btdrv_rxgain_ths_tbl_ecc,
                            sizeof(btdrv_rxgain_ths_tbl_ecc));
        if (sRet)
        {
            TRACE(1, "%s line:%d sRet:%d", __func__, __LINE__, sRet);
        }
    }

    BT_DRV_REG_OP_CLK_DIB();
}

void btdrv_reg_op_bts_to_bt_time(uint32_t bts, uint32_t* p_hs, uint16_t* p_hus)
{
    BT_DRV_REG_OP_CLK_ENB();
    /// Integer part of the time (in half-slot)
    uint32_t last_hs = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_0_val);
    static uint32_t record_last_hs = 0;
    /// Fractional part of the time (in half-us) (range: 0-624)
    uint16_t last_hus = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_1_val);
    static uint16_t record_last_hus = 0;
    /// Bluetooth timestamp value (in us) 32 bits counter
    uint32_t last_bts = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_lust_in_ret_rwip_val);
    static uint32_t record_last_bts = 0;
    /// the times that record bt time
    uint8_t record_time = 0;
    static bool bt_time_recorded = false;
    uint8_t i=0;
    static uint32_t bt2bts_systick;

    uint32_t current_systick = hal_sys_timer_get();

    if (__TICKS_TO_MS(current_systick - bt2bts_systick) > 15 * 60000)
    {
        bt_time_recorded = false;
    }
    else if (last_bts - record_last_bts > 15 * 60000)
    {
        bt_time_recorded = false;
    }

    if (false == bt_time_recorded)
    {
        record_last_hs = last_hs;
        record_last_hus = last_hus;
        record_last_bts = last_bts;
        for (i=0; i<100; i++)
        {
            last_hs = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_0_val);
            last_hus = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_1_val);
            last_bts = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_lust_in_ret_rwip_val);

            if ((record_last_hs == last_hs) &&
                (record_last_hus == last_hus) &&
                (record_last_bts == last_bts))
            {
                record_time++;
                if (record_time >= 3)
                {
                    bt_time_recorded = true;
                    break;
                }
            }
            else
            {
                record_last_hs = last_hs;
                record_last_hus = last_hus;
                record_last_bts = last_bts;
                last_hs = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_0_val);
                last_hus = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_1_val);
                last_bts = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_lust_in_ret_rwip_val);
                record_time = 0;
            }
        }
        ASSERT(i<100, "%s i %d record %d", __func__, i, record_time);
    }

    // compute time in half microseconds between last sampled time and BT time provided in parameters
    int32_t clk_diff_hus = CLK_DIFF(record_last_hs, last_hs) * HALF_SLOT_SIZE;
    clk_diff_hus        += (int32_t)last_hus - (int32_t)record_last_hus;
    if (last_bts == (record_last_bts + (clk_diff_hus >> 1)))
    {
        record_last_hs = last_hs;
        record_last_hus = last_hus;
        record_last_bts = last_bts;
    }

    clk_diff_hus = 0;
    int32_t clk_diff_us = (int32_t) (bts - record_last_bts);

    //*p_hus = HALF_SLOT_SIZE - last_hus - 1;
    *p_hus = record_last_hus;
    *p_hs  = record_last_hs;

    // check if clock difference is positive or negative
    if(clk_diff_us > 0)
    {
        clk_diff_hus = (clk_diff_us << 1);
        *p_hus += CO_MOD(clk_diff_hus, HALF_SLOT_SIZE);
        *p_hs  += (clk_diff_hus / HALF_SLOT_SIZE);

        if(*p_hus >= HALF_SLOT_SIZE)
        {
            *p_hus -= HALF_SLOT_SIZE;
            *p_hs  += 1;
        }
        *p_hus = HALF_SLOT_SIZE - *p_hus - 1;
    }
    else
    {
        uint32_t diff_hus;
        clk_diff_hus = (record_last_bts - bts) << 1;
        diff_hus = CO_MOD(clk_diff_hus, HALF_SLOT_SIZE);

        if(*p_hus < diff_hus)
        {
            *p_hus += HALF_SLOT_SIZE;
            *p_hs  -= 1;
        }

        *p_hus -= diff_hus;
        *p_hus = HALF_SLOT_SIZE - *p_hus - 1;
        *p_hs  -= (clk_diff_hus / HALF_SLOT_SIZE);
    }

    // wrap clock
    *p_hs = (*p_hs & RWIP_MAX_CLOCK_TIME);

    BT_DRV_REG_OP_CLK_DIB();
}

uint32_t btdrv_reg_op_bt_time_to_bts(uint32_t hs, uint16_t hus)
{
    uint32_t bts;

    BT_DRV_REG_OP_CLK_ENB();
    /// Integer part of the time (in half-slot)
    uint32_t last_hs = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_0_val);
    static uint32_t record_last_hs = 0;
    /// Fractional part of the time (in half-us) (range: 0-624)
    uint16_t last_hus = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_1_val);
    static uint16_t record_last_hus = 0;
    /// Bluetooth timestamp value (in us) 32 bits counter
    uint32_t last_bts = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_lust_in_ret_rwip_val);
    static uint32_t record_last_bts = 0;
    /// the times that record bt time
    uint8_t record_time = 0;
    static bool bt_time_recorded = false;
    uint8_t i=0;
    static uint32_t systick;

    uint32_t current_systick = hal_sys_timer_get();

    if (__TICKS_TO_MS(current_systick - systick) > 15 * 60000)
    {
        bt_time_recorded = false;
    }
    else if (CLK_DIFF(record_last_hs, hs) > 3 * 15 * 60000)
    {
        bt_time_recorded = false;
    }

    if (false == bt_time_recorded)
    {
        record_last_hs = last_hs;
        record_last_hus = last_hus;
        record_last_bts = last_bts;
        for (i=0; i<150; i++)
        {
            last_hs = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_0_val);
            last_hus = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_1_val);
            last_bts = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_lust_in_ret_rwip_val);

            if ((record_last_hs == last_hs) &&
                (record_last_hus == last_hus) &&
                (record_last_bts == last_bts))
            {
                record_time++;
                if (record_time >= 2)
                {
                    bt_time_recorded = true;
                    break;
                }
            }
            else
            {
                record_last_hs = last_hs;
                record_last_hus = last_hus;
                record_last_bts = last_bts;
                last_hs = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_0_val);
                last_hus = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_h_in_ret_rwip_1_val);
                last_bts = *(volatile uint32_t *)(btc_symbol_addr.rwip_env_addr + btc_symbol_offset.off_lust_in_ret_rwip_val);
                record_time = 0;
            }
        }
        ASSERT(i<150, "%s i %d record %d", __func__, i, record_time);
    }

    // compute time in half microseconds between last sampled time and BT time provided in parameters
    int32_t clk_diff_hus = CLK_DIFF(record_last_hs, last_hs) * HALF_SLOT_SIZE;
    clk_diff_hus        += (int32_t)last_hus - (int32_t)record_last_hus;
    if (last_bts == (record_last_bts + (clk_diff_hus >> 1)))
    {
        record_last_hs = last_hs;
        record_last_hus = last_hus;
        record_last_bts = last_bts;
        systick = current_systick;
    }

    // compute time in half microseconds between last record sampled time and BT time provided in parameters
    clk_diff_hus = CLK_DIFF(record_last_hs, hs) * HALF_SLOT_SIZE;
    clk_diff_hus        += (int32_t)hus - (int32_t)record_last_hus;

    bts = record_last_bts + (clk_diff_hus >> 1);

    BT_DRV_REG_OP_CLK_DIB();

    // compute BTS time in microseconds
    return bts;
}

void bt_drv_reg_op_le_rf_reg_txpwr_set(uint16_t rf_reg, uint16_t val)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    bt_drv_ble_rf_reg_txpwr_set(rf_reg, val);
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

int32_t bt_drv_reg_op_get_clkoffset(uint16_t linkid)
{
    uint32_t clkoff = 0;
    uint32_t acl_evt_ptr = 0x0;
    int32_t offset;
    uint32_t local_offset;

    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ld_acl_env_addr)
    {
        acl_evt_ptr = *(uint32_t *)(btc_symbol_addr.ld_acl_env_addr+linkid*4);
    }

    if (acl_evt_ptr != 0)
    {
        //[last_sync_clk_off]=0xa8
        clkoff = *(uint32_t *)(acl_evt_ptr + btc_symbol_offset.off_lsco_in_laet_ld_val);
    }
    else
    {
        BT_DRV_TRACE(1,"BT_REG_OP:ERROR LINK ID FOR RD clkoff %x", linkid);
    }

    BT_DRV_REG_OP_CLK_DIB();
    local_offset = clkoff & 0x0fffffff;
    offset = local_offset;
    offset = (offset << 4)>>4;
   return offset;
}

void btdrv_regop_dump_btpcm_reg(void)
{
    BT_DRV_REG_OP_CLK_ENB();
    BT_DRV_TRACE(2,"btpcm reg = %x,%x\n",BTDIGITAL_REG(BT_BES_PCMCNTL_ADDR),BTDIGITAL_REG(BT_PCMPHYSCNTL1_ADDR));
    BT_DRV_REG_OP_CLK_DIB();
}

uint32_t btdrv_reg_op_cig_anchor_timestamp(uint8_t link_id)
{
    uint32_t cis_addr = 0;
    uint32_t anchor_hs = 0, cig_timestamp = 0, cig_addr = 0;
    uint16_t anchor_hus = 0, iso_interval = 0;
    uint8_t cig_hdl;

    if(btc_symbol_addr.lld_cis_env_addr && btc_symbol_addr.lld_cig_env_addr && (link_id < BLE_ACTIVITY_MAX))
    {
        BT_DRV_REG_OP_ENTER();
        BT_DRV_REG_OP_CLK_ENB();

        cis_addr = *(uint32_t *)(btc_symbol_addr.lld_cis_env_addr + link_id * 4);

        if(cis_addr)
        {
            cig_hdl = *(uint8_t *)(cis_addr + btc_symbol_offset.off_gh_in_lce_lld_val);

            cig_addr = *(uint32_t *)(btc_symbol_addr.lld_cig_env_addr + cig_hdl * 4);

            if(cig_addr)
            {
                anchor_hs = *(uint32_t *)(cig_addr + btc_symbol_offset.off_ah_in_lce_lld_0_val);
                anchor_hus = *(uint16_t *)(cig_addr + btc_symbol_offset.off_ah_in_lce_lld_1_val);
                iso_interval = *(uint16_t *)(cig_addr + btc_symbol_offset.off_ii_in_lce_lld_val);
            }
        }
        if (anchor_hs < btdrv_reg_op_syn_get_curr_ticks())
        {
            anchor_hs += iso_interval;
        }
        BT_DRV_REG_OP_CLK_DIB();
        BT_DRV_REG_OP_EXIT();
    }

    if(cig_addr)
    {
        cig_timestamp = btdrv_reg_op_bt_time_to_bts(anchor_hs, anchor_hus);
    }

    BT_DRV_TRACE(0,"BT_REG_OP:link %d,cis_cig_addr:0x%x,0x%x timestamp:%u\n",link_id, cis_addr, cig_addr, cig_timestamp);
    return cig_timestamp;
}

//todo
uint32_t btdrv_reg_op_big_anchor_timestamp(uint8_t link_id)
{
    uint32_t bis_addr = 0;
    uint32_t anchor_hs = 0, big_timestamp = 0, big_addr = 0;
    uint16_t anchor_hus = 0, iso_interval = 0;
    uint8_t big_hdl;

    if(btc_symbol_addr.lld_bis_env_addr && btc_symbol_addr.lld_big_env_addr && (link_id < BLE_ACTIVITY_MAX))
    {
        BT_DRV_REG_OP_ENTER();
        BT_DRV_REG_OP_CLK_ENB();

        bis_addr = *(uint32_t *)(btc_symbol_addr.lld_bis_env_addr + link_id * 4);

        if(bis_addr)
        {
            big_hdl = *(uint8_t *)(bis_addr + btc_symbol_offset.off_gh_in_lbe_lld_val);

            big_addr = *(uint32_t *)(btc_symbol_addr.lld_big_env_addr + big_hdl * 4);

            if(big_addr)
            {
                anchor_hs = *(uint32_t *)(big_addr + btc_symbol_offset.off_ah_in_lbe_lld_0_val);
                anchor_hus = *(uint16_t *)(big_addr + btc_symbol_offset.off_ah_in_lbe_lld_1_val);
                iso_interval = *(uint16_t *)(big_addr + btc_symbol_offset.off_ii_in_lbe_lld_val);
            }
        }
        if (anchor_hs < btdrv_reg_op_syn_get_curr_ticks())
        {
            anchor_hs += iso_interval;
        }
        BT_DRV_REG_OP_CLK_DIB();
        BT_DRV_REG_OP_EXIT();
    }

    if(big_addr)
    {
        big_timestamp = btdrv_reg_op_bt_time_to_bts(anchor_hs, anchor_hus);
    }

    BT_DRV_TRACE(0,"BT_REG_OP:link %d,cis_cig_addr:0x%x,0x%x timestamp:%u\n",link_id, bis_addr, big_addr, big_timestamp);
    return big_timestamp;
}

void bt_drv_reg_op_low_txpwr(uint8_t enable, uint8_t factor, uint8_t bt_or_ble, uint8_t link_id)
{
    BT_DRV_TRACE(3,"BT_REG_OP:low txpwr: %u %u ,link_id:%u", enable, bt_or_ble,link_id);

    struct hci_dbg_set_txpwr_mode_cmd hci_param;

    hci_param.enable = enable;
    hci_param.factor = factor;
    hci_param.bt_or_ble = bt_or_ble;
    hci_param.link_id = link_id;

    btdrv_send_hci_cmd_bystack(HCI_DBG_SET_TXPWR_MODE_CMD_OPCODE, (uint8_t *)&hci_param, sizeof(struct hci_dbg_set_txpwr_mode_cmd));

}

void bt_drv_reg_op_get_pkt_ts_rssi(uint16_t connhdl, CLKN_SER_NUM_T* buf)
{
}

bool bt_drv_reg_op_read_fa_rssi_in_dbm(rx_agc_t* rx_val)
{
    bool ret = false;
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.ecc_rx_monitor_addr && rx_val != NULL)
    {
        *rx_val = *(rx_agc_t*)btc_symbol_addr.ecc_rx_monitor_addr;
        ret = true;
    }
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
    return ret;
}

uint8_t bt_drv_reg_op_get_max_acl_nb(void)
{
    return MAX_NB_ACTIVE_ACL;
}

void bt_drv_reg_op_sel_btc_intersys(bool sel_sys_flag)
{
    /*
    * NO need for clock gating protection,
    * because this function can only be called before HCI reset
    */
    if(btc_symbol_addr.sens2bt_en_addr)
    {
        *(volatile uint8_t *)(btc_symbol_addr.sens2bt_en_addr) = sel_sys_flag;
    }
}

#ifdef __NEW_SWAGC_MODE__
void btdrv_regop_rx_gain_ths_3m_init(void)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.rf_rx_gain_ths_tbl_3m_addr)
    {
        memcpy((int8_t *)btc_symbol_addr.rf_rx_gain_ths_tbl_3m_addr, btdrv_rxgain_gain_ths_3m, 30);
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

uint8_t bt_drv_reg_op_read_bt_3m_rxgain(void)
{
    uint8_t rx_monitor_3m_rxgain = 0xff;
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.rx_monitor_3m_rxgain_addr != 0)
    {
        rx_monitor_3m_rxgain = *(uint8_t *)(btc_symbol_addr.rx_monitor_3m_rxgain_addr);
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();

    return rx_monitor_3m_rxgain;
}
#endif

uint8_t bt_drv_reg_op_get_slot_num_by_type(uint8_t type)
{
    uint8_t slot_number = 0;
    //only for EDR en
    switch(type)
    {
        case ID_NUL_TYPE:
        case POLL_TYPE:
        case FHS_TYPE:
        case DM1_TYPE:
        case DH1_2_TYPE:
        case HV1_TYPE:
        case EV3_2_TYPE:
        case DH1_3_TYPE:
        case EV3_3_TYPE:
        case AUX1_TYPE:
            slot_number = 1;
        break;
        case EV5_2_TYPE:
        case EV5_3_TYPE:
        case DH3_2_TYPE:
        case DH3_3_TYPE:
            slot_number = 3;
        break;
        case DH5_2_TYPE:
        case DH5_3_TYPE:
            slot_number = 5;
        default:
        break;
    }
    return slot_number;
}

void bt_drv_reg_op_dump_rx_record(void)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    if(btc_symbol_addr.rx_record_addr)
    {
        struct ld_rx_status_record * rx_status_ptr = (struct ld_rx_status_record *)btc_symbol_addr.rx_record_addr;
        uint32_t current_clk = btdrv_reg_op_syn_get_curr_ticks();
        BT_DRV_TRACE(2, "%s, Current CLK=0x%x",__func__, current_clk);
        for(uint8_t i=0; i < RX_RECORD_NUMBER; i++)
        {
            if (rx_status_ptr[i].link_id < MAX_NB_ACTIVE_ACL)
            {
                uint32_t clk_offset = bt_drv_reg_op_get_clkoffset(rx_status_ptr[i].link_id);
                uint32_t refs_clk = CLK_ADD_2(rx_status_ptr[i].clock, clk_offset);
                if(((rx_status_ptr[i].rxstat) & EM_BT_RXSYNCERR_BIT) == 0)
                {
                    uint8_t slot_nb = bt_drv_reg_op_get_slot_num_by_type(rx_status_ptr[i].type);
                    refs_clk = CLK_SUB(refs_clk, 2*slot_nb);
                }

                BT_DRV_TRACE(9,"id=%d,clkn=0x%x,refs=0x%x,chanl=%d,snr=%d,gain=%d,sta=0x%0x,type=%x,fa=%d",
                    rx_status_ptr[i].link_id,
                    rx_status_ptr[i].clock,
                    refs_clk,
                    rx_status_ptr[i].rxchannel,
                    rx_status_ptr[i].snr,
                    rx_status_ptr[i].rx_gain,
                    rx_status_ptr[i].rxstat,
                    rx_status_ptr[i].type,
                    rx_status_ptr[i].fa_ok);
            }
        }
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

void btdrv_reg_op_config_coex_mode(uint8_t mode)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    bt_swagc_rx_bt_bt_wifi_coex_setf(mode);

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

void bt_drv_reg_op_set_page_device_support_le_audio(bool support)
{
#ifdef __BT_RAMRUN_NEW__
    BT_DRV_REG_OP_CLK_ENB();

    if (btc_symbol_addr.master_con_support_le_audio_addr)
    {
        BT_DRV_TRACE(0,"%s,en=%d", __func__, support);
        *(volatile uint8_t *)(btc_symbol_addr.master_con_support_le_audio_addr) = support;
    }

    BT_DRV_REG_OP_CLK_DIB();
#endif
}

void bt_drv_reg_op_cfg_coex_param(uint16_t con_hdl, uint8_t tdd)
{
#ifdef BT_COEX_SUPPORT
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();

    uint8_t idx = btdrv_conhdl_to_linkid(con_hdl);
    if (!btdrv_is_link_index_valid(idx))
    {
        bt_intersys_oper_btcore(WAKEUP_BT_USER_DRV, MSG_COEX_PARAM_RESTORE);
    }
    else
    {
        if (btc_symbol_addr.coex_cfg_addr)
        {
            BT_DRIVER_PUT_U8_REG_VAL(btc_symbol_addr.coex_cfg_addr + btc_symbol_offset.off_sli_in_hdcc_hci, idx);
            BT_DRIVER_PUT_U8_REG_VAL(btc_symbol_addr.coex_cfg_addr + btc_symbol_offset.off_te_in_hdcc_hci, tdd);
            bt_intersys_oper_btcore(WAKEUP_BT_USER_DRV, MSG_COEX_PARAM_SET);
        }
    }

    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
    BT_DRV_TRACE(0, "BT:cfg coex, hdl:%d tdd:%d", con_hdl, tdd);
#endif /* BT_COEX_SUPPORT */
}

void bt_drv_reg_op_set_dhkey_calc_mode(uint8_t calc_by_host)
{
    BT_DRV_REG_OP_ENTER();
    BT_DRV_REG_OP_CLK_ENB();
    if(btc_symbol_addr.dbg_bt_common_setting_t2_addr)
    {
        *(volatile uint8_t *)(btc_symbol_addr.dbg_bt_common_setting_t2_addr + btc_symbol_offset.off_dcm_in_dbcst_dbg_val) = calc_by_host;
        BT_DRV_TRACE(1,"%s mode %d", __func__, calc_by_host);
    }
    BT_DRV_REG_OP_CLK_DIB();
    BT_DRV_REG_OP_EXIT();
}

void bt_drv_reg_op_init(void)
{
    BT_DRV_TRACE(1,"%s", __func__);

    uint32_t btc_version = bt_drv_get_btc_sw_version();
    if (btc_version < MCU_WAKEUP_BT_V2_VERSION)
    {
        ASSERT(0, "Please merge MCU_WAKEUP_BT_V2 code from AOS BSP");
    }

    bt_drv_reg_op_ble_rx_gain_thr_tbl_set();

    bt_drv_reg_op_ble_rx_gain_thr_tbl_2m_set();

    bt_drv_reg_op_ecc_rx_gain_thr_tbl_set();

    bt_drv_reg_op_init_rssi_setting();

#ifdef __NEW_SWAGC_MODE__
    btdrv_regop_rx_gain_ths_3m_init();
#endif

#ifdef PCM_PRIVATE_DATA_FLAG
    bt_drv_reg_op_sco_pri_data_init();
#endif

#ifdef __SW_TRIG__
    btdrv_reg_op_play_trig_mode_set(1);
#endif
}
