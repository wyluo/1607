
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_ANT_SYMBOL_H__
#define  __BT_CONTROLLER_ANT_SYMBOL_H__

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD                                             0XE6
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD                                           0XCE
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD                                             0XF0
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD                                           0XB8
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD                                             0XCA
// ld_acl_env_tag/allowed_edr_packet_types
#define OFF_AEPT_IN_LAET_LD                                           0XE8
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
// lld_cig_env/anchor_hs
#define OFF_AH_IN_LCE_LLD_0                                           0X80
// lld_cig_env/anchor_hus
#define OFF_AH_IN_LCE_LLD_1                                           0X84
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD                                             0X92
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD                                             0X1C
// lld_big_env/anchor_hs
#define OFF_AH_IN_LBE_LLD_0                                           0XE8
// lld_big_env/anchor_hus
#define OFF_AH_IN_LBE_LLD_1                                           0XEC
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD                                             0XEE
// dbg_bt_common_setting_t2/bt_master_sleep_en
#define OFF_BMSE_IN_DBCST_DBG                                         0X2F
// dbg_bt_common_setting_t2/bt_master_tx_silence_en
#define OFF_BMTSE_IN_DBCST_DBG                                        0X30
// dbg_bt_common_setting_t2/tws_sleep_dura_dec
#define OFF_TSDD_IN_DBCST_DBG                                         0X3A
// dbg_bt_common_setting_t2/normal_sleep_dura_inc
#define OFF_NSDI_IN_DBCST_DBG                                         0X3B
// ld_acl_env_tag/cur_txpwr_idx
#define OFF_CTI_IN_LAET_LD                                            0X15C
// rwip_rf_api/ble_txpwr_max
#define OFF_BTM_IN_RRA_RWIP                                           0X56


#define HCI_FC_ENV_ADDR                                               0X68007D48
#define LD_ACL_ENV_ADDR                                               0X68005260
#define BT_UTIL_BUF_ENV_ADDR                                          0X68004CA0
#define BLE_UTIL_BUF_ENV_ADDR                                         0X680056A4
#define DBG_STATE_ADDR                                                0X68007F6A
#define LC_STATE_ADDR                                                 0X680051A8
#define LD_SCO_ENV_ADDR                                               0X680055F8
#define RX_MONITOR_ADDR                                               0X68008A4C
#define LC_ENV_ADDR                                                   0X68005168
#define LM_ENV_ADDR                                                   0X68004ED4
#define HCI_ENV_ADDR                                                  0X68007C40
#define LC_SCO_ENV_ADDR                                               0X68005144
#define LLM_ENV_ADDR                                                  0X68005ACC
#define LD_ENV_ADDR                                                   0X680051F4
#define RWIP_ENV_ADDR                                                 0X68008B2C
#define BLE_RX_MONITOR_ADDR                                           0X68008949
#define LLC_ENV_ADDR                                                  0X68006918
#define RWIP_RF_ADDR                                                  0X68008ABC
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0X68008880
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0X68007F84
#define DBG_BT_COMMON_SETTING_ADDR                                    0X68007E10
#define DBG_BT_SCHE_SETTING_ADDR                                      0X68007EC8
#define DBG_BT_IBRT_SETTING_ADDR                                      0X68007EAC
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0X68007E88
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0X68007FB8
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0X68004A28
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0X68004A46
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0X6800888C
#define LLM_LOCAL_LE_FEATS_ADDR                                       0X6800475A
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0X68004956
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0X68007E36
#define LLD_CON_ENV_ADDR                                              0X68006E58
#define LLD_ISO_ENV_ADDR                                              0X68006EA8
#define __STACKLIMIT_ADDR                                             0X680095D0
#define PER_MONITOR_PARAMS_ADDR                                       0X68004754
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0X6800517C
#define SCH_PROG_DBG_ENV_ADDR                                         0X68007AA0
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0X68004751
#define CON_LATENCY_APPLY_ADDR                                        0X68004784
#define LLD_PER_ADV_ENV_ADDR                                          0X68006DA4
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0X68006E54
#define LLD_BIS_ENV_ADDR                                              0X68007434
#define LLD_BIG_ENV_ADDR                                              0X68007414
#define LLD_CIS_ENV_ADDR                                              0X680073C4
#define LLD_CIG_ENV_ADDR                                              0X680073A4
#define LLD_ADV_BT2MCU_INTERSYS1_ADDR                                 0X68006CC4
#define LLD_CON_BT2MCU_INTERSYS1_ADDR                                 0X68006CCC
#define SENS2BT_EN_ADDR                                               0X68004050
#define PCM_NEED_START_FLAG_ADDR                                      0X68005640
#define DBG_BT_SCHE_SETTING_COEX_CIS_ADDR                             0X68007EEE
#define DBG_BT_SCHE_SETTING_COEX_BIS_ADDR                             0X68007EE0
#define ANTSYS_VND_OPS_ADDR                                           0X680040A8
#define ANTSYS_CORE_CALLBACKS_ADDR                                    0X68004080
#define REPLACE_MOBILE_LE_LINK_ID_ADDR                                0X68004778
#define REPLACE_MOBILE_LE_LINK_ID_VALID_ADDR                          0X680069A4

//commit f5f4b96fc383de8e1723d500c7eaa2eb152a42a2
//Author: jiansong <jiansong@bestechnic.com>
//Date:   Thu Jul 25 14:23:37 2024 +0800
//    [ibrt]add protect sniff trans in esco mode
//    
//    Change-Id: Ib370b0ccd3d5c6c3a9ebf2e60a841ebfa7554dec
//    (cherry picked from commit bdb5925094c7b0d4a3938797cd355065edda0a83)

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit f5f4b96fc383de8e1723d500c7eaa2eb152a42a2"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: jiansong <jiansong@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Thu Jul 25 14:23:37 2024 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "[ibrt]add protect sniff trans in esco mode  Change-Id: Ib370b0ccd3d5c6c3a9ebf2e60a841ebfa7554dec (cherry picked from commit bdb5925094c7b0d4a3938797cd355065edda0a83) "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2024-07-31 14:15:36"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "Leo"
#endif

#endif
