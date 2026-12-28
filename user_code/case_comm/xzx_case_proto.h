/* TW24 charging case protocol V1.0 (docs/tw24/TW24充电盒和耳机通信协议V1.0.xlsx), no SDK dependency.
 *
 * Head(05) Type Length CMD Data cs
 *   Type:   case -> earbud 5A left / 5B right, earbud -> case 5C left / 5D right
 *   Length: CMD + Data + cs
 *   cs:     low 8 bits of the sum of all bytes before it
 *
 * The reply only means "accepted": actions run after it. A frame that is not accepted (other side, bad
 * checksum or length, unknown command, busy) gets no reply, the case has to send it again.
 * BT addresses are sent low byte first, as the SDK stores them.
 */
#ifndef __XZX_CASE_PROTO_H__
#define __XZX_CASE_PROTO_H__

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

#define CASE_HEAD               0x05
#define CASE_TYPE_REQ_LEFT      0x5A
#define CASE_TYPE_REQ_RIGHT     0x5B
#define CASE_TYPE_RSP_LEFT      0x5C
#define CASE_TYPE_RSP_RIGHT     0x5D

#define CASE_CMD_OPEN_BOX       0x02
#define CASE_CMD_CLOSE_BOX      0x03
#define CASE_CMD_POWER_OFF      0x04
#define CASE_CMD_STATUS         0x06
#define CASE_CMD_EXCHANGE_ADDR  0x10
#define CASE_CMD_PAIRING        0x20
#define CASE_CMD_FACTORY_RESET  0x21
#define CASE_CMD_FACTORY_TEST   0x30

// Second data byte of 30
#define CASE_TEST_DUT           0x01
#define CASE_TEST_SINGLE        0x02
#define CASE_TEST_PAIRING       0x03
#define CASE_TEST_FACTORY_RESET 0x04
#define CASE_TEST_POWER_OFF     0x10
#define CASE_TEST_SHIP_MODE     0x20

// Low 4 bits of the state in the 06 reply; the high 4 bits are the number of connected phones
#define CASE_STATE_IDLE         0
#define CASE_STATE_PAIRING      1
#define CASE_STATE_CONNECTED    2
#define CASE_STATE_RECONNECTING 3

#define CASE_LEN_MIN            2       // CMD + cs
#define CASE_LEN_MAX            13      // the longest request is 12 bytes, a frame fits in 16
#define CASE_FRAME_MAX          (3 + CASE_LEN_MAX)
#define CASE_REPLY_MAX          18      // 03
#define CASE_RX_TIMEOUT_MS      100     // a longer gap inside a frame drops the first part

typedef enum {
    CASE_ACT_NONE = 0,
    CASE_ACT_OPEN_BOX,
    CASE_ACT_CLOSE_BOX,
    CASE_ACT_PAIRING,
    CASE_ACT_RESTART,
    CASE_ACT_POWER_OFF,
    CASE_ACT_FACTORY_RESET,
    CASE_ACT_DUT,
    CASE_ACT_SINGLE,
    CASE_ACT_SHIP_MODE,
} case_action_t;

typedef struct {
    bool right;                         // side of this earbud
    uint8_t (*battery)(void);           // 0..100
    void (*local_addr)(uint8_t addr[6]);
    void (*peer_addr)(uint8_t addr[6]);
    uint8_t (*state)(void);             // state byte of the 06 reply
    uint8_t (*role)(void);              // 0 master, 1 slave, FF unknown (TWS not connected)
    bool (*busy)(void);                 // OTA, or an action is waiting: only 02, 06 and reading addresses are accepted
    void (*save_peer)(const uint8_t addr[6]);
    void (*send)(const uint8_t *data, uint8_t len);
    void (*action)(case_action_t act);  // called after send()
} case_ops_t;

void case_proto_init(const case_ops_t *ops);
// Calls on_frame for every complete frame with a good checksum, 5 to CASE_FRAME_MAX bytes
typedef void (*case_frame_cb_t)(const uint8_t *frame, uint8_t len);
void case_proto_feed(uint32_t now_ms, const uint8_t *data, uint32_t len, case_frame_cb_t on_frame);
void case_proto_handle(const uint8_t *frame);
bool case_addr_is_valid(const uint8_t addr[6]);     // not all 00, not all FF

#ifdef __cplusplus
}
#endif

#endif
