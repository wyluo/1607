/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#include <stdlib.h>
#include <string.h>
#include "bthci_io.h"
#include "bthci.h"
#include "bthci_factory.h"
#include "hal_trace.h"
#include "stdbool.h"

#define OPCODE_LE_TEST_END (0x201F)

typedef struct {
    const char* string;
    uint8_t idex;
} BT_PACKET_TYPE;

typedef struct {
    const char* string;
    uint8_t idex;
} BT_PAYLOAD_TYPE;

struct bt_test_cmd {
    const char *cmd;
    int (*handler) (int argc, char *argv[]);
};

static bool need_check_le_rx_nosig_result = false;
static bool need_check_bredr_rx_nosig_result = false;
static uint16_t rx_payload_bit = 0;

const BT_PACKET_TYPE  bt_packet_type_cfg[] = {
    {"ID_NUL",0x0},
    {"POLL",  0x1},
    {"FHS",   0x2},
    {"DM1",   0x3},
    {"DH1",   0x4},
    {"2-DH1", 0x4},
    {"3-DH1", 0x8},
    {"HV1",   0x5},
    {"HV2",   0x6},
    {"2-EV3", 0x6},
    {"HV3",   0x7},
    {"EV3",   0x7},
    {"3-EV3", 0x7},
    {"DV",    0x8},
    {"AUX1",  0x9},
    {"DM3",   0xa},
    {"DH3",   0xb},
    {"2-DH3", 0xa},
    {"3-DH3", 0xb},
    {"EV4",   0xc},
    {"2-EV5", 0xc},
    {"EV5",   0xd},
    {"3-EV5", 0xd},
    {"DM5",   0xe},
    {"DH5",   0xf},
    {"2-DH5", 0xe},
    {"3-DH5", 0xf},
};

const BT_PAYLOAD_TYPE  bt_payload_type_cfg[] = {
    {"0x00",  0x0},
    {"0xFF",  0x1},
    {"0x55",  0x2},
    {"0x0F",  0x3},
    {"PRBS9", 0x4},
};

const BT_PAYLOAD_TYPE  ble_payload_type_cfg[] = {
    {"PRBS9", 0x0},
    {"0x0F",  0x1},
    {"0x55",  0x2},
    {"PRBS15",0x3},
    {"0xFF",  0x4},
    {"0x00",  0x5},
    {"0xF0",  0x6},
    {"0xAA",  0x7},
};

/**
 * Support hexadecimal, decimal, binary, Octal.
 * Negative numbers are not supported.
 */
static bool bt_atoi(char s[], uint8_t *sum)
{
    int i;
    int n = 0;
    int len = strlen(s);
    int base;

    /* hex offset*/
    if (len > 2 && (s[0] == '0' && s[1] == 'x')) {
        s += 2;
        len -= 2;
        base = 16;
    /* binary offset*/
    } else if (len > 2 && (s[0] == '0' && s[1] == 'b')) {
        s += 2;
        len -= 2;
        base = 2;
    /* Octal offset*/
    } else if (len > 1 && s[0] == '0') {
        s += 1;
        len -= 1;
        base = 8;
    } else {
        base = 10;
    }

    for (i = 0; i < len; ++i) {
        if (base == 2 && (s[i] < '0' || s[i] > '1'))
            return false;
        if (base == 8 && (s[i] < '0' || s[i] > '7'))
            return false;
        if (base == 10 && (s[i] < '0' || s[i] > '9'))
            return false;
        if (base == 16) {
            if (s[i] >= '0' && s[i] <= '9') {
                n = base * n + (s[i] - '0');
            } else if (s[i] >= 'a' && s[i] <= 'f') {
                n = base * n + (s[i] - 'a' + 10);
            } else if (s[i] >= 'A' && s[i] <= 'F') {
                n = base * n + (s[i] - 'A' + 10);
            } else {
                return false;
            }
        } else {
            n = base * n + (s[i] - '0');
        }
    }

    if (n > 255)
        return false;
    sum[0] = n;
    return true;
}

static void lower2upper(char *str)
{
    if (!str)
        return ;
    int i;
    int len = strlen(str);

    /* hex offset*/
    if (len > 2 && (str[0] == '0' && str[1] == 'x')) {
        str += 2;
        len -= 2;
    }

    for (i = 0; i < len; i++) {
        if (str[i] >= 'a' && str[i] <= 'z')
            str[i] -= 32;
    }
}

static uint8_t packet2index(char *Packet)
{
    lower2upper(Packet);
    for (int i = 0; i < (sizeof(bt_packet_type_cfg) / sizeof(BT_PACKET_TYPE)); i++) {
        if (strncmp(Packet, bt_packet_type_cfg[i].string, strlen(Packet)) == 0) {
            return bt_packet_type_cfg[i].idex;
        }
    }

    eshell_putstring("Packet2Index packet cmd unknown!\r\n");

    return 0xff;
}

static uint8_t payload2index(char *Payload)
{
    lower2upper(Payload);
    for (int i = 0; i < (sizeof(bt_payload_type_cfg) / sizeof(BT_PACKET_TYPE)); i++) {
        if(strncmp(Payload, bt_payload_type_cfg[i].string, strlen(Payload)) == 0) {
            return bt_payload_type_cfg[i].idex;
        }
    }

    eshell_putstring("Payload2Index payload cmd unknown!\r\n");

    return 0xff;
}

uint16_t check_payload_size(uint8_t edr,uint8_t type)
{
    uint16_t payload_size = 0;
    switch(type)
    {
        case 0x00:    //ID_NUL_TYPE
            payload_size = 0;
        break;
        case 0x01:   //POLL_TYPE
            payload_size = 0;
        break;
        case 0x02:    //FHS_TYPE
            payload_size = 18;
        break;
        case 0x03:
            payload_size = 17;
        break;
        case 0x04:
            if(edr)
                payload_size = 54;
            else
                payload_size = 27;
        break;
        case 0x05:
            payload_size = 10;
        break;
        case 0x06:
            if(edr)
                payload_size = 60;
            else
                payload_size = 20;
        break;
        case 0x07:
            if(edr)
                payload_size = 90;
            else
                payload_size = 30;
        break;
        case 0x08:
            if(edr)
                payload_size = 83;
            else
                payload_size = 10;
        break;
        case 0x09:
            payload_size = 29;
        break;
        case 0x0A:
            if(edr)
                payload_size = 367;
            else
                payload_size = 121;
        break;
        case 0x0B:
            if(edr)
                payload_size = 552;
            else
                payload_size = 183;
        break;
        case 0x0C:
            if(edr)
                payload_size = 360;
            else
                payload_size = 120;
        break;
        case 0x0D:
            if(edr)
                payload_size = 540;
            else
                payload_size = 180;
        break;
        case 0x0E:
            if(edr)
                payload_size = 679;
            else
                payload_size = 224;
        break;
        case 0x0F:
            if(edr)
                payload_size = 1021;
            else
                payload_size = 339;
        break;
        default :
        break;
    }
    return payload_size;
}


static POSSIBLY_UNUSED uint8_t payload2index_ble(char *Payload)
{
    lower2upper(Payload);
    for (int i = 0; i < (sizeof(ble_payload_type_cfg) / sizeof(BT_PACKET_TYPE)); i++) {
        if(strncmp(Payload, ble_payload_type_cfg[i].string, strlen(Payload)) == 0) {
            return ble_payload_type_cfg[i].idex;
        }
    }

    eshell_putstring("Payload2Index payload cmd unknown!\r\n");

    return 0xff;
}

static uint8_t hexChar2Dec(const char c)
{
    int r = 0;
    if ((c >= '0') && (c <= '9'))
        r = c - '0';
    else if ((c >= 'a') && (c <= 'f'))
        r = c - 'a' + 10;
    else if ((c >= 'A') && (c <= 'F'))
        r = c - 'A' + 10;
    else
        r = 16; /* invalid hex character */

    return (uint8_t)r;
}

static POSSIBLY_UNUSED int hexString2CharBuf(const char *string, uint8_t *charBuf, uint32_t charBufLength)
{
    uint32_t i, k = 0;
    uint8_t hNibble, lNibble;
    /* sanity checks */
    if (string[0] == '\0') {
        return -1; /* invalid string size */
    }
    if (strlen(string) != 4) {
        return -1; /* invalid string size */
    }

    if (string[0] != '0' || string[1] != 'x') {
        return -4;  /* not hexadecimal characters */
    }

    string += 2;

    if (charBufLength <= 0){
        return -2; /* invalid buffer size */
    }
    /* convert to hex characters to corresponding 8bit value */
    for (i = 0; (string[i] != '\0') && ((i >> 1) < charBufLength); i += 2) {
        k = i >> 1;
        hNibble = hexChar2Dec(string[i]);
        lNibble = hexChar2Dec(string[i + 1]);
        if ((hNibble == 16) || (lNibble == 16)) {
            return -3; /* invalid character */
        }
        charBuf[k] = ((hNibble << 4) & 0xf0) + lNibble;
    }
    /* check if last character was string terminator */
    if ((string[i - 2] != 0) && (string[i] != 0)) {
        return -1; /* invalid string size */
    }
    /* fill charBuffer with zeros */
    for (i = k + 1; i < charBufLength; i++) {
        charBuf[i] = 0;
    }
    return 0;
}

int send_hci(uint8_t *buff, int len, int switch_id)
{
    uint8_t tx_buff[64] = {0};

    tx_buff[0] = 0x01;
    tx_buff[1] = 0xff;
    tx_buff[2] = 0xff;
    tx_buff[3] = len + 1;
    tx_buff[4] = switch_id;

    memcpy(tx_buff+5, buff, len);

    bthci_save_data_to_btc_queue(tx_buff, len + 5);

    return 0;
}

static int bt_test_cmd_hci_reset(int argc, char *argv[])
{
    int ret;
    uint8_t HciBuff[26] = {0};

    memset(HciBuff, 0, sizeof(HciBuff));

    HciBuff[0] = 0x01;
    HciBuff[1] = 0x03;
    HciBuff[2] = 0x0C;
    HciBuff[3] = 0x00;

    ret = send_hci(HciBuff, 4, bt_hci_reset);
    if (ret) {
        eshell_putstring("fail! ret:%d\r\n", ret);
        return -1;
    } else {
        eshell_putstring("success!\r\n");
    }

    return 0;
}

static int bt_test_cmd_bdr_tx_signal(int argc, char *argv[])
{
    uint8_t HciTxBuff[32] = {0x01,0x87,0xFC,0x1C,0x00,0xe8,0x03,0x00,0x00,0x00,0x00,0x03,0x55,0x55,0x55,0x55,0x00,0x00,
                        0x01,0x00,0x0F,0x03,0x53,0x01,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF};
    uint8_t dataBuff[24] = {0};
    uint16_t payload_size;

    if ((argc < 4) || (argc > 6)) {
        return -1;
    }

    if (!bt_atoi(argv[1], dataBuff + 0)) {
        eshell_putstring("%s format err\r\n", argv[1]);
        return -2;
    }
    if ((dataBuff[1] = packet2index(argv[2])) == 0xff) {
        return -3;
    }
    if ((dataBuff[2] = payload2index(argv[3])) == 0xff) {
        return -4;
    }

    if (argc >= 5) {
        if (!bt_atoi(argv[4], &dataBuff[3])) {
            eshell_putstring("%s 0x%02x hopping err\r\n", argv[4], dataBuff[3]);
            return -5;
        }
        if (dataBuff[3]) {
            HciTxBuff[7] = 0x01;
        } else {
            HciTxBuff[7] = 0x00;
        }
    }

    if (argc == 6) {
        if (!bt_atoi(argv[5], &dataBuff[4])) {
            eshell_putstring("%s 0x%02x tx_pwr_idx err\n", argv[5], dataBuff[4]);
            return -6;
        }
        HciTxBuff[11] = dataBuff[4];
    }

    HciTxBuff[4] = 0x00;
    HciTxBuff[19] = 0x00;
    HciTxBuff[9]  = dataBuff[0];
    HciTxBuff[20] = dataBuff[1];
    HciTxBuff[21] = dataBuff[2];
    payload_size = check_payload_size(HciTxBuff[19],HciTxBuff[20]);
    HciTxBuff[22] = payload_size%0x100;
    HciTxBuff[23] = payload_size/0x100;

    send_hci(HciTxBuff, sizeof(HciTxBuff), bt_bdr_tx_signal);

    return 0;
}

static int bt_test_cmd_set_bdr_power(int argc, char *argv[])
{
    int err;
    uint8_t dataBuff[24] = {0};

    if (argc != 3) {
        return -1;
    }

    for (int i = 0; i < 2; i++) {
        err = hexString2CharBuf(argv[i + 1], &dataBuff[i], 1);
        if (err) {
            eshell_putstring("hexString to hexNum fail, err = %d\r\n", err);
            return -2;
        }
    }

    send_hci(dataBuff, sizeof(dataBuff), bt_set_bdr_power);

    return 0;
}

static int bt_test_cmd_edr_tx_signal(int argc, char *argv[])
{
    uint8_t HciTxBuff[32] = {0x01,0x87,0xFC,0x1C,0x00,0xe8,0x03,0x00,0x00,0x00,0x00,0x03,0x55,0x55,0x55,0x55,0x00,0x00,
                        0x01,0x00,0x0F,0x03,0x53,0x01,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF};
    uint8_t dataBuff[24] = {0};
    uint16_t payload_size;

    if ((argc < 4) || (argc > 6)) {
        return -1;
    }

    if (!bt_atoi(argv[1], dataBuff + 0)) {
        eshell_putstring("%s format err\r\n", argv[1]);
        return -2;
    }
    if ((dataBuff[1] = packet2index(argv[2])) == 0xff) {
        return -3;
    }
    if ((dataBuff[2] = payload2index(argv[3])) == 0xff) {
        return -4;
    }

    if (argc >= 5) {
        if (!bt_atoi(argv[4], &dataBuff[3])) {
            eshell_putstring("%s 0x%02x hopping err\r\n", argv[4], dataBuff[3]);
            return -5;
        }
        if (dataBuff[3]) {
            HciTxBuff[7] = 0x01;
        } else {
            HciTxBuff[7] = 0x00;
        }
    }

    if (argc == 6) {
        if (!bt_atoi(argv[5], &dataBuff[4])) {
            eshell_putstring("%s 0x%02x tx_pwr_idx err\n", argv[5], dataBuff[4]);
            return -6;
        }
        HciTxBuff[11] = dataBuff[4];
    }

    HciTxBuff[4] = 0x00;
    HciTxBuff[19] = 0x01;
    HciTxBuff[9]  = dataBuff[0];
    HciTxBuff[20] = dataBuff[1];
    HciTxBuff[21] = dataBuff[2];
    payload_size = check_payload_size(HciTxBuff[19],HciTxBuff[20]);
    HciTxBuff[22] = payload_size%0x100;
    HciTxBuff[23] = payload_size/0x100;

    send_hci(HciTxBuff, sizeof(HciTxBuff), bt_edr_tx_signal);

    return 0;
}

static int bt_test_cmd_set_edr_power(int argc, char *argv[])
{
    int err;
    uint8_t dataBuff[24] = {0};

    if (argc != 3) {
        return -1;
    }

    for (int i = 0; i < 2; i++) {
        err = hexString2CharBuf(argv[i + 1], &dataBuff[i], 1);
        if (err) {
            eshell_putstring("hexString to hexNum fail, err = %d\r\n", err);
            return -2;
        }
    }

    send_hci(dataBuff, sizeof(dataBuff), bt_set_edr_power);

    return 0;
}

static int bt_test_cmd_transmitter_test(int argc, char *argv[])
{
    if (argc != 5) {
        return -1;
    }

    uint8_t HciBuff[8] = {0};
    uint8_t dataBuff[8] = {0};

    HciBuff[0] = 0x01;
    HciBuff[1] = 0x34;
    HciBuff[2] = 0x20;
    HciBuff[3] = 0x04;

    if (!bt_atoi(argv[1], dataBuff + 0) ||
        !bt_atoi(argv[2], dataBuff + 1) ||
        !bt_atoi(argv[4], HciBuff + 7)) {
        eshell_putstring("%s or %s or %s format err\r\n", argv[1], argv[2], argv[4]);
        return -2;
    }
    if ((dataBuff[2] = payload2index_ble(argv[3])) == 0xff) {
        return -3;
    }

    HciBuff[4] = dataBuff[0];
    HciBuff[5] = dataBuff[1];
    HciBuff[6] = dataBuff[2];

    send_hci(HciBuff, 8, bt_le_transmitter_test);

    return 0;
}

static void le_rx_nosig_result_parse(const uint8_t *data, uint16_t len)
{
    const unsigned char le_test_end_hdr[] = {0x04, 0x0e, 0x06};
    uint16_t opcode = data[4] | ((uint16_t)data[5] << 8);
    if (!memcmp(data, le_test_end_hdr, sizeof(le_test_end_hdr)) && (opcode == OPCODE_LE_TEST_END)) {
        need_check_le_rx_nosig_result = false;

        uint16_t recv_pkt_num = data[8]*0x100 + data[7];
        eshell_putstring("le_test_end receive packet num:%d \r\n", recv_pkt_num);
    }
}

static int bt_test_cmd_test_end(int argc, char *argv[])
{
    uint8_t HciBuff[8] = {0};

    if (argc != 1) {
        return -1;
    }

    HciBuff[0] = 0x01;
    HciBuff[1] = 0x1F;
    HciBuff[2] = 0x20;
    HciBuff[3] = 0x00;

    send_hci(HciBuff, 4, bt_le_test_end);

    need_check_le_rx_nosig_result = true;
    return 0;
}

static int bt_test_cmd_bdr_rx_signal(int argc, char *argv[])
{
    uint8_t HciTxBuff[32] = {0x01,0x87,0xFC,0x1C,0x00,0xe8,0x03,0x00,0x00,0x00,0x00,0x03,0x55,0x55,0x55,0x55,0x00,0x00,
                        0x01,0x00,0x0F,0x03,0x53,0x01,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF};
    uint8_t dataBuff[24] = {0};
    uint16_t payload_size;

    if (argc != 4) {
        return -1;
    }

    if (!bt_atoi(argv[1], dataBuff + 0)) {
        eshell_putstring(0, "%s format err\r\n", argv[1]);
        return -2;
    }
    if ((dataBuff[1] = packet2index(argv[2])) == 0xff) {
        return -3;
    }
    if ((dataBuff[2] = payload2index(argv[3])) == 0xff) {
        return -4;
    }

    HciTxBuff[4] = 0x01;
    HciTxBuff[19] = 0x00;
    HciTxBuff[10] = dataBuff[0];
    HciTxBuff[20] = dataBuff[1];
    HciTxBuff[21] = dataBuff[2];
    payload_size = check_payload_size(HciTxBuff[19],HciTxBuff[20]);
    HciTxBuff[22] = payload_size%0x100;
    HciTxBuff[23] = payload_size/0x100;

    rx_payload_bit = payload_size*8;

    send_hci(HciTxBuff, sizeof(HciTxBuff), bt_bdr_rx_signal);

    return 0;
}

static void bredr_rx_nosig_result_parse(const uint8_t *data, uint16_t len)
{
    const unsigned char nonsig_test_report_bt[] = {0x04, 0x0e, 0x12};
    uint16_t opcode = data[4] | ((uint16_t)data[5] << 8);
    if (!memcmp(data, nonsig_test_report_bt, sizeof(nonsig_test_report_bt)) && (opcode == 0xfc87)) {
        need_check_bredr_rx_nosig_result = false;

        uint16_t recv_pkt_num, head_error,payload_error,adv_estsw,adv_esttpl;
        uint32_t payload_bit_error;
        double ber;

        recv_pkt_num = data[8] * 0x100 + data[7];
        head_error = data[10] * 0x100 + data[9];
        payload_error = data[12] * 0x100 + data[11];
        adv_estsw = data[14] * 0x100 + data[13];
        adv_esttpl = data[16] * 0x100 + data[15];
        payload_bit_error = data[20] * 0x1000000 + data[19] * 0x10000 + data[18] * 0x100 + data[17];

        if (rx_payload_bit && recv_pkt_num) {
            ber = (double)payload_bit_error/((double)rx_payload_bit*recv_pkt_num)*100;
        } else {
            ber = 0;
        }

        eshell_putstring("receive packet num:%d \r\n",recv_pkt_num);
        eshell_putstring("head_error:%d \r\n", head_error);
        eshell_putstring("payload_error:%d \r\n", payload_error);
        eshell_putstring("adv_estsw:%d \r\n", adv_estsw);
        eshell_putstring("adv_esttpl:%d \r\n", adv_esttpl);
        eshell_putstring("payload_bit_error:%d \r\n", payload_bit_error);
        eshell_putstring("rx payload size:%d \r\n",rx_payload_bit);
        eshell_putstring("BER:%.5f%% \n", ber);
    }
}

static int bt_test_cmd_stop_rx_signal(int argc, char *argv[])
{
    uint8_t HciTxBuff[32] = {0x01,0x87,0xFC,0x1C,0x00,0xe8,0x03,0x00,0x00,0x00,0x00,0x03,0x55,0x55,0x55,0x55,0x00,0x00,
                        0x01,0x00,0x0F,0x03,0x53,0x01,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF};
    uint8_t dataBuff[24] = {0};

    if (argc != 1) {
        return -1;
    }

    memset(dataBuff,0,sizeof(dataBuff));
    HciTxBuff[4] = 0x02;
    send_hci(HciTxBuff, sizeof(HciTxBuff), bt_stop_rx_signal);

    need_check_bredr_rx_nosig_result = true;

    return 0;
}

static int bt_test_cmd_edr_rx_signal(int argc, char *argv[])
{
    uint8_t HciTxBuff[32] = {0x01,0x87,0xFC,0x1C,0x00,0xe8,0x03,0x00,0x00,0x00,0x00,0x03,0x55,0x55,0x55,0x55,0x00,0x00,
                        0x01,0x00,0x0F,0x03,0x53,0x01,0x00,0x00,0x00,0x00,0xFF,0xFF,0xFF,0xFF};
    uint8_t dataBuff[24] = {0};
    uint16_t payload_size;

    if (argc != 4) {
        return -1;
    }

    if (!bt_atoi(argv[1], dataBuff + 0)) {
        eshell_putstring("%s format err\r\n", argv[1]);
        return -2;
    }
    if ((dataBuff[1] = packet2index(argv[2])) == 0xff) {
        return -3;
    }
    if ((dataBuff[2] = payload2index(argv[3])) == 0xff) {
        return -4;
    }

    HciTxBuff[4] = 0x01;
    HciTxBuff[19] = 0x01;
    HciTxBuff[10] = dataBuff[0];
    HciTxBuff[20] = dataBuff[1];
    HciTxBuff[21] = dataBuff[2];
    payload_size = check_payload_size(HciTxBuff[19],HciTxBuff[20]);
    HciTxBuff[22] = payload_size%0x100;
    HciTxBuff[23] = payload_size/0x100;

    rx_payload_bit = payload_size*8;

    send_hci(HciTxBuff, sizeof(HciTxBuff), bt_edr_rx_signal);

    return 0;
}

static int bt_test_cmd_receiver_test(int argc, char *argv[])
{
    uint8_t HciBuff[8] = {0};

    if (argc != 3) {
        return -1;
    }

    HciBuff[0] = 0x01;
    HciBuff[1] = 0x33;
    HciBuff[2] = 0x20;
    HciBuff[3] = 0x03;
    if (!bt_atoi(argv[1], HciBuff + 4) ||
        !bt_atoi(argv[2], HciBuff + 5)) {
        eshell_putstring("%s or %s format err\r\n", argv[1], argv[2]);
        return -2;
    }
    HciBuff[6] = 0x00;

    send_hci(HciBuff, 7, bt_le_receiver_test);

    return 0;
}

static int bt_test_cmd_enter_signal_mode(int argc, char *argv[])
{
    if (argc != 1) {
        return -1;
    }

    uint8_t hci_cmd_enable_dut[] = { 0x01,0x03, 0x18, 0x00};
    uint8_t hci_cmd_enable_allscan[] = {0x01, 0x1a, 0x0c, 0x01, 0x03};
    uint8_t hci_cmd_autoaccept_connect[] = { 0x01,0x05, 0x0c, 0x03, 0x02, 0x00, 0x02};

    send_hci(hci_cmd_enable_dut, sizeof(hci_cmd_enable_dut), bt_enter_signal_mode);
    send_hci(hci_cmd_enable_allscan, sizeof(hci_cmd_enable_allscan), bt_enter_signal_mode);
    send_hci(hci_cmd_autoaccept_connect, sizeof(hci_cmd_autoaccept_connect), bt_enter_signal_mode);

    return 0;
}

static int bt_test_cmd_scan(int argc, char *argv[])
{
    uint8_t HciBuff[8] = {0};

    if (argc != 2) {
        return -1;
    }

    HciBuff[0] = 0x01;
    HciBuff[1] = 0x1a;
    HciBuff[2] = 0x0c;
    HciBuff[3] = 0x01;
    if (strncmp(argv[1], "on", strlen(argv[1])) == 0) {
        HciBuff[4] = 0x03;
    } else if (strncmp(argv[1], "off", strlen(argv[1])) == 0) {
        HciBuff[4] = 0x00;
    }
    send_hci(HciBuff, 5, bt_scan);

    return 0;
}

static int bt_test_cmd_read_reg(int argc, char *argv[])
{
    uint8_t HciBuff[32] = {0};
    uint32_t addr;

    if (argc != 2) {
        return -1;
    }

    addr = strtoul(argv[1], NULL, 16);
    memcpy (&HciBuff[0], &addr, sizeof(addr));
    send_hci(HciBuff, sizeof(addr), bt_read_reg);

    return 0;
}

static int bt_test_cmd_write_reg(int argc, char *argv[])
{
    uint8_t HciBuff[32] = {0};
    uint32_t reg_val;
    uint32_t addr;

    if (argc != 3) {
        return -1;
    }

    addr = strtoul(argv[1], NULL, 16);
    reg_val = strtoul(argv[2], NULL, 16);

    memcpy (&HciBuff[0], &addr, sizeof(addr));
    memcpy (&HciBuff[4], &reg_val, sizeof(reg_val));
    send_hci(HciBuff, sizeof(addr) + sizeof(reg_val), bt_write_reg);

    return 0;
}

static int bt_le_test_cmd_nosignal_start(int argc, char *argv[])
{
    eshell_putstring("special cmd not suppoprt now! \r\n");

    return 0;
}

static int bt_le_test_cmd_nosignal_stop(int argc, char *argv[])
{
    eshell_putstring("special cmd not suppoprt now! \r\n");

    return 0;
}

static int bt_test_cmd_save_power_cali(int argc, char *argv[],
                                       int vender_id, enum bt_power_sel power_type)
{
    uint8_t HciBuff[32] = {0};

    if (argc != 3) {
        return -1;
    }

    if (!bt_atoi(argv[1], HciBuff + 0) ||
        !bt_atoi(argv[2], HciBuff + 1)) {
        eshell_putstring("%s or %s format err\n", argv[1], argv[2]);
        return -2;
    }

    /* at least send 4 byts */
    memset(HciBuff + 2, 0, 2);

    send_hci(HciBuff, 4, vender_id);

    return 0;
}

static int bt_test_cmd_save_bdr_power(int argc, char *argv[])
{
    return bt_test_cmd_save_power_cali(argc, argv, bt_save_bdr_power, BDR_POWER);
}

static int bt_test_cmd_save_edr_power(int argc, char *argv[])
{
    return bt_test_cmd_save_power_cali(argc, argv, bt_save_edr_power, EDR_POWER);
}

static int bt_test_cmd_power_calib_finish(int argc, char *argv[])
{
    uint8_t HciBuff[32] = {0};

    if (argc != 1) {
        return -1;
    }

    /* at least send 4 byts */
    memset(HciBuff, 0, 4);

    send_hci(HciBuff, 4, bt_set_power_cali_flag);

    return 0;
}

static int bt_test_cmd_get_power_calib(int argc, char *argv[],
                                       int vender_id, enum bt_power_sel power_type)
{
    uint8_t HciBuff[32] = {0};

    if (argc != 1) {
        return -1;
    }

    /* at least send 4 byts */
    memset(HciBuff, 0, 4);

    send_hci(HciBuff, 4, vender_id);

    return 0;
}

static int bt_test_cmd_get_bdr_power(int argc, char *argv[])
{
    return bt_test_cmd_get_power_calib(argc, argv, bt_get_bdr_power_cali, BDR_POWER);
}

static int bt_test_cmd_get_edr_power(int argc, char *argv[])
{
    return bt_test_cmd_get_power_calib(argc, argv, bt_get_edr_power_cali, EDR_POWER);
}

static void btrf_vendor_event_parse(const uint8_t *buf, uint16_t len)
{
    int vendor_id = buf[1];
    uint8_t strbuf[64] = {0};
    int ret_type;
    uint32_t *data;

    switch (vendor_id)
    {
    case bt_read_reg:
        /* fall through */
    case bt_write_reg:
        memcpy(strbuf, buf, len);
        eshell_putstring("%s\r\n", &strbuf[2]);
        break;
    case bt_get_bdr_power_cali:
        /* fall through */
    case bt_get_edr_power_cali:
        data = (uint32_t *)(buf + 2);
        ret_type = data[0];
        if (ret_type == BT_POWER_SAVE_TO_EFUSE ||
            ret_type == BT_POWER_SAVE_TO_FLASH) {
            if(data[1]) {
                eshell_putstring("get %s power cali fail:\r\n",
                vendor_id == bt_get_bdr_power_cali ? "bdr":"edr");
            } else {
                eshell_putstring("get %s power cali success!\r\n",
                vendor_id == bt_get_bdr_power_cali ? "bdr":"edr");
                eshell_putstring("div: %02x, power_level: %02x\n", data[2], data[3]);
            }
        } else if (ret_type == BT_POWER_SAVE_TO_LINUX) {
            eshell_putstring("Not currently supported\r\n");
        } else {
            eshell_putstring("get %s power cali, bad msg!\r\n",
            vendor_id == bt_get_bdr_power_cali ? "bdr":"edr");
        }
        break;
    default:
        break;
    }
}

static const struct bt_test_cmd bt_test_commands[] = {
    {"bt_hci_reset", bt_test_cmd_hci_reset},
    {"bt_bdr_tx_signal", bt_test_cmd_bdr_tx_signal},
    {"bt_set_bdr_power", bt_test_cmd_set_bdr_power},
    {"bt_edr_tx_signal", bt_test_cmd_edr_tx_signal},
    {"bt_set_edr_power", bt_test_cmd_set_edr_power},
    {"bt_le_transmitter_test", bt_test_cmd_transmitter_test},
    {"bt_le_test_end", bt_test_cmd_test_end},
    {"bt_bdr_rx_signal", bt_test_cmd_bdr_rx_signal},
    {"bt_stop_rx_signal", bt_test_cmd_stop_rx_signal},
    {"bt_edr_rx_signal", bt_test_cmd_edr_rx_signal},
    {"bt_le_receiver_test", bt_test_cmd_receiver_test},
    {"bt_enter_signal_mode", bt_test_cmd_enter_signal_mode},
    {"bt_scan", bt_test_cmd_scan},
    {"bt_read_reg", bt_test_cmd_read_reg},
    {"bt_write_reg", bt_test_cmd_write_reg},
    {"read", bt_test_cmd_read_reg},
    {"write", bt_test_cmd_write_reg},
    {"ble_nosignal_start", bt_le_test_cmd_nosignal_start},
    {"ble_nosignal_stop", bt_le_test_cmd_nosignal_stop},
    {"bt_save_bdr_power", bt_test_cmd_save_bdr_power},
    {"bt_save_edr_power", bt_test_cmd_save_edr_power},
    {"bt_power_calib_finish", bt_test_cmd_power_calib_finish}, /* only efuse */
    {"bt_get_bdr_power_cali", bt_test_cmd_get_bdr_power},
    {"bt_get_edr_power_cali", bt_test_cmd_get_edr_power},
};

static void do_bt_rf_test(int argc, char *argv[])
{
    eshell_putstring("enter %s cmd \r\n", __func__);
    if(argc < 2) {
        eshell_putstring("too few argument!!!\r\n");
        return;
    }

    for (int i = 0;i < sizeof(bt_test_commands) / sizeof(struct bt_test_cmd); i++) {
        if (!memcmp(argv[1], bt_test_commands[i].cmd, strlen(bt_test_commands[i].cmd))) {
            eshell_putstring("enter %s cmd argc:%d\r\n", bt_test_commands[i].cmd, argc);
            bt_test_commands[i].handler(argc - 1, &argv[1]);
        }
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_RF_TEST, "btrf", "bt rf test", do_bt_rf_test);

void eshell_btrf_cmd_event_parse(const uint8_t *data, uint16_t len)
{
    if (need_check_le_rx_nosig_result) {
        le_rx_nosig_result_parse(data, len);
    } else if (need_check_bredr_rx_nosig_result) {
        bredr_rx_nosig_result_parse(data, len);
    } else if (data[0] == 0xff) {
        btrf_vendor_event_parse(data, len);
    }
}

#endif