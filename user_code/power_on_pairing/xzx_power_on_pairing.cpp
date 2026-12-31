#include <string.h>
#include "cmsis_os2.h"
#include "hal_trace.h"
#include "apps.h"
#include "app_battery.h"
#include "app_factory.h"
#include "besbt.h"
#include "bes_me_api.h"
#include "bts_core_if.h"
#include "bts_tws_api.h"
#include "nvrecord_extension.h"
#include "nvrecord_bt.h"
#include "ota_control.h"
#include "app_ibrt_customif_cmd.h"
#include "xzx_power_on_pairing_core.h"
#include "xzx_power_on_pairing.h"

#define POWER_ON_PAIRING_POWER_OFF_DELAY_MS  500     // time for the power off message to reach the peer
#define POWER_ON_PAIRING_PHONE_NUM           4

// A phone that was really connected (encrypted)
typedef struct
{
    bt_bdaddr_t addr;
    bool used;
    bool slave;     // link owned by the TWS master, this earphone only follows it
} power_on_pairing_phone_t;

typedef struct
{
    uint8_t  msg;
    uint32_t remain_ms;
} __attribute__((packed)) power_on_pairing_pkt_t;

// Everything runs in the BT thread, hooks and timers only post an event
enum
{
    POWER_ON_PAIRING_EVT_BOX,
    POWER_ON_PAIRING_EVT_TWS,
    POWER_ON_PAIRING_EVT_PHONE,
    POWER_ON_PAIRING_EVT_PHONE_DISCONNECTED,    // param: HCI reason
    POWER_ON_PAIRING_EVT_MSG,        // param: power_on_pairing_msg_t in the low 4 bits, remaining ms above
    POWER_ON_PAIRING_EVT_TICK,
};

static osTimerId_t g_tick_timer;
static osTimerId_t g_power_off_timer;
static power_on_pairing_phone_t g_phones[POWER_ON_PAIRING_PHONE_NUM];

// in: also read the page state of the recorded phones, may be NULL
static bool power_on_pairing_has_mobile_record(power_on_pairing_in_t *in)
{
    static const uint8_t no_key[16] = {0};
    nvrec_btdevicerecord *list = NULL;
    int num = nv_record_get_paired_dev_list(&list);
    bool found = false;

    for (int i = 0; i < num; i++)
    {
        const btif_device_record_t *rec = &list[i].record;

        // Same rule as bta_tws_box_event_entry(BTA_TWS_OPEN)
        if (!bts_tws_if_is_tws_addr(rec->bdAddr.address) && memcmp(rec->linkKey, no_key, sizeof(no_key)))
        {
            bt_bdaddr_t addr = rec->bdAddr;
            bool paging = false;
            bool pending = false;

            found = true;
            if (in == NULL)
            {
                break;
            }
            bta_tws_get_page_status(&addr, &paging, &pending);
            in->paging |= paging;
            in->page_pending |= pending;
        }
    }
    return found;
}

static void power_on_pairing_read_state(power_on_pairing_in_t *in)
{
    bta_tws_sync_state_t tws = bta_tws_get_sync_state();
    bt_ui_role_t role = bta_tws_get_ui_role();

    memset(in, 0, sizeof(*in));
    in->now_ms = osKernelGetTickCount();     // 1 ms tick, wraps at 32 bits
    in->tws = tws == BTA_TWS_SYNCED ? POWER_ON_PAIRING_TWS_SYNCED :
              tws == BTA_TWS_SYNCING ? POWER_ON_PAIRING_TWS_SYNCING : POWER_ON_PAIRING_TWS_DISCONNECTED;
    in->master = role == BT_IBRT_MASTER;
    in->slave = role == BT_IBRT_SLAVE;
    in->charging = app_battery_is_charging();
    in->has_record = power_on_pairing_has_mobile_record(in);
    in->pairing_on = bta_tws_is_pairing_mode_enabled();
    in->blocked = app_factorymode_get() || bta_tws_is_freeman_mode_enabled() || app_is_power_off_in_progress();
    in->ota = ota_is_in_progress();
    in->links = bes_bt_me_count_link(BT_COUNT_MOBILE_LINK);
    for (int i = 0; i < POWER_ON_PAIRING_PHONE_NUM; i++)
    {
        in->phones += g_phones[i].used && !g_phones[i].slave;
    }
}

static void power_on_pairing_event_handler(uint32_t evt, uint32_t param)
{
    power_on_pairing_in_t in;

    power_on_pairing_read_state(&in);
    switch (evt)
    {
        case POWER_ON_PAIRING_EVT_BOX:
            power_on_pairing_on_box(&in, param);
            break;
        case POWER_ON_PAIRING_EVT_TWS:
            power_on_pairing_on_tws(&in);
            break;
        case POWER_ON_PAIRING_EVT_PHONE:
            power_on_pairing_on_phone_connected(&in);
            break;
        case POWER_ON_PAIRING_EVT_PHONE_DISCONNECTED:
            power_on_pairing_on_phone_disconnected(&in, param);
            break;
        case POWER_ON_PAIRING_EVT_MSG:
            power_on_pairing_on_msg(&in, (power_on_pairing_msg_t)(param & 0x0F), param >> 4);
            break;
        case POWER_ON_PAIRING_EVT_TICK:
            power_on_pairing_on_tick(&in);
            break;
        default:
            break;
    }
}

static void power_on_pairing_post_event(uint32_t evt, uint32_t param)
{
    app_bt_start_custom_function_in_bt_thread(evt, param, (uint32_t)(uintptr_t)power_on_pairing_event_handler);
}

static void power_on_pairing_tick_timer_handler(void *arg)
{
    power_on_pairing_post_event(POWER_ON_PAIRING_EVT_TICK, 0);
}

static void power_on_pairing_power_off_timer_handler(void *arg)
{
    app_shutdown();
}

static void power_on_pairing_set_pairing_callback(bool on)
{
    bta_tws_enable_pairing_mode(on);
}

static void power_on_pairing_set_page_callback(bool on)
{
    if (on)
    {
        bta_tws_connect_all_bt_devices(POWER_ON_PAIRING_PAGE_COUNT);
    }
    else
    {
        bta_tws_clear_all_device_page();
    }
}

static void power_on_pairing_send_callback(power_on_pairing_msg_t msg, uint32_t remain_ms)
{
    power_on_pairing_pkt_t pkt = {(uint8_t)msg, remain_ms};

    TRACE(0, "[XZX_PWRON_PAIR] tx msg=%d remain=%dms", msg, remain_ms);
    tws_ctrl_send_cmd(APP_IBRT_CUSTOM_CMD_XZX_POWER_ON_PAIRING, (uint8_t *)&pkt, sizeof(pkt));
}

static void power_on_pairing_set_tick_callback(bool on)
{
    if (on)
    {
        osTimerStart(g_tick_timer, POWER_ON_PAIRING_TICK_MS);
    }
    else
    {
        osTimerStop(g_tick_timer);
    }
}

static void power_on_pairing_power_off_callback(bool peer_too)
{
    if (peer_too)
    {
        osTimerStart(g_power_off_timer, POWER_ON_PAIRING_POWER_OFF_DELAY_MS);
    }
    else
    {
        app_shutdown();
    }
}

static void power_on_pairing_log_callback(const char *what, uint32_t remain_ms)
{
    TRACE(0, "[XZX_PWRON_PAIR] %s, remain=%dms tws=%d role=%d record=%d", what, remain_ms,
          bta_tws_get_sync_state(), bta_tws_get_ui_role(), power_on_pairing_has_mobile_record(NULL));
}

void xzx_power_on_pairing_init(void)
{
    static const power_on_pairing_ops_t ops =
    {
        .set_pairing = power_on_pairing_set_pairing_callback,
        .set_page = power_on_pairing_set_page_callback,
        .send = power_on_pairing_send_callback,
        .set_tick = power_on_pairing_set_tick_callback,
        .power_off = power_on_pairing_power_off_callback,
        .log = power_on_pairing_log_callback,
    };

    g_tick_timer = osTimerNew(power_on_pairing_tick_timer_handler, osTimerPeriodic, NULL, NULL);
    g_power_off_timer = osTimerNew(power_on_pairing_power_off_timer_handler, osTimerOnce, NULL, NULL);
    ASSERT(g_tick_timer && g_power_off_timer, "[XZX_PWRON_PAIR] no timer");
    power_on_pairing_init(&ops, XZX_POWER_ON_PAIRING_SEC * 1000, XZX_POWER_ON_RECONNECT_SEC * 1000);
}

void xzx_power_on_pairing_box_changed(bta_tws_box_state_t box_state)
{
    power_on_pairing_post_event(POWER_ON_PAIRING_EVT_BOX, box_state >= BTA_TWS_IN_BOX_OPEN);
}

void xzx_power_on_pairing_tws_changed(void)
{
    power_on_pairing_post_event(POWER_ON_PAIRING_EVT_TWS, 0);
}

static power_on_pairing_phone_t *power_on_pairing_find_phone(const bt_bdaddr_t *addr, bool add)
{
    power_on_pairing_phone_t *free_phone = NULL;

    for (int i = 0; i < POWER_ON_PAIRING_PHONE_NUM; i++)
    {
        if (!g_phones[i].used)
        {
            free_phone = &g_phones[i];
        }
        else if (!memcmp(&g_phones[i].addr, addr, sizeof(*addr)))
        {
            return &g_phones[i];
        }
    }
    if (!add)
    {
        return NULL;
    }
    if (free_phone == NULL)
    {
        free_phone = &g_phones[0];
    }
    free_phone->addr = *addr;
    return free_phone;
}

void xzx_power_on_pairing_phone_link_changed(const bt_bdaddr_t *addr, bta_tws_bt_link_event_t event,
                                             bt_ibrt_role_t role, uint8_t reason)
{
    power_on_pairing_phone_t *phone;

    if (bta_tws_is_tws_addr(addr))
    {
        return;
    }
    switch (event)
    {
        case BTA_TWS_BT_ENCRYPTED_EVENT:
        case BTA_TWS_IBRT_CONNECTED_EVENT:
        case BTA_TWS_IBRT_ROLE_CHANGED_EVENT:
            phone = power_on_pairing_find_phone(addr, true);
            phone->slave = role == BT_IBRT_SLAVE;
            phone->used = true;
            if (event == BTA_TWS_BT_ENCRYPTED_EVENT)
            {
                power_on_pairing_post_event(POWER_ON_PAIRING_EVT_PHONE, 0);
            }
            break;
        case BTA_TWS_BT_CONNECTED_EVENT:        // new link, not encrypted yet
        case BTA_TWS_BT_DISCONNECTED_EVENT:
            phone = power_on_pairing_find_phone(addr, false);
            if (phone == NULL)
            {
                break;
            }
            phone->used = false;
            if (event == BTA_TWS_BT_DISCONNECTED_EVENT)
            {
                TRACE(0, "[XZX_PWRON_PAIR] phone disconnected, reason=0x%02x slave=%d", reason, phone->slave);
                if (!phone->slave)
                {
                    power_on_pairing_post_event(POWER_ON_PAIRING_EVT_PHONE_DISCONNECTED, reason);
                }
            }
            break;
        default:
            break;
    }
}

void xzx_power_on_pairing_tws_cmd_send(uint8_t *p_buff, uint16_t length)
{
    bts_tws_if_send_cmd_without_rsp(APP_IBRT_CUSTOM_CMD_XZX_POWER_ON_PAIRING, p_buff, length);
}

void xzx_power_on_pairing_tws_cmd_received(uint16_t rsp_seq, uint8_t *p_buff, uint16_t length)
{
    power_on_pairing_pkt_t pkt;

    if (length < sizeof(pkt))
    {
        return;
    }
    memcpy(&pkt, p_buff, sizeof(pkt));
    TRACE(0, "[XZX_PWRON_PAIR] rx msg=%d remain=%dms", pkt.msg, pkt.remain_ms);
    power_on_pairing_post_event(POWER_ON_PAIRING_EVT_MSG, (pkt.remain_ms << 4) | (pkt.msg & 0x0F));
}
