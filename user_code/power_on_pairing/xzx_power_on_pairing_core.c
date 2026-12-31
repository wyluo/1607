#include <string.h>
#include "xzx_power_on_pairing_core.h"

typedef enum
{
    POWER_ON_PAIRING_PHASE_IDLE,
    POWER_ON_PAIRING_PHASE_RECONNECT,
    POWER_ON_PAIRING_PHASE_PAIRING,
} power_on_pairing_phase_t;

static struct
{
    const power_on_pairing_ops_t *ops;
    uint32_t pairing_ms;
    uint32_t reconnect_ms;
    uint32_t deadline_ms;
    uint32_t disconnect_ms;
    uint32_t open_ms;
    power_on_pairing_phase_t phase;
    bool box_open;
    bool wait_page;     // reconnect: no phone paged yet, deadline_ms is the end of the wait
    bool page_asked;    // reconnect: BES had nothing to page, asked once
    bool record_known;  // pairing: a record does not lead to a (new) reconnect
    bool disconnected;  // idle: a phone disconnected by itself, judged with the next tick
    bool closing;       // phones were connected when the lid closed, BES disconnects them
    bool by_lid;        // disconnected: caused by the lid close, not by the phone
    bool peer_active;   // the peer takes part in the same countdown
    bool told;          // master and slave agree on the countdown since TWS connected
    uint8_t record_ticks;
    uint8_t no_pairing_ticks;
    uint8_t no_page_ticks;
} g_pairing;

static uint32_t power_on_pairing_get_remain(const power_on_pairing_in_t *in)
{
    int32_t left = (int32_t)(g_pairing.deadline_ms - in->now_ms);

    if (g_pairing.phase == POWER_ON_PAIRING_PHASE_RECONNECT && g_pairing.wait_page)
    {
        return g_pairing.reconnect_ms;
    }
    return left > 0 ? (uint32_t)left : 0;
}

static void power_on_pairing_start(const power_on_pairing_in_t *in, power_on_pairing_phase_t phase, uint32_t remain_ms)
{
    g_pairing.phase = phase;
    g_pairing.deadline_ms = in->now_ms + remain_ms;
    g_pairing.wait_page = false;
    g_pairing.page_asked = false;
    g_pairing.disconnected = false;
    g_pairing.record_known = in->has_record;
    g_pairing.record_ticks = 0;
    g_pairing.no_pairing_ticks = 0;
    g_pairing.no_page_ticks = 0;
    g_pairing.ops->set_tick(true);
}

static void power_on_pairing_stop(void)
{
    g_pairing.phase = POWER_ON_PAIRING_PHASE_IDLE;
    g_pairing.ops->set_tick(false);
}

// Leave the BES state of the running phase. A connected phone does not stop the paging of the second one
static void power_on_pairing_undo(const power_on_pairing_in_t *in, power_on_pairing_phase_t phase)
{
    if (phase == POWER_ON_PAIRING_PHASE_PAIRING)
    {
        g_pairing.ops->set_pairing(false);
    }
    else if (phase == POWER_ON_PAIRING_PHASE_RECONNECT && in->links == 0)
    {
        g_pairing.ops->set_page(false);
    }
}

// The countdown is over for both earphones
static void power_on_pairing_cancel_all(const power_on_pairing_in_t *in, const char *why)
{
    power_on_pairing_phase_t phase = g_pairing.phase;

    g_pairing.ops->log(why, power_on_pairing_get_remain(in));
    power_on_pairing_stop();
    power_on_pairing_undo(in, phase);
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_CANCEL, 0);
    }
    g_pairing.peer_active = false;
}

// Only this earphone leaves. Pairing mode and paging are shared, so they stay on for a peer that goes on
static void power_on_pairing_cancel_local(const power_on_pairing_in_t *in, const char *why)
{
    power_on_pairing_phase_t phase = g_pairing.phase;

    g_pairing.ops->log(why, power_on_pairing_get_remain(in));
    power_on_pairing_stop();
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && g_pairing.peer_active)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_LEFT, 0);
    }
    else
    {
        power_on_pairing_undo(in, phase);
    }
    g_pairing.peer_active = false;
}

static void power_on_pairing_tell_slave(const power_on_pairing_in_t *in)
{
    if (in->tws != POWER_ON_PAIRING_TWS_SYNCED || !in->master || g_pairing.told)
    {
        return;
    }
    g_pairing.told = true;
    if (g_pairing.phase == POWER_ON_PAIRING_PHASE_RECONNECT)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_RECONNECT, power_on_pairing_get_remain(in));
    }
    else if (g_pairing.phase == POWER_ON_PAIRING_PHASE_PAIRING)
    {
        g_pairing.ops->send(g_pairing.record_known ? POWER_ON_PAIRING_MSG_PAIRING : POWER_ON_PAIRING_MSG_ACTIVE,
                            power_on_pairing_get_remain(in));
    }
    else if (!g_pairing.box_open || in->charging)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_LEFT, 0);     // not judged here, the slave goes on alone
    }
    else
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_CANCEL, 0);
    }
}

// no_reconnect: phones are not paged, also if a record is found later
static void power_on_pairing_enter_pairing(const power_on_pairing_in_t *in, bool no_reconnect, const char *why)
{
    power_on_pairing_start(in, POWER_ON_PAIRING_PHASE_PAIRING, g_pairing.pairing_ms);
    g_pairing.record_known |= no_reconnect;
    g_pairing.ops->log(why, g_pairing.pairing_ms);
    if (g_pairing.record_known)
    {
        g_pairing.ops->set_page(false);
    }
    g_pairing.ops->set_pairing(true);
    g_pairing.told = false;
    power_on_pairing_tell_slave(in);
}

// The reconnect time starts with the first page of a phone, see power_on_pairing_reconnect_tick()
static void power_on_pairing_enter_reconnect(const power_on_pairing_in_t *in, const char *why)
{
    bool was_pairing = g_pairing.phase == POWER_ON_PAIRING_PHASE_PAIRING;

    power_on_pairing_start(in, POWER_ON_PAIRING_PHASE_RECONNECT, POWER_ON_PAIRING_WAIT_PAGE_MS);
    g_pairing.wait_page = true;
    g_pairing.ops->log(why, g_pairing.reconnect_ms);
    if (was_pairing)
    {
        g_pairing.ops->set_pairing(false);
    }
    g_pairing.told = false;
    power_on_pairing_tell_slave(in);
}

static void power_on_pairing_enter_by_record(const power_on_pairing_in_t *in)
{
    if (in->has_record)
    {
        power_on_pairing_enter_reconnect(in, "start reconnect");
    }
    else
    {
        power_on_pairing_enter_pairing(in, false, "start");
    }
}

static void power_on_pairing_join(const power_on_pairing_in_t *in, power_on_pairing_msg_t msg, uint32_t remain_ms)
{
    bool was_pairing = g_pairing.phase == POWER_ON_PAIRING_PHASE_PAIRING;

    if (msg == POWER_ON_PAIRING_MSG_RECONNECT)
    {
        g_pairing.ops->log("join master, reconnect", remain_ms);
        power_on_pairing_start(in, POWER_ON_PAIRING_PHASE_RECONNECT, remain_ms);
        if (was_pairing)
        {
            g_pairing.ops->set_pairing(false);   // TWS merges the pairing mode of both earphones
        }
    }
    else
    {
        // Judged by the master's record (PRD), also if this earphone has one
        g_pairing.ops->log(msg == POWER_ON_PAIRING_MSG_PAIRING ? "join master, pairing, no reconnect" :
                           in->has_record ? "join master, but has record" : "join master", remain_ms);
        power_on_pairing_start(in, POWER_ON_PAIRING_PHASE_PAIRING, remain_ms);
        g_pairing.record_known = in->has_record || msg == POWER_ON_PAIRING_MSG_PAIRING;
    }
    g_pairing.peer_active = true;
    g_pairing.ops->send(POWER_ON_PAIRING_MSG_JOINED, 0);
}

void power_on_pairing_init(const power_on_pairing_ops_t *ops, uint32_t pairing_ms, uint32_t reconnect_ms)
{
    memset(&g_pairing, 0, sizeof(g_pairing));
    g_pairing.ops = ops;
    g_pairing.pairing_ms = pairing_ms;
    g_pairing.reconnect_ms = reconnect_ms;
}

bool power_on_pairing_is_active(void)
{
    return g_pairing.phase != POWER_ON_PAIRING_PHASE_IDLE;
}

void power_on_pairing_on_box(const power_on_pairing_in_t *in, bool open)
{
    if (open == g_pairing.box_open)
    {
        return;
    }
    g_pairing.box_open = open;

    if (!open)
    {
        g_pairing.disconnected = false;
        g_pairing.closing = in->phones != 0;
        if (power_on_pairing_is_active())
        {
            power_on_pairing_cancel_local(in, "cancel: lid closed");
        }
        return;
    }
    g_pairing.open_ms = in->now_ms;
    if (in->charging || in->blocked || in->links)
    {
        g_pairing.ops->log(in->charging ? "not started: charging" :
                           in->blocked ? "not started: factory/freeman mode" : "not started: phone connected", 0);
        return;
    }
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && in->slave)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_OPENED, 0);   // the master decides
        return;
    }
    power_on_pairing_enter_by_record(in);
}

void power_on_pairing_on_tws(const power_on_pairing_in_t *in)
{
    if (in->tws == POWER_ON_PAIRING_TWS_DISCONNECTED)
    {
        // Go on alone with the remaining time, the tick does the rest
        g_pairing.told = false;
        g_pairing.peer_active = false;
        return;
    }
    power_on_pairing_tell_slave(in);
}

void power_on_pairing_on_phone_connected(const power_on_pairing_in_t *in)
{
    g_pairing.disconnected = false;
    g_pairing.closing = false;
    if (power_on_pairing_is_active())
    {
        power_on_pairing_cancel_all(in, "cancel: phone connected");
    }
    else if (g_pairing.peer_active && in->tws == POWER_ON_PAIRING_TWS_SYNCED)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_CANCEL, 0);
        g_pairing.peer_active = false;
    }
}

void power_on_pairing_on_phone_disconnected(const power_on_pairing_in_t *in, uint8_t reason)
{
    if (power_on_pairing_is_active())
    {
        return;
    }
    // The last phone decides. Judged a tick later: then the lid, the charger and the link of the slave are up to date
    g_pairing.disconnected = reason != POWER_ON_PAIRING_REASON_LINK_LOSS;
    g_pairing.disconnect_ms = in->now_ms;
    // The lid can be open again before the phones are gone. A phone that BES kept is not affected later on
    g_pairing.by_lid = g_pairing.closing && reason == POWER_ON_PAIRING_REASON_LOCAL &&
                       (!g_pairing.box_open || in->now_ms - g_pairing.open_ms < POWER_ON_PAIRING_REOPEN_MS);
    g_pairing.ops->set_tick(g_pairing.disconnected);
}

static bool power_on_pairing_can_start(const power_on_pairing_in_t *in)
{
    return g_pairing.box_open && !in->charging && !in->blocked && !in->links;
}

static void power_on_pairing_disconnected_tick(const power_on_pairing_in_t *in)
{
    if (in->links && !in->phones && in->now_ms - g_pairing.disconnect_ms < POWER_ON_PAIRING_LINK_GRACE_MS)
    {
        return;     // another phone is just connecting: wait for the result
    }
    g_pairing.disconnected = false;
    g_pairing.ops->set_tick(false);
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && in->slave)
    {
        return;     // the master decides
    }
    if (power_on_pairing_can_start(in))
    {
        if (g_pairing.by_lid)
        {
            g_pairing.ops->log("lid opened again before the phone was gone", 0);
            power_on_pairing_enter_by_record(in);
            return;
        }
        power_on_pairing_enter_pairing(in, true, "phone disconnected, pairing");
    }
    else if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && !in->links && !in->blocked)
    {
        // LEFT: the slave reconnects if it has a record
        g_pairing.ops->send(g_pairing.by_lid ? POWER_ON_PAIRING_MSG_LEFT : POWER_ON_PAIRING_MSG_DISCONNECTED, 0);
    }
}

void power_on_pairing_on_msg(const power_on_pairing_in_t *in, power_on_pairing_msg_t msg, uint32_t remain_ms)
{
    switch (msg)
    {
        case POWER_ON_PAIRING_MSG_ACTIVE:
        case POWER_ON_PAIRING_MSG_RECONNECT:
        case POWER_ON_PAIRING_MSG_PAIRING:
            g_pairing.told = true;
            if (in->links)
            {
                power_on_pairing_cancel_all(in, "cancel: phone connected");
            }
            else if (!g_pairing.box_open || in->charging)
            {
                g_pairing.ops->send(POWER_ON_PAIRING_MSG_LEFT, 0);
            }
            else
            {
                power_on_pairing_join(in, msg, remain_ms);
            }
            break;
        case POWER_ON_PAIRING_MSG_JOINED:
            if (power_on_pairing_is_active())
            {
                g_pairing.peer_active = true;
            }
            else
            {
                g_pairing.ops->send(POWER_ON_PAIRING_MSG_CANCEL, 0);   // cancelled in the meantime
            }
            break;
        case POWER_ON_PAIRING_MSG_CANCEL:
            g_pairing.told = true;
            g_pairing.peer_active = false;
            if (power_on_pairing_is_active())
            {
                power_on_pairing_phase_t phase = g_pairing.phase;

                g_pairing.ops->log("cancel: by peer", power_on_pairing_get_remain(in));
                power_on_pairing_stop();
                if (phase == POWER_ON_PAIRING_PHASE_PAIRING)
                {
                    g_pairing.ops->set_pairing(false);      // the paging is up to the peer
                }
            }
            break;
        case POWER_ON_PAIRING_MSG_LEFT:
            g_pairing.peer_active = false;
            // The master's lid is closed or it is charging: this earphone decides by its own record
            if (in->slave && !power_on_pairing_is_active() && power_on_pairing_can_start(in))
            {
                power_on_pairing_enter_by_record(in);
            }
            break;
        case POWER_ON_PAIRING_MSG_DISCONNECTED:
            if (in->slave && !power_on_pairing_is_active() && power_on_pairing_can_start(in))
            {
                power_on_pairing_enter_pairing(in, true, "phone disconnected, master not in use, pairing");
            }
            break;
        case POWER_ON_PAIRING_MSG_OPENED:
            g_pairing.told = false;
            power_on_pairing_tell_slave(in);
            break;
        case POWER_ON_PAIRING_MSG_POWER_OFF:
            if (power_on_pairing_is_active())
            {
                g_pairing.ops->log("power off: by peer", 0);
                power_on_pairing_stop();
                g_pairing.ops->power_off(false);
            }
            break;
        default:
            break;
    }
}

// A phone is just connecting at the timeout: wait for the result
static bool power_on_pairing_wait_link(const power_on_pairing_in_t *in)
{
    return in->links && (int32_t)(in->now_ms - g_pairing.deadline_ms) < POWER_ON_PAIRING_LINK_GRACE_MS;
}

static void power_on_pairing_reconnect_tick(const power_on_pairing_in_t *in)
{
    bool expired = (int32_t)(g_pairing.deadline_ms - in->now_ms) <= 0;

    if (!in->has_record && in->links == 0)
    {
        // e.g. TWS dropped and only the peer has a record, or the phone deleted the pairing
        power_on_pairing_enter_pairing(in, false, "no record, pairing");
        return;
    }
    if (g_pairing.wait_page)
    {
        if (in->paging || in->links || expired)
        {
            g_pairing.wait_page = false;
            g_pairing.deadline_ms = in->now_ms + g_pairing.reconnect_ms;
            g_pairing.ops->log(in->paging ? "reconnect time starts" : "reconnect time starts, no page seen",
                               g_pairing.reconnect_ms);
            g_pairing.told = false;
            power_on_pairing_tell_slave(in);
            return;
        }
    }
    else if (expired)
    {
        if (!power_on_pairing_wait_link(in))
        {
            power_on_pairing_enter_pairing(in, true, "reconnect timeout, pairing");
        }
        return;
    }

    // BES pages by itself when the lid opens, but not e.g. when the record came with TWS
    if (in->paging || in->page_pending || in->links)
    {
        g_pairing.no_page_ticks = 0;
    }
    else if (!g_pairing.page_asked && ++g_pairing.no_page_ticks >= POWER_ON_PAIRING_SETTLE_TICKS)
    {
        g_pairing.page_asked = true;
        g_pairing.ops->log("page phones", power_on_pairing_get_remain(in));
        g_pairing.ops->set_page(true);
    }
}

void power_on_pairing_on_tick(const power_on_pairing_in_t *in)
{
    bool expired;

    if (!power_on_pairing_is_active())
    {
        if (g_pairing.disconnected)
        {
            power_on_pairing_disconnected_tick(in);
        }
        else
        {
            g_pairing.ops->set_tick(false);
        }
        return;
    }
    if (in->charging)
    {
        power_on_pairing_cancel_local(in, "cancel: charging");
        return;
    }
    power_on_pairing_tell_slave(in);

    // While both take part, only the master acts
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && in->slave && g_pairing.peer_active)
    {
        g_pairing.record_ticks = 0;
        g_pairing.no_pairing_ticks = 0;
        g_pairing.no_page_ticks = 0;
        return;
    }
    if (g_pairing.phase == POWER_ON_PAIRING_PHASE_RECONNECT)
    {
        power_on_pairing_reconnect_tick(in);
        return;
    }
    expired = power_on_pairing_get_remain(in) == 0;

    // A record can arrive after the start: TWS merges the records after it reports "synced"
    if (in->has_record && !g_pairing.record_known)
    {
        if (++g_pairing.record_ticks >= POWER_ON_PAIRING_SETTLE_TICKS || (expired && in->links == 0))
        {
            if (in->links)
            {
                power_on_pairing_cancel_all(in, "cancel: phone connected");
            }
            else
            {
                power_on_pairing_enter_reconnect(in, "record found, reconnect");
            }
        }
        return;
    }
    g_pairing.record_ticks = 0;

    if (expired)
    {
        if (in->tws == POWER_ON_PAIRING_TWS_SYNCING || in->ota)
        {
            return;
        }
        if (power_on_pairing_wait_link(in))
        {
            return;
        }
        bool peer_too = in->tws == POWER_ON_PAIRING_TWS_SYNCED && g_pairing.peer_active;

        g_pairing.ops->log(peer_too ? "timeout: power off both" : "timeout: power off", 0);
        if (peer_too)
        {
            g_pairing.ops->send(POWER_ON_PAIRING_MSG_POWER_OFF, 0);
        }
        power_on_pairing_stop();
        g_pairing.ops->power_off(peer_too);
        return;
    }

    // BES pages again e.g. when the peer opens its lid. Not while pairing after the reconnect
    if (in->links == 0 && (in->paging || in->page_pending))
    {
        g_pairing.ops->log("stop paging phones", power_on_pairing_get_remain(in));
        g_pairing.ops->set_page(false);
    }

    // BES leaves the pairing mode e.g. when the peer closes its lid
    if (in->pairing_on || in->links)
    {
        g_pairing.no_pairing_ticks = 0;
    }
    else if (++g_pairing.no_pairing_ticks >= POWER_ON_PAIRING_SETTLE_TICKS)
    {
        g_pairing.no_pairing_ticks = 0;
        g_pairing.ops->log("pairing mode on again", power_on_pairing_get_remain(in));
        g_pairing.ops->set_pairing(true);
    }
}
