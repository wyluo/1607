
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__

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


#define HCI_FC_ENV_ADDR                                               0XC0009CDC
#define LD_ACL_ENV_ADDR                                               0XC0005454
#define BT_UTIL_BUF_ENV_ADDR                                          0XC0004BCC
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC0005B5C
#define LD_BES_BT_ENV_ADDR                                            0XC0005910
#define DBG_STATE_ADDR                                                0XC0009EEA
#define LC_STATE_ADDR                                                 0XC0005370
#define LD_SCO_ENV_ADDR                                               0XC00057D8
#define RX_MONITOR_ADDR                                               0XC000A9B6
#define LC_ENV_ADDR                                                   0XC00050D8
#define LM_ENV_ADDR                                                   0XC0004E44
#define HCI_ENV_ADDR                                                  0XC0009BD4
#define LC_SCO_ENV_ADDR                                               0XC00050B4
#define LLM_ENV_ADDR                                                  0XC0005F84
#define LD_ENV_ADDR                                                   0XC00053DC
#define RWIP_ENV_ADDR                                                 0XC000AA58
#define BLE_RX_MONITOR_ADDR                                           0XC000A8F0
#define LLC_ENV_ADDR                                                  0XC0008BE0
#define RWIP_RF_ADDR                                                  0XC000A9F4
#define LD_ACL_METRICS_ADDR                                           0XC0005468
#define RF_RX_HWGAIN_TBL_ADDR                                         0XC0004997
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC00048B5
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC000A7D0
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC0009F04
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC0009DA4
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC0009E48
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC0009E2C
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC0009E08
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC0009F34
#define DATA_BACKUP_CNT_ADDR                                          0XC0004070
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0XC0004074
#define DATA_BACKUP_VAL_PTR_ADDR                                      0XC0004078
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC0009B10
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC00048B5
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC000495B
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC0004979
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0XC00048C5
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC0005376
#define REPLACE_ADDR_VALID_ADDR                                       0XC0005375
#define PCM_NEED_START_FLAG_ADDR                                      0XC00057F8
#define RT_SLEEP_FLAG_CLEAR_ADDR                                      0XC000B40C
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC000A7DC
#define LD_IBRT_ENV_ADDR                                              0XC0005924
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC000477A
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004901
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC0009DCA
#define LLD_CON_ENV_ADDR                                              0XC000911C
#define LLD_ISO_ENV_ADDR                                              0XC000916C
#define ECC_RX_MONITOR_ADDR                                           0XC000A93C
#define __STACKLIMIT_ADDR                                             0XC000B570
#define PER_MONITOR_PARAMS_ADDR                                       0XC0004774
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC00050EC
#define RX_RECORD_ADDR                                                0XC0005806
#define SCH_PROG_DBG_ENV_ADDR                                         0XC0009958
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC000493D
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0XC00049E9
#define CON_LATENCY_APPLY_ADDR                                        0XC000479C
#define LLD_PER_ADV_ENV_ADDR                                          0XC0009068
#define MHDT_SWAGC_EN_ADDR                                            0XC000A964
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_2M_ADDR                          0XC000A7FA
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_3M_ADDR                          0XC000A818
#define RF_RX_GAIN_THS_TBL_MHDT_BT4M_2M_ADDR                          0XC000A836
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0XC0009118
#define LLD_BIS_ENV_ADDR                                              0XC00096F8
#define LLD_BIG_ENV_ADDR                                              0XC00096D8
#define LLD_CIS_ENV_ADDR                                              0XC0009688
#define LLD_CIG_ENV_ADDR                                              0XC0009668
#define RF_BLE_TX_PW_CONV_TBL_ADDR                                    0XC00048A6
#define LLD_ADV_BT2MCU_INTERSYS1_ADDR                                 0XC0008F88
#define LLD_CON_BT2MCU_INTERSYS1_ADDR                                 0XC0008F90
#define SENS2BT_EN_ADDR                                               0XC0004050

//commit ad83f5701483f1f37fa4bb4ec0bb09bdae62a206
//Author: Leo <junhongliu@bestechnic.com>
//Date:   Thu Dec 21 19:36:01 2023 +0800
//    [sys]:refactor rf interface PD HCI CMD
//    
//    Change-Id: I8d2d2d59de8add1f52dd2e68ecc3252ae4ee14cc

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit ad83f5701483f1f37fa4bb4ec0bb09bdae62a206"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: Leo <junhongliu@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Thu Dec 21 19:36:01 2023 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "[sys]:refactor rf interface PD HCI CMD  Change-Id: I8d2d2d59de8add1f52dd2e68ecc3252ae4ee14cc "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2023-12-21 19:48:14"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "Leo"
#endif

#endif
