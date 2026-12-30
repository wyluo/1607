// Two simulated earphones: the core has one static state, so it is swapped per earphone.
#include <stdio.h>
#include <stdlib.h>
#include "../xzx_power_on_pairing_core.c"

#define MIN5 300000u
#define CHECK(c) do { if (!(c)) { printf("FAIL %s:%d %s\n", name, __LINE__, #c); exit(1); } } while (0)

typedef struct
{
    power_on_pairing_in_t in;
    bool     tick, off, pairing_req;
    struct { power_on_pairing_msg_t msg; uint32_t ms; } q[16];
    int      qn;
} ear_t;

static ear_t ear[2];
static unsigned char ctx[2][sizeof(g_pairing)];
static int cur;
static const char *name;

static void set_pairing(bool on)
{
    ear[cur].in.pairing_on = on;
    ear[cur].pairing_req = on;
    if (ear[cur].in.tws == POWER_ON_PAIRING_TWS_SYNCED)
    {
        ear[!cur].in.pairing_on = on;   // shared by the TWS UI
    }
}
static void send_msg(power_on_pairing_msg_t m, uint32_t ms)
{
    ear_t *p = &ear[!cur];
    if (ear[cur].in.tws == POWER_ON_PAIRING_TWS_SYNCED) { p->q[p->qn].msg = m; p->q[p->qn++].ms = ms; }
}
static void set_tick(bool on) { ear[cur].tick = on; }
static void power_off(bool both) { (void)both; ear[cur].off = true; }
static void log_(const char *w, uint32_t ms) { (void)w; (void)ms; }
static const power_on_pairing_ops_t ops = {set_pairing, send_msg, set_tick, power_off, log_};

static void sel(int i) { memcpy(ctx[cur], &g_pairing, sizeof(g_pairing)); cur = i; memcpy(&g_pairing, ctx[i], sizeof(g_pairing)); }
static void pump(void)
{
    while (ear[0].qn || ear[1].qn)
    {
        for (int i = 0; i < 2; i++)
        {
            if (!ear[i].qn) continue;
            power_on_pairing_msg_t m = ear[i].q[0].msg; uint32_t ms = ear[i].q[0].ms;
            memmove(&ear[i].q[0], &ear[i].q[1], sizeof(ear[i].q[0]) * --ear[i].qn);
            sel(i); power_on_pairing_on_msg(&ear[i].in, m, ms);
        }
    }
}
static void reset(const char *n, uint32_t t0)
{
    name = n;
    memset(ear, 0, sizeof(ear));
    for (int i = 0; i < 2; i++) { sel(i); ear[i].in.now_ms = t0; power_on_pairing_init(&ops, MIN5); }
}
static void box(int i, bool open) { sel(i); power_on_pairing_on_box(&ear[i].in, open); pump(); }
static void phone(int i) { sel(i); ear[i].in.links = 1; power_on_pairing_on_phone_connected(&ear[i].in); pump(); }
static void run(uint32_t s)
{
    while (s--)
    {
        for (int i = 0; i < 2; i++) ear[i].in.now_ms += 1000;
        for (int i = 0; i < 2; i++) if (ear[i].tick && !ear[i].off) { sel(i); power_on_pairing_on_tick(&ear[i].in); pump(); }
    }
}
static void tws(bool on)    // ear 0 = master
{
    bool pairing = ear[0].in.pairing_on || ear[1].in.pairing_on;
    for (int i = 0; i < 2; i++)
    {
        ear[i].in.tws = on ? POWER_ON_PAIRING_TWS_SYNCED : POWER_ON_PAIRING_TWS_DISCONNECTED;
        ear[i].in.master = on && i == 0; ear[i].in.slave = on && i == 1;
        if (on) ear[i].in.pairing_on = pairing;
    }
    for (int i = 1; i >= 0; i--) { sel(i); power_on_pairing_on_tws(&ear[i].in); pump(); }
}
static bool act(int i) { sel(i); return power_on_pairing_is_active(); }

int main(void)
{
    reset("single timeout", 0xFFFFFFFF - 100000);   // also across the tick wrap
    box(0, true); CHECK(ear[0].in.pairing_on);
    run(299); CHECK(!ear[0].off); run(1); CHECK(ear[0].off);

    reset("has record", 0);
    ear[0].in.has_record = true; box(0, true); CHECK(!act(0) && !ear[0].in.pairing_on);
    reset("charging", 0);
    ear[0].in.charging = true; box(0, true); CHECK(!act(0));
    reset("factory", 0);
    ear[0].in.blocked = true; box(0, true); CHECK(!act(0));

    reset("phone connects", 0);
    box(0, true); run(100); phone(0); CHECK(!act(0) && !ear[0].in.pairing_on);
    run(400); CHECK(!ear[0].off);

    reset("lid closed", 0);
    box(0, true); run(100); box(0, false); CHECK(!act(0) && !ear[0].in.pairing_on);
    run(400); CHECK(!ear[0].off);
    box(0, true); CHECK(act(0)); run(299); CHECK(!ear[0].off); run(1); CHECK(ear[0].off);

    reset("charging starts", 0);
    box(0, true); run(10); ear[0].in.charging = true; run(1); CHECK(!act(0));

    reset("both, master time counts", 0);
    box(0, true); run(60); box(1, true); run(10); tws(true);
    CHECK(act(0) && act(1)); run(229); CHECK(!ear[0].off && !ear[1].off);
    run(1); CHECK(ear[0].off && ear[1].off);

    reset("slave older, waits for the master", 0);
    box(1, true); run(200); box(0, true); run(5); tws(true);
    run(200); CHECK(!ear[0].off && !ear[1].off); run(95); CHECK(ear[0].off && ear[1].off);

    reset("tws drops", 0);
    box(0, true); box(1, true); run(5); tws(true); run(95); tws(false);
    run(199); CHECK(!ear[0].off && !ear[1].off); run(1); CHECK(ear[0].off && ear[1].off);

    reset("phone on master stops both", 0);
    box(0, true); box(1, true); run(5); tws(true); run(5); phone(0);
    CHECK(!act(0) && !act(1) && !ear[1].in.pairing_on); run(400); CHECK(!ear[0].off && !ear[1].off);

    reset("master has record, slave stops", 0);
    ear[0].in.has_record = true; box(1, true); run(5); box(0, true); tws(true);
    CHECK(!act(0) && !act(1) && !ear[0].in.pairing_on);

    reset("record merged after synced", 0);
    ear[1].in.has_record = true; box(0, true); run(5); box(1, true); tws(true);
    CHECK(act(0)); ear[0].in.has_record = true; run(3);
    CHECK(!act(0) && !act(1) && !ear[0].in.pairing_on);

    reset("record not merged: judged by the master", 0);
    ear[1].in.has_record = true; box(0, true); box(1, true); tws(true);
    run(299); CHECK(!ear[0].off); run(1); CHECK(ear[0].off && ear[1].off);

    reset("master lid closed, slave goes on", 0);
    box(0, true); box(1, true); run(5); tws(true); run(5); box(0, false);
    CHECK(!act(0) && act(1) && ear[1].in.pairing_on); run(290); CHECK(!ear[0].off && ear[1].off);

    reset("slave opens, master lid closed", 0);
    box(1, true); tws(true); CHECK(act(1)); run(300); CHECK(ear[1].off && !ear[0].off);

    reset("slave lid closed, not powered off", 0);
    box(0, true); box(1, true); tws(true); run(5); box(1, false);
    run(295); CHECK(ear[0].off && !ear[1].off);

    reset("pairing mode comes back", 0);
    box(0, true); run(5); ear[0].in.pairing_on = false; run(3); CHECK(ear[0].in.pairing_on);

    reset("phone just pairing at the timeout", 0);
    box(0, true); run(299); ear[0].in.links = 1; run(5); CHECK(!ear[0].off); phone(0);
    run(60); CHECK(!ear[0].off);

    reset("ota holds the power off", 0);
    box(0, true); ear[0].in.ota = true; run(400); CHECK(!ear[0].off);
    ear[0].in.ota = false; run(1); CHECK(ear[0].off);

    reset("slave lid closed and opened again: joins again", 0);
    box(0, true); box(1, true); tws(true); run(5); box(1, false); CHECK(!act(1));
    run(5); box(1, true); CHECK(act(0) && act(1));
    run(289); CHECK(!ear[0].off && !ear[1].off); run(1); CHECK(ear[0].off && ear[1].off);

    reset("slave opens after the master was cancelled: does not start", 0);
    ear[0].in.has_record = true; box(0, true); tws(true); box(1, true);
    run(400); CHECK(!act(1) && !ear[1].off && !ear[1].in.pairing_on);

    reset("slave opens, master lid closed, TWS connected", 0);
    tws(true); box(1, true); CHECK(act(1) && !act(0));
    run(300); CHECK(ear[1].off && !ear[0].off);

    reset("same, but the slave has a record", 0);
    ear[1].in.has_record = true; tws(true); box(1, true); CHECK(!act(1));

    printf("all passed\n");
    return 0;
}
