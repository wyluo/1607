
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
#define OFF_II_IN_LBE_LLD                                             0XDC


#define HCI_FC_ENV_ADDR                                               0X68007B58
#define LD_ACL_ENV_ADDR                                               0X68005184
#define BT_UTIL_BUF_ENV_ADDR                                          0X68004BC4
#define BLE_UTIL_BUF_ENV_ADDR                                         0X680055B4
#define DBG_STATE_ADDR                                                0X68007D72
#define LC_STATE_ADDR                                                 0X680050CC
#define LD_SCO_ENV_ADDR                                               0X68005508
#define RX_MONITOR_ADDR                                               0X6800888C
#define LC_ENV_ADDR                                                   0X6800508C
#define LM_ENV_ADDR                                                   0X68004DF8
#define HCI_ENV_ADDR                                                  0X68007A50
#define LC_SCO_ENV_ADDR                                               0X68005068
#define LLM_ENV_ADDR                                                  0X680059DC
#define LD_ENV_ADDR                                                   0X68005118
#define RWIP_ENV_ADDR                                                 0X68008960
#define BLE_RX_MONITOR_ADDR                                           0X6800874C
#define LLC_ENV_ADDR                                                  0X68006734
#define RWIP_RF_ADDR                                                  0X680088FC
#define LD_ACL_METRICS_ADDR                                           0X68005198
#define RF_RX_HWGAIN_TBL_ADDR                                         0X68004987
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0X680048A5
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0X68008684
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0X68007D8C
#define DBG_BT_COMMON_SETTING_ADDR                                    0X68007C20
#define DBG_BT_SCHE_SETTING_ADDR                                      0X68007CD0
#define DBG_BT_IBRT_SETTING_ADDR                                      0X68007CB4
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0X68007C90
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0X68007DBC
#define DATA_BACKUP_CNT_ADDR                                          0X68004070
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0X68004074
#define DATA_BACKUP_VAL_PTR_ADDR                                      0X68004078
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0X680048A5
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0X6800494B
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0X68004969
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0X680048B5
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0X68008690
#define LLM_LOCAL_LE_FEATS_ADDR                                       0X6800475A
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0X680048F1
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0X68007C46
#define LLD_CON_ENV_ADDR                                              0X68006C74
#define LLD_ISO_ENV_ADDR                                              0X68006CC4
#define __STACKLIMIT_ADDR                                             0X68009340
#define PER_MONITOR_PARAMS_ADDR                                       0X68004754
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0X680050A0
#define SCH_PROG_DBG_ENV_ADDR                                         0X680078B0
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0X68004751
#define CON_LATENCY_APPLY_ADDR                                        0X68004784
#define LLD_PER_ADV_ENV_ADDR                                          0X68006BC0
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0X68006C70
#define LLD_BIS_ENV_ADDR                                              0X68007250
#define LLD_BIG_ENV_ADDR                                              0X68007230
#define LLD_CIS_ENV_ADDR                                              0X680071E0
#define LLD_CIG_ENV_ADDR                                              0X680071C0
#define RF_BLE_TX_PW_CONV_TBL_ADDR                                    0X68004896
#define LLD_ADV_BT2MCU_INTERSYS1_ADDR                                 0X68006AE0
#define LLD_CON_BT2MCU_INTERSYS1_ADDR                                 0X68006AE8
#define SENS2BT_EN_ADDR                                               0X68004050
#define PCM_NEED_START_FLAG_ADDR                                      0X68005550
#define DBG_BT_SCHE_SETTING_COEX_CIS_ADDR                             0X68007CF6
#define DBG_BT_SCHE_SETTING_COEX_BIS_ADDR                             0X68007CE8
#define ANTSYS_VND_OPS_ADDR                                           0X680040A8
#define ANTSYS_CORE_CALLBACKS_ADDR                                    0X68004080
#define REPLACE_MOBILE_LE_LINK_ID_ADDR                                0X68004778
#define REPLACE_MOBILE_LE_LINK_ID_VALID_ADDR                          0X680067C0

//commit 44cf06e5a7f08f45809e876e279a4419353999aa
//Author: Leo <junhongliu@bestechnic.com>
//Date:   Sat Apr 6 22:50:57 2024 +0800
//    [ANT]:implemete ANT encrypt
//    
//    Change-Id: I490d2c742b6d312ba405e44f6f034aae15340348

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit 44cf06e5a7f08f45809e876e279a4419353999aa"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: Leo <junhongliu@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Sat Apr 6 22:50:57 2024 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "[ANT]:implemete ANT encrypt  Change-Id: I490d2c742b6d312ba405e44f6f034aae15340348 "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2024-04-07 13:12:55"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "Leo"
#endif

#endif
