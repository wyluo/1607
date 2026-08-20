
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__


#define HCI_FC_ENV_ADDR                                               0XC000740C
#define LD_ACL_ENV_ADDR                                               0XC0005108
#define BT_UTIL_BUF_ENV_ADDR                                          0XC0004600
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC000533C
#define LD_BES_BT_ENV_ADDR                                            0XC00052A4
#define DBG_STATE_ADDR                                                0XC0007500
#define LC_STATE_ADDR                                                 0XC0004C70
#define LD_SCO_ENV_ADDR                                               0XC0005124
#define RX_MONITOR_ADDR                                               0XC0007F60
#define LC_ENV_ADDR                                                   0XC0004C5C
#define LM_NB_SYNC_ACTIVE_ADDR                                        0XC0004C56
#define LM_ENV_ADDR                                                   0XC0004904
#define LM_KEY_ENV_ADDR                                               0XC0004A74
#define HCI_ENV_ADDR                                                  0XC000732C
#define LC_SCO_ENV_ADDR                                               0XC0004C38
#define LLM_ENV_ADDR                                                  0XC0005860
#define LD_ENV_ADDR                                                   0XC0004D7C
#define RWIP_ENV_ADDR                                                 0XC00080D4
#define BLE_RX_MONITOR_ADDR                                           0XC0007F08
#define LLC_ENV_ADDR                                                  0XC00067C0
#define RWIP_RF_ADDR                                                  0XC000806C
#define LD_ACL_METRICS_ADDR                                           0XC0004DC0
#define RF_RX_HWGAIN_TBL_ADDR                                         0XC00043A6
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC0007EE2
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC00075FC
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC000755C
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC000762C
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC0007486
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC0007530
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC0007654
#define LP_CLK_ADDR                                                   0XC00080D0
#define RWIP_PROG_DELAY_ADDR                                          0XC00080CD
#define DATA_BACKUP_CNT_ADDR                                          0XC0004080
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0XC0004084
#define DATA_BACKUP_VAL_PTR_ADDR                                      0XC0004088
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC0007160
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC000436A
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC0004388
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0XC00042D4
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC0004CD0
#define REPLACE_ADDR_VALID_ADDR                                       0XC0004586
#define PCM_NEED_START_FLAG_ADDR                                      0XC00045C0
#define RT_SLEEP_FLAG_CLEAR_ADDR                                      0XC00045F0
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC0007EC4
#define NORMAL_IQTAB_ADDR                                             0XC0007F30
#define NORMAL_IQTAB_EN_ADDR                                          0XC00045D8
#define POWER_ADJUST_EN_ADDR                                          0XC00045DC
#define LD_IBRT_ENV_ADDR                                              0XC00052B8
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC0004290
#define ISOOHCI_ENV_ADDR                                              0XC00071A4
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004310
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC00075AA
#define LLD_CON_ENV_ADDR                                              0XC0006C04
#define POWER_ADJUST_EN_ADDR                                          0XC00045DC
#define LLD_ISO_ENV_ADDR                                              0XC0006C44
#define ECC_RX_MONITOR_ADDR                                           0XC0007EBC
#define __STACKLIMIT_ADDR                                             0XC0008CD8
#define PER_MONITOR_PARAMS_ADDR                                       0XC0004282
#define TX_POWER_VAL_BKUP_ADDR                                        0XC000801C
#define DBG_ENV_ADDR                                                  0XC00076C4
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC000434C
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC0004584
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC00075AA
#define RX_RECORD_ADDR                                                0XC0005168
#define SCH_PROG_DBG_ENV_ADDR                                         0XC0006E84
#define LLD_PER_ADV_ENV_ADDR                                          0XC0006B6C
#define HCI_DBG_BLE_ADDR                                              0XC00074EC
#define LLD_ENV_ADDR                                                  0XC0006A58
#define RWIP_RST_STATE_ADDR                                           0XC00080CC
#define SENS2BT_EN_ADDR                                               0XC00045ED

//commit ab2f451f0700e476c575b2b703217c9440fb2638
//Author: qiuyimei <yimeiqiu@bestechnic.com>
//Date:   Wed Jan 31 14:02:45 2024 +0800
//    fix ack miss caused by sniff shced just 1 attemp in sco
//    
//    Change-Id: I6d231ece7544e1ea6d9b5987bf1dab89f9f19338

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit ab2f451f0700e476c575b2b703217c9440fb2638"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: qiuyimei <yimeiqiu@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Wed Jan 31 14:02:45 2024 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "fix ack miss caused by sniff shced just 1 attemp in sco  Change-Id: I6d231ece7544e1ea6d9b5987bf1dab89f9f19338 "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2024-01-31 14:04:12"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "qiuyimei"
#endif

#endif
