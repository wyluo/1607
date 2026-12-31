// Power on reconnect and pairing (docs/bt_prd.md "earphone power on"): state machine, no BES dependency.
// No record: pairing, then power off. With a record: reconnect, pairing, then power off.
// The last phone disconnects by itself: pairing, then power off ("Disconnect mobile enter pairing").
// All functions must be called from one thread.
#ifndef __XZX_POWER_ON_PAIRING_CORE_H__
#define __XZX_POWER_ON_PAIRING_CORE_H__

#include <stdbool.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define POWER_ON_PAIRING_TICK_MS         1000
#define POWER_ON_PAIRING_SETTLE_TICKS    3       // a record / pairing mode change must last this long to count
#define POWER_ON_PAIRING_LINK_GRACE_MS   30000   // extra time at the timeout for a phone that is just connecting
#define POWER_ON_PAIRING_WAIT_PAGE_MS    10000   // BES pages TWS first: the reconnect time starts after this at the latest
#define POWER_ON_PAIRING_REASON_LINK_LOSS 0x08   // HCI connection timeout: out of range, battery empty, ...
#define POWER_ON_PAIRING_REASON_LOCAL    0x16    // disconnected by this earphone, e.g. lid closed
#define POWER_ON_PAIRING_REOPEN_MS       10000   // lid opened again: a disconnect of the lid close can still arrive for this time
#define POWER_ON_PAIRING_PAGE_COUNT      3       // pages per phone, same as IBRT_UI_OPEN_RECONNECT_MOBILE_MAX_TIMES

typedef enum
{
    POWER_ON_PAIRING_TWS_DISCONNECTED,
    POWER_ON_PAIRING_TWS_SYNCING,
    POWER_ON_PAIRING_TWS_SYNCED,
} power_on_pairing_tws_t;

// Messages between the two earphones
typedef enum
{
    POWER_ON_PAIRING_MSG_ACTIVE = 1,     // master -> slave: pairing without a record, with the remaining time
    POWER_ON_PAIRING_MSG_JOINED,         // slave -> master: countdown taken over
    POWER_ON_PAIRING_MSG_CANCEL,         // the countdown is over on both earphones, do not power off
    POWER_ON_PAIRING_MSG_LEFT,           // the sender (lid closed / charging) no longer takes part
    POWER_ON_PAIRING_MSG_POWER_OFF,      // timeout, power off together
    POWER_ON_PAIRING_MSG_OPENED,         // slave -> master: lid opened while TWS is connected, tell the state again
    POWER_ON_PAIRING_MSG_RECONNECT,      // master -> slave: reconnect running, with the remaining time
    POWER_ON_PAIRING_MSG_PAIRING,        // master -> slave: pairing after the reconnect or a disconnect, with the remaining time
    POWER_ON_PAIRING_MSG_DISCONNECTED,   // master (lid closed / charging) -> slave: the last phone disconnected, decide alone
} power_on_pairing_msg_t;

// State of this earphone, read again before every call
typedef struct
{
    uint32_t now_ms;
    power_on_pairing_tws_t tws;
    bool master;
    bool slave;
    bool charging;
    bool has_record;   // at least one mobile/PC pairing record
    bool pairing_on;
    bool paging;       // this earphone is paging a phone right now
    bool page_pending; // this earphone still has phones to page
    bool blocked;      // factory / freeman mode: never start
    bool ota;          // OTA in progress: do not power off
    uint8_t links;     // mobile/PC links, also not encrypted yet
    uint8_t phones;    // links of this earphone that were encrypted, i.e. really connected
} power_on_pairing_in_t;

typedef struct
{
    void (*set_pairing)(bool on);
    void (*set_page)(bool on);           // page all recorded phones / stop paging phones, TWS is not touched
    void (*send)(power_on_pairing_msg_t msg, uint32_t remain_ms);
    void (*set_tick)(bool on);
    void (*power_off)(bool peer_too);
    void (*log)(const char *what, uint32_t remain_ms);
} power_on_pairing_ops_t;

void power_on_pairing_init(const power_on_pairing_ops_t *ops, uint32_t pairing_ms, uint32_t reconnect_ms);
void power_on_pairing_on_box(const power_on_pairing_in_t *in, bool open);
void power_on_pairing_on_tws(const power_on_pairing_in_t *in);            // TWS state or role changed
void power_on_pairing_on_phone_connected(const power_on_pairing_in_t *in);
// A phone that was really connected is gone. Not for links that this earphone only follows as TWS slave
void power_on_pairing_on_phone_disconnected(const power_on_pairing_in_t *in, uint8_t reason);
void power_on_pairing_on_msg(const power_on_pairing_in_t *in, power_on_pairing_msg_t msg, uint32_t remain_ms);
void power_on_pairing_on_tick(const power_on_pairing_in_t *in);
bool power_on_pairing_is_active(void);

#ifdef __cplusplus
}
#endif

#endif
