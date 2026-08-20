
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD                                             0XEA
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD                                           0XD2
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD                                             0XF4
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD                                           0XBC
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD                                             0XCE
// ld_acl_env_tag/allowed_edr_packet_types
#define OFF_AEPT_IN_LAET_LD                                           0XEC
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
#define OFF_H_IN_LCE_LLD_0                                            0X5C
// lld_cig_env/anchor/hus
#define OFF_H_IN_LCE_LLD_1                                            0X60
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD                                             0X9E
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD                                             0X20
// lld_big_env/anchor/hs
#define OFF_H_IN_LBE_LLD_0                                            0XC4
// lld_big_env/anchor/hus
#define OFF_H_IN_LBE_LLD_1                                            0XC8
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD                                             0XFC
// dbg_bt_common_setting_t2/bt_master_sleep_en
#define OFF_BMSE_IN_DBCST_DBG                                         0X2F
// dbg_bt_common_setting_t2/bt_master_tx_silence_en
#define OFF_BMTSE_IN_DBCST_DBG                                        0X30
// dbg_bt_common_setting_t2/tws_sleep_dura_dec
#define OFF_TSDD_IN_DBCST_DBG                                         0X3A
// dbg_bt_common_setting_t2/normal_sleep_dura_inc
#define OFF_NSDI_IN_DBCST_DBG                                         0X3B
// dbg_bt_common_setting_t2/ull_cig_enable
#define OFF_UCE_IN_DBCST_DBG                                          0X35
// ld_acl_env_tag/cur_txpwr_idx
#define OFF_CTI_IN_LAET_LD                                            0X194
// rwip_rf_api/ble_txpwr_max
#define OFF_BTM_IN_RRA_RWIP                                           0X5E
// lld_con_env/next_ts
#define OFF_NT_IN_LCE_LLD                                             0XB0
// lld_con_env/interval
#define OFF_I_IN_LCE_LLD                                              0XD8
// lld_con_env/evt_cnt
#define OFF_EC_IN_LCE_LLD                                             0XEA
// lld_con_env_tag/tx_pwr_lvl
#define OFF_TPL_IN_LCET_LLD                                           0X10E
// lc_env/link/Role
#define OFF_R_IN_LE_LC                                                0X3A
// dbg_bt_common_setting_t2/en_sec_con_base_on_le_aud_sup
#define OFF_ESCBOLAS_IN_DBCST_DBG                                     0X2C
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
#define OFF_TAHE_IN_DBCST_DBG                                         0X27
// dbg_bt_common_setting_t2/twp_enable
#define OFF_TE_IN_DBCST_DBG                                           0X26
// dbg_bt_common_setting_t2/le_3rd_link_rob_en
#define OFF_L3LRE_IN_DBCST_DBG                                        0X42
// llc_env/rem_ver/compid
#define OFF_C_IN_LE_LLC                                               0X5A
// dbg_bt_sche_setting_coex_cis/acl_interv_in_cis_mode
#define OFF_AIICM_IN_DBSSCC_DBG                                       0X4
// dbg_bt_sche_setting_coex_bis/acl_interv_in_bis_mode
#define OFF_AIIBM_IN_DBSSCB_DBG                                       0X4
// ld_acl_env_tag/rssi_avg_cnt_thr
#define OFF_RACT_IN_LAET_LD                                           0X190
// ld_acl_env_tag/he_tx_pwr_ctrl_en
#define OFF_HTPCE_IN_LAET_LD                                          0X191
// ld_acl_env_tag/fake_txpwr_idx
#define OFF_FTI_IN_LAET_LD                                            0X193
// ld_acl_env_tag/he_tx_pwr_ctrl_high_thr
#define OFF_HTPCHT_IN_LAET_LD                                         0X195
// ld_acl_env_tag/he_tx_pwr_ctrl_low_thr
#define OFF_HTPCLT_IN_LAET_LD                                         0X196


#define HCI_FC_ENV_ADDR                                               0XC000B4B4
#define LD_ACL_ENV_ADDR                                               0XC00053D4
#define BT_UTIL_BUF_ENV_ADDR                                          0XC0004E08
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC000639C
#define LD_BES_BT_ENV_ADDR                                            0XC0005EBC
#define DBG_STATE_ADDR                                                0XC000B978
#define LC_STATE_ADDR                                                 0XC00052E8
#define LD_SCO_ENV_ADDR                                               0XC0005CF8
#define RX_MONITOR_ADDR                                               0XC000C53C
#define LC_ENV_ADDR                                                   0XC000524C
#define LM_ENV_ADDR                                                   0XC0004FB8
#define HCI_ENV_ADDR                                                  0XC000B3AC
#define LC_SCO_ENV_ADDR                                               0XC0005228
#define LLM_ENV_ADDR                                                  0XC0006C18
#define LD_ENV_ADDR                                                   0XC0005358
#define RWIP_ENV_ADDR                                                 0XC000C650
#define BLE_RX_MONITOR_ADDR                                           0XC000C3D9
#define LLC_ENV_ADDR                                                  0XC0009BBC
#define RWIP_RF_ADDR                                                  0XC000C5D0
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC000C2F2
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC000B990
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC000B752
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC000B81C
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC000B800
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC000B7DC
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC000B9C0
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC000B2E8
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC0004B3E
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC0004B5C
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC00052F8
#define REPLACE_ADDR_VALID_ADDR                                       0XC00052F4
#define PCM_NEED_START_FLAG_ADDR                                      0XC0005D98
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC000C2FE
#define LD_IBRT_ENV_ADDR                                              0XC0006140
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC00048BA
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004AE4
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC000B778
#define LLD_CON_ENV_ADDR                                              0XC000A164
#define LLD_ISO_ENV_ADDR                                              0XC000A204
#define ECC_RX_MONITOR_ADDR                                           0XC000C40D
#define __STACKLIMIT_ADDR                                             0XC000D2C8
#define PER_MONITOR_PARAMS_ADDR                                       0XC0004C3E
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC0005260
#define RX_RECORD_ADDR                                                0XC0005DA6
#define SCH_PROG_DBG_ENV_ADDR                                         0XC000B130
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC0004B20
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0XC00047C1
#define LLD_PER_ADV_ENV_ADDR                                          0XC000A0B0
#define MHDT_SWAGC_EN_ADDR                                            0XC000C46C
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_2M_ADDR                          0XC000C31C
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_3M_ADDR                          0XC000C33A
#define RF_RX_GAIN_THS_TBL_MHDT_BT4M_2M_ADDR                          0XC000C358
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0XC000A160
#define LLD_BIS_ENV_ADDR                                              0XC000A780
#define LLD_BIG_ENV_ADDR                                              0XC000A770
#define LLD_CIS_ENV_ADDR                                              0XC000A720
#define LLD_CIG_ENV_ADDR                                              0XC000A710
#define LLD_ADV_BT2MCU_INTERSYS1_ADDR                                 0XC0009FC4
#define LLD_CON_BT2MCU_INTERSYS1_ADDR                                 0XC0009FCC
#define SENS2BT_EN_ADDR                                               0XC0004090
#define DBG_BT_SCHE_SETTING_COEX_CIS_ADDR                             0XC000B842
#define DBG_BT_SCHE_SETTING_COEX_BIS_ADDR                             0XC000B834
#define ANTSYS_VND_OPS_ADDR                                           0XC00040E8
#define ANTSYS_CORE_CALLBACKS_ADDR                                    0XC00040C0
#define REPLACE_MOBILE_LE_LINK_ID_ADDR                                0XC00048D8
#define REPLACE_MOBILE_LE_LINK_ID_VALID_ADDR                          0XC0009C48
#define LLI_ENV_ADDR                                                  0XC0009ADC
#define LLI_CIS_ENV_ADDR                                              0XC0009B6C
#define AFH_ASSESS_REPORT_TRACE_ENABLE_ADDR                           0XC000CDBC
#define CONTROLLER_VERISON_ADDR                                       0XC00040A0
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0XC000A160

//commit 62f629ed30c9fc5893a579ab4e7ec96c74584acf
//Author: jisenzhang <jisenzhang@bestechnic.com>
//Date:   Sat Apr 19 21:39:53 2025 +0800
//    [symbol]add symbol output
//    
//    Change-Id: Ia29e1263d2d90dd87cd60dd8b0ea19e59bc6bdbd

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit 62f629ed30c9fc5893a579ab4e7ec96c74584acf"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: jisenzhang <jisenzhang@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Sat Apr 19 21:39:53 2025 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "[symbol]add symbol output  Change-Id: Ia29e1263d2d90dd87cd60dd8b0ea19e59bc6bdbd "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2025-04-19 21:43:20"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "jisenzhang"
#endif

#endif
