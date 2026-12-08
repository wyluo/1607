/***************************************************************************
 *
 * Copyright 2015-2023 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include <stdlib.h>
#include <stdio.h>
#include <strings.h>
#include "plat_addr_map.h"
#include "cmsis_os2.h"
#include "bwifi_interface.h"
#include "net_misc.h"
#include "net_debug.h"
#include "plat_types.h"
#if (WIFI_STACK_VER == 2) && !defined(FHOST_MASTER)
#include "net_def.h"
#endif
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif
#if LWIP_SUPPORT
#include <netdb.h>
#endif
#ifdef NET_PING_SUPPORT
#include "ping.h"
#endif
#ifdef __SNIFFER_MODE__
#include "bes_sniffer.h"
#endif
#ifdef KERNEL_FREERTOS
#include "task.h"
#endif
#ifdef NET_UNIT_SOCKET_TEST
#include "test_socket.h"
#endif
#include "hal_sysfreq.h"
#include "hal_bootmode.h"

#ifdef WIFI_NET_TOOL_SUPPORT
#include "bwifi_net_tool.h"
#endif
#ifdef LWIP_IPV6_SUPPORT
#include "ipv6_socket.h"
#endif
#ifdef __P2P_MODE_SUPPORT__
#include "bwifi_p2p_interface.h"
#endif
#ifdef SDIO_WIFI_HOST
#include "sdio_host_adapter.h"
#endif
#if LWIP_ETHERNETIF
#include "bwifi_lwip.h"
#endif

#ifdef WFTSF_BASE
#include "hal_wifitsf.h"
#endif

#ifdef IEEE8021X_SUPPORT
#include "wifi_eap_config.h"
#endif

#ifdef __AWARE_MODE_SUPPORT__
#include "bwifi_aware.h"
#ifdef AWARE_BUILD_IN_APP
#include "nan_app/nan_ios_app.h"
#endif
#endif

#define HW_READ_REG(a) *(volatile uint32_t *)(a)
#define HW_WRITE_REG(a,v) *(volatile uint32_t *)(a) = v

#ifdef UTILS_ESHELL_EN
#ifdef KERNEL_FREERTOS
#include "FreeRTOS.h"
#include "task.h"
#endif
#define tskRUNNING_CHAR     ( 'X' )
#define tskBLOCKED_CHAR     ( 'B' )
#define tskREADY_CHAR       ( 'R' )
#define tskDELETED_CHAR     ( 'D' )
#define tskSUSPENDED_CHAR   ( 'S' )

POSSIBLY_UNUSED
static uint32_t eshell_strtoul(char *str)
{
    int base = 10;
    if (strstr(str, "0x"))
        base = 16;
    return (uint32_t)strtoul(str, NULL, base);
}

void show_Runtime_Stat(int argc, char *argv[])
{
#ifdef KERNEL_FREERTOS
    uint8_t x;
    uint32_t ulRunTimeTick,uxArraySize;
    uxArraySize = uxTaskGetNumberOfTasks();
    TaskStatus_t * pxTaskStatusArray = pvPortMalloc( uxArraySize * sizeof( TaskStatus_t ) );
    if( pxTaskStatusArray != NULL )
    {
        /* Generate the (binary) data. */
        uxArraySize = uxTaskGetSystemState( pxTaskStatusArray, uxArraySize, &ulRunTimeTick );
        TRACE(0, "%-15.15s %-10.10s %-10.10s %-10.10s %-10.10s %-10.10s %-10.10s %-10.10s",
              "TskName","TskNum","TskState","TskPrio","StackBase","TcbAddr","MinFreeStk","CPU Usage");
        POSSIBLY_UNUSED char cStatus;
        for(x = 0;x < uxArraySize; x++)
        {
            switch( pxTaskStatusArray[ x ].eCurrentState )
            {
                case eRunning:      cStatus = tskRUNNING_CHAR;
                                    break;
                case eReady:        cStatus = tskREADY_CHAR;
                                    break;
                case eBlocked:      cStatus = tskBLOCKED_CHAR;
                                    break;
                case eSuspended:    cStatus = tskSUSPENDED_CHAR;
                                    break;
                case eDeleted:      cStatus = tskDELETED_CHAR;
                                    break;
                case eInvalid:      /* Fall through. */
                default:            cStatus = ( char ) 0x00;
                                    break;
            }
            TRACE(0, "%-15.15s %-10.1d %-10c %-10.1d 0x%x 0x%x %-10.1d %0.2f%%",
                  pxTaskStatusArray[x].pcTaskName,
                  (int)pxTaskStatusArray[x].xTaskNumber,
                  cStatus,
                  (int)pxTaskStatusArray[x].uxCurrentPriority,
                  ( unsigned int )pxTaskStatusArray[x].pxStackBase,
                  ( unsigned int )pxTaskStatusArray[x].xHandle,
                  (int)pxTaskStatusArray[x].usStackHighWaterMark,
                  (double)((float)pxTaskStatusArray[x].ulRunTimeCounter*1.0/ulRunTimeTick*100));
        }
        TRACE(0, "freeHeapSize:%u, minimumEver:%u", xPortGetFreeHeapSize(), xPortGetMinimumEverFreeHeapSize());
        TRACE(0, "dump task ok!");
    }
    vPortFree( pxTaskStatusArray );
#if 0
    static char task_memory[2048] = {0};
    int i = 0, len = 0;
    char buf[49] = {0};

    memset(task_memory, 0, sizeof(task_memory));
    vTaskGetRunTimeStats(task_memory);
    len = strlen(task_memory);

    hal_trace_flush_buffer();
    eshell_putstring("run time info: len %d\n", len);
    for (i = 0; i < len; i += 48) {
        memset(buf, 0, 49);
        memcpy(buf, &task_memory[i], 48);
        eshell_putstring("%s", buf);
    }
    eshell_putstring("\n");
    hal_trace_flush_buffer();
    eshell_putstring("run time info end\n");
#endif
#endif

#ifdef KERNEL_LITEOS_M
    extern uint32_t OsGetAllTskInfo(void);
    OsGetAllTskInfo();
#endif

#ifdef KERNEL_RTX5
    extern void rtx_show_all_threads(void);
    rtx_show_all_threads();
#endif

#ifdef KERNEL_RHINO
    extern void debug_task_overview(int (*print_func)(const char *fmt, ...));
    debug_task_overview(printf);
#endif
}

void show_free_heap_size(int argc, char *argv[])
{
#if defined(KERNEL_FREERTOS) && !defined(MODULE_KERNEL_STUB)
    int TotalSz = -1;
    int FreeSz = -1;
    int UsedSz = -1;
    int SucAllocNum = -1;
    int SucFreeNum = -1;
    int MinFreeSz = -1;
    int MaxFreeBlkSz = -1;
    int MinFreeBlkSz = -1;
    int BlkNum = -1;

    HeapStats_t pxHeapStats;
    vPortGetHeapStats(&pxHeapStats);
    extern size_t xPortGetTotalHeapSize( void );

    TotalSz = (int)xPortGetTotalHeapSize();
    FreeSz = (int)pxHeapStats.xAvailableHeapSpaceInBytes;
    UsedSz = TotalSz - FreeSz;
    SucAllocNum = (int)pxHeapStats.xNumberOfSuccessfulAllocations;
    SucFreeNum = (int)pxHeapStats.xNumberOfSuccessfulFrees;
    MinFreeSz = (int)pxHeapStats.xMinimumEverFreeBytesRemaining;
    MaxFreeBlkSz = (int)pxHeapStats.xSizeOfLargestFreeBlockInBytes;
    MinFreeBlkSz = (int)pxHeapStats.xSizeOfSmallestFreeBlockInBytes;
    BlkNum = (int)pxHeapStats.xNumberOfFreeBlocks;
    eshell_putstring("-------------------------------------------------------------------------------------------------\r\n");
    eshell_putstring("[HEAP]| TotalSz      | FreeSz       | UsedSz       | MinFreeSz    | SucAllocNum  | SucFreeNum   |\r\n");
    eshell_putstring("      | 0x%08X   | 0x%08X   | 0x%08X   | 0x%08X   | 0x%08X   | 0x%08X   |\r\n",
                    TotalSz,   FreeSz,    UsedSz,    MinFreeSz, SucAllocNum,   SucFreeNum);
    eshell_putstring("      -------------------------------------------------------------------------------------------\r\n");
    eshell_putstring("      | BlkNum       | MaxFreeBlkSz | MinFreeBlkSz |\r\n");
    eshell_putstring("      | 0x%08X   | 0x%08X   | 0x%08X   |\r\n",
                    BlkNum,        MaxFreeBlkSz,  MinFreeBlkSz);
    eshell_putstring("----------------------------------------------------\r\n");
#endif /* KERNEL_FREERTOS */

#ifdef KERNEL_LITEOS_M
    extern uint32_t LOS_MemPoolList(void);
    LOS_MemPoolList();
#endif

#ifdef KERNEL_RHINO
    extern uint32_t dumpsys_mm_overview_func(uint32_t len);
    dumpsys_mm_overview_func(1);
#endif
}

static void do_show_system_info(int argc, char *argv[])
{
    eshell_putstring("========== Heap Info  ==========\r\n");
    show_free_heap_size(argc,argv);

    eshell_putstring("========== Task Info  =========\r\n");
    show_Runtime_Stat(argc,argv);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "dbgsys", "debug system", do_show_system_info);

#if !defined(FHOST_DEVICE)
static void do_init(int argc, char *argv[])
{
    int ret = bwifi_init();

    if (ret == 0)
        eshell_putstring("%s OK\r\n",__func__);
    else
        eshell_putstring("%s FAIL!\r\n",__func__);
}

static void do_deinit(int argc, char *argv[])
{
    int ret;
    uint8_t flag = 0;

    if (argc > 1)
        flag = atoi(argv[1]);

    ret = bwifi_deinit(flag);
    if (ret == 0)
        eshell_putstring("%s OK\r\n",__func__);
    else
        eshell_putstring("%s FAIL!\r\n",__func__);
}

static BWIFI_SEC_TYPE_T string_to_security(char *str)
{
    if (!strcmp(str, "wep40")) {
        return BWIFI_SECURITY_WEP40;
    } else if (!strcmp(str, "wep104")) {
        return BWIFI_SECURITY_WEP104;
    } else if (!strcmp(str, "wpa")) {
        return BWIFI_SECURITY_WPA;
    } else if (!strcmp(str, "wpa2")) {
        return BWIFI_SECURITY_WPA2;
    } else if (!strcmp(str, "wpa-wpa2")) {
        return BWIFI_SECURITY_WPA_WPA2;
    } else if (!strcmp(str, "wpa3")) {
        return BWIFI_SECURITY_WPA3_SAE;
    } else if (!strcmp(str, "wpa2-wpa3")) {
        return BWIFI_SECURITY_WPA3_SAE_WPA2;
    } else {
        return BWIFI_SECURITY_UNSPEC;
    }
}

static BWIFI_MFP_OPTION_T string_to_mfp(char *str)
{
    if (!strcmp(str, "disable")) {
        return BWIFI_MFP_DISABLE;
    } else if (!strcmp(str, "enable")) {
        return BWIFI_MFP_ENABLE;
    } else if (!strcmp(str, "required")) {
        return BWIFI_MFP_REQUIRED;
    } else {
        return BWIFI_MFP_DEFAULT;
    }
}

static void do_conn(int argc, char *argv[])
{
    int ret = -1;
    char *ssid = NULL;
    char *passwd = NULL;
    int8_t wep_keyid = 0;
    u8 hidden = 0;
    u8 bssid[ETH_ALEN];
    struct bwifi_connect_config_extra extra = {0};

    if (bwifi_init_done() == false) {
        eshell_putstring("wifi is not ready\r\n");
        return;
    }

    if (argc <= 1) {
        return;
    }

    if (argc > 1) {
        ssid = argv[1];
    }

    if (argc > 2) {
        passwd = argv[2];
    }

    if (argc > 3) {
        if (!strcmp(argv[3], "hidden")) {
            hidden = 1;
        }
    }

    if (argc > 4 && strlen(argv[4])==17) {
        str2mac(argv[4], bssid);
        if (!net_is_valid_mac(bssid)) {
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }
    } else {
        memset(bssid, 0, ETH_ALEN);
    }

    if (argc > 5) {
        wep_keyid = atoi(argv[5]);
    }

    extra.mfp = BWIFI_MFP_DEFAULT;
    extra.sec_type = BWIFI_SECURITY_UNSPEC;
    for (int i = 2; i < argc; i++) {
        if (!strncmp(argv[i], "MFP=", 4)) {
            extra.mfp = string_to_mfp(argv[i] + 4);
        }
        if (!strncmp(argv[i], "SEC=", 4)) {
            extra.sec_type = string_to_security(argv[i] + 4);
        }
        if (!strncmp(argv[i], "CHANNEL=", 8)) {
            struct bwifi_quick_connect_config quick_config = {0};

            if (strlen(ssid) > SSID_MAX_LEN) {
                eshell_putstring("Invalid SSID length!\n");
                goto finish;
            }
            quick_config.config.ssid_len = strlen(ssid);
            memcpy(quick_config.config.ssid, ssid, strlen(ssid));
            memcpy(quick_config.config.bssid, bssid, ETH_ALEN);
            strncpy((char *)quick_config.config.passwd, passwd, sizeof(quick_config.config.passwd) - 1);
            quick_config.channel = atoi(argv[i] + 8);
            ret = bwifi_quick_connect(&quick_config);
            goto finish;
        }
    }

    ret = bwifi_connect_to_ssid(ssid, passwd, wep_keyid, hidden, bssid, &extra);

finish:
    if (ret) {
        eshell_putstring("connect to %s failed, ret:%d\r\n", ssid, ret);
    } else {
        eshell_putstring("connect to %s success\r\n", ssid);
    }
}

#ifdef IEEE8021X_SUPPORT
static void do_eap_config_set(int argc, char *argv[])
{
    wifi_eap_config_set(CLIENT_CERT_DEMO, CLIENT_KEY_DEMO);
}

static void do_eap_conn(int argc, char *argv[])
{
    int ret = -1;
    char *ssid = NULL;
    BWIFI_EAP_TYPE_T eap_type = BWIFI_EAP_NONE;
    BWIFI_EAP_TYPE_T phase2_type = BWIFI_EAP_NONE;
    char *identity = NULL;
    char *passwd = NULL;

    if (bwifi_init_done() == 0)
    {
        eshell_putstring("wifi is not ready\r\n");
        return;
    }

    if (argc <= 1)
        return;

    if (argc > 1)
        ssid = argv[1];

    if (argc > 2) {
        if (strcmp(argv[2], "eap_peap") == 0)
            eap_type = BWIFI_EAP_PEAP;
        else if (strcmp(argv[2], "eap_tls") == 0)
            eap_type = BWIFI_EAP_TLS;
    }

    if (argc > 3)
        identity = argv[3];

    if (argc > 4)
        passwd = argv[4];

    if (argc > 5) {
        if (strcmp(argv[5], "eap_md5") == 0)
            phase2_type = BWIFI_EAP_MD5;
        else if (strcmp(argv[5], "eap_gtc") == 0)
            phase2_type = BWIFI_EAP_GTC;
        else if (strcmp(argv[5], "eap_mschapv2") == 0)
            phase2_type = BWIFI_EAP_MSCHAPV2;
    }

    ret = bwifi_connect_to_ssid_with_enterprise(ssid, identity, passwd, eap_type, phase2_type);
    if (ret) {
        eshell_putstring("connect to %s failed, ret:%d\r\n", ssid, ret);
    } else {
        eshell_putstring("connect to %s success\r\n", ssid);
    }

}
#endif

static void do_scan(int argc, char *argv[])
{
    int i;
    int ret = 0;
    struct bwifi_ssid *scan_ssid, *prev_scan_ssid;
    struct bwifi_scan_config scan_config = {0};
    struct bwifi_bss_info *scan_result;

    if (bwifi_init_done() == false) {
        eshell_putstring("wifi is not ready\r\n");
        return;
    }

    if (argc == 1) {
        ret = bwifi_scan();
        if (ret < 0) {
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }
        eshell_putstring("%s OK\r\n",__func__);
        return;
    }

    if (argc == 2 && argv[1][0] == '?') {
        /* max num of scan result rely on the number of WIFI_MAX_BSS_COUNT */
        ret = WIFI_MAX_BSS_COUNT;
        scan_result = (struct bwifi_bss_info *)malloc(ret*sizeof(struct bwifi_bss_info));
        if (scan_result == NULL) {
            eshell_putstring("malloc scan result buf fail\r\n");
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }

        memset(scan_result, 0, ret*sizeof(struct bwifi_bss_info));
        ret = bwifi_get_scan_result(scan_result, ret);
#ifndef WIFI_SCAN_DUMP
        for (i = 0; i < ret; i++) {
            eshell_putstring("scan result%d:(ch:%d, secu:%d, \"%s\",%d,\""MACSTR"\")\r\n", i,
                             scan_result[i].channel, scan_result[i].security_type,
                             TR_SSID(scan_result[i].ssid, scan_result[i].ssid_len), scan_result[i].rssi,
                             TR_MAC2STR(scan_result[i].bssid));
        }
#endif
        free(scan_result);

        eshell_putstring("scan result num:%d\n", ret);

        return;
    }

    if (argc == 2 && strcmp(argv[1], "FLUSH") == 0) {
        bwifi_flush_scan_result();
        eshell_putstring("%s FLUSH SCAN RESULTS OK\r\n", __func__);
        return;
    }

    for (i = 1; i < argc; i++) {
        if (strncmp(argv[i], "SSID=", 5) == 0) {
            prev_scan_ssid = NULL;
            char *ssids = argv[i] + 5;
            char *tmp_tok = NULL;
            char *tok = strtok_r((char *)ssids, ",", &tmp_tok);
            while (tok != NULL) {
                if (strlen(tok) == 0 || strlen(tok) > SSID_MAX_LEN) {
                    eshell_putstring("ERROR_FAIL: Invalid SSID length:%d\r\n", strlen(tok));
                    tok = strtok_r(NULL, ",", &tmp_tok);
                    continue;
                }
                scan_ssid = (struct bwifi_ssid *)malloc(sizeof(struct bwifi_ssid));
                if (scan_ssid == NULL) {
                    eshell_putstring("malloc scan ssid struct fail\r\n");
                    eshell_putstring("ERROR_FAIL\r\n");
                    goto end;
                }
                scan_ssid->ssid_len = strlen(tok);
                memcpy(scan_ssid->ssid, tok, scan_ssid->ssid_len);
                scan_ssid->next = NULL;
                if (prev_scan_ssid) {
                    prev_scan_ssid->next = scan_ssid;
                } else {
                    scan_config.ssids = scan_ssid;
                }
                prev_scan_ssid = scan_ssid;
                tok = strtok_r(NULL, ",", &tmp_tok);
            }
        } else if (strncmp(argv[i], "BAND=", 5) == 0) {
            char *band = argv[i] + 5;
            if (strcmp(band, "2G4") == 0) {
                scan_config.band = 1;
            } else if (strcmp(band, "5G") == 0) {
                scan_config.band = 2;
            } else if (strcmp(band, "6G") == 0) {
                scan_config.band = 3;
            } else if (strcmp(band, "AUTO") == 0) {
                scan_config.band = 0;
            }
        } else if (strncmp(argv[i], "CHANNEL=", 8) == 0) {
            uint8_t ch[CHANNEL_2G4_NUM_MAX + CHANNEL_5G_NUM_MAX + 1] = {0};
            uint8_t ch_6g[CHANNEL_6G_NUM_MAX + 1] = {0};
            char *channels = argv[i] + 8;
            char *tmp_tok = NULL;
            char *tok = strtok_r(channels, ",", &tmp_tok);
            for (int j = 0, k = 0; tok != NULL;) {
                if (strncmp(tok, "*", 1) == 0) {
                    if (j >= sizeof(ch_6g))
                        break;
                    ch_6g[j++] = (uint8_t)atoi(tok + 1);
                } else {
                    if (k >= sizeof(ch))
                        break;
                    ch[k++] = (uint8_t)atoi(tok);
                }
                tok = strtok_r(NULL, ",", &tmp_tok);
            }
            scan_config.channels = ch;
            scan_config.channels_6g = ch_6g;
        } else if (strncmp(argv[i], "DURATION=", 9) == 0) {
            scan_config.duration_ms = atoi(argv[i] + 9);
        } else if (strncmp(argv[i], "MAX_PROBE=", 10) == 0) {
            scan_config.max_probes = atoi(argv[i] + 10);
        } else if (strncmp(argv[i], "PROBE_INTERVAL=", 15) == 0) {
            scan_config.probe_interval_ms = atoi(argv[i] + 15);
        } else if (strncmp(argv[i], "PASSIVE=", 8) == 0) {
            scan_config.passive = atoi(argv[i] + 8);
        } else {
            eshell_putstring("ERROR_ARG\r\n");
            eshell_putstring("wscan with optional arguments: \"SSID=\" \"BAND=\" "
                             "\"CHANNEL=\" \"DURATION=\" \"MAX_PROBE=\" "
                             "\"PROBE_INTERVAL=\" \"PASSIVE=\"");
            goto end;
        }
    }

    ret = bwifi_config_scan(&scan_config);
    if (ret < 0) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("%s OK\r\n",__func__);
    }

end:
    scan_ssid = scan_config.ssids;
    while (scan_ssid) {
        prev_scan_ssid = scan_ssid;
        scan_ssid = scan_ssid->next;
        free(prev_scan_ssid);
    }
    return;
}

static void do_add_network(int argc, char *argv[])
{
    int ret;
    u8 bssid[ETH_ALEN];
    struct bwifi_network_config config;

    memset(&config, 0, sizeof(config));
    if (argc > 1) {
        if (strlen(argv[1]) == 0 || strlen(argv[1]) > SSID_MAX_LEN) {
            eshell_putstring("ERROR_FAIL: Invalid SSID length:%d\r\n", strlen(argv[1]));
            return;
        }
        config.ssid_len = strlen(argv[1]);
        memcpy(config.ssid, argv[1], config.ssid_len);
    }

    if (argc > 2) {
        strncpy((char *)config.passwd, argv[2], sizeof(config.passwd) - 1);
        config.passwd[sizeof(config.passwd) - 1] = '\0';
    }

    if (argc > 3) {
        if (!strcmp(argv[3], "hidden")) {
            config.hidden = 1;
        }
    }

    if (argc > 4 && strlen(argv[4])==17) {
        str2mac(argv[4], bssid);
        if (!net_is_valid_mac(bssid)) {
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }
        memcpy(config.bssid, bssid, ETH_ALEN);
    }

    if (argc > 5) {
        config.wep_keyid = atoi(argv[5]);
    }

    ret = bwifi_add_network(&config);
    if (ret < 0) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_modify_network(int argc, char *argv[])
{
    int ret = -1;
    struct bwifi_config_item item;

    if (argc != 4) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    item.nid = atoi(argv[1]);
    if (item.nid < 0) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    if (!strcmp(argv[2], "wapi_pri_key")) {
        item.item_index = WIFI_CONFIG_ITEM_WAPI_CERT_PRIVATE_KEY;
    } else if(!strcmp(argv[2], "wapi_as_cert")) {
        item.item_index = WIFI_CONFIG_ITEM_WAPI_CERT_AS_CERT;
    } else if(!strcmp(argv[2], "wapi_user_cert")) {
        item.item_index = WIFI_CONFIG_ITEM_WAPI_CERT_ASUE_CERT;
    } else {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    item.val_len = strlen(argv[3]);
    if (item.val_len + 1 > BWIFI_CONFIG_VAL_LEN) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    strncpy((char *)item.val, argv[3], BWIFI_CONFIG_VAL_LEN - 1);
    ret = bwifi_modify_network(&item);
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }

    eshell_putstring("%s OK\r\n",__func__);
}

#define MAIN_CONFIG_COUNT 8
static void do_get_configured_networks(int argc, char *argv[])
{
    int i;
    struct bwifi_network_info network[MAIN_CONFIG_COUNT];

    if (argc == 2 && argv[1][0] == '?') {
        int num = bwifi_get_configured_networks(network, MAIN_CONFIG_COUNT);
        if (num != 0) {
            eshell_putstring("network id / ssid / bssid / flags\r\n");
            for (i = 0; i < num; ++i) {
                eshell_putstring(" %d \t\"%s\" \t"MACSTR" \t%s%s\r\n",
                                 network[i].nid, TR_SSID(network[i].ssid, network[i].ssid_len),
                                 TR_MAC2STR(network[i].bssid), network[i].disabled ? "[DISABLED]" : "",
                                 network[i].disabled == 2 ? "[P2P-PERSISTENT]" : "");
            }
        }
        eshell_putstring("current network num:%d\r\n", num);
    } else {
        eshell_putstring("ERROR_ARG\r\n");
    }
}

static void do_del_network(int argc, char *argv[])
{
    int ret;
    u8 bssid[ETH_ALEN];
    struct bwifi_network_config config;

    memset(&config, 0, sizeof(config));

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("wsdnw cmd need 2 parameters at least\r\n");
        return;
    }

    if (argc == 2 && !strcasecmp(argv[1], "all")) {
        eshell_putstring("delete all configured networks\r\n");
        ret = bwifi_del_network(NULL);
        if (ret) {
            eshell_putstring("ERROR_FAIL\r\n");
        } else {
            eshell_putstring("delete network success\r\n");
        }
        return;
    }

    if (argc > 1) {
        if (strlen(argv[1]) == 0 || strlen(argv[1]) > SSID_MAX_LEN) {
            eshell_putstring("ERROR_FAIL: Invalid SSID length:%d\r\n", strlen(argv[1]));
            return;
        }
        config.ssid_len = strlen(argv[1]);
        memcpy(config.ssid, argv[1], config.ssid_len);
    }

    if (argc > 2) {
        strncpy((char *)config.passwd, argv[2], sizeof(config.passwd) - 1);
        config.passwd[sizeof(config.passwd) - 1] = '\0';
    }

    if (argc > 3) {
        if (!strcmp(argv[3], "hidden")) {
            config.hidden = 1;
        }
    }

    if (argc > 4 && strlen(argv[4])==17) {
        str2mac(argv[4], bssid);
        if (!net_is_valid_mac(bssid)) {
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }
        memcpy(config.bssid, bssid, ETH_ALEN);
    }

    if (argc > 5) {
        config.wep_keyid = atoi(argv[5]);
    } else {
        config.wep_keyid = -1;
    }

    ret = bwifi_del_network(&config);
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }

    eshell_putstring("%s OK\r\n",__func__);
}

static void do_auto_conn(int argc, char *argv[])
{
    int ret;

    ret = bwifi_auto_connect();
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_netid_conn(int argc, char *argv[])
{
    int ret;
    u8 net_id = 0;

    if(argc != 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    net_id = atoi(argv[1]);
    ret = bwifi_connect_to_nid(net_id);
    if (ret) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static const char *sectype_txt(BWIFI_SEC_TYPE_T sec_type)
{
    switch (sec_type) {
    case BWIFI_SECURITY_UNSPEC:         return "UNSPEC";
    case BWIFI_SECURITY_NONE:           return "NONE";
    case BWIFI_SECURITY_WEP40:          return "WEP40";
    case BWIFI_SECURITY_WEP104:         return "WEP104";
    case BWIFI_SECURITY_WPA:            return "WPA";
    case BWIFI_SECURITY_WPA2:           return "WPA2";
    case BWIFI_SECURITY_WPA_WPA2:       return "WPA_WPA2";
    case BWIFI_SECURITY_WPA3_SAE:       return "WPA3_SAE";
    case BWIFI_SECURITY_WPA3_SAE_WPA2:  return "WPA3_SAE_WPA2";
    default:                            return "UNKNOWN";
    }
}

static const char *wifi_proto_txt(uint8_t proto)
{
    switch (proto) {
    case PROTOCOL_LEGACY:  return "802.11a/b/g";
    case PROTOCOL_HT:      return "802.11n";
    case PROTOCOL_VHT:     return "802.11ac";
    case PROTOCOL_HE:      return "802.11ax";
    case PROTOCOL_EHT:     return "802.11be";
    default:               return "UNKNOWN";
    }
}

static void do_get_connected_state(int argc, char *argv[])
{
    int ret;
    uint8_t ssid[SSID_MAX_LEN] = {0};
    uint8_t ssid_len;
    struct bwifi_bss_capa capa = {0};
    u8 channel;
    int8_t rssi;
#if LWIP_SUPPORT
    struct ip_info ip;
#endif

    if (argc == 2 && argv[1][0] == '?') {
        BWIFI_STATUS_T status = bwifi_get_current_status();
        const char *state = (status == BWIFI_STATUS_INVALID) ? "invalid" :
                            (status >= BWIFI_STATUS_CONNECTED) ? "connected" : "not-connected";
        eshell_putstring("current connected status: %d (%s)\r\n", status, state);

        if (status >= BWIFI_STATUS_CONNECTED) {
            ret = bwifi_get_current_ssid(ssid, &ssid_len);
            if (!ret) {
                eshell_putstring("current ssid:%s\r\n", TR_SSID(ssid, ssid_len));
            } else {
                eshell_putstring("get current ssid fail:%d\r\n", ret);
            }

            ret = bwifi_get_current_bss_capa(&capa);
            if (!ret) {
                eshell_putstring("current bssid:"MACSTR"\r\n", TR_MAC2STR(capa.bssid));
                eshell_putstring("current security:%s\r\n", sectype_txt(capa.sec_type));
                eshell_putstring("current wifi proto:%s\r\n", wifi_proto_txt(capa.wifi_proto));
            } else {
                eshell_putstring("get current bss capa fail:%d\r\n", ret);
            }

            channel = bwifi_get_current_channel();
            if (channel > 0) {
                eshell_putstring("current channel:%d\r\n", channel);
            } else {
                eshell_putstring("get current channel fail:%d\r\n", channel);
            }

            rssi = bwifi_get_current_rssi();
            if (rssi != -128) {
                eshell_putstring("current rssi:%d\r\n", rssi);
            } else {
                eshell_putstring("get current rssi fail:%d\r\n", rssi);
            }

#if LWIP_SUPPORT
            if (status >= BWIFI_STATUS_GOT_IP) {
                ret = bwifi_get_current_ip(WIFI_IF_STATION, &ip);
                if (!ret) {
                    eshell_putstring("current ip:%s\r\n", inet_ntoa(ip.ip));
                    eshell_putstring("current mask:%s\r\n", inet_ntoa(ip.netmask));
                    eshell_putstring("current gw:%s\r\n", inet_ntoa(ip.gw));
                } else {
                    eshell_putstring("get current ip fail:%d\r\n", ret);
                }
            } else {
                eshell_putstring("no IP obtained yet\r\n");
            }
#endif
        }
        return;
    } else {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
}

static void do_disconn(int argc, char *argv[])
{
    int ret;
    ret = bwifi_disconnect();
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_set_reconnect_retries(int argc, char *argv[])
{
    uint8_t retries;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\r\n");
    }

    retries = (uint8_t)atoi(argv[1]);

    bwifi_set_reconnect_retries(retries);
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_get_link_signal(int argc, char *argv[])
{
    int8_t rssi;
    uint32_t cca_busy_ratio;

    if (argc == 2 && argv[1][0] == '?') {
        BWIFI_STATUS_T status = bwifi_get_current_status();
        if (status >= BWIFI_STATUS_CONNECTED) {
            rssi = bwifi_get_current_rssi();
            cca_busy_ratio = bwifi_get_cca_busy_ratio();
            eshell_putstring("link signal: %d dBm, CCA busy ratio:%u.%u%%\r\n",
                             rssi, cca_busy_ratio / 10, cca_busy_ratio % 10);
            eshell_putstring("%s OK\r\n",__func__);
        } else {
            eshell_putstring("current status(%d) is not connected\r\n", status);
            eshell_putstring("ERROR_FAIL\r\n");
        }
        return;
    } else {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
}

static void do_set_fix_rate(int argc, char *argv[])
{
    uint32_t rate_idx;

    if (argc < 2) {
        goto error_arg;
    }

    rate_idx = eshell_strtoul(argv[1]);
    eshell_putstring("fix rate idx 0x%08x\n", rate_idx);

    if ((argc > 2) && (strlen(argv[2]) == 17)) {
        uint8_t mac[ETH_ALEN];

        str2mac(argv[2], mac);
        if (!net_is_valid_mac(mac)) {
            goto error_arg;
        }

        bwifi_set_fix_rate(mac, rate_idx);
    } else {
        bwifi_set_fix_rate(NULL, rate_idx);
    }

    eshell_putstring("%s OK\r\n",__func__);
    return;

error_arg:
    eshell_putstring("ERROR_ARG\r\n");
    return;
}

/*
  suppilcant log level: wlog wpa <level>
                <level>: [EXCESSIVE, MSGDUMP, DEBUG, INFO, WARNING, ERROR]
  firmware log level : wlog fw <mod> <mask>
                <mod>: [KERNEL, LMAC, CHAN, STA, AP, P2P, MESH, TDLS, RM, RTOS, FHOST, APP, TWT, FTM, COEX]
                <mask>: each bit stands for a specific function of the module
  firmware log switch: wlog fws <mode>
                <mode>: 0 - disable, 1 - print to driver, 2 - print to wifi uart
  diag log: wlog diag pta
*/
static void do_set_wifi_log_level(int argc, char *argv[])
{
    int ret;

    if (argc < 3) {
        goto error_arg;
    }

    if (strcmp(argv[1], "wpa") == 0) {
        if (strcmp(argv[2], "EXCESSIVE") == 0 || strcmp(argv[2], "MSGDUMP") == 0 ||
            strcmp(argv[2], "DEBUG") == 0 || strcmp(argv[2], "INFO") == 0 ||
            strcmp(argv[2], "WARNING") == 0 || strcmp(argv[2], "ERROR") == 0) {
            char *level = NULL;
            level = argv[2];
            ret = bwifi_set_wpa_log_level(level);
        } else {
            goto error_arg;
        }
    }
#if (WIFI_STACK_VER == 2)
    else if (strcmp(argv[1], "fw") == 0 && (argc > 3)) {
        int level = eshell_strtoul(argv[3]);
        ret = bwifi_set_lmac_module_log_level(argv[2], level);
    }
#ifdef DUMP_DEV_LOG_TO_DRIVER
    else if (strcmp(argv[1], "fws") == 0) {
        uint8_t log_mode = (uint8_t)atoi(argv[2]);
        ret = bwifi_set_lmac_log_mode(log_mode);
    }
#endif
    else if (strcmp(argv[1], "diag") == 0) {
        ret = bwifi_diag(argv[2]);
    }
#endif
    else if (strcmp(argv[1], "drv") == 0 && (argc > 2)) {
        char *module = NULL;
        int level = eshell_strtoul(argv[2]);

        if ((level < 0) || (level > 6)) {
            eshell_putstring("log level support 0-6, input log level error\r\n");
            eshell_putstring("0:KERN_ALERT 1:KERN_CRIT 2:KERN_ERR 3:KERN_WARN 4:KERN_INFO 5:KERN_DEBUG 6:KERN_LOUD\r\n");
            goto error_arg;
        }

        ret = bwifi_set_driver_log_level(module, level);
    }
    else {
        goto error_arg;
    }

    eshell_putstring("%s %s %s ret %d\r\n", __func__, argv[1], (ret == 0) ? "OK" : "FAIL", ret);
    return;

error_arg:
    eshell_putstring("ERROR_ARG\r\n");
    return;
}

#ifdef __AP_MODE__
static void do_start_ap(int argc, char *argv[])
{
    char *ssid = NULL;
    uint8_t channel = 0;
    uint8_t bandwidth = BAND_WIDTH_20M;
    uint8_t hidden = 0;
    BWIFI_SEC_TYPE_T sec = BWIFI_SECURITY_NONE;
    char *passwd = NULL;
    struct bwifi_softap_config_extra extra = {0};
    int i;

    if (argc < 3) {
        goto error;
    }

    if (strcmp("", argv[1])) {
        /* ssid is not "" */
        ssid = argv[1];
    }


    if (strncmp(argv[2], "*", 1) == 0) {
        extra.is_6ghz = true;
        channel = (uint8_t)atoi(argv[2] + 1);
    } else {
        channel = (uint8_t)atoi(argv[2]);
    }

    if (argc > 3) {
        if (!strcasecmp(argv[3], "20m")) {
            bandwidth = BAND_WIDTH_20M;
        } else if (!strcasecmp(argv[3], "40m")) {
            bandwidth = BAND_WIDTH_40M;
        } else if (!strcasecmp(argv[3], "80m")) {
            bandwidth = BAND_WIDTH_80M;
        } else {
            goto error;
        }
    }

    if (argc > 4) {
        hidden = atoi(argv[4]);
    }

    if (argc > 5) {
        if (!strcasecmp(argv[5], "wpa-psk")) {
            sec = BWIFI_SECURITY_WPA;
        } else if (!strcasecmp(argv[5], "wpa2-psk")) {
            sec = BWIFI_SECURITY_WPA2;
        } else if (!strcasecmp(argv[5], "wpa-wpa2-psk")) {
            sec = BWIFI_SECURITY_WPA_WPA2;
        } else if (!strcasecmp(argv[5], "wpa3-sae")) {
            sec = BWIFI_SECURITY_WPA3_SAE;
        } else if (!strcasecmp(argv[5], "wpa2-wpa3")) {
            sec = BWIFI_SECURITY_WPA3_SAE_WPA2;
        } else if (!strcasecmp(argv[5], "open")) {
            sec = BWIFI_SECURITY_NONE;
        } else {
            goto error;
        }
    }

    if (argc > 6 && strcmp("", argv[6])) {
        /* passwd is not "" */
        passwd = argv[6];
    }

    if (!ssid || (sec != BWIFI_SECURITY_NONE && !passwd)) {
        goto error;
    }

    if (argc > 7) { //extra configuration
        for (i = 7; i < argc; i++) {
            if (strncmp(argv[i], "BCN_INT=", 8) == 0) {
                extra.bcn_int = (uint16_t)atoi(argv[i] + 8);
            } else if (strncmp(argv[i], "DTIM=", 5) == 0) {
                extra.dtim = (uint8_t)atoi(argv[i] + 5);
            } else {
                goto error;
            }
        }
    }

    if (bwifi_softap_set_config(ssid, channel, bandwidth, hidden, sec, passwd, &extra)) {
        goto error;
    }

    if (bwifi_softap_start()) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("%s OK\r\n",__func__);
    }

    return;

error:
    eshell_putstring("ERROR_ARG\r\n");
    eshell_putstring("wastart \"ssid\" \"channel\" \"bandwidth(20m|40m|80m)\" \"hidden\" \"security(open|wpa-psk|wpa2-psk)\" "
                     "\"password\" [extra(BCN_INT=xx DTIM=xx)]");
    return;
}

static void do_stop_ap(int argc, char *argv[])
{
    bwifi_softap_stop();
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_get_sta_info(int argc, char *argv[])
{
    struct bwifi_mac_addr mac[10] = {0};
    int num, i;
    struct bwifi_station_linkinfo info;
#if LWIP_SUPPORT
    in_addr_t ip[10] = {0};
#endif
    num = sizeof(mac) / sizeof(mac[0]);

    if (argc == 2 && argv[1][0] == '?') {
        BWIFI_SOFTAP_STATUS_T softap_status = bwifi_softap_get_current_status();
        if (softap_status == BWIFI_SOFTAP_STATUS_INVALID) {
            eshell_putstring("softap status query failed\r\n");
            return;
        }
        if (softap_status == BWIFI_SOFTAP_STATUS_ON) {
            if (bwifi_softap_get_station_list(mac, &num)) {
                eshell_putstring("get current connected sta fail\r\n");
                eshell_putstring("ERROR_FAIL\r\n");
            } else {
                for (i = 0; i < num; i++) {
                    memset(&info, 0, sizeof(struct bwifi_station_linkinfo));
                    if (bwifi_softap_get_sta_linkinfo(mac[i].mac, &info)) {
                        eshell_putstring("ERROR_FAIL\r\n");
                        return;
                    }
#if LWIP_SUPPORT
                    bwifi_get_client_ip(WIFI_IF_SOFTAP, mac[i], &ip[i]);
                    eshell_putstring("sta[%d]: mac_addr=" MACSTR " ip_addr=%s rssi= %d\r\n",
                                     i, TR_MAC2STR(mac[i].mac), inet_ntoa(ip[i]), info.rssi);
#else
                    eshell_putstring("sta[%d]: mac_addr=" MACSTR "rssi= %d\r\n",
                                     i, TR_MAC2STR(mac[i].mac), info.rssi);
#endif
                }
                eshell_putstring("%s OK\r\n",__func__);
            }
        } else {
            eshell_putstring("softap status(%d) is not started\r\n", softap_status);
            eshell_putstring("ERROR_FAIL\r\n");
        }
        return;
    } else {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
}
#endif

#ifdef __P2P_MODE_SUPPORT__
static int do_p2p_find(int argc, char *argv[], bool force)
{
    char buf[100] = {0};
    char *pos, *end;
    int i = 0;
    int ret = 0;
    if (argc == 2) {
        return bwifi_p2p_find("3600", force);
    }

    pos = buf;
    end = pos + sizeof(buf);

    for (i = 0; i < (argc-2); i++) {
        ret = snprintf(pos, end - pos, "%s ", argv[i+2]);
        if (ret < 0 || ret >= (end - pos)) {
            eshell_putstring("ERROR_ARG: Too many\r\n");
            return 0;
        }
        pos += ret;
    }

    /*
     *  [timeout] [type=*] = Find P2P Devices for up-to timeout seconds
     *  eg:wp2p_cmd P2P_FIND 30 type=social/progressive
     */
    return bwifi_p2p_find("3600", force);
}


#ifdef __P2P_WFD_MODE_SUPPORT__
static int do_p2p_set_wfd_subelem(int argc, char *argv[])
{
    u8 *ie = malloc(300);

    if (ie == NULL) {
        return -1;
    }
#if 0
    /* Fill WFD IE info */
    strcpy(char *ie,"all ");
    bwifi_p2p_set_wfd_subelem((u8 *)ie, strlen(ie));
#else
    char *str = "0 000600111c440006";
    bwifi_p2p_set_wfd_subelem((u8 *)str, strlen(str));
    str = "7 00020001";
    bwifi_p2p_set_wfd_subelem((u8 *)str, strlen(str));
#endif
    free(ie);
    return 0;
}

static int do_p2p_get_wfd_subelem(int argc, char *argv[])
{
    u8 *ie = NULL;
    int len = 300;
    int ret_len = 0;

    if (argc < 3) {
        return -1;
    }

    ie = malloc(len);
    if (ie == NULL) {
        return -1;
    }

    /*
    wp2p_cmd WFD_SUBELEM_GET all
    [00000600111c4400060700020001]
    wp2p_cmd WFD_SUBELEM_GET 0
    [000600111c440006]
    wp2p_cmd WFD_SUBELEM_GET 7
    [00020001]
    */
    strcpy((char *)ie, argv[2]);
    bwifi_p2p_get_wfd_subelem(ie, len, &ret_len);

    eshell_putstring("do_p2p_get_wfd_subelem:ret_len=%d [%s %s]\n", ret_len, argv[2], (char *)ie);
#if 0
    u8 *tmp = ie;
    for(int i =0; i < (ret_len+10) / 10; i++) {
        eshell_putstring("num=%d 0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x:0x%02x\n",
                         i*10, *tmp, *(tmp+1), *(tmp+2), *(tmp+3), *(tmp+4), *(tmp+5), *(tmp+6), *(tmp+7), *(tmp+8), *(tmp+10));
        tmp += 10;
    }
#endif
    free(ie);
    return 0;
}
#endif
static void do_p2p_peer(int argc, char *argv[])
{
    char *buf;
    u8 mac_addr[ETH_ALEN];
    int ret = -1;

    if (argc < 3) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    if (strlen(argv[2]) == 17) {
        str2mac(argv[2], mac_addr);
        if (!net_is_valid_mac(mac_addr)) {
            eshell_putstring("mac addr is not valid\r\n");
            return;
        }
    } else {
        eshell_putstring("error mac addr\r\n");
        return;
    }

    buf = malloc(4096);
    if (buf != NULL) {
        memset(buf, 0, 4096);
        ret = bwifi_p2p_peer(argv[2], buf, 4096);
        if (ret == 0) {
            eshell_putstring("\ndo_p2p_peer success\npeer_info:\n%s\r\n", buf);
        } else {
            eshell_putstring("\ndo_p2p_peer fail or peer info is null\r\n");
        }
        free(buf);
    }
}

static void do_p2p_peers(int argc, char *argv[])
{
    char *buf = malloc(4096);
    char *mac_buf = NULL;
    char mac_addr[18] = {0};
    int device_num = 0;
    int ret;

    if (buf != NULL) {
        memset(buf, 0, 4096);
        ret = bwifi_p2p_peers(buf, 4096);
        if (ret == 0) {
            eshell_putstring("do_p2p_peers success peers_info_len=%d\n%s\r\n", strlen(buf), buf);
        } else {
            eshell_putstring("do_p2p_peers fail\r\n");
            free(buf);
            return;
        }

        if (strlen(buf) == 0) {
            eshell_putstring("peers info is NULL\r\n");
            free(buf);
            return;
        }

        mac_buf = malloc(strlen(buf));
        if (mac_buf) {
             memcpy(mac_buf, buf, strlen(buf));
        } else {
            eshell_putstring("do_p2p_peers alloc mac_buf fail\r\n");
            free(buf);
            return;
        }

        device_num = strlen(buf) / sizeof(mac_addr);

        for (int i = 0; i < device_num; i++) {
            memcpy(mac_addr, mac_buf + i * sizeof(mac_addr), sizeof(mac_addr));
            mac_addr[17] = '\0';
            memset(buf, 0, 4096);
            ret = bwifi_p2p_peer(mac_addr, buf, 4096);
            if (ret == 0) {
                eshell_putstring("\npeer_info[%d]:\n%s\n", i, buf);
            } else {
                eshell_putstring("\npeer_info[%d] fail\r\n", i);
            }
        }
        free(mac_buf);
        free(buf);
    } else
    eshell_putstring("do_p2p_peers alloc buf fail");
}

static void do_p2p_cmd(int argc, char *argv[])
{
    int ret = 0;

    if (argc < 2) {
        goto err_args;
    }

    if (strcmp(argv[1], "P2P_CMD") == 0) {
        char *buf = malloc(4096);
        int len = 4096;
        buf[0] = 0;
        ret = bwifi_p2p_cmd(argv[2], buf, &len);
        if (buf[0] != 0)
            printf("%s resp[%s]\n", __func__, buf);
        free(buf);
    } else if (strcmp(argv[1], "P2P_GET_STATUS") == 0) {
        ret = bwifi_p2p_get_current_status();
    } else if (strcmp(argv[1], "P2P_INIT") == 0) {
        ret = bwifi_p2p_open();
    } else if (strcmp(argv[1], "P2P_DEINIT") == 0) {
        ret = bwifi_p2p_close();
#if (WIFI_STACK_VER == 2)
    } else if (strcmp(argv[1], "TIMESLOTS") == 0) {
        if (argc >= 4) {
            bwifi_p2p_timeslot_repartition(atoi(argv[2]), atoi(argv[3]));
        } else {
            goto err_args;
        }
#endif
#if (WIFI_STACK_VER == 1)
    } else if (strcmp(argv[1], "P2P_RECONNECT") == 0) {
        bwifi_p2p_reconnect();
#endif

#ifdef __P2P_WFD_MODE_SUPPORT__
    } else if (strcmp(argv[1], "WFD_SUBELEM_SET") == 0) {
       ret = do_p2p_set_wfd_subelem(argc, argv);
    } else if (strcmp(argv[1], "WFD_SUBELEM_GET") == 0) {
       ret = do_p2p_get_wfd_subelem(argc, argv);
#endif
    } else if (strcmp(argv[1], "P2P_PEER") == 0) {
        do_p2p_peer(argc, argv);
    } else if (strcmp(argv[1], "P2P_PEERS") == 0) {
        do_p2p_peers(argc, argv);
    } else if (strcmp(argv[1], "P2P_ENHANCE") == 0) {
        if (argc >= 3) {
            ret = bwifi_p2p_set_p2p_enhance(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_RUN_FLAG") == 0) {
        if (argc >= 3) {
            ret = bwifi_p2p_set_run_flag(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_2G_HT40") == 0) {
        if (argc >= 3) {
            bwifi_p2p_set_2g4_ht40(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_5G_HT40") == 0) {
        if (argc >= 3) {
            bwifi_p2p_set_5g_ht40(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_WPS_MOTHODS") == 0) {
        if (argc >= 3) {
            bwifi_p2p_set_wps_methods(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_OP_CHANNEL") == 0) {
        if (argc >= 3) {
            ret = bwifi_p2p_set_op_channel(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_NAME") == 0) {
        if (argc >= 3) {
            bwifi_p2p_set_name(argv[2]);
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_WILDCARD_SSID") == 0) {
        if (argc >= 3) {
            bwifi_p2p_set_wildcard_ssid(argv[2]);
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "MODULE_NAME") == 0) {
        if (argc >= 3) {
            bwifi_p2p_set_module_name(argv[2]);
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_GO_INTENT") == 0) {
        if (argc >= 3) {
            ret = bwifi_p2p_set_go_intent(atoi(argv[2]));
        } else {
            goto err_args;
        }
    } else if (strcmp(argv[1], "P2P_PERS_AP_SET") == 0) {
        ret = bwifi_p2p_persist_go_set(argv[2], argv[3]);
    } else if (strcmp(argv[1], "P2P_PERS_AP_START") == 0) {
        ret = bwifi_p2p_persist_go_start(argv[2]);
    } else if (strcmp(argv[1], "P2P_REMOVE_CLIENT") == 0) {
        u8 mac[ETH_ALEN] = {0};
        if (argc >= 3) {
            str2mac(argv[2], mac);
        }
        ret = bwifi_p2p_remove_client(mac);
    } else if (strcmp(argv[1], "P2P_PERS_AP_STOP") == 0) {
        ret = bwifi_p2p_persist_go_stop();
    } else if (strcmp(argv[1], "P2P_PERS_GC_CONNECT") == 0) {
        struct bwifi_p2p_connect_config p2p_config = {0};
        int timeout = 30;

        if (argc < 4 || strlen(argv[2]) > SSID_MAX_LEN)
            goto err_args;

        p2p_config.config.ssid_len = strlen(argv[2]);
        memcpy(p2p_config.config.ssid, argv[2], p2p_config.config.ssid_len);

        strncpy((char*)p2p_config.config.passwd, argv[3],
                sizeof(p2p_config.config.passwd) - 1);
        if (argc == 5)
            p2p_config.channel = atoi(argv[4]);
        if (argc == 6)
            timeout = atoi(argv[5]);
        timeout *= 1000;
        ret = bwifi_p2p_connect_persist_go(&p2p_config, timeout);
    } else if (strcmp(argv[1], "P2P_PERS_GC_DISCON") == 0) {
        bwifi_p2p_disconnect_persist_go();
    } else if (strcmp(argv[1], "P2P_CONNECT") == 0) {
        u8 mac[ETH_ALEN];
        str2mac(argv[2], mac);
        ret = bwifi_p2p_connect(mac);
    } else if (strcmp(argv[1], "P2P_DISCONNECT") == 0) {
        if(argc >= 3) {
            u8 mac[ETH_ALEN];
            str2mac(argv[2], mac);
            ret = bwifi_p2p_disconnect(mac);
        } else {
            ret = bwifi_p2p_disconnect(NULL);
        }
    } else if (strcmp(argv[1], "P2P_FIND") == 0) {
        ret = do_p2p_find(argc, argv, 0);
    } else if (strcmp(argv[1], "P2P_STOP_FIND") == 0) {
        ret = bwifi_p2p_stop_find();
    } else if (strcmp(argv[1], "P2P_LISTEN") == 0) {
        if (argc == 2) {
            ret = bwifi_p2p_listen(3600, false);
        } else {
            ret = bwifi_p2p_listen(atoi(argv[2]), false);
        }
    } else if (strcmp(argv[1], "P2P_STOP_LISTEN") == 0) {
        ret = bwifi_p2p_stop_listen();
    } else if (strcmp(argv[1], "P2P_CLR_FORCE") == 0) {
        ret = bwifi_p2p_clr_force();
    } else if (strcmp(argv[1], "P2P_FORCE_LISTEN") == 0) {
        ret = bwifi_p2p_listen(0, true);
    } else if (strcmp(argv[1], "P2P_FORCE_FIND") == 0) {
        ret = do_p2p_find(argc, argv, 1);
    } else if (strcmp(argv[1], "P2P_GO_CLIENT_INFO") == 0) {
        struct bwifi_mac_addr mac[10] = { 0 };
#if LWIP_SUPPORT
        in_addr_t ip_addr[10] = { 0 };
#endif
        int num = sizeof(mac) / sizeof(mac[0]);
        ret = bwifi_p2p_go_get_client_list(mac, &num);
        if (ret == 0) {
            for (int i = 0; i < num; i++) {
#if LWIP_SUPPORT
                bwifi_get_client_ip(WIFI_IF_P2P, mac[i], &ip_addr[i]);
                eshell_putstring("p2p_go client[%d]: mac_addr=" MACSTR " ip_addr=%s\r\n",
                                  i, TR_MAC2STR(mac[i].mac), inet_ntoa(ip_addr[i]));
#else
                eshell_putstring("p2p_go client[%d]: mac_addr=" MACSTR "\r\n",
                                  i, TR_MAC2STR(mac[i].mac));
#endif
            }
        }
    } else if (strcmp(argv[1], "P2P_GC_GET_BSSID") == 0) {
        uint8_t bssid[ETH_ALEN];
        ret = bwifi_p2p_gc_get_bssid(bssid);
        if (ret == 0) {
            eshell_putstring("GC connected BSSID:"MACSTR"\r\n", TR_MAC2STR(bssid));
        }
    } else if (strcmp(argv[1], "P2P_GC_GET_GO_RSSI") == 0) {
        int rssi = bwifi_p2p_gc_get_go_rssi();
        eshell_putstring("P2P GO rssi %d\r\n", rssi);
    } else if (strcmp(argv[1], "P2P_DEVICE_TYPE") == 0) {
        if (argc < 3)
            goto err_args;
        char *dev_type = argv[2];
        ret = bwifi_p2p_set_device_type(dev_type);
    } else if (strcmp(argv[1], "P2P_SEC_DEVICE_TYPE") == 0) {
        if (argc < 3)
            goto err_args;
        char *dev_type = argv[2];
        ret = bwifi_p2p_set_sec_device_type(dev_type);
    } else {
        goto err_args;
    }

    if (ret != 0)
        eshell_putstring("%s %s FAIL(%d)\r\n", __func__, argv[1], ret);
    else
        eshell_putstring("%s OK\r\n", __func__);

    return;
err_args:
    eshell_putstring("%s ERROR_ARG(argc=%d, argv[%s])\r\n", __func__, argc, argv[0]);
}
#endif

static void do_set_ps_mode(int argc, char *argv[])
{
    uint8_t ps_mode;
    BWIFI_INTF_TYPE_T type;

    if (argc < 3) {
        eshell_putstring("error too less params\r\n");
        return;
    }

    type = atoi(argv[1]);
    if (type >= WIFI_IF_MAX) {
        eshell_putstring("error interface type, must be 0~2: STA = 0, SOFTAP = 1, P2P = 2\n");
        return;
    }

    ps_mode = atoi(argv[2]);
    ps_mode = ps_mode ? 1 : 0;
    if (bwifi_set_ifa_ps_cfg(type, ps_mode))
        eshell_putstring("ERROR_ARG\r\n");
    else
        eshell_putstring("%s OK\r\n", __func__);
}

#ifdef ADVANCED_CSA_SUPPORT
static u8 _csa_mode = 0;
static void do_set_csa_mode(int argc, char *argv[])
{
    uint8_t csa_mode;

    if (argc > 2) {
        eshell_putstring("error too much params\r\n");
        return;
    }

    /* only one param support to set here, that is CSA mode type */
    csa_mode = atoi(argv[1]);
    if (csa_mode >= CSA_MODE_MAX) {
        eshell_putstring("error CSA mode, input max = %d\r\n", CSA_MODE_MAX - 1);
        return;
    }

    if (bwifi_set_csa_mode(csa_mode, 0)) {
        eshell_putstring("%s FAIL\r\n", __func__);
    } else {
        _csa_mode = csa_mode;
        eshell_putstring("%s OK\r\n", __func__);
    }
}
#endif

static void do_set_ch(int argc, char *argv[])
{
    BWIFI_INTF_TYPE_T type;
    uint8_t primary_channel;
    uint8_t bandwidth = BAND_WIDTH_20M;
    uint8_t csa_count = 2;
    bool is_6ghz = false;

    if (argc < 4) {
        return;
    }

    type = (BWIFI_INTF_TYPE_T)atoi(argv[1]);
    if (type < WIFI_IF_STATION || type > WIFI_IF_P2P) {
        eshell_putstring("error interface type, must be 0~2: STA = 0, SOFTAP = 1, P2P = 2\r\n");
        return;
    }

    if (strncmp(argv[2], "*", 1) == 0) {
        is_6ghz = true;
        primary_channel = (uint8_t)atoi(argv[2] + 1);
    } else {
        primary_channel = (uint8_t)atoi(argv[2]);
    }

    if (!strcasecmp(argv[3], "20m")) {
        bandwidth = BAND_WIDTH_20M;
    } else if (!strcasecmp(argv[3], "40m")) {
        bandwidth = BAND_WIDTH_40M;
    } else if (!strcasecmp(argv[3], "80m")) {
        bandwidth = BAND_WIDTH_80M;
    } else {
        eshell_putstring("ERROR_ARG\r\n");
    }

    if (argc > 4) {
#ifdef ADVANCED_CSA_SUPPORT
        if (_csa_mode == ACTION_CSA_FOR_SWITCH_IN_SCHEDULE) {
            uint32_t sched_time;

            sched_time = atoi(argv[4]);

            /* Mainly to set switch wait time for AP/P2P GO*/
            if (bwifi_set_csa_mode(_csa_mode, sched_time)) {
                eshell_putstring("%s: set CSA mode FAIL\r\n", __func__);
                return;
            } else {
                eshell_putstring("%s: set CSA mode OK\r\n", __func__);
            }
        } else
#endif
        {
            csa_count = atoi(argv[4]);
            if (csa_count < 2) {
                csa_count = 2;
            }
        }
    }

    if (bwifi_switch_channel(type, primary_channel, bandwidth, csa_count, is_6ghz)) {
        eshell_putstring("%s FAIL\r\n",__func__);
    } else {
        eshell_putstring("%s OK\r\n",__func__);
    }

    return;
}

static void do_send_mlme(int argc, char *argv[])
{
    BWIFI_INTF_TYPE_T type;
    uint8_t channel = 0;
    uint8_t mac_addr[ETH_ALEN] = {0};
    uint8_t data[] = {
        0x40, 0x00, 0x00, 0x00, // probe req,
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff,// da
        0x00, 0x03, 0x7f, 0x10, 0x40, 0x98,// sa, will be refilled by our mac addr
        0xff, 0xff, 0xff, 0xff, 0xff, 0xff,// bssid
        0x00, 0x00, //seq num
        0x00, 0x00, //ssid
        0x01, 0x08, 0x82, 0x84, 0x8b, 0x96, 0x0c, 0x12, 0x18, 0x24,// support rate
        0x32, 0x04, 0x30, 0x48, 0x60, 0x6c, // extended support rate
        //0x00, 0x00, 0x00, 0x00, //fcs
        };

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    type = (BWIFI_INTF_TYPE_T)atoi(argv[1]);
    if (type < WIFI_IF_STATION || type > WIFI_IF_SOFTAP) {
        eshell_putstring("error interface type, must be 0~1: STA = 0, SOFTAP = 1\r\n");
        return;
    }

    if (argc > 2) {
        channel = atoi(argv[2]);
    }

    if (bwifi_get_dev_mac(type, mac_addr) || net_is_zero_mac(mac_addr)) {
        eshell_putstring("error mac address, interface is not ready!\r\n");
        return;
    }

    memcpy(&data[10], mac_addr, 6);

    if (bwifi_send_mgmt_frame(type, (const u8 *)data, sizeof(data), 0, channel)) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("%s OK\r\n", __func__);
    }

    return;
}

static void do_reset(int argc, char *argv[])
{
    uint8_t mode = 0;
    int ret;

    if (argc > 1) {
        mode = atoi(argv[1]);
    }

    if (mode == 0) {
       ret = bwifi_reset();
    } else {
       bwifi_deinit(0);
       osDelay(500);
       ret = bwifi_init();
    }

    if (ret)
        eshell_putstring("ERROR_FAIL\r\n");
    else
        eshell_putstring("%s OK\r\n", __func__);
}

#if LWIP_SUPPORT
static void do_set_static_ip(int argc, char *argv[])
{
    int ret;
    int enable;
    struct ip_info ip;

    if (argc != 2 && argc != 5) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    enable = atoi(argv[1]);
    if (enable == 0) {
        ret = bwifi_set_static_ip(WIFI_IF_STATION, NULL);
        if (ret) {
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }
    } else {
        if (argc != 5) {
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }

        ret = inet_aton(argv[2], &ip.ip) &&
            inet_aton(argv[3], &ip.netmask) &&
            inet_aton(argv[4], &ip.gw);
        if (ret == 0) {
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }

        ret = bwifi_set_static_ip(WIFI_IF_STATION, &ip);
        if (ret) {
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_ndns(int argc, char *argv[])
{
    ip_addr_t addr;
    BWIFI_STATUS_T status;
    BWIFI_SOFTAP_STATUS_T softap_status;

    if (argc < 1) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    status = bwifi_get_current_status();
    softap_status = bwifi_softap_get_current_status();
    if (status == BWIFI_STATUS_INVALID || softap_status == BWIFI_SOFTAP_STATUS_INVALID) {
        eshell_putstring("status query failed (sta:%d ap:%d)\r\n", status, softap_status);
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    if ((status < BWIFI_STATUS_GOT_IP) && (softap_status != BWIFI_SOFTAP_STATUS_ON)) {
        eshell_putstring("current status(%d) is not connected and softap status(%d) is not started\r\n",
            status, softap_status);
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }

    struct hostent * host = gethostbyname(argv[1]);
    if (!host){
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    addr = *(ip_addr_t *)(host->h_addr_list[0]);
    struct in_addr addr_ip;
#ifdef LWIP_IPV6_SUPPORT
    addr_ip.s_addr = addr.u_addr.ip4.addr;
#else
    addr_ip.s_addr = addr.addr;
#endif
    eshell_putstring("%s OK\r\n %s\r\n", __func__, inet_ntoa(addr_ip));
}

#ifdef NET_APP_SUPPORT
void test_tcp_rx(void);
void test_udp_rx(void);
void test_tcp_tx(int argc, char *argv[]);
void test_udp_tx(int argc, char *argv[]);
static void do_tcp_server(int argc, char *argv[])
{
    test_tcp_rx();
    eshell_putstring("%s OK\r\n",__func__);
}
static void do_udp_server(int argc, char *argv[])
{
    test_udp_rx();
    eshell_putstring("%s OK\r\n",__func__);
}
static void do_tcp_client(int argc, char *argv[])
{
    if (argc < 3) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("ntcpcli \"ip address\" \"port\" \"time_in_sec\"\r\n");
        return;
    }

    test_tcp_tx(argc,argv);
    eshell_putstring("%s OK\r\n",__func__);
}
static void do_udp_client(int argc, char *argv[])
{
    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("nudpcli \"ip address\" \"port\"\r\n");
        return;
    }

    test_udp_tx(argc,argv);
    eshell_putstring("%s OK\r\n",__func__);
}
#endif

static void do_ifconfig(int argc, char *argv[])
{
    if (argc == 1) {
#if (LWIP_VER_NUM >= 212) || !defined(LWIP_VER_NUM)
        struct netif *netif;
        NETIF_FOREACH(netif) {
            eshell_putstring("\n%c%c%d: flags=%u< ", netif->name[0], netif->name[1], netif->num, netif->flags);
            if (netif->flags & NETIF_FLAG_UP) {
                eshell_putstring("UP ");
            }

            if (netif->flags & NETIF_FLAG_BROADCAST) {
                eshell_putstring("BROADCAST ");
            }

            if (netif->flags & NETIF_FLAG_LINK_UP) {
                eshell_putstring("RUNNING ");
            }

            if (netif->flags & NETIF_FLAG_IGMP) {
                eshell_putstring("MULTICAST ");
            }

            eshell_putstring("> mtu %u\n", netif->mtu);
            struct in_addr addr_ip, addr_netmask, addr_gw;
#ifdef LWIP_IPV6_SUPPORT
            addr_ip.s_addr = netif->ip_addr.u_addr.ip4.addr;
            addr_netmask.s_addr = netif->netmask.u_addr.ip4.addr;
            addr_gw.s_addr = netif->gw.u_addr.ip4.addr;
#else
            addr_ip.s_addr = netif->ip_addr.addr;
            addr_netmask.s_addr = netif->netmask.addr;
            addr_gw.s_addr = netif->gw.addr;
#endif
            eshell_putstring("\tinet %s ", inet_ntoa(addr_ip));
            eshell_putstring("netmask %s ", inet_ntoa(addr_netmask));
            eshell_putstring("gateway %s\n", inet_ntoa(addr_gw));
            eshell_putstring("\tether %02x:%02x:%02x:%02x:%02x:%02x\n",
                netif->hwaddr[0], netif->hwaddr[1], netif->hwaddr[2],
                netif->hwaddr[3], netif->hwaddr[4], netif->hwaddr[5]);
#ifdef LWIP_IPV6_SUPPORT
            for(int i = 0; i < LWIP_IPV6_NUM_ADDRESSES; i++) {
                if (ip6_addr_isvalid(netif_ip6_addr_state(netif, i))) {
                    eshell_putstring("\tinet6[%d] %s\n", i, inet6_ntoa(netif->ip6_addr[i]));
                }
            }
#endif
        }
        eshell_putstring("%s OK\r\n",__func__);
#else
        eshell_putstring("ERROR_ARG\r\n");
#endif
    } else if (argc == 5) {
#if (LWIP_VER_NUM >= 212) || defined(LWIP_VER_NUM)
        u8_t ifindex = netifapi_netif_name_to_index(argv[1]);
        if (ifindex == 0) {
            eshell_putstring("unknown interface: %s\r\n", argv[1]);
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }
        ip4_addr_t ip, netmask, gw;
        int ret = inet_aton(argv[2], &ip);
        ret += inet_aton(argv[3], &netmask);
        ret += inet_aton(argv[4], &gw);
        if (ret != 3) {
            eshell_putstring("inet_aton error\n");
            eshell_putstring("ERROR_ARG\r\n");
        }
        netifapi_netif_set_addr(netif_get_by_index(ifindex), &ip, &netmask, &gw);
        eshell_putstring("%s OK\r\n",__func__);
#else
        eshell_putstring("ERROR_ARG\r\n");
#endif
    } else {
        eshell_putstring("ERROR_ARG\r\n");
    }
    return;
}

#ifdef LWIP_NETSTAT
static void do_netstat(int argc, char *argv[]) {
#define NETSTAT_MAX_LEN 64
    net_conn_t conn_list[NETSTAT_MAX_LEN] = {0};
    int real_count = 0;
    int ret = netstat(conn_list, sizeof(conn_list) / sizeof(net_conn_t), &real_count);

    if (ret == -1) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }

    eshell_putstring("=============================\n");
    for (int i = 0; i < real_count; i++) {
        net_conn_t conn = conn_list[i];
        eshell_putstring("%s:%d %s:%d %s\n",
                         conn.local_ip, conn.local_port, conn.remote_ip, conn.remote_port, conn.state);
    }
    eshell_putstring("=============================\n");
}
#endif
#endif

#ifdef NET_WIFI_SOCKET_SUPPORT
static void do_wifi_socket(int argc, char *argv[])
{
    struct WIFI_SOCKET_C wifisocket;

    eshell_putstring("%s\r\n",__func__);
    if(argc < 2)
    {
        return;
    }
    for (int i = 0; i < argc; i++)
    {
        eshell_putstring("argv[%d] = %s  \r\n",i,argv[i]);
        if (i > 0)
        {
            char *p = argv[i];
            if ( *p == 45) /* '-' */
            {
                p++;
                char opt = *p;
                char optarg[20] = {0};
                p++;
                int i = 0;
                for (; *p != '\0'; i++)
                {
                    optarg[i] = *p;
                    p++;
                }
                switch(opt) {
                    case 's':
                        memcpy(wifisocket.wifi_socket_ip, optarg, i);
                        break;
                    case 'p':
                        wifisocket.wifi_socket_port = atoi(optarg);
                        break;
                    default:
                        break;
                }
            }
        }
    }
    return wifi_socket_start(&wifisocket);
}

static void do_srecord(int argc, char *argv[])
{
    if(argc < 2) {
        eshell_putstring("param error\r\n");
        return;
    }
    char state = atoi(argv[1]);
    set_wifi_audio_state((bool)state);
}
#endif

#ifdef NET_PING_SUPPORT
static void do_nping(int argc, char *argv[])
{
    int ret;
    int count, interval, len, echo_level;
    in_addr_t ping_dst;
    in_addr_t ping_src;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    if (argc >= 3) {
        count = atoi(argv[2]);
    } else {
        count = 4;
    }

    if (argc >= 4) {
        interval = atoi(argv[3]);
    } else {
        interval = 1000;
    }

    if (argc >= 5) {
        len = atoi(argv[4]);
    } else {
        len = 32;
    }

    if (argc >= 6) {
        echo_level = atoi(argv[5]);
    } else {
        echo_level = 1;
    }

    if (argc >= 7) {
        // if src is x.x.x.x
        ret = inet_aton(argv[6], &ping_src);
        if (!ret) {
            eshell_putstring("ERROR_ARG ping_src:%s\r\n", argv[6]);
            return;
        }
    } else {
        ping_src = INADDR_ANY;
    }

    if (count <= 0 || interval <= 0 || len <= 0) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    if (interval < 5 ) {
        interval = 5;
    } else if (interval > 10*1000) {
        interval = 10*1000;
    }

    if (len > 1460) {
        len = 1460;
    }

    if (echo_level > 0) {
        echo_level = 1;
    } else {
        echo_level = 0;
    }

    // if dest is x.x.x.x
    ret = inet_aton(argv[1], &ping_dst);
    if (!ret) {
        // if dest needs dns resolving
        struct hostent * host = gethostbyname(argv[1]);
        if (!host){
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }
        ping_dst = *(in_addr_t *)(host->h_addr_list[0]);
    }


    ping_init(&ping_dst, count, interval, len, echo_level, &ping_src);
    eshell_putstring("%s OK\r\n",__func__);
}
#endif

#ifdef NET_ICMP_REPLY_LEN_SET
extern void icmp_set_reply_len(u16_t len);
static void do_icmp_reply_len_set(int argc, char *argv[])
{
    int arg;
    arg = atoi(argv[1]);
    icmp_set_reply_len((u16_t)arg);
    eshell_putstring("set ping reply length: %d\n", arg);
}
#endif

#ifdef __SNIFFER_MODE__
static void at_sniffer_handler(const u8 *data, u32 data_len, int signal)
{
    u16 seq;
    u8 type;
    char *type_c = NULL;
    const u8 *frame = data;
    if (data == NULL) {
        eshell_putstring("ldpc:%d\n", data_len);
    } else {
        type = frame[0] & 0xFC;
        switch (type) {
            case BEACON:
                //channel = get_channel_of_beaon((u8 *)frame, data_len);
                type_c = "BEACON";
                break;
            case QOS_DATA:
            case DATA:
                if ((frame[1] & 0x3) == 0x1) {
                    type_c = "TODS_DATA";
                } else {
                    type_c = "FROMDS_DATA";
                }
                break;
            case PROBE_REQ:
                type_c = "PROBE_REQ";
                break;
            case PROBE_RSP:
                type_c = "PROBE_RSP";
                break;
            case AUTH:
                type_c = "AUTH";
                break;
            case DEAUTH:
                type_c = "DEAUTH";
                break;
            case ASSOC_REQ:
                type_c = "ASSOC_REQ";
                break;
            case ASSOC_RSP:
                type_c = "ASSOC_RSP";
                break;
            case RTS:
                type_c = "RTS";
                break;
            case CTS:
                type_c = "CTS";
                break;
            case ACK:
                type_c = "ACK";
                break;
            case DATA_ACK:
                type_c = "DATA_ACK";
                break;
            case BLOCKACK:
                type_c = "BLOCKACK";
                break;
            case ACTION:
                type_c = "ACTION";
                break;
            case QOS_NULL_FRAME:
                type_c = "QOS_NULL_FRAME";
                break;
            case NULL_FRAME:
                type_c = "NULL_FRAME";
                break;
            case BLOCKACK_REQ:
                type_c = "BLOCKACK_REQ";
                break;
            case PS_POLL:
                type_c = "PS_POLL";
                break;
            default:
                type_c = "UNKNOWN";
                eshell_putstring("UNKNOWN type:0x%02x, len:%d\n", type, data_len);
                DUMP8("%02x ", data - 16, 16);
                DUMP8("%02x ", data, MIN(26, data_len));
                return;
        }

        if (data_len < 16) {
            eshell_putstring("%s A1=" MACSTR " len:%d rssi:%d\n", type_c,
                   TR_MAC2STR(frame + 4), data_len, signal);
        } else if (data_len < 22) {
            eshell_putstring("%s A1=" MACSTR " A2=" MACSTR ", len:%d, rssi:%d\n", type_c,
                   TR_MAC2STR(frame + 4), TR_MAC2STR(frame + 10), data_len, signal);
        } else {
            seq = (frame[22] | (frame[23] << 8)) >> 4;
            eshell_putstring("%s A1=" MACSTR " A2=" MACSTR " A3=" MACSTR ", seq:%d, len:%d, rssi:%d\n", type_c,
                   TR_MAC2STR(frame + 4), TR_MAC2STR(frame + 10), TR_MAC2STR(frame + 16),
                   seq, data_len, signal);
        }
    }
    return;
}

static void do_sniffer_start(int argc, char *argv[])
{
    int ret;
    int i;
    uint8_t f_mgmt=0, f_fromds=0, f_tods=0, f_error=0, f_ack=0, f_null=0, f_rts=0;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    bes_sniffer_start(at_sniffer_handler);

    for (i = 1; i < argc; ++i) {
        //eshell_putstring("%s\n", argv[i]);
        if (strcmp(argv[i], "MGMT") == 0) {
            f_mgmt = 1;
        } else if (strcmp(argv[i], "FROMDS") == 0) {
            f_fromds = 1;
        } else if (strcmp(argv[i], "TODS") == 0) {
            f_tods = 1;
        } else if (strcmp(argv[i], "LDPC") == 0) {
            f_error = 1;
        } else if (strcmp(argv[i], "ACK") == 0) {
            f_ack = 1;
        } else if (strcmp(argv[i], "NULL") == 0) {
            f_null = 1;
        } else if (strcmp(argv[i], "RTS") == 0) {
            f_rts = 1;
        } else {
            bes_sniffer_stop();
            eshell_putstring("ERROR_ARG\r\n");
            return;
        }
    }
    ret = bes_sniffer_set_filter(f_mgmt, f_fromds, f_tods, f_error, f_ack, f_rts, f_null);
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_sniffer_set_channel(int argc, char *argv[])
{
    int ret;
    u8 channel;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    channel = atoi(argv[1]);
    ret = bes_sniffer_set_channel(channel);
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);
}

static void do_sniffer_stop(int argc, char *argv[])
{
    if (argc != 1) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    bes_sniffer_stop();
    eshell_putstring("%s OK\r\n",__func__);
}
#endif

#if WIFI_NET_TOOL_SUPPORT
void do_net_tool_test(int argc, char *argv[])
{
    int ret;

    ret = bes_net_tool_test();
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }
    eshell_putstring("%s OK\r\n",__func__);

    return;
}
#endif

#ifdef WIFI_BT_COEX_SUPPORT
static void do_coex_cmd(int argc, char *argv[])
{
    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    if (strcasecmp(argv[1], "epta") == 0 && argc == 5) {
        int wifi_duration = atoi(argv[2]);
        int bt_duration = atoi(argv[3]);
        int hw_epta_enable = atoi(argv[4]);

        eshell_putstring("wifi_duration %d\n", wifi_duration);
        eshell_putstring("bt_duration %d\n", bt_duration);
        eshell_putstring("hw_epta_enable %d\n", hw_epta_enable);

        bwifi_set_epta_param(wifi_duration, bt_duration, hw_epta_enable);
    } else if (strcasecmp(argv[1], "test") == 0 && argc >= 3 && argc <= 7) {
        int ret;
        uint32_t value[5] = {0};

        for (int i = 0; ((i < (argc - 2)) && (i < (sizeof(value) / sizeof(value[0])))); i++)
            value[i] = eshell_strtoul(argv[i+2]);

        ret = bwifi_coex_test_cmd(value, argc - 2);
        if (ret)
            eshell_putstring("coex test cmd failed! cmd:%d ret:%d\r\n", value[0], ret);
    } else if (strcasecmp(argv[1], "dump_win_stats") == 0 && argc == 2) {
        if (bwifi_dump_coex_win_stats())
            eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("ERROR_ARG\r\n");
    }
}
#endif

#ifdef LWIP_IPV6_SUPPORT
#ifdef WIFI_UNIT_TEST_IPV6_ENABLE
static void do_server_ipv6(int argc, char *argv[])
{
    int ret = 0;
    int socket_type = 0;
    char *ipv6_addr = NULL;
    u16_t port = 0;

    if (argc < 4) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    socket_type = atoi(argv[1]);
    ipv6_addr = argv[2];
    port = atoi(argv[3]);

    ret = ipv6_socket_server(socket_type, ipv6_addr, port);
    if (ret == 0) {
        eshell_putstring("do ipv6 sercer ok\r\n");
    } else {
        eshell_putstring("ERROR_FAIL\r\n");
    }
    return;
}

static void do_client_ipv6(int argc, char *argv[])
{
    int ret = 0;
    int socket_type = 0;
    char *ipv6_addr = NULL;
    u16_t port = 0;

    if (argc < 4) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    socket_type = atoi(argv[1]);
    ipv6_addr = argv[2];
    port = atoi(argv[3]);

    ret = ipv6_socket_client(socket_type, ipv6_addr, port);
    if (ret == 0) {
         eshell_putstring("do ipv6 client ok\r\n");
    } else {
        eshell_putstring("ERROR_FAIL\r\n");
    }
    return;
}
#endif
#endif

#ifdef BWIFI_UNIT_TEST
extern int bwifi_unit_test(void);
static void do_bwifi_unit_test(int argc, char *argv[])
{
    if (argc > 1) {
        eshell_putstring("ERROR_ARG\n");
        eshell_putstring("This command requires no parameters.\n");
        return;
    }

    eshell_putstring("bwifi unit test start...\n");
    int ret = bwifi_unit_test();
    if (ret) {
        eshell_putstring("ERROR_FAIL\n");
    } else {
        eshell_putstring("%s OK\n", __func__);
    }
}
#endif

static void do_get_wifi_dev_addr(int argc, char* argv[])
{
    uint8_t mac_addr[ETH_ALEN] = {0};
    BWIFI_INTF_TYPE_T type;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG, command require 1 parameter \n");
        eshell_putstring("get_mac 0: sta addr \nget_mac 1: softap addr \nget_mac 2: p2p addr \n");
        return;
    }
    type = (BWIFI_INTF_TYPE_T)atoi(argv[1]);
    if (type < WIFI_IF_STATION || type > WIFI_IF_P2P) {
        eshell_putstring("error interface type, must be 0~2: STA = 0, SOFTAP = 1, P2P = 2\n");
        return;
    }

    if (bwifi_get_dev_mac(type, mac_addr)) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("wifi mac_addr=" MACSTR "\r\n", TR_MAC2STR(mac_addr));
    }

    return;
}

static void do_powersave_filter_test(int argc, char* argv[])
{
#if defined(__SET_MULTICAST_FILTER__)
    u8 addr_one[ETH_ALEN] = {0x01,0x00,0x5e,0x7f,0xff,0xfa};
    u8 addr_two[ETH_ALEN] = {0x01,0x00,0x5e,0x00,0x00,0xfb};
#endif
    int mode = -1;
    int ret = -1;

    if (argc == 2) {
        mode = atoi(argv[1]);
    } else {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    switch (mode) {
#if defined(__SET_MULTICAST_FILTER__)
        case 0: /* disable multicast filter */
            ret = bwifi_set_multicast_filter(0, NULL);
            break;
        case 1: /* enable multicast filter */
            ret = bwifi_set_multicast_filter(1, NULL);
            break;
        case 2: /* clean multicast addr table */
            ret = bwifi_set_multicast_filter(2, NULL);
            break;
        case 3: /* filter all multicast */
            ret = bwifi_set_multicast_filter(3, NULL);
            break;
        case 4: /* multicast filter address add */
            ret = bwifi_set_multicast_filter(4, addr_one);
            ret = bwifi_set_multicast_filter(4, addr_two);
            break;
        case 5: /* multicast filter address delete */
            ret = bwifi_set_multicast_filter(5, addr_one);
            break;
#endif
#if defined(__SET_BROADCAST_FILTER__)
        case 6: /* enable broadcast filter */
            ret = bwifi_set_broadcast_filter(1);
            break;
        case 7: /* disable broadcast filter */
            ret = bwifi_set_broadcast_filter(0);
            break;
#endif
#if defined(__SET_ARP_OFFLOAD__)
        case 8: /* enable arp offload */
            ret = bwifi_set_arp_offload(1, 0, 0);
            break;
        case 9: /* disable arp offload */
            ret = bwifi_set_arp_offload(0, 0, 0);
            break;
#endif
#if defined(__SET_BEACON_FILTER__)
        case 10: /* enable beacon filter */
            ret = bwifi_set_beacon_filter(1);
            break;
        case 11: /* disable beacon filter */
            ret = bwifi_set_beacon_filter(0);
            break;
#endif
        default:
            eshell_putstring("%s unknown filter mode(%d)\n", __func__, mode);
            break;
    }

    eshell_putstring("%s done, ret = %d\n", __func__, ret);
}

#ifdef SDIO_WIFI_HOST
static void do_wifi_sdio_power_test(int argc, char* argv[])
{
    bool power_on = false;
    int ret = -1;
    SDIO_INIT_USER_T user;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    power_on = atoi(argv[1]) == 0 ? false : true;

    if (strcasecmp(argv[2], "wifi") == 0) {
        user = SDIO_INIT_USER_WIFI;
    } else if (strcasecmp(argv[2], "bt") == 0) {
        user = SDIO_INIT_USER_BT;
    } else if (strcasecmp(argv[2], "custom") == 0) {
        user = SDIO_INIT_USER_CUSTOM;
    } else {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    if (power_on) {
        ret = app_sdio_host_init(user);
    } else {
        ret = app_sdio_host_deinit(user);
    }

    eshell_putstring("sdio power %s %s done, ret = %d\n", power_on ? "on" : "off", argv[2], ret);
    return;
}
#endif

#ifdef WFTSF_BASE
static void do_wifi_tsf_init(int argc, char* argv[])
{
    static uint8_t tsf_init_flags = 0;

    if (tsf_init_flags) {
        eshell_putstring("wifi tsf module have inited\n");
        return;
    }
    tsf_init_flags = 1;
    hal_wifitsf_enable();
}

static void do_get_wifi_tsf(int argc, char* argv[])
{
    uint32_t tsf_low = 0;
    uint32_t tsf_hig = 0;
    uint64_t tsf = 0;

    tsf  = hal_wifitsf_timer_get();
    tsf_low = tsf & 0xffffffff;
    tsf_hig = (tsf >> 32) & 0xffffffff;
    eshell_putstring("get tsf high = %u low tsf = %u\n", tsf_hig, tsf_low);
}
#endif

static void do_get_country_code(int argc, char *argv[])
{
    int ret;
    char country_code[3]= {0};

    if (argc == 1) {
        ret = bwifi_get_country_code(country_code);
        if (ret == 0) {
            eshell_putstring("country code = %s\r\n", country_code);
        } else {
            eshell_putstring("%s get country code failed!\r\n",__func__);
        }
    }

    if (argc == 2 && argv[1][0] == '?') {
        ret = 14 + 28;
        int *chan_list = (int *)malloc(ret * sizeof(int));
        memset(chan_list, 0, ret * sizeof(int));
        ret = bwifi_get_supported_chan_list(chan_list);
        for (int i = 0; i < ret; i++) {
            eshell_putstring("channel list: %d\n", chan_list[i]);
        }
        free(chan_list);
    }

    return;
}

static void do_set_country_code(int argc, char *argv[])
{
    int ret;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    ret = bwifi_set_country_code(argv[1]);
    if (ret == 0) {
        eshell_putstring("%s OK\r\n",__func__);
    } else {
        eshell_putstring("%s set country code failed!\r\n",__func__);
    }

    return;
}

/********************************************************************************
 * Wi-Fi stack v2 only
 *******************************************************************************/

#if (WIFI_STACK_VER == 2)
#ifdef WIFI_BIGDATA_COLLECT
static void do_get_last_bss_bigdata(int argc, char *argv[])
{
    struct bwifi_bss_bigdata info;
    int ret;

    memset(&info, 0, sizeof(info));

    ret = bwifi_get_last_bss_info(&info);
    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }

    eshell_putstring("Last connected BSS (big data):\r\n");
    eshell_putstring("  oui        : %02x:%02x:%02x\r\n", info.oui[0], info.oui[1], info.oui[2]);
    eshell_putstring("  roam_cnt   : %d\r\n", info.roam_cnt);
    eshell_putstring("  akm        : %d\r\n", info.akm);
    eshell_putstring("  wifi_proto : %d\r\n", info.wifi_proto);
    eshell_putstring("  antenna    : %d\r\n", info.antenna);
    eshell_putstring("  mu_mimo    : %d\r\n", info.mu_mimo);
    eshell_putstring("  kvr_mode   : %d\r\n", info.kvr_mode);
    eshell_putstring("  passpoint  : %d\r\n", info.passpoint);
    eshell_putstring("  country    : %c%c\r\n",
                     (info.country[0] >= 0x20 && info.country[0] <= 0x7e) ? info.country[0] : '-',
                     (info.country[1] >= 0x20 && info.country[1] <= 0x7e) ? info.country[1] : '-');
    eshell_putstring("  kvie       : %d\r\n", info.kvie);
    eshell_putstring("  channel    : %d\r\n", info.channel);
    eshell_putstring("  bw         : %d\r\n", info.bw);
    eshell_putstring("  rssi       : %d\r\n", info.rssi);
    eshell_putstring("  snr        : %d\r\n", info.snr);
    eshell_putstring("  noise      : %d\r\n", info.noise);
    eshell_putstring("  data_rate  : %d\r\n", info.data_rate);
}
#endif

static void do_noa_req(int argc, char *argv[])
{
    BWIFI_INTF_TYPE_T type;
    struct bwifi_noa_config noa_conf;

    if (argc < 5) {
        goto error_arg;
    }

    type = (BWIFI_INTF_TYPE_T)atoi(argv[1]);
    if (type < WIFI_IF_SOFTAP || type > WIFI_IF_P2P) {
        goto error_arg;
    }

    noa_conf.count = (uint8_t)atoi(argv[2]);
    noa_conf.interval = (uint16_t)atoi(argv[3]);
    noa_conf.duration = (uint16_t)atoi(argv[4]);
    noa_conf.dyn_noa = false;

    eshell_putstring("NOA REQ: iftype=%d, count=%d, interval=%d,"
                     " duration=%d, dyn_noa=%d\r\n",
                     type, noa_conf.count, noa_conf.interval,
                     noa_conf.duration, noa_conf.dyn_noa);

    if (bwifi_noa_request(type, &noa_conf)) {
        eshell_putstring("ERROR_FAIL\r\n");
        return;
    }

    eshell_putstring("%s OK\r\n", __func__);
    return;

error_arg:
    eshell_putstring("ERROR_ARG\r\n");
    eshell_putstring("wanoa \"iftype\" \"count\" \"interval\" \"duration\" \r\n");
    eshell_putstring("\tiftype = 1 (SOFTAP) or 2 (P2P)\r\n");
    eshell_putstring("\tcount = 0 ~ 255, 0 for halt and 255 for continuous\r\n");
    eshell_putstring("\tinterval (in ms) should larger than duration (in ms)\r\n");
    return;
}

static void do_wifi_noa_gc_abs_extend(int argc, char *argv[])
{
    int abs_offset;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    abs_offset = atoi(argv[1]);

    if (bwifi_noa_gc_abs_extend(abs_offset))
        eshell_putstring("%s FAIL, abs_offset=%d\r\n", __func__, abs_offset);
    else
        eshell_putstring("%s OK, abs_offset=%d\r\n", __func__, abs_offset);
}

static void do_twt_req(int argc, char *argv[])
{
    uint8_t mac[ETH_ALEN];

    if (argc < 3) {
        goto error_arg;
    }

    str2mac(argv[2], mac);
    if (!net_is_valid_mac(mac)) {
        goto error_arg;
    }

    if (strcmp(argv[1], "setup") == 0) {
        uint8_t setup_type;
        struct bwifi_twt_config twt_conf;

        if (argc < 8) {
            goto error_arg;
        }

        setup_type = (uint8_t)atoi(argv[3]);
        twt_conf.flow_type = (uint8_t)atoi(argv[4]);
        twt_conf.flow_id = 0;
        twt_conf.wake_dur_unit = 0;
        twt_conf.min_wake_dur = (uint8_t)atoi(argv[5]);
        twt_conf.wake_int_exp = (uint8_t)atoi(argv[6]);
        twt_conf.wake_int_mantissa = (uint8_t)atoi(argv[7]);

        eshell_putstring("TWT SETUP: addr=" MACSTR ", setup_type=%d, flow_type=%d,"
                         " wake_dur_unit=%d, min_wake_dur=%d,"
                         " wake_int_exp=%d, wake_int_mantissa=%d\r\n",
                         TR_MAC2STR(mac), setup_type, twt_conf.flow_type,
                         twt_conf.wake_dur_unit, twt_conf.min_wake_dur,
                         twt_conf.wake_int_exp, twt_conf.wake_int_mantissa);

        if (bwifi_twt_setup(mac, setup_type, &twt_conf)) {
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }

    } else if (strcmp(argv[1], "teardown") == 0) {
        uint8_t flow_id;

        if (argc < 4) {
            goto error_arg;
        }

        flow_id = (uint8_t)atoi(argv[3]);
        eshell_putstring("TWT TEARDOWN: addr=" MACSTR ", flow_id=%d\r\n",
                         TR_MAC2STR(mac), flow_id);

        if (bwifi_twt_teardown(mac, flow_id)) {
            eshell_putstring("ERROR_FAIL\r\n");
            return;
        }
    } else {
        goto error_arg;
    }

    eshell_putstring("%s OK\r\n", __func__);
    return;

error_arg:
    eshell_putstring("ERROR_ARG\r\n");
    eshell_putstring("\r\nFor TWT setup request:\r\n");
    eshell_putstring("wstwt setup \"peer_addr\" \"setup_type\" \"flow_type\" "
                     "\"min_wake_duration\" \"wake_interval_exponent\" \"wake_interval_mantissa\""
                     "\r\n");
    eshell_putstring("\tpeer_addr = <xx:xx:xx:xx:xx:xx>\r\n");
    eshell_putstring("\tsetup_type = <0: request, 1: suggest, 2: demand>\r\n");
    eshell_putstring("\tflow_type = <0: announced, 1: unannounced>\r\n");
    eshell_putstring("\tmin_wake_duration = <0 if no constraints>, in 256us\r\n");
    eshell_putstring("\twake_interval_exponent = <0 if no constraints>\r\n");
    eshell_putstring("\twake_interval_mantissa = <0 if no constraints>\r\n");
    eshell_putstring("\r\nFor TWT teardown request:\r\n");
    eshell_putstring("wstwt teardown \"peer_addr\" \"flow_id\"\r\n");
    return;
}

static void do_set_wifi_dbg_gpio(int argc, char *argv[])
{
    int ret;
    uint8_t enable;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    enable = (uint8_t)atoi(argv[1]);

    if (enable == 0) {
        ret = bwifi_set_debug_gpio(0, NULL, 0);
    } else if (enable == 1 && argc > 2) {
        uint8_t gpio[32] = {0};
        int count = 0;

        for (int i = 0; i < (argc - 2); i++) {
            uint32_t value = eshell_strtoul(argv[i + 2]);
            for (int j = 0; (j < 4) && ((j + (i * 4)) < (int)sizeof(gpio)); j++) {
                gpio[j + (i * 4)] = (value >> (j * 8)) & 0xFF;
                count++;
            }
        }
        ret = bwifi_set_debug_gpio(1, gpio, count);
    } else {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    if (ret) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("%s OK\r\n", __func__);
    }
    return;
}

static void do_probe_req(int argc, char *argv[])
{
    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    if (bwifi_set_probe_req_filter((uint8_t)atoi(argv[1]))) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("%s OK\r\n", __func__);
    }
    return;
}

static void do_set_vif_info(int argc, char *argv[])
{
    int vif_idx, offset, value, len;

    if (argc < 5) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    vif_idx = eshell_strtoul(argv[1]);
    offset = eshell_strtoul(argv[2]);
    len = eshell_strtoul(argv[3]);
    value = eshell_strtoul(argv[4]);

    bwifi_set_vif_info(vif_idx, offset, len, &value);
    return;
}

#ifdef STA_HAS_P2P_CAPA
static void do_change_vif_type(int argc, char *argv[])
{
    int vif_idx;
    BWIFI_INTF_WORK_TYPE_T iftype;

    if (argc < 3) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    vif_idx = atoi(argv[1]);
    iftype = (BWIFI_INTF_WORK_TYPE_T)atoi(argv[2]);

    if (bwifi_change_vif_type(vif_idx, iftype))
        eshell_putstring("ERROR_FAIL\r\n");
    else
        eshell_putstring("%s OK\r\n",__func__);
}
#endif

#ifdef __AP_MODE__
static void do_ap_tbtt_move(int argc, char *argv[])
{
    int ret;
    int32_t offset;

    if (argc == 2) {
        offset = atoi(argv[1]);

        ret = bwifi_softap_tbtt_move(offset);
        if (ret == 0)
            eshell_putstring("%s success, offset: %d us\r\n", __func__, offset);
        else
            eshell_putstring("%s fail, offset: %d us\r\n", __func__, offset);
    } else {
        eshell_putstring("ERROR_ARG, usage example: wamove 20000\r\n");
    }
}
#endif

#ifndef FHOST_MASTER
extern int test_amsdu_len_set(uint32_t len);
static void do_amsdu_tx_len_set(int argc, char *argv[])
{
    int len = 0;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }
    len = atoi(argv[1]);
    test_amsdu_len_set(len);
}

void do_set_signal_test(int argc, char *argv[])
{
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_TEST_SIGNALINGMODE);
    eshell_platform_reboot();
}

#ifdef VOWLAN_SUPPORT
extern void vowlan_app_init(void);
void do_volwan_test(int argc, char *argv[])
{
    eshell_putstring("========== VOWLAN START  ==========\r\n");

    vowlan_app_init();
}
#endif

void do_debug_netbuf(int argc, char *argv[])
{
    eshell_putstring("netbuf used %d\r\n", NETBUF_MEM_USED);
#ifdef LWIP_MEM_USER_TRACK
    uint32_t *mem_alloc = NETBUF_MEM_TASK_USED;
    for (int i = 0; i < MAX_REC_TASK_NUM; i++) {
        eshell_putstring("task id:%d, used:%d \r\n", i, mem_alloc[i]);
    }
#endif
}
#endif

#ifdef CSI_REPORT
#if (CHIP_WIFI_CSICAP_VER == 4)
#define CSICAP_MEM_SIZE        (2048)
#else
#define CSICAP_MEM_SIZE        (512)
#endif

uint32_t csi_cap_buf[CSICAP_MEM_SIZE];

void csi_info_enqueue(const void *buf, uint32_t size, uint8_t isStbc)
{
    uint32_t *ptr = csi_cap_buf;

    size <<= 2;//words to bytes
    memset(csi_cap_buf, 0, sizeof(csi_cap_buf));
    memcpy(csi_cap_buf, buf, size);
    if (isStbc) {
#if (CHIP_WIFI_CSICAP_VER == 4)
        csi_dump_hi();
        memcpy(csi_cap_buf+size, buf, size);
#else
        memcpy(csi_cap_buf+size, buf+0x400, size);
#endif
    }
    TRACE(0, "%s: len_h0=%d,isStbc=%d", __func__, size, isStbc);
    TRACE(0, "%s, %d, dump\n", __func__,__LINE__);
    for (int m = 0; m < ((size<<isStbc) / (16<<2)); m++) {
        DUMP32("%08x ", ptr, 16);
        osDelay(2);
        ptr += 16;
    }
}

static void do_csi_cap_req(int argc, char *argv[])
{
    struct bwifi_csi_cap_req param = {0};
    param.bw = 0x7;
    param.fmt = 0x3f;
    param.mac_match = 0;
    param.csi_sniff = 1;
    param.lsig_len_min = 0;
    param.lsig_len_max = 0xffe;
    param.mode = 0;
#if (CHIP_WIFI_CSICAP_VER == 1)
    param.mode = 1;
#endif
#if (CHIP_WIFI_CSICAP_VER == 4)
    param.fcs_match = 2;
    param.addr2_match = 0;
    param.pkt_match = 1;
    param.type_match = 1;
    param.subtype_match = 1;
    param.only1_match = 0;
    param.group_mask = 0xf;
    param.fctl_cfg[0] = 0x88; //DATA
    param.fctl_cfg[1] = 0x50; //PROBE_RSP
    param.fctl_cfg[2] = 0xD4; //ACK
    param.fctl_cfg[3] = 0x80; //BEACON;
#endif

    if (argc == 4) {
        param.mode = strtoul(argv[1], NULL, 16);
        param.csi_sniff = strtoul(argv[2], NULL, 16);
        param.lsig_len_min = strtoul(argv[3], NULL, 16);
    } else if (argc >= 9) {
        param.bw = strtoul(argv[1], NULL, 16);
        param.fmt = strtoul(argv[2], NULL, 16);
        param.stbc = strtoul(argv[3], NULL, 16);
        param.mac_match = strtoul(argv[4], NULL, 16);
        param.mode = strtoul(argv[5], NULL, 16);
        param.csi_sniff = strtoul(argv[6], NULL, 16);
        param.lsig_len_min = strtoul(argv[7], NULL, 16);
        param.lsig_len_max = strtoul(argv[8], NULL, 16);
        if (argc == 13) {
#if (CHIP_WIFI_CSICAP_VER == 4)
            param.match_value = strtoul(argv[9], NULL, 16);
            param.group_mask = strtoul(argv[10], NULL, 16);
            param.fctl_value = strtoul(argv[11], NULL, 16);
            str2mac(argv[12], param.addr2);
#endif
        }
    }

    bwifi_csi_cap_req(&param);

    eshell_putstring("%s OK\r\n",__func__);
}
#endif

#ifdef WIFI_NARROW_BW_SUPPORT
static void do_set_narrow_bw(int argc, char *argv[])
{
    uint8_t bw = 0;
    uint8_t mode = 0;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    bw = atoi(argv[1]);
    mode = atoi(argv[2]);
    bwifi_vendor_set_narrow_bw(bw, mode);

    eshell_putstring("%s OK\r\n",__func__);
}
#endif

static void do_set_listen_inteval(int argc , char *argv[])
{
    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return ;
    }

    if (bwifi_set_listen_interval(atoi(argv[1]))) {
        eshell_putstring("%s FAIL\r\n", __func__);
        return ;
    }

    eshell_putstring("%s OK\r\n", __func__);
}

#ifdef __WIFI_RM_EXTEND__
static void do_radio_measure(int argc, char *argv[])
{
    int ret;
    struct radio_measure_param param = {0};
    BWIFI_INTF_TYPE_T iftype;
    uint8_t type = 0;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    iftype = atoi(argv[1]);
    if (iftype >= WIFI_IF_MAX) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    type = atoi(argv[2]);
    if (type >= RADIO_MEASURE_MAX) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    param.rm_type = type;

    if (type == RADIO_MEASURE_CCA_BUSY_DETECT) {
        if (argc < 5) {
            eshell_putstring("ERROR_ARG\n");
            return;
        }

        if (strncmp(argv[3], "*", 1) == 0) {
            param.cca_busy_detect.is_6ghz = true;
            param.cca_busy_detect.channel = (uint8_t)atoi(argv[3] + 1);
        } else {
            param.cca_busy_detect.is_6ghz = false;
            param.cca_busy_detect.channel = (uint8_t)atoi(argv[3]);
        }

        param.cca_busy_detect.detect_time = (uint32_t)atoi(argv[4]);
        if (argc > 5)
            param.cca_busy_detect.start_tsf = (uint64_t)strtoull(argv[5], NULL, 10);

        if (argc > 6) {
            for (int i = 6; i < argc; i++) {
                if (strncmp(argv[i], "RSSI", 4) == 0)
                    param.cca_busy_detect.flags |= RSSI_DETECT_ENABLE;
                else if (strncmp(argv[i], "FAST", 4) == 0)
                    param.cca_busy_detect.flags |= FAST_FREQ_SWITCH_ENABLE;
            }
        }
    }
#ifdef __WIFI_RM_EXTEND_AFH__
    else if (type == RADIO_MEASURE_AFH_2G4 || type == RADIO_MEASURE_AFH_5G) {
        uint32_t selected_ch_index;

        if (argc < 9) {
            eshell_putstring("Error arg\n");
            return;
        }

        selected_ch_index = eshell_strtoul(argv[3]);
        if (type == RADIO_MEASURE_AFH_2G4)
            selected_ch_index &= AFH_MAX_2G4_CHAN_IDX_MASK;
        else if (type == RADIO_MEASURE_AFH_5G)
            // AFH in the 5 GHz frequency band
            selected_ch_index &= AFH_MAX_5G_CHAN_IDX_MASK;

        param.afh_detect.selected_channel = selected_ch_index;
        param.afh_detect.detect_time = (uint32_t)atoi(argv[4]);
        param.afh_detect.start_tsf = (uint64_t)strtoull(argv[5], NULL, 10);
        param.afh_detect.mode = atoi(argv[6]);
        param.afh_detect.detect_counter = atoi(argv[7]);
        param.afh_detect.detect_interval = (uint32_t)atoi(argv[8]);

        if (argc > 9 && strlen(argv[9]) > 0)
            param.afh_detect.diff_th = (uint32_t)atoi(argv[9]);
        else
            param.afh_detect.diff_th = 10;

        if (argc > 10 && strlen(argv[10]) > 0)
            param.afh_detect.max_acp = (uint32_t)atoi(argv[10]);
        else
            param.afh_detect.max_acp = 50;

        if (argc > 11 && strlen(argv[11]) > 0)
            param.afh_detect.beta = (uint32_t)atoi(argv[11]);
        else
            param.afh_detect.beta = 26;

        if (argc > 12 && strlen(argv[12]) > 0)
            param.afh_detect.target_ch_num = (uint32_t)atoi(argv[12]);
        else
            param.afh_detect.target_ch_num = 2;
    }
#endif

    ret = bwifi_radio_measure(iftype, &param);
    if (ret == 0)
        eshell_putstring("%s OK\r\n",__func__);
    else
        eshell_putstring("%s FAIL!\r\n",__func__);
}
#endif

static void do_set_sleep_mode(int argc, char *argv[])
{
    enum wifi_sleep_config_item sleep_config_item;
    uint8_t val;
    int ret;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    sleep_config_item = atoi(argv[1]);
    val = atoi(argv[2]);

    ret = bwifi_set_sleep_mode(sleep_config_item, val);
    if (ret == 0)
        eshell_putstring("%s OK\r\n",__func__);
    else
        eshell_putstring("%s FAIL!\r\n",__func__);

}

static void do_set_user_sleep(int argc, char *argv[])
{
    bool sleep_en;
    bool fastctrl = false;
    int ret;

    if (argc != 2 && argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    sleep_en = atoi(argv[1]);
    if (argc > 2)
        fastctrl = atoi(argv[2]);
    ret = bwifi_set_user_sleep(sleep_en, fastctrl);
    if (ret == 0)
        eshell_putstring("%s OK\r\n",__func__);
    else
        eshell_putstring("%s FAIL!\r\n",__func__);

}

#ifdef WIFI_PD_SLEEP
static void do_set_pd_sleep(int argc, char *argv[])
{
    uint8_t pd_sleep_en;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    pd_sleep_en = atoi(argv[1]);
    bwifi_set_pd_sleep(pd_sleep_en);

    eshell_putstring("%s OK\r\n",__func__);
}
#endif

#ifdef WIFI_LOGIC_DBG
static const char *report_type_str[LOGIC_DBG_REPORT_TYPE_MAX] = {
    "MANUAL",    // LOGIC_DBG_REPORT_TYPE_TRIGGER
    "AUTO",      // LOGIC_DBG_REPORT_TYPE_AUTO
};

static const char *bes_logic_dbg_get_report_type_str(u8 report_type)
{
    if (report_type >= LOGIC_DBG_REPORT_TYPE_MAX)
        return "UNKOWN";

    return report_type_str[report_type];
}

static void do_get_logic_dbg_param(int argc, char *argv[])
{
    int i;
    bool start;
    uint8_t report_types;

    if (bwifi_get_logic_dbg_param(&start, &report_types)) {
        eshell_putstring("%s FAIL\r\n", __func__);
        return;
    }

    eshell_putstring("running_state:%s\r\n", start ? "started" : "stopped");
    eshell_putstring("report_types:\r\n");
    for (i = 0; i < LOGIC_DBG_REPORT_TYPE_MAX; i++)
        eshell_putstring("\t* %s : %d\n",
                         bes_logic_dbg_get_report_type_str(i),
                         !!(report_types & BIT(i)));
}

static void do_set_logic_dbg_param(int argc, char *argv[])
{
    const char *state_prefix = "running_state:";
    const char *types_prefix = "report_types:";
    char *token;
    int i = 0, start = 0, report_types = 0;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    if (strncmp(argv[1], state_prefix, strlen(state_prefix)) != 0) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    token = argv[1] + strlen(state_prefix);
    if (strncmp(token, "started", strlen("started")) == 0) {
        start = 1;
    } else if (strncmp(token, "stopped", strlen("stopped")) == 0) {
        start = 0;
    } else {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    if (start) {
        if (strncmp(argv[2], types_prefix, strlen(types_prefix)) != 0) {
            eshell_putstring("ERROR_ARG\n");
            return;
        }

        token = argv[2] + strlen(types_prefix);
        for (i = 0; i < LOGIC_DBG_REPORT_TYPE_MAX; i++) {
            if (strstr(token, bes_logic_dbg_get_report_type_str(i)) != NULL)
                report_types |= BIT(i);
        }
    }

    if (bwifi_set_logic_dbg_param(start, report_types)) {
        eshell_putstring("%s FAIL\r\n", __func__);
        return;
    }

    eshell_putstring("%s OK\r\n",__func__);
}
#endif

// Trigger WiFi lmac crash for Abnormal Scenarios test cases.
static void do_trigger_lmac_crash(int argc, char *argv[])
{
    uint8_t ops = 0;

    if (argc > 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    if (argc == 2)
        ops = atoi(argv[1]);

    if (bwifi_trigger_lmac_crash(ops)) {
        eshell_putstring("ERROR_FAIL\r\n");
    } else {
        eshell_putstring("%s OK\r\n", __func__);
    }
    return;
}

static void do_read_fw_mem(int argc, char *argv[])
{
    uint32_t addr;
    uint32_t value = 0;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    addr = eshell_strtoul(argv[1]);

    if (bwifi_read_fw_mem(addr, &value)) {
        eshell_putstring("[FW_RD]:[0x%08x] FAIL\r\n", addr);
        return;
    }

    eshell_putstring("[FW_RD]:[0x%08x]=0x%08x\r\n", addr, value);
}

static void do_write_fw_mem(int argc, char *argv[])
{
    uint32_t addr;
    uint32_t value;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    addr  = eshell_strtoul(argv[1]);
    value = eshell_strtoul(argv[2]);

    if (bwifi_write_fw_mem(addr, value)) {
        eshell_putstring("[FW_WR]:[0x%08x]=0x%08x FAIL\r\n",
                         addr, value);
        return;
    }

    eshell_putstring("[FW_WR]:[0x%08x]=0x%08x\r\n", addr, value);
}

static void do_get_fw_sys_stats(int argc, char *argv[])
{
    struct bwifi_fw_sys_stats stats = {0};
    uint32_t cpu_sleep_pct, doze_pct;
    char buf[128];
    int len = 0;

    if (argc != 1) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    if (bwifi_get_fw_sys_stats(&stats)) {
        eshell_putstring("%s FAIL\r\n", __func__);
        return;
    }

    if (stats.stats_time == 0) {
        eshell_putstring("System statistics: not ready\r\n");
        return;
    }

    cpu_sleep_pct = (uint32_t)(((uint64_t)stats.cpu_sleep_time * 100) / stats.stats_time);
    doze_pct      = (uint32_t)(((uint64_t)stats.doze_time * 100) / stats.stats_time);

    len += snprintf(&buf[len], sizeof(buf) - len, "\nSystem statistics:\r\n");
    len += snprintf(&buf[len], sizeof(buf) - len, "  CPU sleep ratio : %3u%%\r\n", cpu_sleep_pct);
    len += snprintf(&buf[len], sizeof(buf) - len, "  Doze ratio      : %3u%%\r\n", doze_pct);
    len += snprintf(&buf[len], sizeof(buf) - len, "  Stats time      : %u ms\r\n", stats.stats_time);

    eshell_putstring("%s", buf);
}

static void do_mib2_dbg_cfg(int argc, char *argv[])
{
    uint8_t cfg;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    if (strcmp(argv[1], "enable") == 0)
        cfg = 1;
    else if (strcmp(argv[1], "clear") == 0)
        cfg = 2;
    else //get
        cfg = 0;
    bwifi_mib2_dbg_cfg(cfg);

    eshell_putstring("%s OK\r\n",__func__);
}

static void do_set_bcn_prefin(int argc, char *argv[])
{
    uint8_t enable, mode, vif_idx = 0;
    uint32_t pretbtt_margin = 0;

    if (argc < 3) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    enable = atoi(argv[1]);
    mode = atoi(argv[2]);

    if (argc == 4)
        vif_idx = atoi(argv[3]);
    if (argc == 5)
        pretbtt_margin = atoi(argv[4]);

    bwifi_set_bcn_prefin(enable, mode, vif_idx, pretbtt_margin);

    eshell_putstring("%s OK\r\n",__func__);
}

static void do_fix_policy_table_set(int argc, char *argv[])
{
    uint8_t enable;
    uint32_t policy_table;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    enable = strtoul(argv[1], NULL, 16);
    policy_table = strtoul(argv[2], NULL, 16);
    bwifi_fix_policy_table_set(enable, policy_table);

    eshell_putstring("%s OK\r\n",__func__);
}

static void do_bss_color_phy_cfg_set(int argc, char *argv[])
{
    uint32_t cfg0, cfg1, cfg2;

    if (argc != 4) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    cfg0 = strtoul(argv[1], NULL, 16);
    cfg1 = strtoul(argv[2], NULL, 16);
    cfg2 = strtoul(argv[3], NULL, 16);
    bwifi_bss_color_phy_cfg_set(cfg0, cfg1, cfg2);

    eshell_putstring("%s OK\r\n",__func__);
}

static void do_nav_cfg_set(int argc, char *argv[])
{
    uint32_t cfg0, cfg1, cfg2;

    if (argc != 4) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    cfg0 = strtoul(argv[1], NULL, 16);
    cfg1 = strtoul(argv[2], NULL, 16);
    cfg2 = strtoul(argv[3], NULL, 16);
    bwifi_nav_cfg_set(cfg0, cfg1, cfg2);

    eshell_putstring("%s OK\r\n",__func__);
}

#ifdef WIFI_HW_ADAPTIVE_CCA
static void do_hw_cca_req(int argc, char *argv[])
{
    int ret = 0;

    if (argc == 2) {
        uint8_t enable = atoi(argv[1]);
        ret = bwifi_enable_hw_adaptive_cca(enable);
    } else if (argc == 11) {
        struct hw_adaptive_cca_params params;
        params.test_mode_cca_thd = atoi(argv[1]);
        params.enter_test_mode_thd = atoi(argv[2]);
        params.exit_test_mode_thd = atoi(argv[3]);
        params.mac_record_cnt_limit = atoi(argv[4]);
        params.rx_else_cnt_enter = atoi(argv[5]);
        params.rx_else_cnt_exit = atoi(argv[6]);
        params.noise_exit_cnt = atoi(argv[7]);
        params.noise_enter_cnt = atoi(argv[8]);
        params.noise_percentage_enter = atoi(argv[9]);
        params.noise_percentage_exit = atoi(argv[10]);

        ret = bwifi_config_hw_adaptive_cca(&params);
    }

    if (ret == 0) {
        eshell_putstring("%s OK\r\n",__func__);
    } else {
        eshell_putstring("%s FAIL\r\n",__func__);
    }

    return;
}
#endif

#ifdef WIFI_ACKINFO
static void do_ackinfo_cfg(int argc, char *argv[])
{
    if (argc < 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    int ret;

    if (!strcmp(argv[1], "enable")) {
        if (argc < 3) {
            eshell_putstring("ERROR PARAMS, input: ack info enable mode!!!\n");
            eshell_putstring("ackinfo mode: 1 - tx; 2 - rx; 3 - tx+rx \n");
            return;
        }

        uint8_t mode = atoi(argv[2]);
        ret = bwifi_enable_ackinfo(mode);

        if (!ret) {
            eshell_putstring("enable ackinfo %s\r\n", mode == 1 ? "tx mode OK" :
                                                      mode == 2 ? "rx mode OK" :
                                                      mode == 3 ? "tx + rx mode OK" : "err mode fail");
        } else {
            eshell_putstring("enable ackinfo FAIL!\r\n");
        }
    } else if (!strcmp(argv[1], "disable")) {
        ret = bwifi_enable_ackinfo(0);
        if (ret == 0)
            eshell_putstring("disable ackinfo OK\r\n");
        else
            eshell_putstring("disable ackinfo FAIL!\r\n");
    } else if (!strcmp(argv[1], "set")) {
        if (argc < 3) {
            eshell_putstring("ERROR PARAMS, input: ack info value !!!\r\n");
            return;
        }

        uint32_t ackinfo = strtoul(argv[2], NULL, 16);

        ret = bwifi_set_ackinfo(ackinfo);
        if (ret == 0)
            eshell_putstring("set ackinfo OK\r\n");
        else
            eshell_putstring("set ackinfo FAIL!\r\n");
    } else {
        eshell_putstring("ERROR_ARG\n");
    }
}
#endif

#ifdef WIFI_HT_GF
static void do_ht_gf_cfg(int argc, char *argv[])
{
    uint8_t en;
    int ret;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    en = (uint8_t)atoi(argv[1]);
    ret = bwifi_set_ht_gf(en);

    eshell_putstring("%s en %d ret %d\r\n", __func__, en, ret);
}
#endif

static void do_wifi_freq_shift(int argc, char *argv[])
{
    uint8_t en;
    int ret;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    en = (uint8_t)atoi(argv[1]);
    ret = bwifi_set_freq_shift_1M(en);

    eshell_putstring("%s en %d ret %d\r\n", __func__, en, ret);
}

static void do_wifi_phy_misc_config(int argc, char *argv[])
{
    uint16_t type;
    uint16_t val;
    int ret;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    type = (uint16_t)atoi(argv[1]);
    val = (uint16_t)atoi(argv[2]);
    ret = bwifi_set_phy_misc_config(type, val);

    eshell_putstring("%s type %d val %d ret %d\r\n", __func__, type, val, ret);
}

static void do_wifi_mac_misc_config(int argc, char *argv[])
{
    uint16_t type;
    uint16_t val;
    int ret;

    if (argc != 3) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    type = (uint16_t)atoi(argv[1]);
    val = (uint16_t)atoi(argv[2]);
    ret = bwifi_set_mac_misc_config(type, val);

    eshell_putstring("%s type %d val %d ret %d\r\n", __func__, type, val, ret);
}

#ifdef __AWARE_MODE_SUPPORT__
static void bwa_discover_peer(uint8_t *nmi, bool paired, bool connected)
{
    if (!nmi) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware] discover peer. NMI " MACSTR " paired %d, connected %d\n\n",
        MAC2STR(nmi), paired, connected);
}

static void bwa_bootstrapping_done(uint8_t *nmi, enum bwa_status status)
{
    if (!nmi)
        return;

    eshell_putstring("\n[Wi-Fi Aware] bootstrapping %s, peer NMI " MACSTR " \n\n",
        status == BWA_SUCCESS ? "SUCCESS" : "FAIL", MAC2STR(nmi));
}

static void bwa_gen_pin_code(uint8_t *nmi, const char *pin_code)
{
    if (!nmi || !pin_code || strlen(pin_code) < 6) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware] responder generate PIN Code[%c %c %c %c %c %c] initiator NMI " MACSTR " \n\n",
        pin_code[0], pin_code[1], pin_code[2], pin_code[3], pin_code[4], pin_code[5], MAC2STR(nmi));
}

static void bwa_pairing_done(uint8_t *nmi, enum bwa_status status)
{
    if (!nmi) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware] pairing %s, peer NMI " MACSTR " \n\n",
        status == BWA_SUCCESS ? "SUCCESS" : "FAIL", MAC2STR(nmi));
}

static void bwa_datapath_connect_done(uint8_t *nmi, enum bwa_status status,
                                      uint8_t *peer_ndi, uint16_t peer_port,
                                      uint8_t *local_ndi, uint16_t local_port)
{
    if (!nmi) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware] connect %s, peer NMI " MACSTR " \n",
        status == BWA_SUCCESS ? "SUCCESS" : "FAIL", MAC2STR(nmi));

    if (status == BWA_SUCCESS && peer_ndi && local_ndi) {
        eshell_putstring("[Wi-Fi Aware] connected peer NDI " MACSTR " peer_port %d\n",
            MAC2STR(peer_ndi), peer_port);
        eshell_putstring("[Wi-Fi Aware] connected local NDI " MACSTR " local_port %d\n\n",
            MAC2STR(local_ndi), local_port);
#ifdef AWARE_BUILD_IN_APP
        nan_ios_ndp_connected_handle(nmi, peer_ndi, peer_port, local_ndi, local_port);
#endif
    }
}

static void bwa_datapath_disconnected(uint8_t *nmi)
{
    if (!nmi) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware] disconnect with NMI " MACSTR " \n\n", MAC2STR(nmi));
}

#ifdef AWARE_BUILD_IN_APP
static void nan_ios_connected(uint8_t *nmi, uint8_t *ndi)
{
    if (!nmi || !ndi) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware iOS Demo] connected with NMI " MACSTR " \n", MAC2STR(nmi));
    eshell_putstring("[Wi-Fi Aware iOS Demo] connected with NDI " MACSTR " \n\n", MAC2STR(ndi));
}

static void nan_ios_disconnected(uint8_t *nmi, uint8_t *ndi)
{
    if (!nmi || !ndi) {
        eshell_putstring("%s ERROR_ARG\n", __func__);
        return;
    }

    eshell_putstring("\n[Wi-Fi Aware iOS Demo] disconnected with NMI " MACSTR " \n", MAC2STR(nmi));
    eshell_putstring("[Wi-Fi Aware iOS Demo] disconnected with NDI " MACSTR " \n\n", MAC2STR(ndi));

    bwa_datapath_disconnect(nmi);
}

static void nan_ios_recv(uint8_t *data, uint32_t len)
{
    eshell_putstring("\n[Wi-Fi Aware iOS Demo] recv %d\n\n", len);
}
#endif // AWARE_BUILD_IN_APP

static void do_bwa_init(int argc, char *argv[])
{
    enum bwa_role role;
    enum bwa_transport_protocol protocol = BWA_TRANSPORT_TCP;
    struct bwa_event evt;

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }

    if (strcmp(argv[1], "Initiator") == 0) {
        role = BWA_INITIATOR;
    } else if (strcmp(argv[1], "Responder") == 0) {
        role = BWA_RESPONDER;
    } else {
        eshell_putstring("ERROR_ARG role\n");
        return;
    }

    if (argc > 2) {
        if (strcmp(argv[2], "TCP") == 0) {
            protocol = BWA_TRANSPORT_TCP;
        } else if (strcmp(argv[2], "UDP") == 0) {
            protocol = BWA_TRANSPORT_UDP;
        } else {
            eshell_putstring("ERROR_ARG protocol\n");
            return;
        }
    }

    memset(&evt, 0, sizeof(evt));
    if (role == BWA_INITIATOR) {
        evt.bwa_discover_peer = bwa_discover_peer;
        evt.bwa_bootstrapping_done = bwa_bootstrapping_done;
    }
    if (role == BWA_RESPONDER) {
        evt.bwa_gen_pin_code = bwa_gen_pin_code;
    }
    evt.bwa_pairing_done = bwa_pairing_done;
    evt.bwa_datapath_connect_done = bwa_datapath_connect_done;
    evt.bwa_datapath_disconnected = bwa_datapath_disconnected;

    if (bwa_init(role, protocol, &evt, NULL)) {
        eshell_putstring("%s bwa init ERROR\n", __func__);
        return;
    }

#ifdef AWARE_BUILD_IN_APP
    enum nan_ios_role nan_ios_role = NAN_IOS_CLIENT;
    enum nan_ios_protocol nan_ios_protocol = NAN_IOS_TCP;
    struct nan_ios_evt nan_ios_evt;

    if (role == BWA_INITIATOR)
        nan_ios_role = NAN_IOS_CLIENT;
    if (role == BWA_RESPONDER)
        nan_ios_role = NAN_IOS_SERVER;

    if (protocol == BWA_TRANSPORT_TCP)
        nan_ios_protocol = NAN_IOS_TCP;
    if (protocol == BWA_TRANSPORT_UDP)
        nan_ios_protocol = NAN_IOS_UDP;

    memset(&nan_ios_evt, 0, sizeof(nan_ios_evt));
    nan_ios_evt.nan_ios_connected = nan_ios_connected;
    nan_ios_evt.nan_ios_disconnected = nan_ios_disconnected;
    nan_ios_evt.nan_ios_recv = nan_ios_recv;

    if (nan_ios_init(nan_ios_role, nan_ios_protocol, &nan_ios_evt)) {
        eshell_putstring("%s nan ios init ERROR\n", __func__);
        bwa_deinit();
        return;
    }
#endif
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_deinit(int argc, char *argv[])
{
#ifdef AWARE_BUILD_IN_APP
    if (nan_ios_deinit()) {
        eshell_putstring("%s nan_ios deinit ERROR\n", __func__);
        return;
    }
#endif

    if (bwa_deinit()) {
        eshell_putstring("%s bwa deinit ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_start_service(int argc, char *argv[])
{
    (void)argc;
    (void)argv;
    if (bwa_service_start(NULL)) {
        eshell_putstring("%s bwa service start ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_stop_service(int argc, char *argv[])
{
    if (bwa_service_stop()) {
        eshell_putstring("%s bwa service stop ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_pairing_bootstrapping(int argc, char *argv[])
{
    uint8_t nmi[ETH_ALEN];

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    if (strlen(argv[1]) == 17) {
        str2mac(argv[1], nmi);
        if (!net_is_valid_mac(nmi)) {
            eshell_putstring("nmi is not valid\n");
            return;
        }
    } else {
        eshell_putstring("ERROR_ARG nmi\n");
        return;
    }

    if (bwa_pairing_bootstrapping(nmi)) {
        eshell_putstring("%s bwa pairing bootstrapping ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_pairing_setup(int argc, char *argv[])
{
    uint8_t nmi[ETH_ALEN];
    char pin_code[BWA_PIN_CODE_MAX_SIZE];

    if (argc < 3) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    if (strlen(argv[1]) == 17) {
        str2mac(argv[1], nmi);
        if (!net_is_valid_mac(nmi)) {
            eshell_putstring("nmi is not valid\n");
            return;
        }
    } else {
        eshell_putstring("ERROR_ARG nmi\n");
        return;
    }
    if (strlen(argv[2]) == BWA_PIN_CODE_LEN) {
        snprintf(pin_code, BWA_PIN_CODE_MAX_SIZE, "%s", argv[2]);
    } else {
        eshell_putstring("ERROR_ARG pin_code\n");
        return;
    }

    if (bwa_pairing_setup(nmi, pin_code)) {
        eshell_putstring("%s bwa pairing setup ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_datapath_connect(int argc, char *argv[])
{
    uint8_t nmi[ETH_ALEN];

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    if (strlen(argv[1]) == 17) {
        str2mac(argv[1], nmi);
        if (!net_is_valid_mac(nmi)) {
            eshell_putstring("nmi is not valid\n");
            return;
        }
    } else {
        eshell_putstring("ERROR_ARG nmi\n");
        return;
    }

    if (bwa_datapath_connect(nmi)) {
        eshell_putstring("%s bwa datapath connect ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_datapath_disconnect(int argc, char *argv[])
{
    uint8_t nmi[ETH_ALEN];

    if (argc < 2) {
        eshell_putstring("ERROR_ARG\n");
        return;
    }
    if (strlen(argv[1]) == 17) {
        str2mac(argv[1], nmi);
        if (!net_is_valid_mac(nmi)) {
            eshell_putstring("nmi is not valid\n");
            return;
        }
    } else {
        eshell_putstring("ERROR_ARG nmi\n");
        return;
    }

    if (bwa_datapath_disconnect(nmi)) {
        eshell_putstring("%s bwa datapath disconnect ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_get_paired_device_count(int argc, char *argv[])
{
    u32 count;
    if (bwa_get_paired_device_count(&count)) {
        eshell_putstring("%s ERROR\n", __func__);
        return;
    }
    eshell_putstring("bwa paired device count [%d]\r\n", count);
}

static void do_bwa_erase_paired_device(int argc, char *argv[])
{
    if (bwa_delete_all_paired_device()) {
        eshell_putstring("%s ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
}

static void do_bwa_tp_test(int argc, char *argv[])
{
#ifdef AWARE_BUILD_IN_APP
    uint8_t peer_ndi[ETH_ALEN];
    bool tx = false;
    bool start = false;

    if (argc < 4) {
        eshell_putstring("ERROR_ARG\n");
        eshell_putstring("Usage: bwa_tp_test <peer_ndi> <tx|rx> <start|stop>\n");
        return;
    }

    if (strlen(argv[1]) == 17) {
        str2mac(argv[1], peer_ndi);
        if (!net_is_valid_mac(peer_ndi)) {
            eshell_putstring("peer_ndi is not valid\n");
            return;
        }
    } else {
        eshell_putstring("ERROR_ARG peer_ndi\n");
        return;
    }

    if (strcmp(argv[2], "tx") == 0) {
        tx = true;
    } else if (strcmp(argv[2], "rx") == 0) {
        tx = false;
    } else {
        eshell_putstring("ERROR_ARG direction (tx|rx)\n");
        return;
    }

    if (strcmp(argv[3], "start") == 0) {
        start = true;
    } else if (strcmp(argv[3], "stop") == 0) {
        start = false;
    } else {
        eshell_putstring("ERROR_ARG action (start|stop)\n");
        return;
    }
    if (nan_ios_tp_test(peer_ndi, tx, start)) {
        eshell_putstring("%s bwa tp test ERROR\n", __func__);
        return;
    }
    eshell_putstring("%s OK\n", __func__);
#else
    eshell_putstring("%s Not support\n", __func__);
#endif
}
#endif /* __AWARE_MODE_SUPPORT__ */

#ifdef WIFI_AGC_DYN_UPDATE
static void do_agc_update(int argc, char *argv[])
{
    uint8_t idx;
    int ret;

    if (argc != 2) {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    idx = (uint8_t)atoi(argv[1]);
    ret = bwifi_update_agc_bin((uint8_t)idx);

    eshell_putstring("%s idx %d ret %d\r\n", __func__, idx, ret);
}
#endif

static void do_get_chan_survey(int argc, char *argv[])
{
    struct bwifi_chan_survey_info survey[BWIFI_SURVEY_MAX_CNT];
    int cnt;
    int i;

    cnt = bwifi_get_chan_survey(survey, BWIFI_SURVEY_MAX_CNT);
    if (cnt < 0) {
        eshell_putstring("get chan survey failed: %d\r\n", cnt);
        return;
    }

    eshell_putstring("channel |chan_time(ms)|chan_busy(ms)|util(%%)\r\n");
    for (i = 0; i < cnt; i++) {
        uint32_t util = 0;
        if (survey[i].chan_time_ms > 0)
            util = survey[i].chan_time_busy_ms * 100 / survey[i].chan_time_ms;
        eshell_putstring("%-8d|%-13d|%-13d|%-7d\r\n",
                         survey[i].channel, survey[i].chan_time_ms,
                         survey[i].chan_time_busy_ms, util);
    }
}

#ifdef WIFI_SCHED_SCAN
static void do_set_sched_scan(int argc, char *argv[])
{
    long iftype;
    bool start;
    const char *plans = NULL;
    char *end = NULL;
    int ret;

    if (argc < 3 || argc > 4) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("Usage: wsscan <iftype> <0|1> [<plans>]\r\n");
        eshell_putstring("  plans: interval[:iterations] pairs in seconds,"
                         " the last plan loops forever\r\n");
        eshell_putstring("  <plans> is required when starting (1),"
                         " not needed when stopping (0)\r\n");
        return;
    }

    iftype = strtol(argv[1], &end, 10);
    if (end == argv[1] || *end != '\0' ||
        iftype < 0 || iftype >= WIFI_IF_MAX) {
        eshell_putstring("Invalid iftype '%s' (0..%d)\r\n",
                         argv[1], WIFI_IF_MAX - 1);
        return;
    }

    if ((argv[2][0] != '0' && argv[2][0] != '1') ||
        (argv[2][1] != '\0')) {
        eshell_putstring("ERROR_ARG\r\n");
        eshell_putstring("Usage: wsscan <iftype> <0|1> [<plans>]\r\n");
        return;
    }
    start = (bool)atoi(argv[2]);

    if (start) {
        if (argc < 4) {
            eshell_putstring("ERROR_ARG\r\n");
            eshell_putstring("Usage: wsscan <iftype> <0|1> [<plans>]\r\n");
            eshell_putstring("  <plans> is required when starting (1)\r\n");
            return;
        }
        plans = argv[3];
        if (plans[0] == '\0') {
            eshell_putstring("Invalid plans, non-empty string expected\r\n");
            return;
        }
    }

    ret = bwifi_set_sched_scan((BWIFI_INTF_TYPE_T)iftype, start, plans);
    if (ret != BWIFI_R_OK) {
        eshell_putstring("%s sched scan fail(%d)\r\n",
                         start ? "Start" : "Stop",
                         ret);
        return;
    }

    eshell_putstring("%s sched scan OK\r\n", start ? "Start" : "Stop");
}
#endif /* WIFI_SCHED_SCAN */
#endif /* WIFI_STACK_VER == 2 */

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "get_mac", "get wifi dev mac addr", do_get_wifi_dev_addr);

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "winit", "wifi init", do_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wdeinit", "wifi deinit", do_deinit);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsconn", "start wifi connect", do_conn);
#ifdef IEEE8021X_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wseapset", "set wifi eap config", do_eap_config_set);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wseapconn", "start wifi enterprise connect", do_eap_conn);
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wscan", "start wifi scan", do_scan);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsanw", "add network config", do_add_network);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsmnw", "modify specific network config item", do_modify_network);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsgnw", "get configured networks", do_get_configured_networks);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsdnw", "del network config", do_del_network);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsaconn", "start wifi auto connect", do_auto_conn);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsniconn", "start wifi connect to specific network id", do_netid_conn);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsgsta", "get connect state", do_get_connected_state);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsdisconn", "disconnect AP", do_disconn);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wssetrecon", "set reconnect retries", do_set_reconnect_retries);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsglinksig", "get current link signal (RSSI)", do_get_link_signal);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsrate", "set fix rate", do_set_fix_rate);

#ifdef WIFI_BT_COEX_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wcoex", "execute coex cmd", do_coex_cmd);
#endif

#ifdef WFTSF_BASE
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wifi_tsf_init", "init system wifi tsf module", do_wifi_tsf_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wifi_tsf_get", "get system wifi tsf", do_get_wifi_tsf);
#endif

#ifdef __AP_MODE__
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wastart", "do start softap", do_start_ap);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wastop", "do stop softap", do_stop_ap);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wagsta", "get current connected sta info", do_get_sta_info);
#endif

#ifdef __P2P_MODE_SUPPORT__
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wp2p_cmd", "do p2p peer", do_p2p_cmd);
#endif

#ifdef ADVANCED_CSA_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wacsa_mode", "set CSA mode", do_set_csa_mode);
#endif

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsps", "set wifi PS mode", do_set_ps_mode);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsetch", "set operating channel", do_set_ch);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsend", "send management frame", do_send_mlme);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wrst", "do wifi reset", do_reset);

#if LWIP_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wssetip", "set static ip addr", do_set_static_ip);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ndns", "do dns", do_ndns);
#ifdef NET_APP_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ntcpser", "start tcp server", do_tcp_server);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nudpser", "start udp server", do_udp_server);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ntcpcli", "start tcp client", do_tcp_client);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nudpcli", "start udp client", do_udp_client);
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ifconfig", "show or config netif", do_ifconfig);
#ifdef LWIP_IPV6_SUPPORT
#ifdef WIFI_UNIT_TEST_IPV6_ENABLE
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nip6cli", "start ipv6 client", do_client_ipv6);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nip6ser", "show ipv6 server", do_server_ipv6);
#endif
#endif
#ifdef NET_ICMP_REPLY_LEN_SET
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "icmplen", "set icmp reply length", do_icmp_reply_len_set);
#endif
#ifdef LWIP_NETSTAT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "netstat", "show net stat", do_netstat);
#endif
#endif

#ifdef NET_WIFI_SOCKET_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nwifisocket", "open wifi socket", do_wifi_socket);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nsrecord", "open socket record", do_srecord);
#endif

#ifdef NET_PING_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nping", "do ping", do_nping);
#endif

#ifdef __SNIFFER_MODE__
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "snstart", "start sniffer", do_sniffer_start);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "snsetch", "set sniffer channel", do_sniffer_set_channel);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "snstop", "stop sniffer", do_sniffer_stop);
#endif

#if WIFI_NET_TOOL_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "netdiag", "test net tool", do_net_tool_test);
#endif

#ifdef NET_UNIT_SOCKET_TEST
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "socket_test", "socket test", do_wifi_unit_socket_test);
#endif

#ifdef BWIFI_UNIT_TEST
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwifi_test", "test bwifi functions", do_bwifi_unit_test);
#endif

#ifdef VOWLAN_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "vowstart", "start volwan test", do_volwan_test);
#endif

#ifdef SDIO_WIFI_HOST
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsdio_power", "wifi sdio power on/off device", do_wifi_sdio_power_test);
#endif

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "set_country", "set country code", do_set_country_code);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "get_country", "get country code", do_get_country_code);

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wlog", "set wifi log level", do_set_wifi_log_level);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "psfilter", "powersave filter test", do_powersave_filter_test);

/********************************************************************************
 * Wi-Fi stack v2 only
 *******************************************************************************/

#if (WIFI_STACK_VER == 2)
#ifdef WIFI_BIGDATA_COLLECT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsglbss", "get the big data of last connected BSS", do_get_last_bss_bigdata);
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wanoa", "send noa req", do_noa_req);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsnoa_extend", "wifi noa gc extend", do_wifi_noa_gc_abs_extend);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wstwt", "send twt req", do_twt_req);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wgpio", "set wifi debug gpio", do_set_wifi_dbg_gpio);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "waprobe", "set probe req filter", do_probe_req);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wvifinfo", "set vifinfo", do_set_vif_info);
#ifdef STA_HAS_P2P_CAPA
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wviftype", "change viftype", do_change_vif_type);
#endif
#ifdef __AP_MODE__
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wamove", "move ap tbtt", do_ap_tbtt_move);
#endif
#ifndef FHOST_MASTER
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "netbuf", "show net buffer statistic", do_debug_netbuf);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "sig_test", "enter into specific signal test", do_set_signal_test);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "amsdu_len", "set amsdu tx length", do_amsdu_tx_len_set);
#endif
#ifdef CSI_REPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "csi_cap_req", "dump csi_cap info", do_csi_cap_req);
#endif

#ifdef WIFI_NARROW_BW_SUPPORT
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nbset", "set wifi narrow bandwidth mode", do_set_narrow_bw);
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wslisten_itv", "set wifi listen interval", do_set_listen_inteval);
#ifdef __WIFI_RM_EXTEND__
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rm_ext", "radio measure extend", do_radio_measure);
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "sleep_mode", "set wifi sleep mode", do_set_sleep_mode);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "user_sleep", "set wifi user sleep enable", do_set_user_sleep);
#ifdef WIFI_PD_SLEEP
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wpd_sleep", "set wifi pd sleep", do_set_pd_sleep);
#endif
#ifdef WIFI_LOGIC_DBG
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "logic_dbg_get", "get the parameters of logic debug", do_get_logic_dbg_param);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "logic_dbg_set", "set the parameters of logic debug", do_set_logic_dbg_param);
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "lmac_crash", "trigger lmac crash", do_trigger_lmac_crash);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "fw_rd", "read fw mem <addr>", do_read_fw_mem);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "fw_wr", "write fw mem <addr> <val>", do_write_fw_mem);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "fw_sys_stats", "get wifi fw system statistics", do_get_fw_sys_stats);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "mib2_dbg", "mib2 dbginfo get/enable/clear", do_mib2_dbg_cfg);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bcn_prefin", "set bcn_prefin", do_set_bcn_prefin);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "fix_poltab", "fix policy table set", do_fix_policy_table_set);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bss_color_phy", "bss color phy cfg set", do_bss_color_phy_cfg_set);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "nav_cfg", "nav cfg set", do_nav_cfg_set);
#ifdef WIFI_HW_ADAPTIVE_CCA
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "whwcca", "start or config hw cca", do_hw_cca_req);
#endif

#ifdef WIFI_ACKINFO
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ackinfo", "ack info config", do_ackinfo_cfg);
#endif
#ifdef WIFI_HT_GF
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ht_gf", "HT_GF config", do_ht_gf_cfg);
#endif

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "freq_shift", "wifi freq shift config", do_wifi_freq_shift);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "phy_misc_config", "wifi phy misc config", do_wifi_phy_misc_config);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "mac_misc_config", "wifi mac misc config", do_wifi_mac_misc_config);

#ifdef __AWARE_MODE_SUPPORT__
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_init", "BES Wi-Fi Aware Init <role>(Initiator or Responder) [transport protocol](TCP or UDP) ", do_bwa_init);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_deinit", "BES Wi-Fi Aware Deinit", do_bwa_deinit);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_service_start", "BES Wi-Fi Aware start service [service_name](user specific and same on both side)", do_bwa_start_service);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_service_stop", "BES Wi-Fi Aware stop service", do_bwa_stop_service);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_pairing_bootstrapping", "BES Wi-Fi Aware Pairing Bootstrapping <nmi of responder>", do_bwa_pairing_bootstrapping);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_pairing_setup", "BES Wi-Fi Aware Pairing Setup <nmi of responder> <pin_code>(6-character)", do_bwa_pairing_setup);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_datapath_connect", "BES Wi-Fi Aware Setup Datapath <nmi>", do_bwa_datapath_connect);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_datapath_disconnect", "BES Wi-Fi Aware Terminate Datapath <nmi>", do_bwa_datapath_disconnect);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_paired_info", "BES Wi-Fi Aware show paired device count", do_bwa_get_paired_device_count);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_erase", "BES Wi-Fi Aware erase all paired device info", do_bwa_erase_paired_device);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "bwa_tp_test", "BES Wi-Fi Aware throughput test <peer_ndi> <tx|rx> <start|stop>", do_bwa_tp_test);
#endif /* __AWARE_MODE_SUPPORT__ */

#ifdef WIFI_AGC_DYN_UPDATE
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wagc_update", "wifi update agc index", do_agc_update);
#endif

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "ch_survey", "get channel survey info", do_get_chan_survey);

#ifdef WIFI_SCHED_SCAN
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wsscan", "start/stop sched scan: wsscan <iftype> <0|1> [<plans>]", do_set_sched_scan);
#endif /* WIFI_SCHED_SCAN */
#endif /* WIFI_STACK_VER == 2 */

#endif/*FHOST_DEVICE*/
#endif/*UTILS_ESHELL_EN*/
