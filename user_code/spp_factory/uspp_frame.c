#include <string.h>
#include "uspp_frame.h"

static uint16_t get_u16(const uint8_t *p)
{
    return (uint16_t)(p[0] | (p[1] << 8));
}

static uint32_t get_u32(const uint8_t *p)
{
    return p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}

void uspp_parser_reset(uspp_parser_t *p)
{
    p->len = 0;
}

static void drop(uspp_parser_t *p, uint32_t n)
{
    p->len -= n;
    memmove(p->buf, p->buf + n, p->len);
}

// Consume every complete frame in the buffer; a bad one costs 1 byte, then search SOF again
static void parse(uspp_parser_t *p, uspp_frame_cb_t cb, void *ctx)
{
    while (p->len) {
        uint32_t i = 0;

        while (i < p->len && !(p->buf[i] == USPP_SOF0 &&
                               (i + 1 == p->len || p->buf[i + 1] == USPP_SOF1))) {
            i++;
        }
        if (i) {
            drop(p, i);
            continue;
        }
        if (p->len < USPP_HDR_LEN) {
            if (p->len > 2 && p->buf[2] != USPP_VER) {
                drop(p, 1);
                continue;
            }
            return;
        }

        uint16_t plen = get_u16(&p->buf[7]);
        if (p->buf[2] != USPP_VER || plen > USPP_MAX_PAYLOAD) {
            drop(p, 1);
            continue;
        }

        uint32_t total = USPP_HDR_LEN + plen + USPP_CRC_LEN;
        if (p->len < total) {
            return;
        }
        if (uspp_crc32(&p->buf[2], USPP_HDR_LEN - 2 + plen) != get_u32(&p->buf[USPP_HDR_LEN + plen])) {
            drop(p, 1);
            continue;
        }

        uspp_frame_t f = {
            .type = p->buf[3],
            .seq = p->buf[4],
            .cmd = get_u16(&p->buf[5]),
            .len = plen,
            .payload = &p->buf[USPP_HDR_LEN],
        };
        cb(&f, ctx);
        drop(p, total);
    }
}

void uspp_parser_feed(uspp_parser_t *p, uint32_t now_ms, const uint8_t *data, uint32_t len,
                      uspp_frame_cb_t cb, void *ctx)
{
    if (p->len && (uint32_t)(now_ms - p->last_ms) > USPP_RX_TIMEOUT_MS) {
        p->len = 0;
    }
    p->last_ms = now_ms;

    while (len) {
        // parse() always leaves less than one full frame, so there is room here
        uint32_t n = sizeof(p->buf) - p->len;
        if (n > len) {
            n = len;
        }
        memcpy(&p->buf[p->len], data, n);
        p->len += n;
        data += n;
        len -= n;
        parse(p, cb, ctx);
    }
}

uint32_t uspp_frame_seal(uint8_t *out, uint8_t type, uint8_t seq, uint16_t cmd, uint16_t len)
{
    uint32_t crc;

    out[0] = USPP_SOF0;
    out[1] = USPP_SOF1;
    out[2] = USPP_VER;
    out[3] = type;
    out[4] = seq;
    out[5] = (uint8_t)cmd;
    out[6] = (uint8_t)(cmd >> 8);
    out[7] = (uint8_t)len;
    out[8] = (uint8_t)(len >> 8);
    crc = uspp_crc32(&out[2], USPP_HDR_LEN - 2 + len);
    for (int i = 0; i < USPP_CRC_LEN; i++) {
        out[USPP_HDR_LEN + len + i] = (uint8_t)(crc >> (8 * i));
    }
    return USPP_HDR_LEN + len + USPP_CRC_LEN;
}
