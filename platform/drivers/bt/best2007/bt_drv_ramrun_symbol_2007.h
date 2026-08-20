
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


#define HCI_FC_ENV_ADDR                                               0XC00078E4
#define LD_ACL_ENV_ADDR                                               0XC00051A0
#define BT_UTIL_BUF_ENV_ADDR                                          0XC0004BE0
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC00055C8
#define DBG_STATE_ADDR                                                0XC0007AEE
#define LC_STATE_ADDR                                                 0XC00050E8
#define LD_SCO_ENV_ADDR                                               0XC0005524
#define RX_MONITOR_ADDR                                               0XC0008600
#define LC_ENV_ADDR                                                   0XC00050A8
#define LM_ENV_ADDR                                                   0XC0004E14
#define HCI_ENV_ADDR                                                  0XC00077DC
#define LC_SCO_ENV_ADDR                                               0XC0005084
#define LLM_ENV_ADDR                                                  0XC00059B4
#define LD_ENV_ADDR                                                   0XC0005134
#define RWIP_ENV_ADDR                                                 0XC00086D4
#define BLE_RX_MONITOR_ADDR                                           0XC00084C0
#define LLC_ENV_ADDR                                                  0XC00066FC
#define RWIP_RF_ADDR                                                  0XC0008670
#define LD_ACL_METRICS_ADDR                                           0XC00051B4
#define RF_RX_HWGAIN_TBL_ADDR                                         0XC000499F
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC00048BD
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC00083F8
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC0007B08
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC00079A4
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC0007A4C
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC0007A30
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC0007A0C
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC0007B38
#define DATA_BACKUP_CNT_ADDR                                          0XC0004070
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0XC0004074
#define DATA_BACKUP_VAL_PTR_ADDR                                      0XC0004078
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC00048BD
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC0004963
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC0004981
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0XC00048CD
#define PCM_NEED_START_FLAG_ADDR                                      0XC000556C
#define RT_SLEEP_FLAG_CLEAR_ADDR                                      0XC0008F44
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC0008404
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC000475A
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004909
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC00079CA
#define LLD_CON_ENV_ADDR                                              0XC0006C38
#define LLD_ISO_ENV_ADDR                                              0XC0006C88
#define __STACKLIMIT_ADDR                                             0XC00090A8
#define PER_MONITOR_PARAMS_ADDR                                       0XC0004754
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC00050BC
#define SCH_PROG_DBG_ENV_ADDR                                         0XC000763C
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC0004945
#define RX_MONITOR_3M_RXGAIN_ADDR                                     0XC00049F1
#define CON_LATENCY_APPLY_ADDR                                        0XC000477C
#define LLD_PER_ADV_ENV_ADDR                                          0XC0006B84
#define LE_CON_SKIP_3_INTERVAL_ADDR                                   0XC0006C34
#define LLD_BIS_ENV_ADDR                                              0XC0006FF4
#define LLD_BIG_ENV_ADDR                                              0XC0006FE4
#define LLD_CIS_ENV_ADDR                                              0XC0006F94
#define LLD_CIG_ENV_ADDR                                              0XC0006F84
#define RF_BLE_TX_PW_CONV_TBL_ADDR                                    0XC00048AE
#define LLD_ADV_BT2MCU_INTERSYS1_ADDR                                 0XC0006AA4
#define LLD_CON_BT2MCU_INTERSYS1_ADDR                                 0XC0006AAC
#define SENS2BT_EN_ADDR                                               0XC0004050
#define DBG_BT_SCHE_SETTING_COEX_CIS_ADDR                             0XC0007A72
#define DBG_BT_SCHE_SETTING_COEX_BIS_ADDR                             0XC0007A64
#define ANTSYS_VND_OPS_ADDR                                           0XC00040A4
#define ANTSYS_CORE_CALLBACKS_ADDR                                    0XC0004080

//commit 81abe4fe366310c288b8c87da3060b1170f1c320
//Author: Leo <junhongliu@bestechnic.com>
//Date:   Wed Feb 21 10:23:05 2024 +0800
//    2007P_t2_rom
//    
//    Change-Id: Ie9af3b880d7539525afd78923bd4fa203feda59e

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit 81abe4fe366310c288b8c87da3060b1170f1c320"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: Leo <junhongliu@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Wed Feb 21 10:23:05 2024 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "2007P_t2_rom  Change-Id: Ie9af3b880d7539525afd78923bd4fa203feda59e "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2024-02-21 10:34:54"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "Leo"
#endif

#endif
