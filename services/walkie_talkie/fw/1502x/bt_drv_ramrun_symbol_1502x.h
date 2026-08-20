
/*******************************************************************************************************************************/
/*********************************************bt controller symbol**************************************************************/

#ifndef  __BT_CONTROLLER_SYMBOL_H__
#define  __BT_CONTROLLER_SYMBOL_H__


#define HCI_FC_ENV_ADDR                                               0XC0007270
#define LD_ACL_ENV_ADDR                                               0XC000511C
#define BT_UTIL_BUF_ENV_ADDR                                          0XC000460C
#define BLE_UTIL_BUF_ENV_ADDR                                         0XC0005350
#define LD_BES_BT_ENV_ADDR                                            0XC00052B8
#define DBG_STATE_ADDR                                                0XC000736C
#define LC_STATE_ADDR                                                 0XC0004C84
#define LD_SCO_ENV_ADDR                                               0XC0005138
#define RX_MONITOR_ADDR                                               0XC0007BC0
#define LC_ENV_ADDR                                                   0XC0004C70
#define LM_NB_SYNC_ACTIVE_ADDR                                        0XC0004C6A
#define LM_ENV_ADDR                                                   0XC0004918
#define LM_KEY_ENV_ADDR                                               0XC0004A88
#define HCI_ENV_ADDR                                                  0XC000717C
#define LC_SCO_ENV_ADDR                                               0XC0004C4C
#define LLM_ENV_ADDR                                                  0XC0005874
#define LD_ENV_ADDR                                                   0XC0004D90
#define RWIP_ENV_ADDR                                                 0XC0007D34
#define BLE_RX_MONITOR_ADDR                                           0XC0007B68
#define LLC_ENV_ADDR                                                  0XC0006614
#define RWIP_RF_ADDR                                                  0XC0007CCC
#define LD_ACL_METRICS_ADDR                                           0XC0004DD4
#define RF_RX_HWGAIN_TBL_ADDR                                         0XC00043AA
#define RF_RX_GAIN_FIXED_TBL_ADDR                                     0XC0007B42
#define HCI_DBG_EBQ_TEST_MODE_ADDR                                    0XC0007460
#define HOST_REF_CLK_ADDR                                             0XC00045DC
#define DBG_TRC_TL_ENV_ADDR                                           0XC0007526
#define DBG_TRC_MEM_ENV_ADDR                                          0XC0007530
#define DBG_BT_COMMON_SETTING_ADDR                                    0XC00073C8
#define DBG_BT_SCHE_SETTING_ADDR                                      0XC0007490
#define DBG_BT_IBRT_SETTING_ADDR                                      0XC00072F2
#define DBG_BT_HW_FEAT_SETTING_ADDR                                   0XC000739C
#define HCI_DBG_SET_SW_RSSI_ADDR                                      0XC00074B8
#define LP_CLK_ADDR                                                   0XC0007D30
#define RWIP_PROG_DELAY_ADDR                                          0XC0007D2D
#define DATA_BACKUP_CNT_ADDR                                          0XC0004080
#define DATA_BACKUP_ADDR_PTR_ADDR                                     0XC0004084
#define DATA_BACKUP_VAL_PTR_ADDR                                      0XC0004088
#define SCH_MULTI_IBRT_ADJUST_ENV_ADDR                                0XC0006FB0
#define RF_RX_GAIN_THS_TBL_LE_ADDR                                    0XC000436E
#define RF_RX_GAIN_THS_TBL_LE_2M_ADDR                                 0XC000438C
#define RF_RPL_TX_PW_CONV_TBL_ADDR                                    0XC00042D8
#define REPLACE_MOBILE_ADDR_ADDR                                      0XC0004CE4
#define REPLACE_ADDR_VALID_ADDR                                       0XC000458E
#define PCM_NEED_START_FLAG_ADDR                                      0XC00045C8
#define RT_SLEEP_FLAG_CLEAR_ADDR                                      0XC00045FC
#define RF_RX_GAIN_THS_TBL_BT_3M_ADDR                                 0XC0007B24
#define NORMAL_IQTAB_ADDR                                             0XC0007B90
#define NORMAL_IQTAB_EN_ADDR                                          0XC00045E4
#define POWER_ADJUST_EN_ADDR                                          0XC00045E8
#define LD_IBRT_ENV_ADDR                                              0XC00052CC
#define LLM_LOCAL_LE_FEATS_ADDR                                       0XC0004290
#define ISOOHCI_ENV_ADDR                                              0XC0006FF4
#define RF_RX_GAIN_THS_TBL_BT_ADDR                                    0XC0004314
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC0007416
#define LLD_CON_ENV_ADDR                                              0XC0006A58
#define POWER_ADJUST_EN_ADDR                                          0XC00045E8
#define LLD_ISO_ENV_ADDR                                              0XC0006A98
#define ECC_RX_MONITOR_ADDR                                           0XC0007B1C
#define __STACKLIMIT_ADDR                                             0XC0008920
#define PER_MONITOR_PARAMS_ADDR                                       0XC0004282
#define TX_POWER_VAL_BKUP_ADDR                                        0XC0007C7C
#define DBG_TRC_ENV_ADDR                                              0XC0007540
#define DBG_ENV_ADDR                                                  0XC0007548
#define RF_RX_GAIN_THS_TBL_ECC_ADDR                                   0XC0004350
#define MASTER_CON_SUPPORT_LE_AUDIO_ADDR                              0XC000458C
#define DBG_BT_COMMON_SETTING_T2_ADDR                                 0XC0007416
#define RX_RECORD_ADDR                                                0XC000517C
#define SCH_PROG_DBG_ENV_ADDR                                         0XC0006CD8
#define LLD_PER_ADV_ENV_ADDR                                          0XC00069C0
#define HCI_DBG_BLE_ADDR                                              0XC0007358
#define LLD_ENV_ADDR                                                  0XC00068AC

//commit 0e43c48c9cf7bd1e83630aa2bebf895e592f50f5
//Author: Leo <junhongliu@bestechnic.com>
//Date:   Mon Apr 24 19:41:31 2023 +0800
//    remove EM/RAM pd code to save rom size(2)
//    
//    1.remove dma trans EM to ram function
//    
//    Change-Id: Idae2c492fdb56514b09e23686934f16c55b7986e

#ifndef  BT_CONTROLLER_COMMIT_ID
#define  BT_CONTROLLER_COMMIT_ID                            "commit 0e43c48c9cf7bd1e83630aa2bebf895e592f50f5"
#endif
#ifndef  BT_CONTROLLER_COMMIT_AUTHOR
#define  BT_CONTROLLER_COMMIT_AUTHOR                        "Author: Leo <junhongliu@bestechnic.com>"
#endif
#ifndef  BT_CONTROLLER_COMMIT_DATE
#define  BT_CONTROLLER_COMMIT_DATE                          "Date:   Mon Apr 24 19:41:31 2023 +0800"
#endif
#ifndef  BT_CONTROLLER_COMMIT_MESSAGE
#define  BT_CONTROLLER_COMMIT_MESSAGE                       "remove EM/RAM pd code to save rom size(2)  1.remove dma trans EM to ram function  Change-Id: Idae2c492fdb56514b09e23686934f16c55b7986e "
#endif
#ifndef  BT_CONTROLLER_BUILD_TIME
#define  BT_CONTROLLER_BUILD_TIME                           "2023-05-15 13:08:55"
#endif
#ifndef  BT_CONTROLLER_BUILD_OWNER
#define  BT_CONTROLLER_BUILD_OWNER                          "TianxuWu"
#endif

#endif
