
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_1702_T0_SYMBOL_H__
#define  __BT_CONTROLLER_1702_T0_SYMBOL_H__

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD_T0                                          0XEA
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD_T0                                        0XD2
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD_T0                                          0XF4
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD_T0                                        0XBC
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD_T0                                          0XCE
// ld_acl_env_tag/allowed_edr_packet_types
#define OFF_AEPT_IN_LAET_LD_T0                                        0XEC
// bt_util_buf_env_tag/acl_rx_free
#define OFF_ARF_IN_BUBET_BT_T0                                        0X14
// bt_util_buf_env_tag/acl_tx_free
#define OFF_ATF_IN_BUBET_BT_T0                                        0X28
// ble_util_buf_env_tag/acl_tx_free
#define OFF_ATF_IN_BUBET_BLE_T0                                       0X28
// dbg_bt_sche_setting_cmd/music_playing_link
#define OFF_MPL_IN_DBSSC_DBG_T0                                       0XA
// dbg_bt_sche_setting_cmd/acl_slot_in_ibrt_mode
#define OFF_ASIIM_IN_DBSSC_DBG_T0                                     0XC
// dbg_bt_sche_setting_cmd/acl_interv_in_ibrt_normal_mode
#define OFF_AIIINM_IN_DBSSC_DBG_T0                                    0X2
// dbg_bt_common_setting_cmd/trace_level
#define OFF_TL_IN_DBCSC_DBG_T0                                        0X8
// dbg_bt_common_setting_cmd/pscan_gap_slot_in_a2dp
#define OFF_PGSIA_IN_DBCSC_DBG_0_T0                                   0X24
// dbg_bt_common_setting_cmd/page_gap_slot_in_a2dp
#define OFF_PGSIA_IN_DBCSC_DBG_1_T0                                   0X25
// ld_bes_bt_env_tag/tws_device_env/link_id
#define OFF_LI_IN_LBBET_LD_T0                                         0X12
// dbg_bt_ibrt_setting_cmd/accept_remote_enter_sniff
#define OFF_ARES_IN_DBISC_DBG_T0                                      0XF
// dbg_bt_ibrt_setting_cmd/ibrt_second_sco_decision
#define OFF_ISSD_IN_DBISC_DBG_T0                                      0XE
// lc_sco_env_tag/p_link_params/link_id
#define OFF_LI_IN_LSET_LC_T0                                          0X1E
// lc_sco_nego_params_tag/air_params_received/t_esco
#define OFF_TE_IN_LSNPT_LC_T0                                         0X45
// lc_sco_nego_params_tag/air_params_received/m2s_pkt_type
#define OFF_MPT_IN_LSNPT_LC_T0                                        0X47
// lc_sco_nego_params_tag/air_params_received/air_mode
#define OFF_AM_IN_LSNPT_LC_T0                                         0X4E
// dbg_bt_hw_feat_setting_cmd/bt_sync_swagc_en
#define OFF_BSSE_IN_DBHFSC_DBG_T0                                     0XF
// dbg_bt_hw_feat_setting_cmd/le_sync_swagc_en
#define OFF_LSSE_IN_DBHFSC_DBG_T0                                     0X10
// rwip_env_tag/lp_clk
#define OFF_LC_IN_RET_RWIP_T0                                         0X530
// rwip_env_tag/last_bt_samp_time/hs
#define OFF_H_IN_RET_RWIP_0_T0                                        0X28
// rwip_env_tag/last_bt_samp_time/hus
#define OFF_H_IN_RET_RWIP_1_T0                                        0X2C
// rwip_env_tag/last_us_samp_time
#define OFF_LUST_IN_RET_RWIP_T0                                       0X34
// lld_cis_env/grp_hdl
#define OFF_GH_IN_LCE_LLD_T0                                          0X1A
// lld_cig_env/anchor/hs
#define OFF_H_IN_LCE_LLD_0_T0                                         0X5C
// lld_cig_env/anchor/hus
#define OFF_H_IN_LCE_LLD_1_T0                                         0X60
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD_T0                                          0X9E
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD_T0                                          0X20
// lld_big_env/anchor/hs
#define OFF_H_IN_LBE_LLD_0_T0                                         0XC4
// lld_big_env/anchor/hus
#define OFF_H_IN_LBE_LLD_1_T0                                         0XC8
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD_T0                                          0XFC
// dbg_bt_common_setting_t2/en_sec_con_base_on_le_aud_sup
#define OFF_ESCBOLAS_IN_DBCST_DBG_T0                                  0X2C
// dbg_bt_common_setting_t2/bt_master_sleep_en
#define OFF_BMSE_IN_DBCST_DBG_T0                                      0X2F
// dbg_bt_common_setting_t2/bt_master_tx_silence_en
#define OFF_BMTSE_IN_DBCST_DBG_T0                                     0X30
// dbg_bt_common_setting_t2/check_host_iso_packet_late
#define OFF_CHIPL_IN_DBCST_DBG_T0                                     0X31
// dbg_bt_common_setting_t2/ble_frame_space_min
#define OFF_BFSM_IN_DBCST_DBG_T0                                      0X53
// hci_dbg_set_sw_rssi/sw_rssi_en
#define OFF_SRE_IN_HDSSR_HCI_T0                                       0X0
// hci_dbg_set_sw_rssi/link_agc_thd_mobile
#define OFF_LATM_IN_HDSSR_HCI_T0                                      0X4
// hci_dbg_set_sw_rssi/link_agc_thd_mobile_time
#define OFF_LATMT_IN_HDSSR_HCI_T0                                     0X8
// hci_dbg_set_sw_rssi/link_agc_thd_tws
#define OFF_LATT_IN_HDSSR_HCI_T0                                      0XC
// hci_dbg_set_sw_rssi/link_agc_thd_tws_time
#define OFF_LATTT_IN_HDSSR_HCI_T0                                     0X10
// hci_dbg_set_sw_rssi/rssi_mobile_step
#define OFF_RMS_IN_HDSSR_HCI_T0                                       0X14
// hci_dbg_set_sw_rssi/rssi_tws_step
#define OFF_RTS_IN_HDSSR_HCI_T0                                       0X15
// hci_dbg_set_sw_rssi/rssi_min_value_mobile
#define OFF_RMVM_IN_HDSSR_HCI_T0                                      0X16
// hci_dbg_set_sw_rssi/rssi_min_value_tws
#define OFF_RMVT_IN_HDSSR_HCI_T0                                      0X17
// hci_dbg_set_sw_rssi/ble_sw_rssi_en
#define OFF_BSRE_IN_HDSSR_HCI_T0                                      0X18
// hci_dbg_set_sw_rssi/ble_link_agc_thd
#define OFF_BLAT_IN_HDSSR_HCI_T0                                      0X1C
// hci_dbg_set_sw_rssi/ble_link_agc_thd_time
#define OFF_BLATT_IN_HDSSR_HCI_T0                                     0X20
// hci_dbg_set_sw_rssi/ble_rssi_step
#define OFF_BRS_IN_HDSSR_HCI_T0                                       0X24
// hci_dbg_set_sw_rssi/ble_rssidbm_min_value
#define OFF_BRMV_IN_HDSSR_HCI_T0                                      0X25
// hci_dbg_set_sw_rssi/bt_no_sync_en
#define OFF_BNSE_IN_HDSSR_HCI_0_T0                                    0X26
// hci_dbg_set_sw_rssi/bt_link_no_snyc_thd
#define OFF_BLNST_IN_HDSSR_HCI_0_T0                                   0X28
// hci_dbg_set_sw_rssi/bt_link_no_sync_rssi
#define OFF_BLNSR_IN_HDSSR_HCI_0_T0                                   0X27
// hci_dbg_set_sw_rssi/bt_link_no_sync_timeout
#define OFF_BLNST_IN_HDSSR_HCI_1_T0                                   0X2A
// hci_dbg_set_sw_rssi/ble_no_sync_en
#define OFF_BNSE_IN_HDSSR_HCI_1_T0                                    0X2C
// hci_dbg_set_sw_rssi/ble_link_no_sync_rssi
#define OFF_BLNSR_IN_HDSSR_HCI_1_T0                                   0X2D
// dbg_bt_common_setting_t2/twp_a2dp_heavy_enable
#define OFF_TAHE_IN_DBCST_DBG_T0                                      0X27
// dbg_bt_common_setting_t2/twp_enable
#define OFF_TE_IN_DBCST_DBG_T0                                        0X26
// dbg_bt_common_setting_t2/le_3rd_link_rob_en
#define OFF_L3LRE_IN_DBCST_DBG_T0                                     0X42
// llc_env/rem_ver/compid
#define OFF_C_IN_LE_LLC_T0                                            0X5A
// dbg_bt_sche_setting_coex_cis/acl_interv_in_cis_mode
#define OFF_AIICM_IN_DBSSCC_DBG_T0                                    0X4
// dbg_bt_sche_setting_coex_bis/acl_interv_in_bis_mode
#define OFF_AIIBM_IN_DBSSCB_DBG_T0                                    0X4
// ld_acl_env_tag/rssi_avg_cnt_thr
#define OFF_RACT_IN_LAET_LD_T0                                        0X18C
// ld_acl_env_tag/he_tx_pwr_ctrl_en
#define OFF_HTPCE_IN_LAET_LD_T0                                       0X18D
// ld_acl_env_tag/fake_txpwr_idx
#define OFF_FTI_IN_LAET_LD_T0                                         0X18F
// ld_acl_env_tag/he_tx_pwr_ctrl_high_thr
#define OFF_HTPCHT_IN_LAET_LD_T0                                      0X191
// ld_acl_env_tag/he_tx_pwr_ctrl_low_thr
#define OFF_HTPCLT_IN_LAET_LD_T0                                      0X192
// dbg_bt_common_setting_t2/dhkey_calc_mode
#define OFF_DCM_IN_DBCST_DBG_T0                                       0X41
// dbg_bt_common_setting_t2/multi_cis_sch_plan_en
#define OFF_MCSPE_IN_DBCST_DBG_T0                                     0X3F
// dbg_bt_common_setting_t2/multi_cis_iso_interval
#define OFF_MCII_IN_DBCST_DBG_T0                                      0X40


#define HCI_FC_ENV_T0_ADDR                                            0XC000B784
#define LD_ACL_ENV_T0_ADDR                                            0XC0005630
#define BT_UTIL_BUF_ENV_T0_ADDR                                       0XC0004E60
#define BLE_UTIL_BUF_ENV_T0_ADDR                                      0XC00065CC
#define LD_BES_BT_ENV_T0_ADDR                                         0XC0006104
#define DBG_STATE_T0_ADDR                                             0XC000BC48
#define LC_STATE_T0_ADDR                                              0XC0005544
#define LD_SCO_ENV_T0_ADDR                                            0XC0005F58
#define RX_MONITOR_T0_ADDR                                            0XC000C888
#define LC_ENV_T0_ADDR                                                0XC00052A8
#define LM_NB_SYNC_ACTIVE_T0_ADDR                                     0XC0005294
#define LM_ENV_T0_ADDR                                                0XC0005010
#define HCI_ENV_T0_ADDR                                               0XC000B65C
#define LC_SCO_ENV_T0_ADDR                                            0XC0005284
#define LLM_ENV_T0_ADDR                                               0XC00068F0
#define LD_ENV_T0_ADDR                                                0XC00055B0
#define RWIP_ENV_T0_ADDR                                              0XC000C9B8
#define BLE_RX_MONITOR_T0_ADDR                                        0XC000C6B4
#define LLC_ENV_T0_ADDR                                               0XC0009894
#define RWIP_RF_T0_ADDR                                               0XC000C944
#define LD_ACL_METRICS_T0_ADDR                                        0XC0005644
#define RF_RX_HWGAIN_TBL_T0_ADDR                                      0XC0004BAC
#define RF_HWAGC_RSSI_CORRECT_TBL_T0_ADDR                             0XC0004A9C
#define RF_RX_GAIN_FIXED_TBL_T0_ADDR                                  0XC000C5C4
#define HCI_DBG_EBQ_TEST_MODE_T0_ADDR                                 0XC000BC64
#define DBG_BT_COMMON_SETTING_T0_ADDR                                 0XC000BA20
#define DBG_BT_SCHE_SETTING_T0_ADDR                                   0XC000BAE8
#define DBG_BT_IBRT_SETTING_T0_ADDR                                   0XC000BAC8
#define DBG_BT_HW_FEAT_SETTING_T0_ADDR                                0XC000BAA4
#define HCI_DBG_SET_SW_RSSI_T0_ADDR                                   0XC000BC94
#define RWIP_PROG_DELAY_T0_ADDR                                       0XC000C940
#define SCH_MULTI_IBRT_ADJUST_ENV_T0_ADDR                             0XC000B598
#define RF_HWAGC_RSSI_CORRECT_TBL_T0_ADDR                             0XC0004A9C
#define RF_RX_GAIN_THS_TBL_LE_T0_ADDR                                 0XC0004B4C
#define RF_RX_GAIN_THS_TBL_LE_2M_T0_ADDR                              0XC0004B6C
#define RF_RPL_TX_PW_CONV_TBL_T0_ADDR                                 0XC0004AAC
#define REPLACE_MOBILE_ADDR_T0_ADDR                                   0XC0005554
#define REPLACE_ADDR_VALID_T0_ADDR                                    0XC0005550
#define PCM_NEED_START_FLAG_T0_ADDR                                   0XC0005FDC
#define RF_RX_GAIN_THS_TBL_BT_3M_T0_ADDR                              0XC000C5D0
#define LD_IBRT_ENV_T0_ADDR                                           0XC0006388
#define LLM_LOCAL_LE_FEATS_T0_ADDR                                    0XC00048C0
#define RF_RX_GAIN_THS_TBL_BT_T0_ADDR                                 0XC0004AEC
#define DBG_BT_COMMON_SETTING_T2_T0_ADDR                              0XC000BA48
#define LLD_CON_ENV_T0_ADDR                                           0XC0009E44
#define LLD_ISO_ENV_T0_ADDR                                           0XC0009EE4
#define ECC_RX_MONITOR_T0_ADDR                                        0XC000C6EC
#define __STACKLIMIT_T0_ADDR                                          0XC000D9C0
#define PER_MONITOR_PARAMS_T0_ADDR                                    0XC0004C8C
#define SENS2BT_EN_T0_ADDR                                            0XC0004090
#define RF_RX_GAIN_THS_TBL_ECC_T0_ADDR                                0XC0004B2C
#define LLD_BIS_ENV_T0_ADDR                                           0XC000A490
#define LLD_BIG_ENV_T0_ADDR                                           0XC000A480
#define LLD_CIS_ENV_T0_ADDR                                           0XC000A430
#define LLD_CIG_ENV_T0_ADDR                                           0XC000A420
#define RX_MONITOR_3M_RXGAIN_T0_ADDR                                  0XC00047C5
#define INTERSYS_MSG_TX_MODE_T0_ADDR                                  0XC0004060
#define DBG_BT_SCHE_SETTING_COEX_CIS_T0_ADDR                          0XC000BB10
#define DBG_BT_SCHE_SETTING_COEX_BIS_T0_ADDR                          0XC000BB00
#define REPLACE_MOBILE_LE_LINK_ID_VALID_T0_ADDR                       0XC0009920
#define REPLACE_MOBILE_LE_LINK_ID_T0_ADDR                             0XC00048DC
#define LE_CON_SKIP_3_INTERVAL_T0_ADDR                                0XC0009E40
#define RX_RECORD_T0_ADDR                                             0XC0005FEC
#define MASTER_CON_SUPPORT_LE_AUDIO_T0_ADDR                           0XC00052BC

#endif