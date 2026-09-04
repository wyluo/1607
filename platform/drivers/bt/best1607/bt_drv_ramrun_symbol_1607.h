
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD                                             0X11A
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD                                           0X102
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD                                             0X124
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD                                           0XEC
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD                                             0XFE
// ld_acl_env_tag/allowed_edr_packet_types
#define OFF_AEPT_IN_LAET_LD                                           0X11C
// bt_util_buf_env_tag/acl_rx_free
#define OFF_ARF_IN_BUBET_BT                                           0X14
// bt_util_buf_env_tag/acl_tx_free
#define OFF_ATF_IN_BUBET_BT                                           0X28
// ble_util_buf_env_tag/acl_tx_free
#define OFF_ATF_IN_BUBET_BLE                                          0X28
// dbg_bt_sche_setting_cmd/music_playing_link
#define OFF_MPL_IN_DBSSC_DBG                                          0XA
// dbg_bt_sche_setting_cmd/acl_slot_in_ibrt_mode
#define OFF_ASIIM_IN_DBSSC_DBG                                        0XC
// dbg_bt_sche_setting_cmd/acl_interv_in_ibrt_normal_mode
#define OFF_AIIINM_IN_DBSSC_DBG                                       0X2
// dbg_bt_common_setting_cmd/trace_level
#define OFF_TL_IN_DBCSC_DBG                                           0X8
// dbg_bt_common_setting_cmd/pscan_gap_slot_in_a2dp
#define OFF_PGSIA_IN_DBCSC_DBG_0                                      0X24
// dbg_bt_common_setting_cmd/page_gap_slot_in_a2dp
#define OFF_PGSIA_IN_DBCSC_DBG_1                                      0X25
// ld_bes_bt_env_tag/tws_device_env/link_id
#define OFF_LI_IN_LBBET_LD                                            0X12
// dbg_bt_ibrt_setting_cmd/accept_remote_enter_sniff
#define OFF_ARES_IN_DBISC_DBG                                         0XF
// dbg_bt_ibrt_setting_cmd/ibrt_second_sco_decision
#define OFF_ISSD_IN_DBISC_DBG                                         0XE
// lc_sco_env_tag/p_link_params/link_id
#define OFF_LI_IN_LSET_LC                                             0X1E
// lc_sco_nego_params_tag/air_params_received/t_esco
#define OFF_TE_IN_LSNPT_LC                                            0X45
// lc_sco_nego_params_tag/air_params_received/m2s_pkt_type
#define OFF_MPT_IN_LSNPT_LC                                           0X47
// lc_sco_nego_params_tag/air_params_received/air_mode
#define OFF_AM_IN_LSNPT_LC                                            0X4E
// dbg_bt_hw_feat_setting_cmd/bt_sync_swagc_en
#define OFF_BSSE_IN_DBHFSC_DBG                                        0XF
// dbg_bt_hw_feat_setting_cmd/le_sync_swagc_en
#define OFF_LSSE_IN_DBHFSC_DBG                                        0X10
// rwip_env_tag/lp_clk
#define OFF_LC_IN_RET_RWIP                                            0X39C
// rwip_env_tag/last_bt_samp_time/hs
#define OFF_H_IN_RET_RWIP_0                                           0X28
// rwip_env_tag/last_bt_samp_time/hus
#define OFF_H_IN_RET_RWIP_1                                           0X2C
// rwip_env_tag/last_us_samp_time
#define OFF_LUST_IN_RET_RWIP                                          0X34
// lld_cis_env/grp_hdl
#define OFF_GH_IN_LCE_LLD                                             0X1A
// lld_cig_env/anchor/hs
#define OFF_H_IN_LCE_LLD_0                                            0X64
// lld_cig_env/anchor/hus
#define OFF_H_IN_LCE_LLD_1                                            0X68
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD                                             0XA6
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD                                             0X24
// lld_big_env/anchor/hs
#define OFF_H_IN_LBE_LLD_0                                            0XD8
// lld_big_env/anchor/hus
#define OFF_H_IN_LBE_LLD_1                                            0XDC
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD                                             0X110
// dbg_bt_common_setting_t2/bt_master_sleep_en
#define OFF_BMSE_IN_DBCST_DBG                                         0X27
// dbg_bt_common_setting_t2/bt_master_tx_silence_en
#define OFF_BMTSE_IN_DBCST_DBG                                        0X28
// dbg_bt_common_setting_t2/tws_sleep_dura_dec
#define OFF_TSDD_IN_DBCST_DBG                                         0X32
// dbg_bt_common_setting_t2/normal_sleep_dura_inc
#define OFF_NSDI_IN_DBCST_DBG                                         0X33
// dbg_bt_common_setting_t2/ull_cig_enable
#define OFF_UCE_IN_DBCST_DBG                                          0X2D
// dbg_bt_common_setting_t2/esco_reject_6slots_enable
#define OFF_ER6E_IN_DBCST_DBG                                         0X77
// ld_acl_env_tag/cur_txpwr_idx
#define OFF_CTI_IN_LAET_LD                                            0X1C0
// rwip_rf_api/ble_txpwr_max
#define OFF_BTM_IN_RRA_RWIP                                           0X66
// lld_con_env/next_ts
#define OFF_NT_IN_LCE_LLD                                             0XFC
// lld_con_env/interval
#define OFF_I_IN_LCE_LLD                                              0X124
// lld_con_env/evt_cnt
#define OFF_EC_IN_LCE_LLD                                             0X136
// lld_con_env/evt_inc
#define OFF_EI_IN_LCE_LLD                                             0X138
// lld_con_env_tag/tx_pwr_lvl
#define OFF_TPL_IN_LCET_LLD                                           0X15D
// lc_env/link/Role
#define OFF_R_IN_LE_LC                                                0X3A
// dbg_bt_common_setting_t2/en_sec_con_base_on_le_aud_sup
#define OFF_ESCBOLAS_IN_DBCST_DBG                                     0X24
// hci_dbg_set_sw_rssi/sw_rssi_en
#define OFF_SRE_IN_HDSSR_HCI                                          0X0
// hci_dbg_set_sw_rssi/link_agc_thd_mobile
#define OFF_LATM_IN_HDSSR_HCI                                         0X4
// hci_dbg_set_sw_rssi/link_agc_thd_mobile_time
#define OFF_LATMT_IN_HDSSR_HCI                                        0X8
// hci_dbg_set_sw_rssi/link_agc_thd_tws
#define OFF_LATT_IN_HDSSR_HCI                                         0XC
// hci_dbg_set_sw_rssi/link_agc_thd_tws_time
#define OFF_LATTT_IN_HDSSR_HCI                                        0X10
// hci_dbg_set_sw_rssi/rssi_mobile_step
#define OFF_RMS_IN_HDSSR_HCI                                          0X14
// hci_dbg_set_sw_rssi/rssi_tws_step
#define OFF_RTS_IN_HDSSR_HCI                                          0X15
// hci_dbg_set_sw_rssi/rssi_min_value_mobile
#define OFF_RMVM_IN_HDSSR_HCI                                         0X16
// hci_dbg_set_sw_rssi/rssi_min_value_tws
#define OFF_RMVT_IN_HDSSR_HCI                                         0X17
// hci_dbg_set_sw_rssi/ble_sw_rssi_en
#define OFF_BSRE_IN_HDSSR_HCI                                         0X18
// hci_dbg_set_sw_rssi/ble_link_agc_thd
#define OFF_BLAT_IN_HDSSR_HCI                                         0X1C
// hci_dbg_set_sw_rssi/ble_link_agc_thd_time
#define OFF_BLATT_IN_HDSSR_HCI                                        0X20
// hci_dbg_set_sw_rssi/ble_rssi_step
#define OFF_BRS_IN_HDSSR_HCI                                          0X24
// hci_dbg_set_sw_rssi/ble_rssidbm_min_value
#define OFF_BRMV_IN_HDSSR_HCI                                         0X25
// hci_dbg_set_sw_rssi/bt_no_sync_en
#define OFF_BNSE_IN_HDSSR_HCI_0                                       0X26
// hci_dbg_set_sw_rssi/bt_link_no_snyc_thd
#define OFF_BLNST_IN_HDSSR_HCI_0                                      0X28
// hci_dbg_set_sw_rssi/bt_link_no_sync_rssi
#define OFF_BLNSR_IN_HDSSR_HCI_0                                      0X27
// hci_dbg_set_sw_rssi/bt_link_no_sync_timeout
#define OFF_BLNST_IN_HDSSR_HCI_1                                      0X2A
// hci_dbg_set_sw_rssi/ble_no_sync_en
#define OFF_BNSE_IN_HDSSR_HCI_1                                       0X2C
// hci_dbg_set_sw_rssi/ble_link_no_sync_rssi
#define OFF_BLNSR_IN_HDSSR_HCI_1                                      0X2D
// dbg_bt_common_setting_t2/twp_a2dp_heavy_enable
#define OFF_TAHE_IN_DBCST_DBG                                         0X1F
// dbg_bt_common_setting_t2/twp_enable
#define OFF_TE_IN_DBCST_DBG                                           0X1E
// dbg_bt_common_setting_t2/le_3rd_link_rob_en
#define OFF_L3LRE_IN_DBCST_DBG                                        0X36
// dbg_bt_common_setting_t2/ble_frame_space_min
#define OFF_BFSM_IN_DBCST_DBG                                         0X49
// llc_env/rem_ver/compid
#define OFF_C_IN_LE_LLC                                               0X7E
// dbg_bt_sche_setting_coex_cis/acl_interv_in_cis_mode
#define OFF_AIICM_IN_DBSSCC_DBG                                       0X4
// dbg_bt_sche_setting_coex_bis/acl_interv_in_bis_mode
#define OFF_AIIBM_IN_DBSSCB_DBG                                       0X4
// ld_acl_env_tag/rssi_avg_cnt_thr
#define OFF_RACT_IN_LAET_LD                                           0X1BC
// ld_acl_env_tag/he_tx_pwr_ctrl_en
#define OFF_HTPCE_IN_LAET_LD                                          0X1BD
// ld_acl_env_tag/fake_txpwr_idx
#define OFF_FTI_IN_LAET_LD                                            0X1BF
// ld_acl_env_tag/he_tx_pwr_ctrl_high_thr
#define OFF_HTPCHT_IN_LAET_LD                                         0X1C1
// ld_acl_env_tag/he_tx_pwr_ctrl_low_thr
#define OFF_HTPCLT_IN_LAET_LD                                         0X1C2
// dbg_bt_common_setting_t2/one_musiclink_gap
#define OFF_OMG_IN_DBCST_DBG                                          0X5C
// dbg_bt_common_setting_t2/page_no_prio_inc
#define OFF_PNPI_IN_DBCST_DBG_0                                       0X11
// dbg_bt_common_setting_t2/esco_ble_coex_data_ctrl_enable
#define OFF_EBCDCE_IN_DBCST_DBG                                       0X67
// dbg_bt_common_setting_t2/le_max_tx_len_1m
#define OFF_LMTL1_IN_DBCST_DBG                                        0X68
// dbg_bt_common_setting_t2/le_max_tx_len_2m
#define OFF_LMTL2_IN_DBCST_DBG                                        0X69
// dbg_bt_common_setting_t2/fsu_ble_pll_lock_en
#define OFF_FBPLE_IN_DBCST_DBG                                        0X78
// dbg_bt_common_setting_t2/tws_le_link_fs
#define OFF_TLLF_IN_DBCST_DBG                                         0X7A
// dbg_bt_common_setting_t2/check_host_iso_packet_late
#define OFF_CHIPL_IN_DBCST_DBG                                        0X29
// dbg_bt_common_setting_t2/iso_intv_min
#define OFF_IIM_IN_DBCST_DBG                                          0X4E
// dbg_bt_common_setting_t2/dhkey_calc_mode
#define OFF_DCM_IN_DBCST_DBG                                          0X41
// dbg_set_tws_relay_setting_cmd/sco_relay_en
#define OFF_SRE_IN_DSTRSC_DBG                                         0X4
// dbg_set_tws_relay_setting_cmd/tws_relay_max_retry
#define OFF_TRMR_IN_DSTRSC_DBG                                        0X1
// dbg_bt_common_setting_t2/pscan_no_prio_inc
#define OFF_PNPI_IN_DBCST_DBG_1                                       0X12
// dbg_bt_common_setting_t2/multi_cis_sch_plan_en
#define OFF_MCSPE_IN_DBCST_DBG                                        0X37
// dbg_bt_common_setting_t2/multi_cis_iso_interval
#define OFF_MCII_IN_DBCST_DBG                                         0X38
// ld_acl_env_tag/bttx_3m_type_disable
#define OFF_B3TD_IN_LAET_LD                                           0X276
// dbg_bt_common_setting_t2/le_acl_sch_duration
#define OFF_LASD_IN_DBCST_DBG                                         0X84


#define HCI_FC_ENV_ADDR                                               0XC000A0CC
#define LD_ACL_ENV_ADDR                                               0XC0005254
#define BT_UTIL_BUF_ENV_ADDR                                          0XC0004C78
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC0005A9C
#define LD_BES_BT_ENV_ADDR                                            0XC000573C
#define DBG_STATE_ADDR                                                0XC000A3FC
#define LC_STATE_ADDR                                                 0XC0005168
#define LD_SCO_ENV_ADDR                                               0XC00055EC
#define RX_MONITOR_ADDR                                               0XC000AEDE
#define LC_ENV_ADDR                                                   0XC00050F0
#define LM_ENV_ADDR                                                   0XC0004E48
#define HCI_ENV_ADDR                                                  0XC0009EAC
#define LC_SCO_ENV_ADDR                                               0XC00050CC
#define LLM_ENV_ADDR                                                  0XC0007C38
#define LD_ENV_ADDR                                                   0XC00051DC
#define RWIP_ENV_ADDR                                                 0XC000AFD4
#define BLE_RX_MONITOR_ADDR                                           0XC000AE57
#define LLC_ENV_ADDR                                                  0XC0008C24
#define RWIP_RF_ADDR                                                  0XC000AF2C
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC000ADCA
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC000A428
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC000A19C
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC000A298
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC000A27C
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC000A254
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC000A460
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC0009DE8
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC00049DE
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC00049FC
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC0005174
#define REPLACE_ADDR_VALID_ADDR                                       0XC0005170
#define PCM_NEED_START_FLAG_ADDR                                      0XC00042D8
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC000ADD6
#define LD_IBRT_ENV_ADDR                                              0XC00059C4
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC00043D5
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004966
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC000A1CC
#define LLD_CON_ENV_ADDR                                              0XC0009234
#define LLD_ISO_ENV_ADDR                                              0XC0009284
#define ECC_RX_MONITOR_ADDR                                           0XC000AE8B
#define __STACKLIMIT_ADDR                                             0XC000BDA0
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC0005104
#define RX_RECORD_ADDR                                                0XC0005625
#define SCH_PROG_DBG_ENV_ADDR                                         0XC0009C24
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC00049A2
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0XC00042DC
#define LLD_PER_ADV_ENV_ADDR                                          0XC0009180
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0XC0009230
#define LLD_BIS_ENV_ADDR                                              0XC0009964
#define LLD_BIG_ENV_ADDR                                              0XC0009954
#define LLD_CIS_ENV_ADDR                                              0XC0009900
#define LLD_CIG_ENV_ADDR                                              0XC00098F0
#define SENS2BT_EN_ADDR                                               0XC0004090
#define DBG_BT_SCHE_SETTING_COEX_CIS_ADDR                             0XC000A2BE
#define DBG_BT_SCHE_SETTING_COEX_BIS_ADDR                             0XC000A2B0
#define REPLACE_MOBILE_LE_LINK_ID_ADDR                                0XC0004734
#define REPLACE_MOBILE_LE_LINK_ID_VALID_ADDR                          0XC0008CC8
#define LLI_ENV_ADDR                                                  0XC0008B44
#define LLI_CIS_ENV_ADDR                                              0XC0008BD4
#define CONTROLLER_VERISON_ADDR                                       0XC00040A0
#define LE_CON_CHECK_ADDR_EN_ADDR                                     0XC00043E4
#define TUNING_OFFSET_ADDR                                            0XC0009950
#define DBG_TWS_RELAY_SETTING_ADDR                                    0XC000A3FE
#define DBG_BT_TXRX_GAIN_SETTING_ADDR                                 0XC000A2CC
#define RF_PARAMS_MONITOR_ENV_ADDR                                    0XC0005616

//commit af034946b35701ebe243c4fd24a10c9a3643a9ba
//Author: zhengxianzhang <zhengxianzhang@bestechnic.com>
//Date:   Fri Aug 14 14:50:03 2026 +0800
//    [SCH]: replace co_util_clk_shift_forward with co_util_clk_shift
//    
//    co_util_clk_shift_forward was wrongly called with a negative offset in
//    sch_arb_resche_shift. Use co_util_clk_shift, which supports signed
//    two-way shift, to make the negative offset take effect.
//    
//    Change-Id: I6a89f1b8fca84bed3bcbfe1b53d7ec42e8a82ad1

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit af034946b35701ebe243c4fd24a10c9a3643a9ba"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: zhengxianzhang <zhengxianzhang@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Fri Aug 14 14:50:03 2026 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "[SCH]: replace co_util_clk_shift_forward with co_util_clk_shift  co_util_clk_shift_forward was wrongly called with a negative offset in sch_arb_resche_shift. Use co_util_clk_shift, which supports signed two-way shift, to make the negative offset take effect.  Change-Id: I6a89f1b8fca84bed3bcbfe1b53d7ec42e8a82ad1 "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2026-08-20 16:24:30"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "zhengxianzhang"
#endif

#endif
