
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_1700_T0_SYMBOL_H__
#define  __BT_CONTROLLER_1700_T0_SYMBOL_H__


#define HCI_FC_ENV_T0_ADDR                                            0X6800A300
#define LD_ACL_ENV_T0_ADDR                                            0X68005754
#define BT_UTIL_BUF_ENV_T0_ADDR                                       0X68004C68
#define BLE_UTIL_BUF_ENV_T0_ADDR                                      0X68005B18
#define LD_BES_BT_ENV_T0_ADDR                                         0X680058D0
#define DBG_STATE_T0_ADDR                                             0X6800A454
#define LC_STATE_T0_ADDR                                              0X680050EC
#define LD_SCO_ENV_T0_ADDR                                            0X68005770
#define RX_MONITOR_T0_ADDR                                            0X6800ABC8
#define LC_ENV_T0_ADDR                                                0X680050C8
#define LM_NB_SYNC_ACTIVE_T0_ADDR                                     0X680050C2
#define LM_ENV_T0_ADDR                                                0X68004E38
#define HCI_ENV_T0_ADDR                                               0X6800A1F8
#define LC_SCO_ENV_T0_ADDR                                            0X680050A4
#define LLM_ENV_T0_ADDR                                               0X68005F28
#define LD_ENV_T0_ADDR                                                0X680053C4
#define RWIP_ENV_T0_ADDR                                              0X6800AD94
#define BLE_RX_MONITOR_T0_ADDR                                        0X6800AB68
#define LLC_ENV_T0_ADDR                                               0X68009220
#define RWIP_RF_T0_ADDR                                               0X6800AD30
#define LD_ACL_METRICS_T0_ADDR                                        0X68005408
#define RF_RX_HWGAIN_TBL_T0_ADDR                                      0X6800499C
#define RF_HWAGC_RSSI_CORRECT_TBL_T0_ADDR                             0X680048AC
#define RF_RX_GAIN_FIXED_TBL_T0_ADDR                                  0X6800AB24
#define HCI_DBG_EBQ_TEST_MODE_T0_ADDR                                 0X6800A514
#define DBG_BT_COMMON_SETTING_T0_ADDR                                 0X6800A4B4
#define DBG_BT_SCHE_SETTING_T0_ADDR                                   0X6800A544
#define DBG_BT_IBRT_SETTING_T0_ADDR                                   0X6800A3BC
#define DBG_BT_HW_FEAT_SETTING_T0_ADDR                                0X6800A48C
#define HCI_DBG_SET_SW_RSSI_T0_ADDR                                   0X6800A55C
#define RWIP_PROG_DELAY_T0_ADDR                                       0X6800AD90
#define DATA_BACKUP_CNT_T0_ADDR                                       0X68004070
#define DATA_BACKUP_ADDR_PTR_T0_ADDR                                  0X68004074
#define DATA_BACKUP_VAL_PTR_T0_ADDR                                   0X68004078
#define SCH_MULTI_IBRT_ADJUST_ENV_T0_ADDR                             0X6800A1B0
#define RF_HWAGC_RSSI_CORRECT_TBL_T0_ADDR                             0X680048AC
#define RF_RX_GAIN_THS_TBL_LE_T0_ADDR                                 0X6800495C
#define RF_RX_GAIN_THS_TBL_LE_2M_T0_ADDR                              0X6800497C
#define RF_RPL_TX_PW_CONV_TBL_T0_ADDR                                 0X680048BC
#define REPLACE_MOBILE_ADDR_T0_ADDR                                   0X68005368
#define REPLACE_ADDR_VALID_T0_ADDR                                    0X68004BAE
#define PCM_NEED_START_FLAG_T0_ADDR                                   0X68004BD0
#define RT_SLEEP_FLAG_CLEAR_T0_ADDR                                   0X68004C58
#define RF_RX_GAIN_THS_TBL_BT_3M_T0_ADDR                              0X6800AB04
#define LD_IBRT_ENV_T0_ADDR                                           0X680058E8
#define LLM_LOCAL_LE_FEATS_T0_ADDR                                    0X68004780
#define RF_RX_GAIN_THS_TBL_BT_T0_ADDR                                 0X680048FC
#define DBG_BT_COMMON_SETTING_T2_T0_ADDR                              0X6800A4DC
#define LLD_CON_ENV_T0_ADDR                                           0X6800973C
#define LLD_ISO_ENV_T0_ADDR                                           0X6800978C
#define ECC_RX_MONITOR_T0_ADDR                                        0X6800AAFC
#define __STACKLIMIT_T0_ADDR                                          0X6800B930
#define PER_MONITOR_PARAMS_T0_ADDR                                    0X68004778
#define SENS2BT_EN_T0_ADDR                                            0X68004050
#define RF_RX_GAIN_THS_TBL_ECC_T0_ADDR                                0X6800493C
#define RX_MONITOR_3M_RXGAIN_T0_ADDR                                  0X680049E5
#define LLD_CIG_ENV_T0_ADDR                                           0X68009C88
#define LLD_CIS_ENV_T0_ADDR                                           0X68009CA8
#define LLD_BIS_ENV_T0_ADDR                                           0X68009D18
#define LLD_BIG_ENV_T0_ADDR                                           0X68009CF8

/*****   Macro Definition of Relative Offset of Variables   *****/

// ld_acl_env_tag/rssi_record
#define OFF_RR_IN_LAET_LD_T0                                          0XD6
// ld_acl_env_tag/last_sync_bit_off
#define OFF_LSBO_IN_LAET_LD_T0                                        0XBE
// ld_acl_env_tag/t_poll
#define OFF_TP_IN_LAET_LD_T0                                          0XE0
// ld_acl_env_tag/last_sync_clk_off
#define OFF_LSCO_IN_LAET_LD_T0                                        0XA8
// ld_acl_env_tag/rxbit_1us
#define OFF_R1_IN_LAET_LD_T0                                          0XBA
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
#define OFF_LC_IN_RET_RWIP_T0                                         0X200
// rwip_env_tag/last_bt_samp_time/hs
#define OFF_H_IN_RET_RWIP_0_T0                                        0X1C
// rwip_env_tag/last_bt_samp_time/hus
#define OFF_H_IN_RET_RWIP_1_T0                                        0X20
// rwip_env_tag/last_us_samp_time
#define OFF_LUST_IN_RET_RWIP_T0                                       0X24
// lld_cis_env/grp_hdl
#define OFF_GH_IN_LCE_LLD_T0                                          0X1A
// lld_cig_env/anchor_hs
#define OFF_AH_IN_LCE_LLD_0_T0                                        0X74
// lld_cig_env/anchor_hus
#define OFF_AH_IN_LCE_LLD_1_T0                                        0X78
// lld_cig_env/iso_interval
#define OFF_II_IN_LCE_LLD_T0                                          0X86
// lld_bis_env/grp_hdl
#define OFF_GH_IN_LBE_LLD_T0                                          0X1C
// lld_big_env/anchor_hs
#define OFF_AH_IN_LBE_LLD_0_T0                                        0XD4
// lld_big_env/anchor_hus
#define OFF_AH_IN_LBE_LLD_1_T0                                        0XD8
// lld_big_env/iso_interval
#define OFF_II_IN_LBE_LLD_T0                                          0XC8


#endif