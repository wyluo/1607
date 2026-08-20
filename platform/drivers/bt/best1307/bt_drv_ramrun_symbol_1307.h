
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD                                             0XD6
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD                                           0XBE
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD                                             0XE0
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD                                           0XA8
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD                                             0XBA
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
// rwip_env_tag/lp_clk
#define OFF_LC_IN_RET_RWIP                                            0X200
// rwip_env_tag/last_bt_samp_time/hs
#define OFF_H_IN_RET_RWIP_0                                           0X1C
// rwip_env_tag/last_bt_samp_time/hus
#define OFF_H_IN_RET_RWIP_1                                           0X20
// rwip_env_tag/last_us_samp_time
#define OFF_LUST_IN_RET_RWIP                                          0X24
// lld_cis_env/grp_hdl
#define OFF_GH_IN_LCE_LLD                                             0X1A
// lld_cig_env/anchor_hs
#define OFF_AH_IN_LCE_LLD_0                                           0X74
// lld_cig_env/anchor_hus
#define OFF_AH_IN_LCE_LLD_1                                           0X78
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD                                             0X86
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD                                             0X1C
// lld_big_env/anchor_hs
#define OFF_AH_IN_LBE_LLD_0                                           0XD4
// lld_big_env/anchor_hus
#define OFF_AH_IN_LBE_LLD_1                                           0XD8
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD                                             0XC8


#define HCI_FC_ENV_ADDR                                               0XC0009C60
#define LD_ACL_ENV_ADDR                                               0XC0005754
#define BT_UTIL_BUF_ENV_ADDR                                          0XC0004C70
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC0005B10
#define LD_BES_BT_ENV_ADDR                                            0XC00058C8
#define DBG_STATE_ADDR                                                0XC0009D96
#define LC_STATE_ADDR                                                 0XC00050F4
#define LD_SCO_ENV_ADDR                                               0XC0005770
#define RX_MONITOR_ADDR                                               0XC000A550
#define LC_ENV_ADDR                                                   0XC00050D0
#define LM_ENV_ADDR                                                   0XC0004E40
#define HCI_ENV_ADDR                                                  0XC0009B58
#define LC_SCO_ENV_ADDR                                               0XC00050AC
#define LLM_ENV_ADDR                                                  0XC0005F20
#define LD_ENV_ADDR                                                   0XC00053C8
#define RWIP_ENV_ADDR                                                 0XC000A720
#define BLE_RX_MONITOR_ADDR                                           0XC000A4F0
#define LLC_ENV_ADDR                                                  0XC0008B74
#define RWIP_RF_ADDR                                                  0XC000A6B0
#define LD_ACL_METRICS_ADDR                                           0XC000540C
#define RF_RX_HWGAIN_TBL_ADDR                                         0XC0004997
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC00048B5
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC000A4AE
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC0009E60
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC0009DF2
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC0009E90
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC0009D1A
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC0009DCC
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC0009EA8
#define DATA_BACKUP_CNT_ADDR                                          0XC0004070
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0XC0004074
#define DATA_BACKUP_VAL_PTR_ADDR                                      0XC0004078
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC0009B10
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC00048B5
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC000495B
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC0004979
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0XC00048C5
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC000536C
#define REPLACE_ADDR_VALID_ADDR                                       0XC0004BAE
#define PCM_NEED_START_FLAG_ADDR                                      0XC0004BCC
#define RT_SLEEP_FLAG_CLEAR_ADDR                                      0XC0004C60
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC000A490
#define LD_IBRT_ENV_ADDR                                              0XC00058E0
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC000477A
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004901
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC0009E20
#define LLD_CON_ENV_ADDR                                              0XC000909C
#define LLD_ISO_ENV_ADDR                                              0XC00090EC
#define ECC_RX_MONITOR_ADDR                                           0XC000A488
#define __STACKLIMIT_ADDR                                             0XC000B030
#define PER_MONITOR_PARAMS_ADDR                                       0XC0004774
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC0004BAC
#define RX_RECORD_ADDR                                                0XC00057BA
#define SCH_PROG_DBG_ENV_ADDR                                         0XC00098D8
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC000493D
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0XC00049E9
#define CON_LATENCY_APPLY_ADDR                                        0XC000479C
#define LLD_PER_ADV_ENV_ADDR                                          0XC0008FEC
#define MHDT_SWAGC_EN_ADDR                                            0XC0004C0D
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_1M_ADDR                          0XC000A44C
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_2M_ADDR                          0XC000A4BA
#define RF_RX_GAIN_THS_TBL_MHDT_BT2M_3M_ADDR                          0XC000A560
#define RF_RX_GAIN_THS_TBL_MHDT_BT4M_1M_ADDR                          0XC000A520
#define RF_RX_GAIN_THS_TBL_MHDT_BT4M_2M_ADDR                          0XC000A584
#define RF_RX_GAIN_THS_TBL_MHDT_BT4M_3M_ADDR                          0XC000A68C
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0XC0004BFC
#define LLD_BIS_ENV_ADDR                                              0XC0009678
#define LLD_BIG_ENV_ADDR                                              0XC0009658
#define LLD_CIS_ENV_ADDR                                              0XC0009608
#define LLD_CIG_ENV_ADDR                                              0XC00095E8
#define RF_BLE_TX_PW_CONV_TBL_ADDR                                    0XC00048A6
#define LLD_ADV_BT2MCU_INTERSYS1_ADDR                                 0XC0004BEC
#define LLD_CON_BT2MCU_INTERSYS1_ADDR                                 0XC0004BF0

//commit 5788f087613e4d57e66dd6cbbffaca7c6a68f127
//Author: yihangzhao <yihangzhao@bestechnic.com>
//Date:   Fri Sep 22 15:31:56 2023 +0800
//    Add a Python script to automatically generate the offset of variables in the corresponding structure
//    
//    Change-Id: Iaf56ca89def294431d1b49dfe42a02d72b70ce08

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit 5788f087613e4d57e66dd6cbbffaca7c6a68f127"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: yihangzhao <yihangzhao@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Fri Sep 22 15:31:56 2023 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "Add a Python script to automatically generate the offset of variables in the corresponding structure  Change-Id: Iaf56ca89def294431d1b49dfe42a02d72b70ce08 "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2023-09-26 15:51:20"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "yihangzhao"
#endif

#endif
