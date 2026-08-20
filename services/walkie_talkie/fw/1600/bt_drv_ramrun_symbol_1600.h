
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__


#define HCI_FC_ENV_ADDR                                               0XC0547BF8
#define LD_ACL_ENV_ADDR                                               0XC0545B84
#define BT_UTIL_BUF_ENV_ADDR                                          0XC05452BC
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC0545DA0
#define LD_BES_BT_ENV_ADDR                                            0XC0545D0C
#define DBG_STATE_ADDR                                                0XC0547CF8
#define LC_STATE_ADDR                                                 0XC0545870
#define LD_SCO_ENV_ADDR                                               0XC0545B98
#define RX_MONITOR_ADDR                                               0XC0548568
#define LC_ENV_ADDR                                                   0XC0545864
#define LM_NB_SYNC_ACTIVE_ADDR                                        0XC054585E
#define LM_ENV_ADDR                                                   0XC05455A8
#define LM_KEY_ENV_ADDR                                               0XC05456EC
#define HCI_ENV_ADDR                                                  0XC0547B14
#define LC_SCO_ENV_ADDR                                               0XC0545840
#define LLM_ENV_ADDR                                                  0XC05462A4
#define LD_ENV_ADDR                                                   0XC0545938
#define RWIP_ENV_ADDR                                                 0XC05486E8
#define BLE_RX_MONITOR_ADDR                                           0XC0548510
#define LLC_ENV_ADDR                                                  0XC0546FC4
#define RWIP_RF_ADDR                                                  0XC0548650
#define LD_ACL_METRICS_ADDR                                           0XC0545980
#define RF_RX_HWGAIN_TBL_ADDR                                         0XC054440C
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC054431C
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC05484F4
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC0547DF0
#define HOST_REF_CLK_ADDR                                             0XC0545280
#define DBG_TRC_TL_ENV_ADDR                                           0XC0547EC0
#define DBG_TRC_MEM_ENV_ADDR                                          0XC0547ECC
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC0547D5C
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC0547E20
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC0547C7C
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC0547D30
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC0547E48
#define LP_CLK_ADDR                                                   0XC05486E4
#define RWIP_PROG_DELAY_ADDR                                          0XC05486DC
#define DATA_BACKUP_CNT_ADDR                                          0XC0544060
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0XC0544064
#define DATA_BACKUP_VAL_PTR_ADDR                                      0XC0544068
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC0547948
#define RF_HWAGC_RSSI_CORRECT_TBL_ADDR                                0XC054431C
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC05443CC
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC05443EC
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0XC054432C
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC0545894
#define REPLACE_ADDR_VALID_ADDR                                       0XC0544606
#define PCM_NEED_START_FLAG_ADDR                                      0XC0544948
#define RT_SLEEP_FLAG_CLEAR_ADDR                                      0XC05452A8
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC05484D4
#define NORMAL_IQTAB_ADDR                                             0XC0548538
#define NORMAL_IQTAB_EN_ADDR                                          0XC054528C
#define POWER_ADJUST_EN_ADDR                                          0XC0545290
#define LD_IBRT_ENV_ADDR                                              0XC0545D20
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC05442AC
#define ISOOHCI_ENV_ADDR                                              0XC054798C
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC054436C
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC0547DAC
#define LLD_CON_ENV_ADDR                                              0XC0547404
#define POWER_ADJUST_EN_ADDR                                          0XC0545290
#define LLD_ISO_ENV_ADDR                                              0XC0547444
#define ECC_RX_MONITOR_ADDR                                           0XC05484CC
#define __STACKLIMIT_ADDR                                             0XC0549120
#define PER_MONITOR_PARAMS_ADDR                                       0XC054429C
#define TX_POWER_VAL_BKUP_ADDR                                        0XC0548614
#define DBG_TRC_ENV_ADDR                                              0XC0547EDC
#define DBG_ENV_ADDR                                                  0XC0547EE4
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC05443AC
#define BT_TESTMODE_TXPWR_VAL_ADDR                                    0XC054589B
#define BT_TESTMODE_ENABLE_ADDR                                       0XC0545892
#define BT_TESTMODE_ID_ADDR                                           0XC054589A
#define BT_TESTMODE_2EV3_ADDR                                         0XC054589C
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC0544604
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC0547DAC
#define RX_RECORD_ADDR                                                0XC0545BE0
#define SCH_PROG_DBG_ENV_ADDR                                         0XC054767C
#define BTC_PUBLIC_KEY_GENERATE_ENABLE_ADDR                           0XC0544218
#define LLD_PER_ADV_ENV_ADDR                                          0XC054736C
#define HCI_DBG_BLE_ADDR                                              0XC0547CE4
#define LLD_ENV_ADDR                                                  0XC054725C

//commit 9f0a13ceda69df2acafd6e6c42d5feb4f32531cb
//Author: TianxuWu <tianxuwu@bestechnic.com>
//Date:   Mon May 15 11:53:24 2023 +0800
//    [W-T]:Fix sync duration in arbiter larger than in sch plan.
//    
//    Change-Id: I607f945a4451bbafd2acb0b583a6a20c75136364
//    (cherry picked from commit dc6a82c3e649d5900aa4a52cee5af111beff95e9)

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit 9f0a13ceda69df2acafd6e6c42d5feb4f32531cb"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: TianxuWu <tianxuwu@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Mon May 15 11:53:24 2023 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "[W-T]:Fix sync duration in arbiter larger than in sch plan.  Change-Id: I607f945a4451bbafd2acb0b583a6a20c75136364 (cherry picked from commit dc6a82c3e649d5900aa4a52cee5af111beff95e9) "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2023-05-15 13:10:00"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "TianxuWu"
#endif

#endif
