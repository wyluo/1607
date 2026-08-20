
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_1607_T0_SYMBOL_H__
#define  __BT_CONTROLLER_1607_T0_SYMBOL_H__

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
#define OFF_H_IN_LBE_LLD_0_T0                                         0XC8
// lld_big_env/anchor/hus
#define OFF_H_IN_LBE_LLD_1_T0                                         0XCC
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD_T0                                          0X100
// dbg_bt_common_setting_t2/bt_master_sleep_en
#define OFF_BMSE_IN_DBCST_DBG_T0                                      0X27
// dbg_bt_common_setting_t2/bt_master_tx_silence_en
#define OFF_BMTSE_IN_DBCST_DBG_T0                                     0X28
// dbg_bt_common_setting_t2/check_host_iso_packet_late
#define OFF_CHIPL_IN_DBCST_DBG_T0                                     0X29
// dbg_bt_common_setting_t2/tws_sleep_dura_dec
#define OFF_TSDD_IN_DBCST_DBG_T0                                      0X32
// dbg_bt_common_setting_t2/normal_sleep_dura_inc
#define OFF_NSDI_IN_DBCST_DBG_T0                                      0X33
// dbg_bt_common_setting/pscan_gap_slot_in_a2dp
#define OFF_PGSIA_IN_DBCS_DBG_0_T0                                    0X24
// dbg_bt_common_setting/page_gap_slot_in_a2dp
#define OFF_PGSIA_IN_DBCS_DBG_1_T0                                    0X25
// dbg_bt_sche_setting_coex_cis/acl_interv_in_cis_mode
#define OFF_AIICM_IN_DBSSCC_DBG_T0                                    0X4
// dbg_bt_sche_setting_coex_bis/acl_interv_in_bis_mode
#define OFF_AIIBM_IN_DBSSCB_DBG_T0                                    0X4
// lld_con_env/evt_inc
#define OFF_EI_IN_LCE_LLD_T0                                          0X120
// lld_con_env/evt_cnt
#define OFF_EC_IN_LCE_LLD_T0                                          0X11E
// lld_con_env_tag/next_ts/hs
#define OFF_H_IN_LCET_LLD_T0                                          0XE4
// dbg_bt_common_setting_t2/dhkey_calc_mode
#define OFF_DCM_IN_DBCST_DBG_T0                                       0X41


#define HCI_FC_ENV_T0_ADDR                                            0XC000D5AC
#define LD_ACL_ENV_T0_ADDR                                            0XC000564C
#define BT_UTIL_BUF_ENV_T0_ADDR                                       0XC0005020
#define BLE_UTIL_BUF_ENV_T0_ADDR                                      0XC00066B8
#define LD_BES_BT_ENV_T0_ADDR                                         0XC0006160
#define DBG_STATE_T0_ADDR                                             0XC000DA7C
#define LC_STATE_T0_ADDR                                              0XC0005564
#define LD_SCO_ENV_T0_ADDR                                            0XC0005F70
#define RX_MONITOR_T0_ADDR                                            0XC000E6C5
#define LC_ENV_T0_ADDR                                                0XC0005464
#define LM_NB_SYNC_ACTIVE_T0_ADDR                                     0XC0005450
#define LM_ENV_T0_ADDR                                                0XC00051D0
#define HCI_ENV_T0_ADDR                                               0XC000D464
#define LC_SCO_ENV_T0_ADDR                                            0XC0005440
#define LLM_ENV_T0_ADDR                                               0XC00085E0
#define LD_ENV_T0_ADDR                                                0XC00055D0
#define RWIP_ENV_T0_ADDR                                              0XC000E7F8
#define BLE_RX_MONITOR_T0_ADDR                                        0XC000E4ED
#define LLC_ENV_T0_ADDR                                               0XC000B678
#define RWIP_RF_T0_ADDR                                               0XC000E784
#define LD_ACL_METRICS_T0_ADDR                                        0XC0005660
#define RF_RX_HWGAIN_TBL_T0_ADDR                                      0XC0004D31
#define RF_HWAGC_RSSI_CORRECT_TBL_T0_ADDR                             0XC0004C31
#define RF_RX_GAIN_FIXED_TBL_T0_ADDR                                  0XC000E404
#define HCI_DBG_EBQ_TEST_MODE_T0_ADDR                                 0XC000DAA4
#define DBG_BT_COMMON_SETTING_T0_ADDR                                 0XC000D844
#define DBG_BT_SCHE_SETTING_T0_ADDR                                   0XC000D914
#define DBG_BT_IBRT_SETTING_T0_ADDR                                   0XC000D8F8
#define DBG_BT_HW_FEAT_SETTING_T0_ADDR                                0XC000D8D0
#define HCI_DBG_SET_SW_RSSI_T0_ADDR                                   0XC000DAD4
#define RWIP_PROG_DELAY_T0_ADDR                                       0XC000E780
#define SCH_MULTI_IBRT_ADJUST_ENV_T0_ADDR                             0XC000D3A0
#define RF_HWAGC_RSSI_CORRECT_TBL_T0_ADDR                             0XC0004C31
#define RF_RX_GAIN_THS_TBL_LE_T0_ADDR                                 0XC0004CD7
#define RF_RX_GAIN_THS_TBL_LE_2M_T0_ADDR                              0XC0004CF5
#define RF_RPL_TX_PW_CONV_TBL_T0_ADDR                                 0XC0004C41
#define REPLACE_MOBILE_ADDR_T0_ADDR                                   0XC0005570
#define REPLACE_ADDR_VALID_T0_ADDR                                    0XC000556C
#define PCM_NEED_START_FLAG_T0_ADDR                                   0XC0006034
#define RF_RX_GAIN_THS_TBL_BT_3M_T0_ADDR                              0XC000E410
#define LD_IBRT_ENV_T0_ADDR                                           0XC000645C
#define LLM_LOCAL_LE_FEATS_T0_ADDR                                    0XC000491B
#define RF_RX_GAIN_THS_TBL_BT_T0_ADDR                                 0XC0004C7D
#define DBG_BT_COMMON_SETTING_T2_T0_ADDR                              0XC000D870
#define LLD_CON_ENV_T0_ADDR                                           0XC000BC2C
#define LLD_ISO_ENV_T0_ADDR                                           0XC000BCCC
#define ECC_RX_MONITOR_T0_ADDR                                        0XC000E521
#define __STACKLIMIT_T0_ADDR                                          0XC000F960
#define SENS2BT_EN_T0_ADDR                                            0XC0004090
#define RF_RX_GAIN_THS_TBL_ECC_T0_ADDR                                0XC0004CB9
#define LLD_BIS_ENV_T0_ADDR                                           0XC000C248
#define LLD_BIG_ENV_T0_ADDR                                           0XC000C238
#define LLD_CIS_ENV_T0_ADDR                                           0XC000C1E8
#define LLD_CIG_ENV_T0_ADDR                                           0XC000C1D8
#define RX_MONITOR_3M_RXGAIN_T0_ADDR                                  0XC00047C1
#define INTERSYS_MSG_TX_MODE_T0_ADDR                                  0XC0004060
#define RX_RECORD_T0_ADDR                                             0XC0006042
#define LLM_LOCAL_LE_MTK_FEATS_T0_ADDR                                0XC0009650
#define LM_LOCAL_SUPP_MTK_MHDT_FEATS_T0_ADDR                          0XC0005320
#define DBG_BT_SCHE_SETTING_COEX_CIS_T0_ADDR                          0XC000D93A
#define DBG_BT_SCHE_SETTING_COEX_BIS_T0_ADDR                          0XC000D92C

#endif