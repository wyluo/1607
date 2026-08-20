/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
 **********************************************************************/
#include "hal_trace.h"
#include "hal_aud.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "heap_api.h"
#include "hal_sysfreq.h"
#include "hal_dma.h"
#include "hal_timer.h"
#include "dma_polling_srv.h"
#include "dma_polling_config.h"
#include "audio_dump.h"
#include "mcx.h"
#include "string.h"

#define DMA_POLLING_BUF_SIZE        (1024 * 3)
#define AF_IRQ_CNT                  (4)
#define DMA_POLL_WAIT_TIMEOUT_MS    (500)
#define ANC_IIR_TEST_CH_INDEX       (1)

// #define DMA_POLLING_AUDIO_DUMP

#ifdef RTOS
#define DPA_THREAD_STACK_SIZE       (1024 * 5)
#define DPA_THREAD_SIGNAL_START     (0x1)
static osThreadId dpa_thread_tid = NULL;
static void dpa_thread(void const *argument);
osThreadDef(dpa_thread, osPriorityRealtime, 1, DPA_THREAD_STACK_SIZE, "dma_polling");
#endif

static uint32_t g_ring_buf_base = 0;
static uint32_t g_ring_buf_size = 0;
static uint32_t g_irq_frame_size = 0;
static uint32_t g_irq_frame_size_pending = 0;
static uint32_t g_read_pos = 0;
static bool g_dma_polling_running = false;
static uint8_t g_irq_frame_buf[DMA_POLLING_BUF_SIZE];
static uint32_t *g_dma_reg_ptr = NULL;
static dma_polling_cmd_t g_polling_cmd;

static dma_polling_algo_t g_algo_list[DMA_POLLING_ALGO_MAX_NUM];
static uint32_t g_algo_count = 0;
static const dma_polling_algo_t *g_algo_current = NULL;

int32_t dma_polling_algo_register(const dma_polling_algo_t *algo)
{
    if (algo == NULL || algo->name[0] == '\0') {
        TRACE(0, "[%s] ERROR: invalid algo", __func__);
        return -1;
    }

    for (uint32_t i = 0; i < g_algo_count; i++) {
        if (strncmp(g_algo_list[i].name, algo->name, DMA_POLLING_ALGO_NAME_MAX) == 0) {
            g_algo_list[i] = *algo;
            TRACE(0, "[%s] updated: %s irq_period_ms:%d", __func__, algo->name, algo->irq_period_ms);
            return 0;
        }
    }

    if (g_algo_count >= DMA_POLLING_ALGO_MAX_NUM) {
        TRACE(0, "[%s] ERROR: algo list full(%d)", __func__, g_algo_count);
        return -2;
    }

    g_algo_list[g_algo_count] = *algo;
    g_algo_count++;
    TRACE(0, "[%s] registered: %s irq_period_ms:%d", __func__, algo->name, algo->irq_period_ms);
    return 0;
}

int32_t dma_polling_algo_select(const char *name)
{
    if (name == NULL || name[0] == '\0') {
        TRACE(0, "[%s] ERROR: invalid name", __func__);
        return -1;
    }

    for (uint32_t i = 0; i < g_algo_count; i++) {
        if (strncmp(g_algo_list[i].name, name, DMA_POLLING_ALGO_NAME_MAX) == 0) {
            g_algo_current = &g_algo_list[i];
            TRACE(0, "[%s] selected: %s irq_period_ms:%d", __func__, name, g_algo_current->irq_period_ms);
            return 0;
        }
    }

    TRACE(0, "[%s] ERROR: algo not found: %s", __func__, name);
    return -2;
}

const dma_polling_algo_t *dma_polling_algo_get_current(void)
{
    return g_algo_current;
}

static uint32_t dma_polling_calc_irq_size(const dma_polling_cmd_t *cmd)
{
    if (cmd->sample_rate == 0 || cmd->channel_num == 0 || cmd->sample_bytes == 0) {
        TRACE(0, "[%s] ERROR: invalid param rate:%d ch:%d bytes:%d",
              __func__, cmd->sample_rate, cmd->channel_num, cmd->sample_bytes);
        return 0;
    }

    if (cmd->sample_blocks)
        return cmd->channel_num * cmd->sample_bytes * cmd->sample_blocks;

    return cmd->sample_rate / 1000 * cmd->channel_num * cmd->sample_bytes * cmd->dma_irq_ms;
}

static uint32_t dma_poll_get_ptr(void)
{
    if (g_dma_reg_ptr == NULL) {
        TRACE(0, "[%s] WARNING: dma_reg_ptr is NULL", __func__);
        return 0;
    }
    return g_dma_reg_ptr[0];
}

static int32_t dma_polling_srv_init(void)
{
    g_ring_buf_base = (uint32_t)ADDR_CPU_TO_DEV(g_polling_cmd.data_ptr);
    g_ring_buf_size = g_polling_cmd.data_size;
    g_irq_frame_size = g_ring_buf_size / AF_IRQ_CNT;

    if (g_ring_buf_base == 0 || g_ring_buf_size == 0) {
        TRACE(0, "[%s] ERROR: invalid buf base:0x%x size:%d", __func__, g_ring_buf_base, g_ring_buf_size);
        return -1;
    }

    if (g_algo_current && g_algo_current->init) {
        g_algo_current->init(true);
    }

    TRACE(0, "[%s] base:0x%x size:%d irq_frame:%d", __func__, g_ring_buf_base, g_ring_buf_size, g_irq_frame_size);
#ifdef RTOS
    if (dpa_thread_tid == NULL) {
        dpa_thread_tid = osThreadCreate(osThread(dpa_thread), NULL);
        if (dpa_thread_tid == NULL) {
            TRACE(0, "[%s] ERROR: thread create failed", __func__);
            return -2;
        }
    }
    osSignalSet(dpa_thread_tid, 0x0);
#endif

    return 0;
}

int32_t dma_polling_srv_open(void)
{
    TRACE(0, "[%s] ", __func__);

    if (g_ring_buf_base == 0 || g_ring_buf_size == 0) {
        TRACE(0, "[%s] ERROR: not initialized, base:0x%x size:%d", __func__, g_ring_buf_base, g_ring_buf_size);
        return -1;
    }

    uint32_t cur_pos = dma_poll_get_ptr();
    if (cur_pos > g_ring_buf_base + g_ring_buf_size / 2) {
        g_read_pos = g_ring_buf_base + g_ring_buf_size / 2;
    } else {
        g_read_pos = g_ring_buf_base;
    }
    TRACE(0, "[%s] dma_pos:0x%x read_pos:0x%x", __func__, cur_pos, g_read_pos);

    g_dma_polling_running = true;
#ifdef RTOS
    if (dpa_thread_tid == NULL) {
        TRACE(0, "[%s] ERROR: thread not created", __func__);
        return -2;
    }
    osSignalSet(dpa_thread_tid, DPA_THREAD_SIGNAL_START);
#endif

    return 0;
}

static int32_t anc_iir_gain_test_handler(void *buf, uint32_t len)
{
    static uint32_t s_last_time = 0;
    static uint32_t s_frame_cnt = 0;
    int32_t ret = 0;

    if (buf == NULL || len == 0) {
        TRACE(0, "[%s] ERROR: invalid param buf:%p len:%d", __func__, buf, len);
        return -1;
    }

    uint32_t cur_time = hal_fast_sys_timer_get();
    uint32_t interval_us = FAST_TICKS_TO_US(cur_time - s_last_time);
    s_last_time = cur_time;

    // osDelay(2);
    s_frame_cnt++;

    if (s_frame_cnt % 100 == 0) {
        TRACE(0, "[%s] sub:%d", __func__, interval_us);
    }

#ifdef DMA_POLLING_AUDIO_DUMP
    data_dump_run(0, "px", buf, len);
#endif

    return ret;
}

uint32_t dma_polling_srv_set_irq_ms(uint32_t irq_ms, uint32_t ch_num, uint32_t sample_rate, uint32_t sample_bytes)
{
    if (ch_num == 0 || sample_rate == 0 || sample_bytes == 0) {
        TRACE(0, "[%s] ERROR: invalid param irq_ms:%d ch:%d rate:%d bytes:%d",
              __func__, irq_ms, ch_num, sample_rate, sample_bytes);
        return (uint32_t)-1;
    }
    g_irq_frame_size_pending = irq_ms * ch_num * sample_rate / 1000 * sample_bytes;

    if (g_irq_frame_size_pending > DMA_POLLING_BUF_SIZE) {
        TRACE(0, "[%s] ERROR: irq_size(%d) > buf_size(%d)", __func__, g_irq_frame_size_pending, DMA_POLLING_BUF_SIZE);
        g_irq_frame_size_pending = 0;
        return (uint32_t)-2;
    }

    TRACE(0, "[%s] irq_ms:%d irq_size:%d", __func__, irq_ms, g_irq_frame_size_pending);
    return 0;
}

static void dma_polling_trigger_irq(void)
{
    g_irq_frame_size = g_irq_frame_size_pending;

    if (g_irq_frame_size == 0 || g_irq_frame_size > DMA_POLLING_BUF_SIZE) {
        TRACE(0, "[%s] ERROR: invalid irq_frame_size:%d", __func__, g_irq_frame_size);
        osDelay(10);
        return;
    }

    if (g_ring_buf_base == 0 || g_ring_buf_size == 0) {
        TRACE(0, "[%s] ERROR: ring buf not ready base:0x%x size:%d", __func__, g_ring_buf_base, g_ring_buf_size);
        osDelay(10);
        return;
    }

    uint32_t wait_cnt = 0;
    uint32_t curr_dma_pos = dma_poll_get_ptr();
    uint32_t available = (curr_dma_pos + g_ring_buf_size - g_read_pos) % g_ring_buf_size;

    while (available < g_irq_frame_size) {
        osDelay(1);
        if (!g_dma_polling_running) {
            TRACE(0, "[%s] CLOSED", __func__);

            return;
        }
        curr_dma_pos = dma_poll_get_ptr();
        available = (curr_dma_pos + g_ring_buf_size - g_read_pos) % g_ring_buf_size;
        if (++wait_cnt > DMA_POLL_WAIT_TIMEOUT_MS) {
            TRACE(0, "[%s] ERROR: wait timeout, dma_pos:0x%x read_pos:0x%x avail:%d need:%d",
                  __func__, curr_dma_pos, g_read_pos, available, g_irq_frame_size);
            return;
        }
    }

    uint32_t ring_buf_end = g_ring_buf_base + g_ring_buf_size;
    uint32_t offset_after_read = g_read_pos + g_irq_frame_size - g_ring_buf_base;

    if (offset_after_read <= g_ring_buf_size) {
        memcpy(g_irq_frame_buf, (uint8_t *)(g_read_pos), g_irq_frame_size);
    } else {
        uint32_t first_part_len = ring_buf_end - g_read_pos;
        memcpy(g_irq_frame_buf, (uint8_t *)(g_read_pos), first_part_len);
        memcpy(g_irq_frame_buf + first_part_len, (uint8_t *)(g_ring_buf_base), g_irq_frame_size - first_part_len);
    }

    if (g_algo_current && g_algo_current->proc) {
        g_algo_current->proc((void *)g_irq_frame_buf, g_irq_frame_size);
    }

    g_read_pos = (g_read_pos + g_irq_frame_size - g_ring_buf_base) % g_ring_buf_size + g_ring_buf_base;
}

int32_t dma_polling_srv_close(void)
{
    TRACE(0, "[%s] ", __func__);

    g_dma_polling_running = false;

    return 0;
}

uint32_t dma_polling_srv_deinit(void)
{
    TRACE(0, "[%s] ", __func__);

    g_dma_polling_running = false;

    if (g_algo_current && g_algo_current->init) {
        g_algo_current->init(false);
    }

#ifdef RTOS
    if (dpa_thread_tid != NULL) {
        osDelay(DMA_POLL_WAIT_TIMEOUT_MS);
        osThreadTerminate(dpa_thread_tid);
        dpa_thread_tid = NULL;
    }
#endif

    g_ring_buf_base = 0;
    g_ring_buf_size = 0;
    g_irq_frame_size = 0;
    g_irq_frame_size_pending = 0;
    g_read_pos = 0;
    g_dma_reg_ptr = NULL;
    g_algo_current = NULL;

    return 0;
}

void app_dsp_m55_dma_polling_handler(void *ptr, uint32_t len)
{
    ASSERT(len == sizeof(dma_polling_cmd_t),
           "[%s] input len(%d) != expected(%d)", __func__, len, sizeof(dma_polling_cmd_t));

    if (ptr == NULL) {
        TRACE(0, "[%s] ERROR: ptr is NULL", __func__);
        return;
    }

    memcpy(&g_polling_cmd, (dma_polling_cmd_t *)ptr, sizeof(dma_polling_cmd_t));

    TRACE(0, "[%s] status:%d len:%d buf:%p", __func__, g_polling_cmd.status, len, ptr);

    switch (g_polling_cmd.status) {
    case DAP_STATUS_INIT: {
        hal_sysfreq_req(HAL_SYSFREQ_USER_LCDC, HAL_CMU_FREQ_208M);
        g_dma_reg_ptr = (uint32_t *)ADDR_CPU_TO_DEV(g_polling_cmd.dma_reg_ptr);
        g_irq_frame_size_pending = dma_polling_calc_irq_size(&g_polling_cmd);
        if (g_irq_frame_size_pending == 0) {
            TRACE(0, "[%s] ERROR: calc irq_size failed", __func__);
            return;
        }
        if (g_irq_frame_size_pending > DMA_POLLING_BUF_SIZE) {
            TRACE(0, "[%s] ERROR: irq_size(%d) exceeds buf(%d)", __func__, g_irq_frame_size_pending, DMA_POLLING_BUF_SIZE);
            g_irq_frame_size_pending = 0;
            return;
        }
        if (g_algo_current == NULL) {
            if (g_algo_count > 0) {
                g_algo_current = &g_algo_list[0];
            } else {
                static const dma_polling_algo_t default_algo = {
                    .name = "anc",
                    .irq_period_ms = 0,
                    .init = NULL,
                    .cfg = NULL,
                    .proc = anc_iir_gain_test_handler,
                };
                dma_polling_algo_register(&default_algo);
                dma_polling_algo_select("anc");
            }
        }
        dma_polling_srv_init();
        TRACE(0, "[%s] INIT done, irq_size:%d", __func__, g_irq_frame_size_pending);
        break;
    }
    case DAP_STATUS_OPEN: {
        if (g_polling_cmd.algo_name != 0) {
            char *name = (char *)ADDR_CPU_TO_DEV(g_polling_cmd.algo_name);
            if (name && name[0] != '\0') {
                dma_polling_algo_select(name);
            }
        }
        dma_polling_srv_open();
        TRACE(0, "[%s] OPEN done, irq_size:%d", __func__, g_irq_frame_size_pending);
        break;
    }
    case DAP_STATUS_SEND: {
        uint32_t new_irq_size = dma_polling_calc_irq_size(&g_polling_cmd);
        if (new_irq_size == 0) {
            TRACE(0, "[%s] ERROR: calc irq_size failed on SEND", __func__);
            return;
        }
        if (new_irq_size > DMA_POLLING_BUF_SIZE) {
            TRACE(0, "[%s] ERROR: irq_size(%d) exceeds buf(%d) on SEND", __func__, new_irq_size, DMA_POLLING_BUF_SIZE);
            return;
        }
        g_irq_frame_size_pending = new_irq_size;
        TRACE(0, "[%s] SEND done, irq_size:%d", __func__, g_irq_frame_size_pending);
        break;
    }
    case DAP_STATUS_CLOSE:
        dma_polling_srv_close();
        TRACE(0, "[%s] CLOSE done", __func__);
        break;
    case DAP_STATUS_DEINIT:
        dma_polling_srv_deinit();
        TRACE(0, "[%s] DEINIT done", __func__);
        break;
    default:
        TRACE(0, "[%s] ERROR: unknown status:%d", __func__, g_polling_cmd.status);
        break;
    }
}

uint32_t dma_polling_srv_core_init(void)
{
#ifdef MCX_ENABLE
#if MCX_VERSION_CODE >= MCX_VERSION(1, 2, 0)
    mcx_type_t dma_polling_type = 0;
    mcx_status_t status = MCX_OK;
    mcx_type_alloc("dma_polling", &dma_polling_type, &status);
    if (status != MCX_OK) {
        TRACE(1, "mcx_type_alloc failed: %d", status);
        return 1;
    }

    mcx_endpoint_t ep =
        mcx_endpoint_open(MCX_NODE_M55, dma_polling_type, &status);
    if (status != MCX_OK) {
        TRACE(1, "mcx_endpoint_open failed: %d", status);
        return 1;
    }

    mcx_recv_send_register(ep, app_dsp_m55_dma_polling_handler, NULL);
#else
    mcx_type_init(MCX_TYPE_DMA_POLLING, MCX_NODE_M55);
    mcx_register_rece_send_callback(MCX_TYPE_DMA_POLLING, MCX_NODE_M55,
            app_dsp_m55_dma_polling_handler);
#endif
#endif

    TRACE(0, "[%s] done", __func__);

    return 0;
}

#ifdef RTOS
static void dpa_thread(void const *argument)
{
    osEvent evt;
    uint32_t signals = 0;

    TRACE(0, "[%s] thread started", __func__);

    while (1) {
        evt = osSignalWait(0, osWaitForever);
        signals = evt.value.signals;
        if (evt.status == osEventSignal) {
            if (signals & DPA_THREAD_SIGNAL_START) {
                TRACE(0, "[%s] polling started", __func__);
                while (g_dma_polling_running) {
                    dma_polling_trigger_irq();
                }
                TRACE(0, "[%s] polling stopped", __func__);
            }
        } else {
            TRACE(0, "[%s] ERROR: unexpected evt.status=%d", __func__, evt.status);
        }
    }
}
#endif
