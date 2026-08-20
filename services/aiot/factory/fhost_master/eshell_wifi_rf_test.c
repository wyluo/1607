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

#include "eshell.h"
#include <stdlib.h>
#include <string.h>
#include "bwifi_interface.h"
#include "net_misc.h"
#ifdef BWIFI_RF_TEST_API
#include "bwifi_rf_test.h"
#endif

extern int rf_cmd_process( int argc, char **argv );

#ifndef MAC2STR
#define MAC2STR(a) (a)[0], (a)[1], (a)[2], (a)[3], (a)[4], (a)[5]
#define MACSTR "%02x:%02x:%02x:%02x:%02x:%02x"
#endif

#ifdef FHOST_MASTER
#define RESP_BUF_LEN   1024
POSSIBLY_UNUSED static char resp_buf[RESP_BUF_LEN];
int eshell_handle_cmd(int argc, char *cmd)
{
    memset(resp_buf, 0, RESP_BUF_LEN);

    bwifi_str_cmd(0, cmd, resp_buf, RESP_BUF_LEN);
    if (strstr(cmd, "start")) {
        eshell_putstring("success enter wifi rf test mode\r\n");
    }
    eshell_putstring("%s\r\n", resp_buf);
    return 0;
}
#endif

static void do_wifi_rf_test(int argc, char *argv[])
{
    if(argc <= 0)
        return;

/*not use*/
#if RF_DEBUG
    char sub_param1[10]={0};
    char sub_param2[10]={0};
    char *mode = argv[0];
    char *func = argv[1];
    char *param = NULL;
    if (argc > 2){
        param = argv[2];
    }

    if (!strcmp(mode, "wifi")){
        if(!strcmp(func, "start")){
            eshell_putstring("wifi rf start\r\n");
        }
        if(!strcmp(func, "stop")){
            eshell_putstring("wifi rf stop\r\n");
        }
        if(!strcmp(func, "band")){
            sscanf(param,"%[^,]",sub_param1);
            sscanf(param,"%*[^,],%s",sub_param2);
            eshell_putstring("wifi rf band %s %dM\r\n",sub_param1,atoi(sub_param2));
        }
    }else if(!strcmp(mode, "bt")){
        if(!strcmp(func, "start")){
            eshell_putstring("bt rf start\r\n");
        }
        if(!strcmp(func, "stop")){
            eshell_putstring("bt rf stop\r\n");
        }
    }else{
        eshell_putstring("ERROR_MOde\r\n");
    }
#endif

    int param_count = argc;
    char cmd[64] = {0};
    int cmd_len = 0;
    for (size_t i = 0; i < param_count; i++) {
        memcpy(&cmd[cmd_len], argv[i], strlen(argv[i]));
        cmd_len += strlen(argv[i]);
        cmd[cmd_len++] =' ';
    }
#if (!defined(CHIP_BEST2002) && !defined(SDIO_WIFI_TEST) && !defined(FHOST_MASTER))
    rf_cmd_process (argc, argv);
#elif defined(FHOST_MASTER)
    if (!bwifi_init_done()) {
        eshell_putstring("wifi not inited! wait and try again.\r\n");
        return ;
    }
    eshell_handle_cmd(argc, cmd);
#endif
}

#ifdef BWIFI_RF_TEST_API
static void do_rftest_tx_start(int argc, char *argv[])
{
    struct RF_TEST_TX_PARAM tx_parameters = {0};

    if (argc < 3) {
        eshell_putstring("ERROR_ARG, argc:%d", argc);

        eshell_putstring("tx_start: \"type=NORMAL|MACBYPASS|TONE|DC_TONE\" \"chan=\" "
                         "\"bandwidth=\"\"rate=0~3|6~13|14~21|22~31|32~43|\" \"length=\" "
                         "\"power=\" "
                         "\"interval=\" \"da=\" \"own_mac=\"");
        return;
    }

    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "type=", strlen("type=")) == 0) {
             char *type = argv[i] + 5;
            if (strcmp(type, "NORMAL") == 0) {
                tx_parameters.tx_type = RF_TEST_TX_NORMAL;
            } else if (strcmp(type, "MACBYPASS") == 0) {
                tx_parameters.tx_type = RF_TEST_TX_MAC_BYPASS;
            } else if (strcmp(type, "TONE") == 0) {
                tx_parameters.tx_type = RF_TEST_TX_TONE;
            } else if (strcmp(type, "DC_TONE") == 0) {
                tx_parameters.tx_type = RF_TEST_DC_TONE;
            }
        } else if (strncmp(argv[i], "chan=", strlen("chan=")) == 0) {
            char *chan = argv[i] + 5;
            tx_parameters.tx_chan = atoi(chan);
        } else if (strncmp(argv[i], "bandwidth=", strlen("bandwidth=")) == 0) {
            char *bandwidth = argv[i] + strlen("bandwidth=");
            tx_parameters.tx_bandwidth = atoi(bandwidth);
        } else if (strncmp(argv[i], "rate=", strlen("rate=")) == 0) {
            char *rate = argv[i] + strlen("rate=");
            tx_parameters.tx_rate_id = atoi(rate);
        } else if (strncmp(argv[i], "length=", strlen("length=")) == 0) {
            char *length = argv[i] + strlen("length=");
            tx_parameters.tx_length = atoi(length);
        } else if (strncmp(argv[i], "power=", strlen("power=")) == 0) {
            char *power = argv[i] + strlen("power=");
            tx_parameters.output_power = atoi(power);
        } else if (strncmp(argv[i], "interval=", strlen("interval=")) == 0) {
            char *interval = argv[i] + strlen("interval=");
            tx_parameters.tx_interval = atoi(interval);
        } else if (strncmp(argv[i], "da=", strlen("da=")) == 0) {
            const char *mac = argv[i] + strlen("da=");
            str2mac(mac, tx_parameters.tx_da);
        } else if (strncmp(argv[i], "own_mac=", strlen("own_mac=")) == 0) {
            const char *own_mac = argv[i] + strlen("own_mac=");
            str2mac(own_mac, tx_parameters.own_mac);
        } else {
            eshell_putstring("ERROR_ARG:%d, %s\r\n", i, argv[i]);
            eshell_putstring("tx_start: \"type=NORMAL|MACBYPASS|TONE|DC_TONE\" \"chan=\" "
                             "\"bandwidth=\" \"rate=0~3|6~13|14~21|22~31|32~43|\" "
                             "\"length=\" \"power=\" "
                             "\"interval=\" \"da=\" \"own_mac=\"");
            return;
        }
    }

    bwifi_rftest_tx_start(tx_parameters);

    return;
}

static void do_rftest_tx_stop(int argc, char *argv[])
{
    struct RF_TEST_TX_RESULT tx_results = {0};

    if (bwifi_rftest_tx_stop(&tx_results) < 0) {
        return;
    }

    eshell_putstring(" tx resluts:\n tx_packets=%d\n tx_retries=%d\n tx_drops_maxretries=%d\n max_cons_pkts_dropped=%d\n", tx_results.tx_packets,tx_results.tx_retries,tx_results.tx_drops_maxretries,tx_results.max_cons_pkts_dropped);
}

static void do_rftest_rx_start(int argc, char *argv[])
{
    struct RF_TEST_RX_PARAM rx_parameters = {0};

    if (argc < 2) {
        eshell_putstring("ERROR_ARG");

        eshell_putstring("rx_start: \"type=NORMAL|MACBAYPASS\" \"chan=\"  \"bandwidth=\" \"sa=\" \"da=\"");
        return;
    }

    for (int i = 1; i < argc; i++) {
        if (strncmp(argv[i], "type=", strlen("type=")) == 0) {
             char *type = argv[i] + 5;
            if (strcmp(type, "NORMAL") == 0) {
                rx_parameters.rx_type = RF_TEST_RX_NORMAL;
            } else if (strcmp(type, "MACBYPASS") == 0) {
                rx_parameters.rx_type = RF_TEST_RX_MAC_BYPASS;
            }
        } else if (strncmp(argv[i], "chan=", strlen("chan=")) == 0) {
            char *chan = argv[i] + 5;
            rx_parameters.rx_chan = atoi(chan);
        } else if (strncmp(argv[i], "bandwidth=", strlen("bandwidth=")) == 0) {
            char *bandwidth = argv[i] + strlen("bandwidth=");
            rx_parameters.rx_bandwidth = atoi(bandwidth);
        } else if (strncmp(argv[i], "sa=", strlen("sa=")) == 0) {
            const char *mac = argv[i] + strlen("sa=");
            printf("argv[i]=%s, mac=%s, sa= \n" MACSTR, argv[i], mac, MAC2STR(mac));
            str2mac(mac, rx_parameters.rx_sa);
            printf("rx_sa= \n" MACSTR, MAC2STR(mac));
        } else if (strncmp(argv[i], "da=", strlen("da=")) == 0) {
            const char *da = argv[i] + strlen("da=");
            printf("argv[i]=%s, da=%s, da= \n" MACSTR, argv[i], da, MAC2STR(da));
            str2mac(da, rx_parameters.rx_da);
            printf("da= \n" MACSTR, MAC2STR(da));
        } else {
            eshell_putstring("ERROR_ARG\r\n");
            eshell_putstring("rx_start: \"type=NORMAL|MACBAYPASS\" \"chan=\"  \"bandwidth=\" \"sa=\" \"da=\"");
            return;
        }
    }

    bwifi_rftest_rx_start(rx_parameters);

    return;
}

static void do_rftest_rx_stop(int argc, char *argv[])
{
    struct RF_TEST_RX_RESULT rx_results = {0};

    if (bwifi_rftest_rx_stop(&rx_results) < 0) {
        return;
    }

    eshell_putstring(" rx resluts:\n rx_crc_pass=%d\n rx_crc_fail=%d\n rx_pkt_abort=%d\n false_rx_start=%d\n rx_retries=%d\n rx_rssi=%d\n rx_rssi_avg=%d\n rx_rssi_max=%d\n rx_rssi_min=%d\nrx_mac_pkt_count=%d\n ackread_count=%d\n", rx_results.rx_crc_pass, rx_results.rx_crc_fail, rx_results.rx_pkt_abort, rx_results.false_rx_start, rx_results.rx_retries, rx_results.rx_rssi, rx_results.rx_rssi_avg, rx_results.rx_rssi_max, rx_results.rx_rssi_min, rx_results.rx_mac_pkt_count, rx_results.ackread_count);
}

static void do_rftest_trx_result_clear(int argc, char *argv[])
{
    bwifi_rftest_trx_result_clear();
}

static void do_rftest_tx_resume(int argc, char *argv[])
{
    bwifi_rftest_tx_resume();
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rf_tx_start", "rf tx test", do_rftest_tx_start);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rf_tx_stop", "get tx results", do_rftest_tx_stop);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rf_tx_resume", "resume tx", do_rftest_tx_resume);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rf_rx_start", "rf rx test", do_rftest_rx_start);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rf_rx_stop", "get rx results", do_rftest_rx_stop);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "rf_trx_clear", "clear trx results", do_rftest_trx_result_clear);
#endif

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "besphy", "start wifi rf test", do_wifi_rf_test);

#ifdef UART_DDEMO_TEST
extern void uart_tx_handle(const void *buf, int len);
char str[] = "hello world\r\n";
static void do_wifi_uart_test(int argc, char *argv[])
{
    uart_tx_handle(str, strlen(str)+1);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "uartdemo", "uart test", do_wifi_uart_test);
#endif
