/**
 * @file iap2_tws_sync_manager.c
 * @brief Implementation of the IAP2 TWS synchronization manager.
 *
 * This module centralizes all TWS sync scheduling logic for IAP2 features.
 * It replaces the per-feature inline TWS sync implementations with a
 * unified, array-driven approach that eliminates code duplication.
 */

#include "iap2_tws_sync_manager.h"
#include "iap2_service_if.h"
#include "bts_bt_if.h"
#include "bts_tws_api.h"
#include "bts_tws_ctrl_thread.h"
#include "bts_ibrt_tws_switch.h"
#include "me_api.h"
#include "hal_timer.h"
#include "bthost_logger.h"

/* ------------------------------------------------------------------ */
/*  Runtime configuration (via iap2_service_config_t)                */
/* ------------------------------------------------------------------ */

/**
 * Fallback default when config value is 0 or not yet initialized.
 * Not a compile-time constant anymore — the real value comes from
 * iap2_service_get_config()->tws_sync_min_interval_ms.
 */
#define IAP2_TWS_SYNC_MIN_INTERVAL_DEFAULT_MS    1000

/** Read the current minimum interval from service config */
static uint32_t iap2_tws_sync_get_min_interval_ms(void)
{
    iap2_service_config_t* cfg = iap2_service_get_config();
    uint32_t val = cfg->tws_sync_min_interval_ms;
    return (val > 0) ? val : IAP2_TWS_SYNC_MIN_INTERVAL_DEFAULT_MS;
}

/* ------------------------------------------------------------------ */
/*  Per-device sync context                                           */
/* ------------------------------------------------------------------ */

typedef struct {
    bt_bdaddr_t addr;                  /**< Device address */
    bool        first_sync_completed;  /**< True after the first sync post link-open */
    uint32_t    last_sync_tick_ms;     /**< Timestamp of the last successful sync */
} iap2_tws_sync_dev_ctx_t;

/** Per-device sync context array, indexed by device_id */
static iap2_tws_sync_dev_ctx_t s_tws_sync_ctx[BT_DEVICE_NUM];

/** Per-device one-shot timer IDs, indexed by device_id */
static osTimerId s_tws_sync_timer[BT_DEVICE_NUM];

/* ------------------------------------------------------------------ */
/*  Internal helpers (forward declarations)                           */
/* ------------------------------------------------------------------ */

static void iap2_tws_sync_do_send(const bt_bdaddr_t* addr, uint8_t device_id);

/* ------------------------------------------------------------------ */
/*  CMSIS-RTOS timer definitions (per-device, via macro)              */
/* ------------------------------------------------------------------ */

/**
 * CMSIS-RTOS osTimerDef requires a unique callback name for each instance.
 * This macro generates a static callback + osTimerDef for a given device id.
 */
#define IAP2_TWS_SYNC_TIMER_IMPL(id)                                      \
    static void iap2_tws_sync_timer_cb_##id(void const *param);           \
    osTimerDef(IAP2_TWS_SYNC_TIMER_##id, iap2_tws_sync_timer_cb_##id);   \
    static void iap2_tws_sync_timer_cb_##id(void const *param)            \
    {                                                                      \
        iap2_tws_sync_do_send(&s_tws_sync_ctx[id].addr, id);             \
        s_tws_sync_ctx[id].last_sync_tick_ms = TICKS_TO_MS(hal_sys_timer_get()); \
    }

IAP2_TWS_SYNC_TIMER_IMPL(0)
#if BT_DEVICE_NUM > 1
IAP2_TWS_SYNC_TIMER_IMPL(1)
#endif
#if BT_DEVICE_NUM > 2
IAP2_TWS_SYNC_TIMER_IMPL(2)
#endif

/* ------------------------------------------------------------------ */
/*  Internal helpers                                                  */
/* ------------------------------------------------------------------ */

/** Check whether TWS link is allowed for sync (connected + not role-switching) */
static bool iap2_tws_sync_is_link_allowed(const bt_bdaddr_t* addr)
{
    return bts_tws_if_is_besaud_connnected()
        && bts_bt_if_is_dev_link_connected((bt_bdaddr_t*)addr) == true;
}

/** Check whether the device is currently performing a TWS role switch */
static bool iap2_tws_sync_is_role_switching(const bt_bdaddr_t* addr)
{
    return bts_ibrt_conn_is_tws_role_switching((bt_bdaddr_t*)addr);
}

/** Actually send the TWS sync command for the given device */
static void iap2_tws_sync_do_send(const bt_bdaddr_t* addr, uint8_t device_id)
{
    if (iap2_tws_sync_is_link_allowed(addr) && !iap2_tws_sync_is_role_switching(addr))
    {
        LOG_I("[IAP2]TWS_SYNC sync to slave(d%x)", device_id);
        bts_tws_ctrl_send_cmd(APP_TWS_CMD_SYNC_IAP2_INFO,
                              (uint8_t*)(addr), sizeof(bt_bdaddr_t));
    }
}

/** Validate device_id; log and return false if invalid */
static bool iap2_tws_sync_check_device_id(uint8_t device_id)
{
    if (device_id >= BT_DEVICE_NUM)
    {
        LOG_I("[IAP2]TWS_SYNC_ERROR line %d, device_id(d%x) is invalid",
              __LINE__, device_id);
        return false;
    }
    return true;
}

/** Stop the delayed-sync timer for the given device_id if it is running */
static void iap2_tws_sync_timer_stop_by_id(uint8_t device_id)
{
    if (!iap2_tws_sync_check_device_id(device_id))
    {
        return;
    }

    osTimerId timer = s_tws_sync_timer[device_id];
    if (timer != NULL && osTimerIsRunning(timer))
    {
        osTimerStop(timer);
        LOG_I("[IAP2]TWS_SYNC stop sync to slave(timer%d)", device_id);
    }
}

/** Start the delayed-sync timer for the given device_id */
static void iap2_tws_sync_timer_start_by_id(uint8_t device_id)
{
    if (!iap2_tws_sync_check_device_id(device_id))
    {
        return;
    }

    osTimerId timer = s_tws_sync_timer[device_id];
    if (timer != NULL && !osTimerIsRunning(timer))
    {
        uint32_t timeout_ms = iap2_tws_sync_get_min_interval_ms();
        osTimerStart(timer, timeout_ms);
        LOG_I("[IAP2]TWS_SYNC start sync to slave(timer%d, %dms)", device_id, timeout_ms);
    }
}

/* ------------------------------------------------------------------ */
/*  Public API                                                        */
/* ------------------------------------------------------------------ */

void iap2_tws_sync_manager_init(void)
{
    memset(s_tws_sync_ctx, 0, sizeof(s_tws_sync_ctx));

    /* Create per-device one-shot timers */
    s_tws_sync_timer[0] = osTimerCreate(osTimer(IAP2_TWS_SYNC_TIMER_0), osTimerOnce, NULL);
    if (!s_tws_sync_timer[0])
    {
        LOG_I("[IAP2]TWS_SYNC_INIT sync_timer0 failed");
    }

#if BT_DEVICE_NUM > 1
    s_tws_sync_timer[1] = osTimerCreate(osTimer(IAP2_TWS_SYNC_TIMER_1), osTimerOnce, NULL);
    if (!s_tws_sync_timer[1])
    {
        LOG_I("[IAP2]TWS_SYNC_INIT sync_timer1 failed");
    }
#endif

#if BT_DEVICE_NUM > 2
    s_tws_sync_timer[2] = osTimerCreate(osTimer(IAP2_TWS_SYNC_TIMER_2), osTimerOnce, NULL);
    if (!s_tws_sync_timer[2])
    {
        LOG_I("[IAP2]TWS_SYNC_INIT sync_timer2 failed");
    }
#endif
}

void iap2_tws_sync_on_link_open(const iap2_link_info_t* link_info)
{
    uint8_t device_id = btif_me_get_device_id_from_addr(&link_info->addr.addr);

    if (!iap2_tws_sync_check_device_id(device_id))
    {
        return;
    }

    iap2_tws_sync_dev_ctx_t* ctx = &s_tws_sync_ctx[device_id];
    ctx->addr = link_info->addr.addr;
    ctx->first_sync_completed = false;
    ctx->last_sync_tick_ms = 0;

    LOG_I("[IAP2]TWS_SYNC, d%x sync context has inited", device_id);
}

void iap2_tws_sync_on_link_close(const iap2_link_info_t* link_info)
{
    /* Find the device_id by matching the address stored in context.
     * We cannot use btif_me_get_device_id_from_addr() here because
     * the link may already be torn down at this point. */
    uint8_t device_id = BT_DEVICE_NUM;
    for (uint8_t i = 0; i < BT_DEVICE_NUM; i++)
    {
        if (memcmp(&s_tws_sync_ctx[i].addr, &link_info->addr.addr,
                   sizeof(bt_bdaddr_t)) == 0)
        {
            device_id = i;
            break;
        }
    }

    if (!iap2_tws_sync_check_device_id(device_id))
    {
        return;
    }

    /* Stop any pending delayed-sync timer */
    iap2_tws_sync_timer_stop_by_id(device_id);

    /* Clear the context */
    iap2_tws_sync_dev_ctx_t* ctx = &s_tws_sync_ctx[device_id];
    ctx->first_sync_completed = false;
    ctx->last_sync_tick_ms = 0;
    memset(&ctx->addr, 0, sizeof(bt_bdaddr_t));

    LOG_I("[IAP2]TWS_SYNC, d%x sync context has reset", device_id);
}

void iap2_tws_sync_trigger(iap2_tws_sync_type_t type, const bt_bdaddr_t* addr)
{
    uint8_t device_id = btif_me_get_device_id_from_addr((bt_bdaddr_t*)addr);

    if (!iap2_tws_sync_check_device_id(device_id))
    {
        return;
    }

    iap2_tws_sync_dev_ctx_t* ctx = &s_tws_sync_ctx[device_id];

    /* Always update the address in context */
    ctx->addr = *addr;

    switch (type)
    {
    case IAP2_TWS_SYNC_IDENT_ACCEPTED:
        /* IdentificationAccepted: always perform immediate sync */
        iap2_tws_sync_do_send(addr, device_id);
        ctx->first_sync_completed = true;
        ctx->last_sync_tick_ms = TICKS_TO_MS(hal_sys_timer_get());
        break;

    case IAP2_TWS_SYNC_EA_SESSION_START:
        if (!ctx->first_sync_completed)
        {
            /* First EA session start since link open: immediate sync */
            iap2_tws_sync_do_send(addr, device_id);
            ctx->first_sync_completed = true;
            ctx->last_sync_tick_ms = TICKS_TO_MS(hal_sys_timer_get());
        }
        else
        {
            /* Subsequent EA session starts: enforce minimum interval */
            uint32_t now_ms = TICKS_TO_MS(hal_sys_timer_get());
            uint32_t min_interval_ms = iap2_tws_sync_get_min_interval_ms();
            if (now_ms - ctx->last_sync_tick_ms >= min_interval_ms)
            {
                iap2_tws_sync_do_send(addr, device_id);
                ctx->last_sync_tick_ms = now_ms;
            }
            else
            {
                /* Interval too short: schedule a delayed sync */
                iap2_tws_sync_timer_start_by_id(device_id);
            }
        }
        break;

    default:
        LOG_I("[IAP2]TWS_SYNC_ERROR unknown type %d", type);
        break;
    }
}
