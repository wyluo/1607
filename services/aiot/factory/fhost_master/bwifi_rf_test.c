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
#include "bwifi_interface.h"
#include "bwifi_rf_test.h"
#include "net_misc.h"
#ifndef SDIO_WIFI_HOST
#include "factory_mode.h"
#endif

#define MAC2STR(a) (a)[0], (a)[1], (a)[2], (a)[3], (a)[4], (a)[5]
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#define RESP_BUF_LEN   (1024)

static char resp_buf[RESP_BUF_LEN];

static int rf_test_trx = RF_TEST_RX_NORMAL;
static bool rf_rx_sa_mac_set = false;

static int bwifi_rftest_cmd(char *cmd);

#ifndef SDIO_WIFI_HOST
void bwifi_rf_test_start(void)
{
    bwifi_rftest_cmd("besphy start");
}

int bwifi_rf_parse_command(char *argstr)
{
    int ret;
    int i, len, j, k;
    char* parse_argv[10];
    int parse_argc;
    char parse_argv_buf[10][64];

    memset(&parse_argv_buf[0][0], 0x00, (10 * 64));

    len = strlen(argstr);
    //strcpy(&parse_argv_buf[0][0], "phy");
    j = 0;
    k = 0;
    ret = 0;
    for(i = 0; i < len; i++) {
        if((argstr[i] == '\n') || (argstr[i] == 0x00))
            break;
        else if (argstr[i] == ' ') {
            if (ret == 1) {
                ret = 0;
            }
        } else {
            if (ret == 0) {
                j++;
                k = 0;
            }
            parse_argv_buf[j][k++] = argstr[i];
            ret = 1;
        }
    }
    memset(&parse_argv[0], 0x00000000, (10));
    parse_argc = j + 1;

    //printf("argc = %s parse_argc = %d \n",argstr ,parse_argc);
    for (i = 0; i < j; i++) {
        parse_argv[i] = &parse_argv_buf[i+1][0];
        //printf("parse_argv[%d] = %s \n", i,parse_argv[i]);
    }
    rf_cmd_process(parse_argc,parse_argv);

    return ret;
}
#endif

extern void rf_wifi_trace_callback(char *resp, size_t rsp_size);
static int bwifi_rftest_cmd(char *cmd)
{
    printf("do cmd:%s\n", cmd);

    memset(resp_buf, 0, RESP_BUF_LEN);

#ifdef SDIO_WIFI_HOST
    bwifi_str_cmd(0, cmd, resp_buf, RESP_BUF_LEN);
    if (strstr(cmd, "start")) {
        printf("success:enter wifi rf test mode\r\n\r\n");
    } else {
        printf("resp: %s\r\n\r\n", resp_buf);
    }
#else
    bwifi_rf_parse_command(cmd);
    rf_wifi_trace_callback(resp_buf, RESP_BUF_LEN);
#endif
    return 0;
}

static int find_result_by_key(char *src, char *key, int32_t *val)
{
    char *pos = NULL;

    pos  = strstr(src, key);
    if (pos) {
        *val = atoi((pos + strlen(key)));
    } else {
        return -1;
    }

    return 0;
}

int bwifi_rftest_tx_start(struct RF_TEST_TX_PARAM tx_parameters)
{
    char cmd[100] = {0};

#ifdef SDIO_WIFI_HOST
    bwifi_rftest_cmd("besphy start");
#else
    if (!factory_get_rf_test_flags()) {
        printf("%s, please use 'besphy start' to enter rf test mode first!!!", __func__);
        return -1;
    }
#endif

    rf_test_trx = tx_parameters.tx_type;

    // set dst mac addr
    if (net_is_valid_mac(tx_parameters.tx_da)) {
        snprintf(cmd, sizeof(cmd), "besphy tx_dst_addr " MACSTR, MAC2STR(tx_parameters.tx_da));
        bwifi_rftest_cmd(cmd);
    }

    if (net_is_valid_mac(tx_parameters.own_mac)) {
        snprintf(cmd, sizeof(cmd), "besphy tx_own_addr " MACSTR, MAC2STR(tx_parameters.own_mac));
        bwifi_rftest_cmd(cmd);
    } else {
        // use non-signaling mode default MAC addr: [00:01:02:03:04:05]
    }

    if (tx_parameters.tx_type == RF_TEST_TX_NORMAL) {
        if (net_is_valid_mac(tx_parameters.tx_da)) {
            bwifi_rftest_cmd("besphy mac_tx_unicast");
        } else {
           bwifi_rftest_cmd("besphy mac_tx");
        }
    } else if (tx_parameters.tx_type == RF_TEST_TX_MAC_BYPASS) {
        // tx macbypass
        bwifi_rftest_cmd("besphy tx");
    } else if (tx_parameters.tx_type == RF_TEST_TX_TONE) {
        bwifi_rftest_cmd("besphy tx_tone");
        snprintf(cmd, sizeof(cmd), "besphy channel %d", tx_parameters.tx_chan);
        bwifi_rftest_cmd(cmd);
        return 0;
    } else if (tx_parameters.tx_type == RF_TEST_DC_TONE) {
        bwifi_rftest_cmd("besphy dc_tone");
        snprintf(cmd, sizeof(cmd), "besphy channel %d", tx_parameters.tx_chan);
        bwifi_rftest_cmd(cmd);
        return 0;
    } else {
        printf("%s, unknow tx type:%d !!!", __func__, tx_parameters.tx_type);
        return -1;
    }

    if (tx_parameters.tx_chan) {
        snprintf(cmd, sizeof(cmd), "besphy channel %d", tx_parameters.tx_chan);
        bwifi_rftest_cmd(cmd);
    }

    if (tx_parameters.tx_bandwidth) {
        snprintf(cmd, sizeof(cmd), "besphy bandwidth %d", tx_parameters.tx_bandwidth);
        bwifi_rftest_cmd(cmd);
    }

    if (tx_parameters.tx_length) {
        snprintf(cmd, sizeof(cmd), "besphy frame_length 0x%x", tx_parameters.tx_length);
        bwifi_rftest_cmd(cmd);
    }

    if (tx_parameters.tx_interval) {
        snprintf(cmd, sizeof(cmd), "besphy interval 0x%x", tx_parameters.tx_interval);
        bwifi_rftest_cmd(cmd);
    }

    if (tx_parameters.output_power) {
        snprintf(cmd, sizeof(cmd), "besphy powerlevel 0x%x", tx_parameters.output_power);
        bwifi_rftest_cmd(cmd);
    }

    snprintf(cmd, sizeof(cmd), "besphy rate %d", tx_parameters.tx_rate_id);
    bwifi_rftest_cmd(cmd);

    bwifi_rftest_trx_result_clear();

    return 0;
}

int bwifi_rftest_tx_stop(struct RF_TEST_TX_RESULT *tx_results)
{
    char *token = NULL;

    //suspend tx first.
    bwifi_rftest_cmd("besphy tx_suspend");

    if (rf_test_trx != RF_TEST_TX_NORMAL || tx_results == NULL) {
        printf("%s invalid, rf_test_trx:%d\n", __func__, rf_test_trx);
        return -1;
    }

    bwifi_rftest_cmd("besphy tx_stats");
    printf("tx results:%s\n", resp_buf);

    token = strtok(resp_buf, ",");
    while (token != NULL) {
        find_result_by_key(token, "tx_packets:", &tx_results->tx_packets);
        find_result_by_key(token, "retries:", &tx_results->tx_retries);
        find_result_by_key(token, "drops_maxretries:",
                           &tx_results->tx_drops_maxretries);
        find_result_by_key(token, "max_pkts_dropped:",
                           &tx_results->max_cons_pkts_dropped);
        token = strtok(NULL, ",");
    }

    return 0;
}

int bwifi_rftest_tx_resume(void)
{
    return bwifi_rftest_cmd("besphy tx_resume");
}

int bwifi_rftest_rx_start(struct RF_TEST_RX_PARAM rx_parameters)
{
    char cmd[100] = {0};

#ifdef SDIO_WIFI_HOST
    bwifi_rftest_cmd("besphy start");
#else
    if (!factory_get_rf_test_flags()) {
        printf("%s, please use 'besphy start' to enter rf test mode first!!!", __func__);
        return -1;
    }
#endif

    rf_test_trx = rx_parameters.rx_type;

    if (rf_test_trx == RF_TEST_RX_NORMAL) {
        if (net_is_valid_mac(rx_parameters.rx_sa)) {
            snprintf(cmd, sizeof(cmd), "besphy rx_sa_addr " MACSTR, MAC2STR(rx_parameters.rx_sa));
            bwifi_rftest_cmd(cmd);
            rf_rx_sa_mac_set = true;
        } else {
            rf_rx_sa_mac_set = false;
        }

        if (net_is_valid_mac(rx_parameters.rx_da)) {
            snprintf(cmd, sizeof(cmd), "besphy rx_da_addr " MACSTR, MAC2STR(rx_parameters.rx_da));
            bwifi_rftest_cmd(cmd);
        }
        //mac rx
        bwifi_rftest_cmd("besphy mac_rx");
    } else if (rf_test_trx == RF_TEST_RX_MAC_BYPASS) {
        //macbypass rx
        bwifi_rftest_cmd("besphy rx");
    }

    if (rx_parameters.rx_chan) {
        snprintf(cmd, sizeof(cmd), "besphy channel %d", rx_parameters.rx_chan);
        bwifi_rftest_cmd(cmd);
    }

    if (rx_parameters.rx_bandwidth) {
        snprintf(cmd, sizeof(cmd), "besphy bandwidth %d", rx_parameters.rx_bandwidth);
        bwifi_rftest_cmd(cmd);
    }

    bwifi_rftest_trx_result_clear();

    return 0;
}

int bwifi_rftest_rx_stop(struct RF_TEST_RX_RESULT *rx_results)
{
    char *token = NULL;

    if (rf_test_trx > RF_TEST_RX_MAC_BYPASS || rx_results == NULL) {
        printf("%s invalid, rf_test_trx:%d\n", __func__, rf_test_trx);
        return -1;
    }

    if (rf_test_trx == RF_TEST_RX_MAC_BYPASS) {
        bwifi_rftest_cmd("besphy rx_ackread");
        token = strtok(resp_buf, ",");
        while (token != NULL) {
            find_result_by_key(token, "= ", &rx_results->ackread_count);
            token = strtok(NULL, ",");
        }
        return 0;
    }

    bwifi_rftest_cmd("besphy rx_stats");
    printf("rx results:%s\n", resp_buf);

    token = strtok(resp_buf, ",");
    while (token != NULL) {
        find_result_by_key(token, "crc_PA", &rx_results->rx_crc_pass);
        find_result_by_key(token, "crc_FA", &rx_results->rx_crc_fail);
        find_result_by_key(token, "pkt_abort", &rx_results->rx_pkt_abort);
        if (rf_rx_sa_mac_set) {
            // The following results are useable only after the source MAC address is set.
            find_result_by_key(token, "FA_start", &rx_results->false_rx_start);
            find_result_by_key(token, "pkt_cnt", &rx_results->rx_mac_pkt_count);
            find_result_by_key(token, "retries", &rx_results->rx_retries);
            find_result_by_key(token, "rssi ", &rx_results->rx_rssi);
            find_result_by_key(token, "rssi_avg:", &rx_results->rx_rssi_avg);
            find_result_by_key(token, "rssi_max:", &rx_results->rx_rssi_max);
            find_result_by_key(token, "rssi_min:", &rx_results->rx_rssi_min);
        } else {
            find_result_by_key(token, "FA_start", &rx_results->false_rx_start);
            find_result_by_key(token, "pkt_cnt", &rx_results->rx_mac_pkt_count);
            find_result_by_key(token, "retries", &rx_results->rx_retries);
            find_result_by_key(token, "rssi ", &rx_results->rx_rssi);
            find_result_by_key(token, "rssi_avg:", &rx_results->rx_rssi_avg);
            find_result_by_key(token, "rssi_max:", &rx_results->rx_rssi_max);
            find_result_by_key(token, "rssi_min:", &rx_results->rx_rssi_min);
        }
        token = strtok(NULL, ",");
    }

    return 0;
}

void bwifi_rftest_trx_result_clear(void)
{
    if (rf_test_trx > RF_TEST_TX_NORMAL) {
        return;
    }

    if (rf_test_trx == RF_TEST_RX_MAC_BYPASS) {
        bwifi_rftest_cmd("besphy rx_ackset");
        return;
    }

    bwifi_rftest_cmd("besphy mac_trx_statclr");
}