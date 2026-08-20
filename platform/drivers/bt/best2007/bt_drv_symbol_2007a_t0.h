
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_2007A_T0_SYMBOL_H__
#define  __BT_CONTROLLER_2007A_T0_SYMBOL_H__

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD_2007A_T0                                    0XD6
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD_2007A_T0                                  0XBE
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD_2007A_T0                                    0XE0
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD_2007A_T0                                  0XA8
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD_2007A_T0                                    0XBA
// bt_util_buf_env_tag/acl_rx_free
#define OFF_ARF_IN_BUBET_BT_2007A_T0                                  0X14
// bt_util_buf_env_tag/acl_tx_free
#define OFF_ATF_IN_BUBET_BT_2007A_T0                                  0X28
// ble_util_buf_env_tag/acl_tx_free
#define OFF_ATF_IN_BUBET_BLE_2007A_T0                                 0X28
// dbg_bt_sche_setting_cmd/music_playing_link
#define OFF_MPL_IN_DBSSC_DBG_2007A_T0                                 0XA
// dbg_bt_sche_setting_cmd/acl_slot_in_ibrt_mode
#define OFF_ASIIM_IN_DBSSC_DBG_2007A_T0                               0XC
// dbg_bt_sche_setting_cmd/acl_interv_in_ibrt_normal_mode
#define OFF_AIIINM_IN_DBSSC_DBG_2007A_T0                              0X2
// dbg_bt_common_setting_cmd/trace_level
#define OFF_TL_IN_DBCSC_DBG_2007A_T0                                  0X8
// ld_bes_bt_env_tag/tws_device_env/link_id
#define OFF_LI_IN_LBBET_LD_2007A_T0                                   0X12
// dbg_bt_ibrt_setting_cmd/accept_remote_enter_sniff
#define OFF_ARES_IN_DBISC_DBG_2007A_T0                                0XF
// dbg_bt_ibrt_setting_cmd/ibrt_second_sco_decision
#define OFF_ISSD_IN_DBISC_DBG_2007A_T0                                0XE
// lc_sco_env_tag/p_link_params/link_id
#define OFF_LI_IN_LSET_LC_2007A_T0                                    0X1E
// lc_sco_nego_params_tag/air_params_received/t_esco
#define OFF_TE_IN_LSNPT_LC_2007A_T0                                   0X45
// lc_sco_nego_params_tag/air_params_received/m2s_pkt_type
#define OFF_MPT_IN_LSNPT_LC_2007A_T0                                  0X47
// lc_sco_nego_params_tag/air_params_received/air_mode
#define OFF_AM_IN_LSNPT_LC_2007A_T0                                   0X4E
// dbg_bt_hw_feat_setting_cmd/bt_sync_swagc_en
#define OFF_BSSE_IN_DBHFSC_DBG_2007A_T0                               0XF
// dbg_bt_hw_feat_setting_cmd/le_sync_swagc_en
#define OFF_LSSE_IN_DBHFSC_DBG_2007A_T0                               0X10
// rwip_env_tag/lp_clk
#define OFF_LC_IN_RET_RWIP_2007A_T0                                   0X1EC
// rwip_env_tag/last_bt_samp_time/hs
#define OFF_H_IN_RET_RWIP_0_2007A_T0                                  0X1C
// rwip_env_tag/last_bt_samp_time/hus
#define OFF_H_IN_RET_RWIP_1_2007A_T0                                  0X20
// rwip_env_tag/last_us_samp_time
#define OFF_LUST_IN_RET_RWIP_2007A_T0                                 0X24
// lld_cis_env/grp_hdl
#define OFF_GH_IN_LCE_LLD_2007A_T0                                    0X1A
// lld_cig_env/anchor_hs
#define OFF_AH_IN_LCE_LLD_0_2007A_T0                                  0X74
// lld_cig_env/anchor_hus
#define OFF_AH_IN_LCE_LLD_1_2007A_T0                                  0X78
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD_2007A_T0                                    0X86
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD_2007A_T0                                    0X1C
// lld_big_env/anchor_hs
#define OFF_AH_IN_LBE_LLD_0_2007A_T0                                  0X94
// lld_big_env/anchor_hus
#define OFF_AH_IN_LBE_LLD_1_2007A_T0                                  0X98
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD_2007A_T0                                    0X88


#define HCI_FC_ENV_2007A_T0_ADDR                                      0XC00083F0
#define LD_ACL_ENV_2007A_T0_ADDR                                      0XC00057A4
#define BT_UTIL_BUF_ENV_2007A_T0_ADDR                                 0XC0004CB8
#define BLE_UTIL_BUF_ENV_2007A_T0_ADDR                                0XC0005B68
#define LD_BES_BT_ENV_2007A_T0_ADDR                                   0XC0005920
#define DBG_STATE_2007A_T0_ADDR                                       0XC000855C
#define LC_STATE_2007A_T0_ADDR                                        0XC000513C
#define LD_SCO_ENV_2007A_T0_ADDR                                      0XC00057C0
#define RX_MONITOR_2007A_T0_ADDR                                      0XC0008D54
#define LC_ENV_2007A_T0_ADDR                                          0XC0005118
#define LM_NB_SYNC_ACTIVE_2007A_T0_ADDR                               0XC0005112
#define LM_ENV_2007A_T0_ADDR                                          0XC0004E88
#define HCI_ENV_2007A_T0_ADDR                                         0XC00082E8
#define LC_SCO_ENV_2007A_T0_ADDR                                      0XC00050F4
#define LLM_ENV_2007A_T0_ADDR                                         0XC0005F78
#define LD_ENV_2007A_T0_ADDR                                          0XC0005414
#define RWIP_ENV_2007A_T0_ADDR                                        0XC0008F20
#define BLE_RX_MONITOR_2007A_T0_ADDR                                  0XC0008CD4
#define LLC_ENV_2007A_T0_ADDR                                         0XC0007368
#define RWIP_RF_2007A_T0_ADDR                                         0XC0008EBC
#define LD_ACL_METRICS_2007A_T0_ADDR                                  0XC0005458
#define RF_RX_HWGAIN_TBL_2007A_T0_ADDR                                0XC000499C
#define RF_HWAGC_RSSI_CORRECT_TBL_2007A_T0_ADDR                       0XC00048AC
#define RF_RX_GAIN_FIXED_TBL_2007A_T0_ADDR                            0XC0008C90
#define HCI_DBG_EBQ_TEST_MODE_2007A_T0_ADDR                           0XC0008648
#define DBG_BT_COMMON_SETTING_2007A_T0_ADDR                           0XC00085E8
#define DBG_BT_SCHE_SETTING_2007A_T0_ADDR                             0XC0008678
#define DBG_BT_IBRT_SETTING_2007A_T0_ADDR                             0XC00084C4
#define DBG_BT_HW_FEAT_SETTING_2007A_T0_ADDR                          0XC0008594
#define HCI_DBG_SET_SW_RSSI_2007A_T0_ADDR                             0XC0008690
#define RWIP_PROG_DELAY_2007A_T0_ADDR                                 0XC0008F1C
#define DATA_BACKUP_CNT_2007A_T0_ADDR                                 0XC0004070
#define DATA_BACKUP_ADDR_PTR_2007A_T0_ADDR                            0XC0004074
#define DATA_BACKUP_VAL_PTR_2007A_T0_ADDR                             0XC0004078
#define SCH_MULTI_IBRT_ADJUST_ENV_2007A_T0_ADDR                       0XC00082A0
#define RF_HWAGC_RSSI_CORRECT_TBL_2007A_T0_ADDR                       0XC00048AC
#define RF_RX_GAIN_THS_TBL_LE_2007A_T0_ADDR                           0XC000495C
#define RF_RX_GAIN_THS_TBL_LE_2M_2007A_T0_ADDR                        0XC000497C
#define RF_RPL_TX_PW_CONV_TBL_2007A_T0_ADDR                           0XC00048BC
#define REPLACE_MOBILE_ADDR_2007A_T0_ADDR                             0XC00053B8
#define REPLACE_ADDR_VALID_2007A_T0_ADDR                              0XC0004BE6
#define PCM_NEED_START_FLAG_2007A_T0_ADDR                             0XC0004C08
#define RT_SLEEP_FLAG_CLEAR_2007A_T0_ADDR                             0XC0004CA8
#define RF_RX_GAIN_THS_TBL_BT_3M_2007A_T0_ADDR                        0XC0008C70
#define LD_IBRT_ENV_2007A_T0_ADDR                                     0XC0005938
#define LLM_LOCAL_LE_FEATS_2007A_T0_ADDR                              0XC0004780
#define RF_RX_GAIN_THS_TBL_BT_2007A_T0_ADDR                           0XC00048FC
#define DBG_BT_COMMON_SETTING_T2_2007A_T0_ADDR                        0XC0008610
#define LLD_CON_ENV_2007A_T0_ADDR                                     0XC000787C
#define LLD_ISO_ENV_2007A_T0_ADDR                                     0XC00078CC
#define ECC_RX_MONITOR_2007A_T0_ADDR                                  0XC0008C68
#define __STACKLIMIT_2007A_T0_ADDR                                    0XC0009BF8
#define PER_MONITOR_PARAMS_2007A_T0_ADDR                              0XC0004778
#define RF_RX_GAIN_THS_TBL_ECC_2007A_T0_ADDR                          0XC000493C
#define LLD_BIS_ENV_2007A_T0_ADDR                                     0XC0007E58
#define LLD_BIG_ENV_2007A_T0_ADDR                                     0XC0007E38
#define LLD_CIS_ENV_2007A_T0_ADDR                                     0XC0007DE8
#define LLD_CIG_ENV_2007A_T0_ADDR                                     0XC0007DC8
#define RX_MONITOR_3M_RXGAIN_2007A_T0_ADDR                            0XC00049E5

#endif