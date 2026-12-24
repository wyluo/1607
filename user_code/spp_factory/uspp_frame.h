/* SPP factory protocol, frame layer. Plain C, no SDK dependency (also built on the host).
 *
 * A5 5A | ver 01 | type | seq | cmd u16 LE | len u16 LE | payload | CRC-32 LE (ver..payload)
 * Protocol: docs/tw24/tw24_spp.md
 */
#ifndef __USPP_FRAME_H__
#define __USPP_FRAME_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define USPP_SOF0               0xA5
#define USPP_SOF1               0x5A
#define USPP_VER                0x01
#define USPP_HDR_LEN            9       // SOF..len
#define USPP_CRC_LEN            4
#define USPP_MAX_PAYLOAD        512
#define USPP_MAX_FRAME          (USPP_HDR_LEN + USPP_MAX_PAYLOAD + USPP_CRC_LEN)
#define USPP_RX_TIMEOUT_MS      500     // an incomplete frame is dropped after this

typedef struct {
    uint8_t type;
    uint8_t seq;
    uint16_t cmd;
    uint16_t len;
    const uint8_t *payload;             // valid only inside the callback
} uspp_frame_t;

typedef struct {
    uint8_t buf[USPP_MAX_FRAME];
    uint16_t len;
    uint32_t last_ms;
} uspp_parser_t;

typedef void (*uspp_frame_cb_t)(const uspp_frame_t *frame, void *ctx);

// Implemented by the port: CRC-32 as zlib
uint32_t uspp_crc32(const uint8_t *data, uint32_t len);

void uspp_parser_reset(uspp_parser_t *p);
void uspp_parser_feed(uspp_parser_t *p, uint32_t now_ms, const uint8_t *data, uint32_t len,
                      uspp_frame_cb_t cb, void *ctx);
// The payload must already be at out + USPP_HDR_LEN. Returns the frame length.
uint32_t uspp_frame_seal(uint8_t *out, uint8_t type, uint8_t seq, uint16_t cmd, uint16_t len);

#ifdef __cplusplus
}
#endif

#endif
