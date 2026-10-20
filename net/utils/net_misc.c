/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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

#include "plat_types.h"
#include <stdio.h>
#include "net_misc.h"
#include "string.h"

static int hex2num(char c)
{
    if (c >= '0' && c <= '9')
        return c - '0';
    if (c >= 'a' && c <= 'f')
        return c - 'a' + 10;
    if (c >= 'A' && c <= 'F')
        return c - 'A' + 10;
    return -1;
}

static int hex2byte(const char *hex)
{
    int a, b;
    a = hex2num(*hex++);
    if (a < 0)
        return -1;
    b = hex2num(*hex++);
    if (b < 0)
        return -1;
    return (a << 4) | b;
}

int hexstring2bin(const char *hex, u8 *buf, size_t len)
{
    size_t i;
    int a;
    const char *ipos = hex;
    u8 *opos = buf;

    for (i = 0; i < len; i++) {
        a = hex2byte(ipos);
        if (a < 0)
            return -1;
        *opos++ = a;
        ipos += 2;
    }

    return 0;
}

int bin2hexstring(const uint8_t *in, size_t in_len, char *out, size_t out_len)
{
    char* pos = out;
    int i;
    int32_t rel_out_len = 2*in_len;

    if (!in || !out) {
        return -1;
    }

    if (rel_out_len > out_len) {
        return -1;
    }

    for (i = 0; i < in_len; i++) {
        pos += sprintf(pos, "%02X", in[i]);
    }
    *pos = '\0';

    return 0;
}

/**
 * ethaddr_aton - Convert ASCII string to MAC address
 * @str: MAC address as a string (e.g., "00:11:22:33:44:55")
 * @addr: Buffer for the MAC address (6 bytes)
 * Returns: 0 on success, -1 on failure (e.g., string not a MAC address)
 */
int ethaddr_aton(const char *str, unsigned char *addr)
{
    int i;

    for (i = 0; i < 6; i++) {
        int a, b;

        a = hex2num(*str++);
        if (a < 0)
            return -1;
        b = hex2num(*str++);
        if (b < 0)
            return -1;
        *addr++ = (a << 4) | b;
        if (i < 5 && *str++ != ':')
            return -1;
    }

    return 0;
}

void str2mac(const char *str, uint8_t *mac)
{
    const char *p = str;
    for (int i = 0; i < 6; i++)
    {
        mac[i] = hex2num(*p++) * 16;
        mac[i] += hex2num(*p++);
        p++;
    }
}

static void printf_encode(char *txt, size_t maxlen, const uint8_t *data, size_t len)
{
    char *end = txt + maxlen;
    size_t i;

    for (i = 0; i < len; i++) {
        if (txt + 4 >= end)
            break;

        switch (data[i]) {
        case '\"':
            *txt++ = '\\';
            *txt++ = '\"';
            break;
        case '\\':
            *txt++ = '\\';
            *txt++ = '\\';
            break;
        case '\033':
            *txt++ = '\\';
            *txt++ = 'e';
            break;
        case '\n':
            *txt++ = '\\';
            *txt++ = 'n';
            break;
        case '\r':
            *txt++ = '\\';
            *txt++ = 'r';
            break;
        case '\t':
            *txt++ = '\\';
            *txt++ = 't';
            break;
        default:
            if (data[i] >= 32 && data[i] <= 126) {
                *txt++ = data[i];
            } else {
                txt += snprintf(txt, end - txt, "\\x%02x",
                                data[i]);
            }
            break;
        }
    }

    *txt = '\0';
}

static size_t printf_decode(uint8_t *buf, size_t maxlen, const char *str)
{
    const char *pos = str;
    size_t len = 0;
    int val;

    while (*pos) {
        if (len + 1 >= maxlen)
            break;
        switch (*pos) {
        case '\\':
            pos++;
            switch (*pos) {
            case '\\':
                buf[len++] = '\\';
                pos++;
                break;
            case '"':
                buf[len++] = '"';
                pos++;
                break;
            case 'n':
                buf[len++] = '\n';
                pos++;
                break;
            case 'r':
                buf[len++] = '\r';
                pos++;
                break;
            case 't':
                buf[len++] = '\t';
                pos++;
                break;
            case 'e':
                buf[len++] = '\033';
                pos++;
                break;
            case 'x':
                pos++;
                val = hex2byte(pos);
                if (val < 0) {
                    val = hex2num(*pos);
                    if (val < 0)
                        break;
                    buf[len++] = val;
                    pos++;
                } else {
                    buf[len++] = val;
                    pos += 2;
                }
                break;
            case '0':
            case '1':
            case '2':
            case '3':
            case '4':
            case '5':
            case '6':
            case '7':
                val = *pos++ - '0';
                if (*pos >= '0' && *pos <= '7')
                    val = val * 8 + (*pos++ - '0');
                if (*pos >= '0' && *pos <= '7')
                    val = val * 8 + (*pos++ - '0');
                buf[len++] = val;
                break;
            default:
                break;
            }
            break;
        default:
            buf[len++] = *pos++;
            break;
        }
    }
    if (maxlen > len)
        buf[len] = '\0';

    return len;
}

/*
 * This function can be used to convert SSID into printable form. In most
 * cases, SSID do not use unprintable characters, but IEEE 802.11 standard
 * does not limit the used character set, so anything could be used in an SSID.
 *
 * This function uses a static buffer, so only one call can be used at the
 * time, i.e., this is not re-entrant and the returned buffer must be used
 * before calling this again.
 */
const char *ssid_generate_txt(const uint8_t *ssid, uint8_t ssid_len)
{
    static char ssid_txt[SSID_MAX_LEN * 4 + 1];

    if (ssid == NULL) {
        ssid_txt[0] = '\0';
        return ssid_txt;
    }

    printf_encode(ssid_txt, sizeof(ssid_txt), ssid, ssid_len);
    return ssid_txt;
}

/*
 * This function can be used to convert a printable SSID string into the
 * original 32 bytes array form with no character use limit.
 */
void ssid_parse_txt(const char *str, uint8_t *ssid, uint8_t *ssid_len)
{
    uint8_t ssid_r[SSID_MAX_LEN + 1];
    size_t len;
    len = printf_decode(ssid_r, sizeof(ssid_r), str);
    if (len <= SSID_MAX_LEN) {
        *ssid_len = len;
        memcpy(ssid, ssid_r, len);
    }
}

static uint32_t __div64_32(uint64_t *n, uint32_t base)
{
    uint64_t rem = *n;
    uint64_t b = base;
    uint64_t res, d = 1;
    uint32_t high = rem >> 32;

    /* reduce the thing a bit first */
    res = 0;
    if (high >= base) {
        high /= base;
        res = (uint64_t) high << 32;
        rem -= (uint64_t)(high * base) << 32;
    }

    while ((int64_t)b > 0 && b < rem) {
        b = b + b;
        d = d + d;
    }

    do {
        if (rem >= b) {
            rem -= b;
            res += d;
        }
        b >>= 1;
        d >>= 1;
    } while (d);

    *n = res;
    return rem;
}

/* The unnecessary pointer compare is there
 * to check for type safety (n must be 64bit)
 */
#define do_div(n,base) ({                               \
        uint32_t __base = (base);                       \
        uint32_t __rem;                                 \
        (void)(((typeof((n)) *)0) == ((uint64_t *)0));  \
        if (((n) >> 32) == 0) {                         \
            __rem = (uint32_t)(n) % __base;             \
            (n) = (uint32_t)(n) / __base;               \
        } else                                          \
            __rem = __div64_32(&(n), __base);           \
        __rem;                                          \
    })

uint64_t div_u64_rem(uint64_t dividend, uint32_t divisor, uint32_t *remainder)
{
    *remainder = do_div(dividend, divisor);
    return dividend;
}

uint64_t div_u64(uint64_t dividend, uint32_t divisor)
{
    uint32_t remainder;
    return div_u64_rem(dividend, divisor, &remainder);
}
