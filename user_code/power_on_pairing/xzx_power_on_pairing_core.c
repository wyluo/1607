#include <string.h>
#include "xzx_power_on_pairing_core.h"

static struct
{
    const power_on_pairing_ops_t *ops;
    uint32_t timeout_ms;
    uint32_t deadline_ms;
    bool box_open;
    bool active;
    bool peer_active;   // the peer takes part in the same countdown
    bool told;          // master and slave agree on the countdown since TWS connected
    uint8_t record_ticks;
    uint8_t no_pairing_ticks;
} g_pairing;

static uint32_t power_on_pairing_get_remain(const power_on_pairing_in_t *in)
{
    int32_t left = (int32_t)(g_pairing.deadline_ms - in->now_ms);

    return left > 0 ? (uint32_t)left : 0;
}

static void power_on_pairing_start(const power_on_pairing_in_t *in, uint32_t remain_ms)
{
    g_pairing.active = true;
    g_pairing.deadline_ms = in->now_ms + remain_ms;
    g_pairing.record_ticks = 0;
    g_pairing.no_pairing_ticks = 0;
    g_pairing.ops->set_tick(true);
}

static void power_on_pairing_stop(void)
{
    g_pairing.active = false;
    g_pairing.ops->set_tick(false);
}

// The countdown is over for both earphones
static void power_on_pairing_cancel_all(const power_on_pairing_in_t *in, const char *why)
{
    g_pairing.ops->log(why, power_on_pairing_get_remain(in));
    power_on_pairing_stop();
    g_pairing.ops->set_pairing(false);
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_CANCEL, 0);
    }
    g_pairing.peer_active = false;
}

// Only this earphone leaves. The pairing mode is shared, so it stays on for a peer that goes on
static void power_on_pairing_cancel_local(const power_on_pairing_in_t *in, const char *why)
{
    g_pairing.ops->log(why, power_on_pairing_get_remain(in));
    power_on_pairing_stop();
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && g_pairing.peer_active)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_LEFT, 0);
    }
    else
    {
        g_pairing.ops->set_pairing(false);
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
    if (g_pairing.active)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_ACTIVE, power_on_pairing_get_remain(in));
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

void power_on_pairing_init(const power_on_pairing_ops_t *ops, uint32_t timeout_ms)
{
    memset(&g_pairing, 0, sizeof(g_pairing));
    g_pairing.ops = ops;
    g_pairing.timeout_ms = timeout_ms;
}

bool power_on_pairing_is_active(void)
{
    return g_pairing.active;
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
        if (g_pairing.active)
        {
            power_on_pairing_cancel_local(in, "cancel: lid closed");
        }
        return;
    }
    if (in->charging || in->blocked || in->has_record || in->links)
    {
        g_pairing.ops->log(in->charging ? "not started: charging" :
                           in->blocked ? "not started: factory/freeman mode" :
                           in->has_record ? "not started: has record" : "not started: phone connected", 0);
        return;
    }
    if (in->tws == POWER_ON_PAIRING_TWS_SYNCED && in->slave)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_OPENED, 0);   // the master decides
        return;
    }
    power_on_pairing_start(in, g_pairing.timeout_ms);
    g_pairing.ops->log("start", g_pairing.timeout_ms);
    g_pairing.ops->set_pairing(true);
    g_pairing.told = false;
    power_on_pairing_tell_slave(in);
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
    if (g_pairing.active)
    {
        power_on_pairing_cancel_all(in, "cancel: phone connected");
    }
    else if (g_pairing.peer_active && in->tws == POWER_ON_PAIRING_TWS_SYNCED)
    {
        g_pairing.ops->send(POWER_ON_PAIRING_MSG_CANCEL, 0);
        g_pairing.peer_active = false;
    }
}

void power_on_pairing_on_msg(const power_on_pairing_in_t *in, power_on_pairing_msg_t msg, uint32_t remain_ms)
{
    switch (msg)
    {
        case POWER_ON_PAIRING_MSG_ACTIVE:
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
                // Judged by the master's record (PRD), also if this earphone has one
                g_pairing.ops->log(in->has_record ? "join master, but has record" : "join master", remain_ms);
                power_on_pairing_start(in, remain_ms);
                g_pairing.peer_active = true;
                g_pairing.ops->send(POWER_ON_PAIRING_MSG_JOINED, 0);
            }
            break;
        case POWER_ON_PAIRING_MSG_JOINED:
            if (g_pairing.active)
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
            if (g_pairing.active)
            {
                g_pairing.ops->log("cancel: by peer", power_on_pairing_get_remain(in));
                power_on_pairing_stop();
                g_pairing.ops->set_pairing(false);
            }
            break;
        case POWER_ON_PAIRING_MSG_LEFT:
            g_pairing.peer_active = false;
            // The master's lid is closed or it is charging: this earphone decides by its own record
            if (in->slave && !g_pairing.active && g_pairing.box_open && !in->charging && !in->blocked &&
                !in->has_record && !in->links)
            {
                power_on_pairing_start(in, g_pairing.timeout_ms);
                g_pairing.ops->log("start, master left", g_pairing.timeout_ms);
                g_pairing.ops->set_pairing(true);
            }
            break;
        case POWER_ON_PAIRING_MSG_OPENED:
            g_pairing.told = false;
            power_on_pairing_tell_slave(in);
            break;
        case POWER_ON_PAIRING_MSG_POWER_OFF:
            if (g_pairing.active)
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

void power_on_pairing_on_tick(const power_on_pairing_in_t *in)
{
    bool expired;

    if (!g_pairing.active)
    {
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
        return;
    }
    expired = power_on_pairing_get_remain(in) == 0;

    // A record can arrive after the start: TWS merges the records after it reports "synced"
    if (in->has_record)
    {
        if (++g_pairing.record_ticks >= POWER_ON_PAIRING_SETTLE_TICKS || (expired && in->links == 0))
        {
            power_on_pairing_cancel_all(in, "cancel: record found");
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
        if (in->links && (int32_t)(in->now_ms - g_pairing.deadline_ms) < POWER_ON_PAIRING_LINK_GRACE_MS)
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
