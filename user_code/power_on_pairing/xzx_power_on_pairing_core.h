// Power on pairing (docs/prd.md "earphone power on"): state machine, no BES dependency.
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
#define POWER_ON_PAIRING_LINK_GRACE_MS   30000   // extra time at the timeout for a phone that is just pairing

typedef enum
{
    POWER_ON_PAIRING_TWS_DISCONNECTED,
    POWER_ON_PAIRING_TWS_SYNCING,
    POWER_ON_PAIRING_TWS_SYNCED,
} power_on_pairing_tws_t;

// Messages between the two earphones
typedef enum
{
    POWER_ON_PAIRING_MSG_ACTIVE = 1,     // master -> slave: countdown running, with the remaining time
    POWER_ON_PAIRING_MSG_JOINED,         // slave -> master: countdown taken over
    POWER_ON_PAIRING_MSG_CANCEL,         // the countdown is over on both earphones, do not power off
    POWER_ON_PAIRING_MSG_LEFT,           // the sender (lid closed / charging) no longer takes part
    POWER_ON_PAIRING_MSG_POWER_OFF,      // timeout, power off together
    POWER_ON_PAIRING_MSG_OPENED,         // slave -> master: lid opened while TWS is connected, tell the state again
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
    bool blocked;      // factory / freeman mode: never start
    bool ota;          // OTA in progress: do not power off
    uint8_t links;        // connected mobiles/PCs
} power_on_pairing_in_t;

typedef struct
{
    void (*set_pairing)(bool on);
    void (*send)(power_on_pairing_msg_t msg, uint32_t remain_ms);
    void (*set_tick)(bool on);
    void (*power_off)(bool peer_too);
    void (*log)(const char *what, uint32_t remain_ms);
} power_on_pairing_ops_t;

void power_on_pairing_init(const power_on_pairing_ops_t *ops, uint32_t timeout_ms);
void power_on_pairing_on_box(const power_on_pairing_in_t *in, bool open);
void power_on_pairing_on_tws(const power_on_pairing_in_t *in);            // TWS state or role changed
void power_on_pairing_on_phone_connected(const power_on_pairing_in_t *in);
void power_on_pairing_on_msg(const power_on_pairing_in_t *in, power_on_pairing_msg_t msg, uint32_t remain_ms);
void power_on_pairing_on_tick(const power_on_pairing_in_t *in);
bool power_on_pairing_is_active(void);

#ifdef __cplusplus
}
#endif

#endif
