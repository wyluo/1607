/***************************************************************************
 *
 * Copyright 2015-2022 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "cmsis_os.h"
#include "app_ibrt_conn_evt.h"
#include "app_ui_evt.h"
#include "app_ui_api.h"
#include "app_ui_queues.h"
#include "app_ui_bt_device.h"
#include "app_ui_tws_fsm.h"
#include "bthost_logger.h"
#include "bts_tws_types.h"

/* make xxx APP_UI_MONITOR=1 or #define APP_UI_MONITOR */

#ifdef APP_UI_MONITOR
#include "app_ui_monitor.h"

#ifndef APP_UI_MONITOR_GUARD_TIMEOUT
#define APP_UI_MONITOR_GUARD_TIMEOUT 45000
#endif

/* record buff size(power of 2!) */
#ifndef APP_UI_MONITOR_RECORD_BUF_SIZE
#define APP_UI_MONITOR_RECORD_BUF_SIZE 1024
#endif

/* monitor timer define */
static void app_ui_mnt_timeout_callback(void const *param);
osTimerDef(APP_UI_MONITOR_TIMER, app_ui_mnt_timeout_callback);

/* record mutex define */
osMutexDef(APP_UIMONITOR_MUTEX);

/* monitor record buff */
static uint8_t _monitor_buff[APP_UI_MONITOR_RECORD_BUF_SIZE];

/* record: when who where how what */
typedef struct _record_t{
    /* when */
    uint32_t stamp;
    /* who */
    uint32_t target;
    /* what */
    uint32_t event;
    /* extend data */
    uint32_t extend;
} record_t;

typedef struct _fifo_t
{
    uint8_t *buff;
    uint32_t size;
    uint32_t in;
    uint32_t out;
} fifo_t;


static void fifo_init(fifo_t *fifo, uint8_t *buff, uint32_t len)
{
    fifo->size = len;
    fifo->buff = buff;
    fifo->in = fifo->out = 0;
}

static uint32_t fifo_put(fifo_t *fifo, uint8_t *buff, uint32_t len)
{
    uint32_t l;
    len = MIN(len, fifo->size - fifo->in + fifo->out);

    l = MIN(len, fifo->size - (fifo->in & (fifo->size - 1)));
    memcpy(fifo->buff + (fifo->in & (fifo->size - 1)), buff, l);
    memcpy(fifo->buff, buff + l, len - l);

    fifo->in += len;

    return len;
}

static uint32_t fifo_get(fifo_t *fifo, uint8_t *buff, uint32_t len)
{
    uint32_t l;
    len = MIN(len, fifo->in - fifo->out);

    l = MIN(len, fifo->size - (fifo->out & (fifo->size - 1)));
    memcpy(buff, fifo->buff + (fifo->out & (fifo->size - 1)), l);
    memcpy(buff + l, fifo->buff, len - l);

    fifo->out += len;

    return len;
}

static uint32_t fifo_len(fifo_t *fifo)
{
    return (fifo->in-fifo->out);
}

/* if record is state machine */
/// (state + src + dst + type)
#define SM_EVENT        (0)
#define SM_TRANS        (1)

class PraseRecord
{
private:
    void prase_io_event(const record_t * rcd);
    void prase_super_sm(const record_t * rcd);
    void prase_bttws_sm(const record_t * rcd);
    void prase_btmob_sm(const record_t * rcd);
    void prase_lemob_sm(const record_t * rcd);
public:
    void parse_record(const record_t * rcd);
};

void PraseRecord::prase_io_event(const record_t *rcd)
{
    uint32_t s = rcd->stamp/1000;
    uint32_t ms = rcd->stamp%1000;
    LOG_D("%3d.%03d:input event = %s", s, ms, app_ui_event_to_string((app_ui_evt_t)rcd->event));
}

void PraseRecord::prase_super_sm(const record_t *rcd)
{
    uint32_t s = rcd->stamp / 1000;
    uint32_t ms = rcd->stamp % 1000;
    uint8_t *p = (uint8_t *)&rcd->target;

    if (p[3] == SM_EVENT)
    {
        if ((app_ui_evt_t)rcd->extend != APP_UI_EV_NONE)
            LOG_D("%3d.%03d:[SUPER-SM]%s state on %s,extra %s", s, ms,
                    super_state_to_string((app_ui_super_state)p[2]),
                    app_ui_event_to_string((app_ui_evt_t)rcd->event),
                    app_ui_event_to_string((app_ui_evt_t)rcd->extend));
        else
            LOG_D("%3d.%03d:[SUPER-SM]%s state on %s", s, ms,
                    super_state_to_string((app_ui_super_state)p[2]),
                    app_ui_event_to_string((app_ui_evt_t)rcd->event));
    }
    else
    {
        if (rcd->extend != 0)
            LOG_D("%3d.%03d:[SUPER-SM][%s-->%s] evt=%s,reason=0x%x", s, ms,
                    super_state_to_string((app_ui_super_state)p[2]),
                    super_state_to_string((app_ui_super_state)p[1]),
                    app_ui_event_to_string((app_ui_evt_t)rcd->event),
                    rcd->extend);
        else
            LOG_D("%3d.%03d:[SUPER-SM][%s->%s] evt=%s", s, ms,
                    super_state_to_string((app_ui_super_state)p[2]),
                    super_state_to_string((app_ui_super_state)p[1]),
                    app_ui_event_to_string((app_ui_evt_t)rcd->event));
    }
}

void PraseRecord::prase_bttws_sm(const record_t *rcd)
{
    uint32_t s = rcd->stamp / 1000;
    uint32_t ms = rcd->stamp % 1000;
    uint8_t *p = (uint8_t *)&rcd->target;

    if (p[3] == SM_EVENT)
    {
        if (rcd->extend != 0)
        {
            LOG_D("%3d.%03d:[TWS-SM]%s on %s,reason=0x%x", s, ms,
                    tws_sm_state_to_string((tws_fsm_states)p[2]),
                    app_ui_event_to_string((app_ui_evt_t)rcd->event),
                    rcd->extend);
        }
        else
        {
            LOG_D("%3d.%03d:[TWS-SM]%s on %s", s, ms,
                    tws_sm_state_to_string((tws_fsm_states)p[2]),
                    app_ui_event_to_string((app_ui_evt_t)rcd->event));
        }
    }
    else
    {
        LOG_D("%3d.%03d:[TWS-SM][%s->%s]evt %s", s, ms,
                tws_sm_state_to_string((tws_fsm_states)p[2]),
                tws_sm_state_to_string((tws_fsm_states)p[1]),
                app_ui_event_to_string((app_ui_evt_t)rcd->event));
    }
}

void PraseRecord::prase_btmob_sm(const record_t *rcd)
{
    uint32_t s = rcd->stamp / 1000;
    uint32_t ms = rcd->stamp % 1000;
    uint8_t *p = (uint8_t *)&rcd->target;

    if ((app_ui_evt_t)rcd->extend != APP_UI_EV_NONE)
    {
        LOG_D("%3d.%03d:[BTMOB-SM%d]%s on %s, active %s", s, ms, p[1],
                btmob_sm_state_to_string((btmob_sm_state_e)p[2]),
                app_ui_event_to_string((app_ui_evt_t)rcd->event),
                app_ui_event_to_string((app_ui_evt_t)rcd->extend));
    }
    else
    {
        LOG_D("%3d.%03d:[BTMOB-SM%d]%s on %s", s, ms, p[1],
                btmob_sm_state_to_string((btmob_sm_state_e)p[2]),
                app_ui_event_to_string((app_ui_evt_t)rcd->event));
    }
}

void PraseRecord::prase_lemob_sm(const record_t *rcd)
{
    uint32_t s = rcd->stamp/1000;
    uint32_t ms = rcd->stamp%1000;
    LOG_D("%3d.%03d:TODO", s, ms);
}

void PraseRecord::parse_record(const record_t *rcd)
{
    switch (rcd->target&0xFF)
    {
    case IO_EVENT:
        prase_io_event(rcd);
        break;
    case SUPER_SM:
        prase_super_sm(rcd);
        break;
    case BTTWS_SM:
        prase_bttws_sm(rcd);
        break;
    case BTMOB_SM:
        prase_btmob_sm(rcd);
        break;
    case LEMOB_SM:
        prase_lemob_sm(rcd);
        break;
    default:
        LOG_E("mnt:Unknown record");
    }
}

class UIMonitor
{
private:
    osTimerId monitor_timer;
    osMutexId lock_id;
    PraseRecord prase;
    uint32_t record_time;
    uint32_t record_num;
    fifo_t record;
public:
    UIMonitor();
    ~UIMonitor();

private:
    void mnt_dump_ui_info(void);

public:
    void mnt_record(uint32_t target, uint32_t event, uint32_t extend);
    void mnt_start(uint32_t timeout);
    void mnt_stop();
    void mnt_record_dump();
};

UIMonitor::UIMonitor()
{
    fifo_init(&record, _monitor_buff, APP_UI_MONITOR_RECORD_BUF_SIZE);

    lock_id = osMutexCreate(osMutex(APP_UIMONITOR_MUTEX));
    RUNTIME_ASSERT(lock_id, "mutex create failed in %s", __func__);

    monitor_timer = osTimerCreate(osTimer(APP_UI_MONITOR_TIMER), osTimerOnce, NULL);
    RUNTIME_ASSERT(monitor_timer, "timer create failed in %s", __func__);

    record_num = 0;
    record_time = 0;
}

UIMonitor::~UIMonitor()
{
}

void UIMonitor::mnt_record(uint32_t target, uint32_t event, uint32_t extend)
{
    record_t rcd;
    uint32_t curr_tick = hal_sys_timer_get();

    // LOG_D("mnt:[%d/%d] item=%d", fifo_len(&record), APP_UI_MONITOR_RECORD_BUF_SIZE, sizeof(record_t));

    osMutexWait(lock_id, osWaitForever);

    if ((APP_UI_MONITOR_RECORD_BUF_SIZE - fifo_len(&record)) < sizeof(record_t))
    {
        fifo_get(&record, (uint8_t *)&rcd, sizeof(record_t));
        // LOG_D("mnt:buf is full, pop head first");
        record_num--;
    }

    rcd.stamp = TICKS_TO_MS(curr_tick);
    rcd.target = target;
    rcd.event = event;
    rcd.extend = extend;

    fifo_put(&record, (uint8_t *)&rcd, sizeof(record_t));
    if (record_time == 0)
        record_time = rcd.stamp;
    record_num ++;
    osMutexRelease(lock_id);
}

void UIMonitor::mnt_start(uint32_t timeout)
{
    if (osTimerIsRunning(monitor_timer))
        osTimerStop(monitor_timer);
    LOG_D("mnt:start timer %dms", timeout);
    osTimerStart(monitor_timer, timeout);
}

void UIMonitor::mnt_stop()
{
    if (osTimerIsRunning(monitor_timer))
    {
        osTimerStop(monitor_timer);
        LOG_D("mnt:stop timer");
    }
}

void UIMonitor::mnt_dump_ui_info()
{
    LOG_D("==============UIINFO DUMP==============");
    app_ui_dump_status();
}

void UIMonitor::mnt_record_dump()
{
    record_t rcd;
    uint32_t curr_time = TICKS_TO_MS(hal_sys_timer_get());
    uint32_t s = curr_time/1000;
    uint32_t ms = curr_time%1000;

    LOG_D("==============RECORD DUMP==============");
    LOG_D("==============RECORD:%-4d==============", record_num);
    LOG_D("DUMP START:");

    while (fifo_len(&record) >= sizeof(record_t))
    {
        fifo_get(&record, (uint8_t *)&rcd, sizeof(record_t));
        prase.parse_record(&rcd);
    }
    LOG_D("%3d.%03d:DUMP END.", s, ms);
    mnt_dump_ui_info();
    LOG_D("DUMP END.");
}

static UIMonitor mnt;

static void app_ui_mnt_timeout_callback(void const *param)
{
    LOG_D("monitor timeout");
    mnt.mnt_record_dump();
    RUNTIME_ASSERT(0, "monitor timeout");
}
#endif


/* interface */
void app_ui_mnt_record(uint32_t target, uint32_t event, uint32_t ext_event)
{
#ifdef APP_UI_MONITOR
    mnt.mnt_record(target, event, ext_event);
#endif
}

/* for state transition */
void app_ui_mnt_record(uint32_t target, uint32_t state, uint32_t event, uint32_t ext_event)
{
#ifdef APP_UI_MONITOR
    uint8_t *p = (uint8_t *)&target;
    p[2] = state;
    p[3] = SM_EVENT;
    mnt.mnt_record(target, event, ext_event);
#endif
}

void app_ui_mnt_record(uint32_t target, uint32_t s_src, uint32_t s_dst, uint32_t event, uint32_t ext_event)
{
#ifdef APP_UI_MONITOR
    uint8_t *p = (uint8_t *)&target;
    p[1] = s_dst;
    p[2] = s_src;
    p[3] = SM_TRANS;
    mnt.mnt_record(target, event, ext_event);
#endif
}

void app_ui_mnt_start()
{
#ifdef APP_UI_MONITOR
    mnt.mnt_start(APP_UI_MONITOR_GUARD_TIMEOUT);
#endif
}

void app_ui_mnt_stop()
{
#ifdef APP_UI_MONITOR
    mnt.mnt_stop();
#endif
}

void app_ui_mnt_dump()
{
#ifdef APP_UI_MONITOR
    mnt.mnt_record_dump();
#endif
}
