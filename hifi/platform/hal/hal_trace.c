/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#if !(defined(DEBUG) || defined(REL_TRACE_ENABLE))
// Implement a local copy of dummy trace functions for library linking (which might be built with DEBUG enabled)
#define TRACE_FUNC_SPEC
#endif
#if defined(__NuttX__)
#define __ARCH_XTENSA_INCLUDE_XTENSA_XTENSA_SPECREGS_H
#endif
#include "hal_trace.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
//#include "hal_bootmode.h"
#include "hal_cache.h"
#include "hal_cmu.h"
#include "hal_chipid.h"
#include "hal_dma.h"
//#include "hal_iomux.h"
#include "hal_location.h"
//#include "hal_memsc.h"
//#include "hal_profile.h"
//#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_uart.h"
//#include "hal_cpudump.h"
//#include "hal_wdt.h"
#include "mpu.h"
//#include "pmu.h"
#include "stdarg.h"
#include "stdio.h"
#include "string.h"
#ifdef DYN_LIB_LOADER_ENABLE
//#include "dyn_lib_loader.h"
#endif

#ifdef TRACE_ON_USB
#if defined(TRACE_CPU_IDLE_OUTPUT) || defined(TRACE_CPU_IMM_OUTPUT)
#error "TRACE_ON_USB does NOT support TRACE_CPU_IDLE_OUTPUT or TRACE_CPU_IMM_OUTPUT"
#endif
#include "usb_cdc.h"
#define USB_TRACE_SERIAL_ID             USB_CDC_ID_0
#endif

#ifdef CORE_DUMP
#include "CrashCatcherApi.h"
#endif

extern const char sys_build_info[];
extern const char __repo_revision_start[];
extern const char __repo_revision_end[];

#ifdef FAULT_DUMP
static void hal_trace_fault_dump(const uint32_t *regs, const uint32_t *extra, uint32_t extra_len);
#ifndef __ARM_ARCH_ISA_ARM
static void hal_trace_fault_handler(void *pstk);
#endif
#endif

#if (!(defined(ROM_BUILD) || defined(PROGRAMMER))) || defined(ROM_IN_FLASH) || defined(PROGRAMMER_INFLASH)
#define ASSERT_VERBOSE_DUMP
#endif

#if !(defined(ROM_BUILD) || defined(PROGRAMMER) || defined(CHIP_AS_SUBSYS)) && defined(CODEC_BASE)
#define ASSERT_MUTE_CODEC
//#include "hal_codec.h"
#endif

// DSP_A7 might be built with ROM_BUILD=1
#if !(defined(ROM_BUILD) || defined(PROGRAMMER)) || defined(CHIP_SUBSYS_DSP)
#define CRASH_DUMP_ENABLE
#if !(defined(NO_TRACE_TIME_STAMP) || defined(AUDIO_DEBUG))
#define TRACE_TIME_STAMP
#endif
#endif

#if defined(CP_IN_SAME_EE) && !defined(CONFIG_SMP)
#define CP_TRACE_ENABLE
#define CP_MEMSC_TIMEOUT_CHECK
#endif

#if !(defined(TRACE_CPU_IDLE_OUTPUT) || defined(TRACE_CPU_IMM_OUTPUT))
#define TRACE_UART_DMA_OUTPUT
#endif

#ifndef TRACE_MODULE_LEVEL
#if defined(ROM_BUILD) || defined(PROGRAMMER)
// No trace level
#define TRACE_MODULE_LEVEL              0
#elif (RAM_SIZE < 0x80000)
// Global trace level
#define TRACE_MODULE_LEVEL              1
#else
// Individual module level
#define TRACE_MODULE_LEVEL              2
#endif
#endif

#ifdef AUDIO_DEBUG
// Fix baudrate and buffer size
#if (TRACE_BAUD_RATE < 2000000)
#undef TRACE_BAUD_RATE
#define TRACE_BAUD_RATE                 2000000
#endif
#if (TRACE_BUF_SIZE < (16 * 1024))
#undef TRACE_BUF_SIZE
#define TRACE_BUF_SIZE                  (16 * 1024)
#endif
#endif

#ifndef TRACE_BAUD_RATE
#define TRACE_BAUD_RATE                 921600
#endif

#ifndef TRACE_PRINTF_LEN
#ifdef USE_TRACE_ID
#define TRACE_PRINTF_LEN                70
#else
#define TRACE_PRINTF_LEN                130
#endif
#endif

#ifndef TRACE_DUMP_LEN
#define TRACE_DUMP_LEN                  (250)
#endif

#ifndef TRACE_BUF_SIZE
#ifdef TRACE_CPU_IMM_OUTPUT
#define TRACE_BUF_SIZE                  0
#else
#define TRACE_BUF_SIZE                  (4 * 1024)
#endif
#endif
#if defined(TRACE_CPU_IMM_OUTPUT) && (TRACE_BUF_SIZE > 0)
#error "TRACE_BUF_SIZE must = 0 when TRACE_CPU_IMM_OUTPUT defined"
#endif

#if (TRACE_BUF_SIZE <= (HAL_DMA_MAX_DESC_XFER_SIZE + 1) * 4)
#define TRACE_DMA_DESC_CNT              2
#else
#define TRACE_DMA_DESC_CNT              MIN(9, (TRACE_BUF_SIZE / (HAL_DMA_MAX_DESC_XFER_SIZE + 1) / 4 + 1))
#endif

#define CRASH_BUF_SIZE                  100
#define CRASH_BUF_ATTR                  ALIGNED(4) USED

#ifndef TRACE_STACK_DUMP_PREV_WORD
#define TRACE_STACK_DUMP_PREV_WORD      16
#endif
#ifndef TRACE_STACK_DUMP_WORD
#define TRACE_STACK_DUMP_WORD           32
#endif
#ifndef TRACE_BACKTRACE_NUM
#define TRACE_BACKTRACE_NUM             20
#endif
#ifndef TRACE_BACKTRACE_SEARCH_WORD
#define TRACE_BACKTRACE_SEARCH_WORD     1024
#endif

#define STACK_DUMP_CNT_PER_LEN          4
#define STACK_DUMP_CNT_PREV             ((TRACE_STACK_DUMP_PREV_WORD + STACK_DUMP_CNT_PER_LEN - 1) / STACK_DUMP_CNT_PER_LEN * STACK_DUMP_CNT_PER_LEN)
#define STACK_DUMP_CNT                  ((TRACE_STACK_DUMP_WORD + STACK_DUMP_CNT_PER_LEN - 1) / STACK_DUMP_CNT_PER_LEN * STACK_DUMP_CNT_PER_LEN)

#define TRACE_FLUSH_TIMEOUT_UART        MS_TO_TICKS(2000)
#define TRACE_FLUSH_TIMEOUT_USB         MS_TO_TICKS(500)

#define TRACE_NEAR_FULL_THRESH          200

#ifdef TRACE_CUST_GET_CUR_TIME
extern uint32_t TRACE_CUST_GET_CUR_TIME(void);
#define TRACE_GET_CUR_TIME()            TRACE_CUST_GET_CUR_TIME()
#else
#ifdef TRACE_ACCURATE_TIME
#define TRACE_GET_CUR_TIME()            TICKS_TO_MS(hal_sys_timer_get())
#else
#define TRACE_GET_CUR_TIME()            SLIM_TICKS_TO_MS(hal_sys_timer_get())
#endif
#endif

#ifdef TRACE_CRLF
#define NEW_LINE_STR                    "\r\n"
#else
#define NEW_LINE_STR                    "\n"
#endif

#define HAL_TRACE_ASSERT_ID             0xBE57AAAA
#define HAL_TRACE_EXCEPTION_ID          0xBE57EEEE

#define TRACE_BUF_LOC                   SYNC_FLAGS_LOC

struct ASSERT_INFO_T {
    uint32_t ID;
    uint32_t CPU_ID;
    const char *FILE;
    const char *FUNC;
    uint32_t LINE;
    const char *FMT;
    uint32_t R[16];
    uint32_t SP;
#if XCHAL_HAVE_LOOPS
    uint32_t LCOUNT;
    uint32_t LBEG;
    uint32_t LEND;
#endif
#if XCHAL_HAVE_MAC16
    uint32_t ACCLO;
    uint32_t ACCHI;
    uint32_t MR[4];
#endif
};

struct EXCEPTION_INFO_T {
    uint32_t ID;
    uint32_t CPU_ID;
    const uint32_t *REGS;
    uint32_t PC;
    uint32_t PS;
    uint32_t SP;
    uint32_t SAR;
    uint32_t VPRI;
    uint32_t EXCCAUSE;
#if XCHAL_HAVE_LOOPS
    uint32_t LCOUNT;
    uint32_t LBEG;
    uint32_t LEND;
#endif
#ifdef RTOS
    uint32_t TMP[3];
#else
#if XCHAL_HAVE_MAC16
    uint32_t ACCLO;
    uint32_t ACCHI;
    uint32_t MR[4];
#endif
#endif
};

CRASH_BUF_ATTR char crash_buf[CRASH_BUF_SIZE];

STATIC_ASSERT(sizeof(crash_buf) >= sizeof(((struct ASSERT_INFO_T *)0)->R), "crash_buf too small to hold assert registers");

#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))

#if (TRACE_BUF_SIZE > 0)
struct HAL_TRACE_BUF_T {
    uint8_t buf[TRACE_BUF_SIZE];
    volatile uint32_t wptr;
    volatile uint32_t rptr;
    uint16_t discards;
    bool sending;
    bool in_trace;
    bool wrapped;
    uint8_t pause_cnt;
#ifdef TRACE_UART_DMA_OUTPUT
    uint32_t send_bytes;
#endif
#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP) && defined(CP_TRACE_ENABLE)
    uint32_t app_rptr;
#endif
};

#ifdef TRACE_UART_DMA_OUTPUT
static const enum HAL_DMA_PERIPH_T uart_periph[] = {
#ifdef UART0_BASE
    HAL_GPDMA_UART0_TX,
#endif
#ifdef UART1_BASE
    HAL_GPDMA_UART1_TX,
#endif
#ifdef UART2_BASE
    HAL_GPDMA_UART2_TX,
#endif
#ifdef UART3_BASE
    HAL_GPDMA_UART3_TX,
#endif
#ifdef UART4_BASE
    HAL_GPDMA_UART4_TX,
#endif
};

static struct HAL_DMA_CH_CFG_T dma_cfg;
TRACE_BUF_LOC static struct HAL_DMA_DESC_T dma_desc[TRACE_DMA_DESC_CNT];
#endif

#ifdef TRACE_ON_USB
TRACE_BUF_LOC static uint32_t usb_align_buf[1];
#endif

TRACE_BUF_LOC
static struct HAL_TRACE_BUF_T trace;

static const char discards_prefix[] = NEW_LINE_STR "LOST ";
static const uint32_t max_discards = 99999;
// 5 digits + "\r\n" = 7 chars
static char DTCM_BSS_LOC discards_buf[sizeof(discards_prefix) - 1 + 7];
static const unsigned char discards_digit_start = sizeof(discards_prefix) - 1;
#endif // TRACE_BUF_SIZE > 0

#ifdef UART0_BASE
POSSIBLY_UNUSED
static const struct HAL_UART_CFG_T uart_cfg = {
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_2,
    .clk_div = HAL_UART_CLK_DIV_DEFAULT,
    .baud = TRACE_BAUD_RATE,
    .dma_rx = true,
#ifdef TRACE_UART_DMA_OUTPUT
    .dma_tx = true,
#else
    .dma_tx = false,
#endif
    .dma_rx_stop_on_err = false,
};

POSSIBLY_UNUSED
static enum HAL_UART_ID_T trace_uart = HAL_UART_ID_QTY;
#endif

static enum HAL_TRACE_TRANSPORT_T trace_transport = HAL_TRACE_TRANSPORT_QTY;

// in some test scenario,we need disable trace output
static bool hal_trace_output_enabled = true;

static uint16_t trace_seq;

POSSIBLY_UNUSED
static const char newline[] = NEW_LINE_STR;

#ifdef CRASH_DUMP_ENABLE
static HAL_TRACE_CRASH_DUMP_CB_T crash_dump_cb_list[HAL_TRACE_CRASH_DUMP_MODULE_END];
static bool in_crash_dump = false;
#ifdef TRACE_TO_APP
static HAL_TRACE_APP_NOTIFY_T app_notify_cb[HAL_TRACE_APP_REG_ID_QTY];
static HAL_TRACE_APP_OUTPUT_T app_output_cb[HAL_TRACE_APP_REG_ID_QTY];
static HAL_TRACE_APP_OUTPUT_T app_crash_custom_cb = NULL;
static HAL_TRACE_APP_FLUSH_T app_flush_cb = NULL;
static bool app_output_cb_valid = false;
static bool app_output_enabled =
#ifdef TRACE_TO_APP_INIT_ON
    true;
#else
    false;
#endif

static void hal_trace_app_output_callback(const unsigned char *buf, unsigned int buf_len);
#endif // TRACE_TO_APP
#endif // CRASH_DUMP_ENABLE

#ifdef CP_TRACE_ENABLE
static uint8_t memsc_lock_cnt[2];
#ifdef CP_MEMSC_TIMEOUT_CHECK
static uint8_t memsc_timeout[2];
#endif
#if (TRACE_BUF_SIZE > 0)
static HAL_TRACE_BUF_CTRL_T cp_buffer_cb = NULL;
static bool cp_buffer_cb_running;
#endif
#ifdef CRASH_DUMP_ENABLE
static HAL_TRACE_APP_NOTIFY_T cp_notify_cb = NULL;
#endif
#endif

#ifdef TRACE_GLOBAL_TAG
#ifndef TRACE_MAX_TAG_CB
#define TRACE_MAX_TAG_CB  3
#endif
static HAL_TRACE_GLOBAL_TAG_CB_T gbl_tag_cb[TRACE_MAX_TAG_CB] = { NULL, };
#endif

#ifdef AUDIO_DEBUG
static const char trace_head_buf[] = "[trace]";
#endif

static const char bt_title[] = "Possible Backtrace:" NEW_LINE_STR;

#if (TRACE_MODULE_LEVEL > 0)
#if (TRACE_MODULE_LEVEL == 1)
static enum TR_LEVEL_T trace_max_level;
static uint32_t trace_mod_map[(TR_MODULE_QTY + 31) / 32];
#else
static uint8_t trace_mod_map[TR_MODULE_QTY];
STATIC_ASSERT(TR_LEVEL_QTY <= (1 << (8 * sizeof(trace_mod_map[0]))), "trace_mod_map[n] size too small");
#endif
#endif

POSSIBLY_UNUSED
static bool hal_trace_is_uart_transport(enum HAL_TRACE_TRANSPORT_T transport)
{
    if (
#ifdef UART0_BASE
            transport == HAL_TRACE_TRANSPORT_UART0 ||
#endif
#ifdef UART1_BASE
            transport == HAL_TRACE_TRANSPORT_UART1 ||
#endif
#ifdef UART2_BASE
            transport == HAL_TRACE_TRANSPORT_UART2 ||
#endif
#ifdef UART3_BASE
            transport == HAL_TRACE_TRANSPORT_UART3 ||
#endif
#ifdef UART4_BASE
            transport == HAL_TRACE_TRANSPORT_UART4 ||
#endif
            false
            ) {
        return true;
    }
    return false;
}

#if (TRACE_BUF_SIZE > 0)

#ifdef TRACE_CPU_IDLE_OUTPUT

static void hal_trace_uart_idle_send(void)
{
    int i;
    uint32_t lock;
    uint32_t wptr, rptr;

    lock = int_lock();
    wptr = trace.wptr;
    rptr = trace.rptr;
    int_unlock(lock);

    if (wptr == rptr) {
        return;
    }

    if (wptr < rptr) {
        for (i = rptr; i < TRACE_BUF_SIZE; i++) {
            hal_uart_blocked_putc(trace_uart, trace.buf[i]);
        }
        rptr = 0;
    }

    for (i = rptr; i < wptr; i++) {
        hal_uart_blocked_putc(trace_uart, trace.buf[i]);
    }

    trace.rptr = wptr;
}

#else // !TRACE_CPU_IDLE_OUTPUT

static void hal_trace_uart_dma_send(void)
{
    uint32_t wptr, rptr;
    uint32_t sends[2] = { 0, 0, };
    uint32_t size = 0;
    uint32_t total_size[2] = { 0, 0, };
    uint32_t desc_idx = 0;
    int last_desc = 0;
    uint32_t lock;
    enum HAL_DMA_RET_T ret;

    lock = int_lock();

    // There is a race condition if we do not check s/w flag, but only check the h/w status.
    // [e.g., hal_dma_chan_busy(dma_cfg.ch)]
    // When the DMA is done, but DMA IRQ handler is still pending due to interrupt lock
    // or higher priority IRQ, it will have a chance to send the same content twice.
    if (trace.sending) {
        goto _exit;
    }

    wptr = trace.wptr;
    rptr = trace.rptr;

    if (wptr == rptr) {
        goto _exit;
    }

    if (wptr > rptr) {
        sends[0] = wptr - rptr;
    } else {
        sends[0] = TRACE_BUF_SIZE - rptr;
        sends[1] = wptr;
    }

    size = HAL_DMA_MAX_DESC_XFER_SIZE;
    while (sends[0] > size && desc_idx < (ARRAY_SIZE(dma_desc) - 1)) {
        dma_cfg.src_tsize = size;
        dma_cfg.src = (uint32_t)&trace.buf[rptr + total_size[0]];
        hal_dma_init_desc(&dma_desc[desc_idx], &dma_cfg, &dma_desc[desc_idx + 1], 0);
        total_size[0] += size;
        sends[0] -= size;
        desc_idx++;
    }
    if (sends[1] == 0 || desc_idx == (ARRAY_SIZE(dma_desc) - 1)) {
        last_desc = 1;
    }
    size = MIN(sends[0], HAL_DMA_MAX_DESC_XFER_SIZE);
    dma_cfg.src_tsize = size;
    dma_cfg.src = (uint32_t)&trace.buf[rptr + total_size[0]];
    hal_dma_init_desc(&dma_desc[desc_idx], &dma_cfg, last_desc ? NULL : &dma_desc[desc_idx + 1], last_desc);
    total_size[0] += size;

    if (!last_desc) {
        desc_idx++;
        size = HAL_DMA_MAX_DESC_XFER_SIZE;
        while (sends[1] > size && desc_idx < (ARRAY_SIZE(dma_desc) - 1)) {
            dma_cfg.src_tsize = size;
            dma_cfg.src = (uint32_t)&trace.buf[total_size[1]];
            hal_dma_init_desc(&dma_desc[desc_idx], &dma_cfg, &dma_desc[desc_idx + 1], 0);
            total_size[1] += size;
            sends[1] -= size;
            desc_idx++;
        }
        size = MIN(sends[1], HAL_DMA_MAX_DESC_XFER_SIZE);
        dma_cfg.src_tsize = size;
        dma_cfg.src = (uint32_t)&trace.buf[total_size[1]];
        hal_dma_init_desc(&dma_desc[desc_idx], &dma_cfg, NULL, 1);
        total_size[1] += size;
        total_size[0] += total_size[1];
    }

    trace.send_bytes = total_size[0];

    ret = hal_dma_sg_start(&dma_desc[0], &dma_cfg);
    if (ret == HAL_DMA_OK) {
        trace.sending = true;
    }

_exit:
    int_unlock(lock);
}

static void hal_trace_uart_xfer_done(uint8_t chan, uint32_t remain_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    uint32_t sent;
    uint32_t remain;
    uint32_t rptr;
    uint32_t lock;

    lock = int_lock();

    if (trace.sending) {
        trace.sending = false;

        sent = trace.send_bytes;
        if (error) {
            remain = hal_dma_get_sg_remain_size(chan);
            if (sent > remain) {
                sent -= remain;
            } else {
                sent = 0;
            }
        }

        rptr = trace.rptr;
        rptr += sent;
        if (rptr >= TRACE_BUF_SIZE) {
            rptr -= TRACE_BUF_SIZE;
        }
        trace.rptr = rptr;
        trace.send_bytes = 0;
    }

    if (trace.pause_cnt == 0) {
        hal_trace_uart_dma_send();
    }

    int_unlock(lock);
}

static void hal_trace_uart_stop_dma_send(void)
{
    uint32_t lock;
    uint32_t remain;
    uint32_t sent;
    uint32_t rptr;

    lock = int_lock();

    if (trace.sending) {
        trace.sending = false;

        if (dma_cfg.ch != HAL_DMA_CHAN_NONE && hal_dma_chan_busy(dma_cfg.ch)) {
            hal_dma_cancel(dma_cfg.ch);
            remain = hal_dma_get_sg_remain_size(dma_cfg.ch);
            sent = trace.send_bytes;
            if (sent > remain) {
                sent -= remain;
            } else {
                sent = 0;
            }

            rptr = trace.rptr;
            rptr += sent;
            if (rptr >= TRACE_BUF_SIZE) {
                rptr -= TRACE_BUF_SIZE;
            }
            trace.rptr = rptr;
            trace.send_bytes = 0;
        }
    }

    int_unlock(lock);
}

#ifdef TRACE_ON_USB
static void hal_trace_usb_tx_done(const void *data, uint32_t size, int error);

static void hal_trace_usb_send()
{
    uint32_t lock;
    uint32_t wptr, rptr;
    uint32_t cnt;
    uint8_t *buf;
    int ret;

    lock = int_lock();

    if (trace.sending) {
        goto _exit;
    }
    if (!usb_serial_connected(USB_TRACE_SERIAL_ID)) {
        goto _exit;
    }

    wptr = trace.wptr;
    rptr = trace.rptr;

    if (wptr == rptr) {
        goto _exit;
    }

    if (wptr < rptr) {
        cnt = TRACE_BUF_SIZE - rptr;
    } else {
        cnt = wptr - rptr;
    }

    buf = &trace.buf[rptr];
    if ((uint32_t)buf & 0x3) {
        if (cnt > 3) {
            cnt = 3;
        }
        buf = (uint8_t *)usb_align_buf;
        buf[0] = trace.buf[rptr];
        if (cnt >= 2) {
            buf[1] = trace.buf[rptr + 1];
        }
        if (cnt >= 3) {
            buf[2] = trace.buf[rptr + 2];
        }
    }
    ret = usb_serial_direct_send(USB_TRACE_SERIAL_ID, buf, cnt, hal_trace_usb_tx_done);
    if (ret == 0) {
        trace.sending = true;
    }

_exit:
    int_unlock(lock);
}

static void hal_trace_usb_tx_done(const void *data, uint32_t size, int error)
{
    uint32_t rptr;
    uint32_t lock;

    lock = int_lock();

    if (trace.sending) {
        trace.sending = false;

        rptr = trace.rptr;
        rptr += size;
        if (rptr >= TRACE_BUF_SIZE) {
            rptr -= TRACE_BUF_SIZE;
        }
        trace.rptr = rptr;
    }

    if (trace.pause_cnt == 0) {
        hal_trace_usb_send();
    }

    int_unlock(lock);
}

static void hal_trace_usb_state_callback(enum USB_SERIAL_STATE_EVENT_T event)
{
    if (event == USB_SERIAL_STATE_TERMINAL_CONNECTED) {
        usb_serial_init_xfer(USB_TRACE_SERIAL_ID, USB_SERIAL_XFER_TYPE_ALL);
        hal_trace_usb_send();
    }
}
#endif // TRACE_ON_USB

#endif // !TRACE_CPU_IDLE_OUTPUT

void hal_trace_send(void)
{
#if defined(CP_IN_SAME_EE) && !defined(CONFIG_SMP)
    // CP cannot configure trace h/w regardless of CP_TRACE_ENABLE
    if (get_cpu_id()) {
        return;
    }
#endif

    if (trace.pause_cnt) {
        return;
    }

    if (0) {
    } else if (hal_trace_is_uart_transport(trace_transport)) {
#ifdef TRACE_CPU_IDLE_OUTPUT
        hal_trace_uart_idle_send();
#else
        hal_trace_uart_dma_send();
#endif
#ifdef TRACE_ON_USB
    } else if (trace_transport == HAL_TRACE_TRANSPORT_USB) {
        hal_trace_usb_send();
#endif
    }
}

#endif // TRACE_BUF_SIZE > 0

int hal_trace_output_linefeed(void)
{
    return hal_trace_output((const unsigned char *)newline, sizeof(newline) - 1);
}

#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
static int hal_trace_transport_open(enum HAL_TRACE_TRANSPORT_T transport)
{
    int ret = 0;

    if (0) {
#ifdef UART0_BASE
    } else if (hal_trace_is_uart_transport(transport)) {
        trace_uart = HAL_UART_ID_0 + (transport - HAL_TRACE_TRANSPORT_UART0);
        ret = hal_uart_open(trace_uart, &uart_cfg);
        if (ret) {
            return ret;
        }

#ifdef TRACE_UART_DMA_OUTPUT
        trace.send_bytes = 0;

        memset(&dma_cfg, 0, sizeof(dma_cfg));
        dma_cfg.dst = 0; // useless
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_8;
        dma_cfg.dst_periph = uart_periph[trace_uart - HAL_UART_ID_0];
        dma_cfg.dst_width = HAL_DMA_WIDTH_BYTE;
        dma_cfg.handler = hal_trace_uart_xfer_done;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_32;
        dma_cfg.src_periph = 0; // useless
        dma_cfg.src_width = HAL_DMA_WIDTH_BYTE;
        dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
        dma_cfg.try_burst = 0;
        dma_cfg.ch = hal_dma_get_chan(dma_cfg.dst_periph, HAL_DMA_HIGH_PRIO);

        ASSERT(dma_cfg.ch != HAL_DMA_CHAN_NONE, "Failed to get DMA channel");
#endif
#endif
#ifdef TRACE_ON_USB
    } else if (transport == HAL_TRACE_TRANSPORT_USB) {
        static const struct USB_SERIAL_CFG_T cdc_cfg = {
#if (TRACE_BUF_SIZE > 0)
            .state_callback = hal_trace_usb_state_callback,
#endif
            .mode = USB_SERIAL_API_NONBLOCKING,
        };

        ret = usb_serial_open(USB_TRACE_SERIAL_ID, &cdc_cfg);
        if (ret) {
            return ret;
        }
#endif
    } else if (transport != HAL_TRACE_TRANSPORT_NULL) {
        ret = -1;
    }

#if (TRACE_BUF_SIZE > 0)
    trace.sending = false;
#endif

    return ret;
}

static void hal_trace_transport_close(void)
{
    if (0) {
    } else if (hal_trace_is_uart_transport(trace_transport)) {
#ifdef TRACE_UART_DMA_OUTPUT
        if (dma_cfg.ch != HAL_DMA_CHAN_NONE) {
            hal_dma_cancel(dma_cfg.ch);
            hal_dma_free_chan(dma_cfg.ch);
            dma_cfg.ch = HAL_DMA_CHAN_NONE;
        }
#endif
        hal_uart_close(trace_uart);
#ifdef TRACE_ON_USB
    } else if (trace_transport == HAL_TRACE_TRANSPORT_USB) {
        usb_serial_cancel_send(USB_TRACE_SERIAL_ID);
        usb_serial_close(USB_TRACE_SERIAL_ID);
#endif
    }
}
#endif // TRACE_CPU_IMM_OUTPUT || TRACE_BUF_SIZE > 0

int hal_trace_open(enum HAL_TRACE_TRANSPORT_T transport)
{
    POSSIBLY_UNUSED int ret;
    POSSIBLY_UNUSED char buf[50];
    POSSIBLY_UNUSED int len;

#ifdef UART1_BASE
#ifdef FORCE_TRACE_UART1
    transport = HAL_TRACE_TRANSPORT_UART1;
#endif
#endif

#ifdef UART2_BASE
#ifdef FORCE_TRACE_UART2
    transport = HAL_TRACE_TRANSPORT_UART2;
#endif
#endif

    if (transport >= HAL_TRACE_TRANSPORT_QTY) {
        return 1;
    }

    if (trace_transport < HAL_TRACE_TRANSPORT_QTY) {
        return hal_trace_switch(transport);
    }

#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
#if (TRACE_BUF_SIZE > 0)
    memcpy(discards_buf, discards_prefix, discards_digit_start);

    trace.wptr = 0;
    trace.rptr = 0;
    trace.discards = 0;
    trace.sending = false;
    trace.in_trace = false;
    trace.wrapped = false;
    trace.pause_cnt = 0;
#endif

    ret = hal_trace_transport_open(transport);
    if (ret) {
        return ret;
    }
#endif // TRACE_CPU_IMM_OUTPUT || TRACE_BUF_SIZE > 0

    trace_transport = transport;

#ifdef CRASH_DUMP_ENABLE
    in_crash_dump = false;
#endif

#if (TRACE_MODULE_LEVEL > 0)
#if (TRACE_MODULE_LEVEL == 1)
    trace_max_level = TR_LEVEL_INFO;
    for (int i = 0; i < ARRAY_SIZE(trace_mod_map); i++) {
        trace_mod_map[i] = ~0;
    }
#else
    for (int i = 0; i < ARRAY_SIZE(trace_mod_map); i++) {
        trace_mod_map[i] = TR_LEVEL_INFO;
    }
#endif
#endif

#ifdef FAULT_DUMP
    NVIC_SetDefaultFaultHandler(hal_trace_fault_handler);
#endif

    // Show build info
    hal_trace_output_linefeed();
    hal_trace_output_linefeed();
    hal_trace_output((unsigned char *)sys_build_info, strlen(sys_build_info));
#ifdef REPO_USED
    if ((uint32_t)__repo_revision_end > (uint32_t)__repo_revision_start) {
        uint32_t repo_rev_len;

        repo_rev_len = (uint32_t)__repo_revision_end - (uint32_t)__repo_revision_start;
#ifndef TRACE_REPO_REVISION
        if (repo_rev_len < 512)
#endif
        {
            hal_trace_output_linefeed();
            hal_trace_output((unsigned char *)__repo_revision_start, repo_rev_len);
        }
    }
#endif
    hal_trace_output_linefeed();

#ifndef CHIP_AS_SUBSYS
    len = format_string(buf, sizeof(buf),
        "------" NEW_LINE_STR "METAL_ID: %u" NEW_LINE_STR "------" NEW_LINE_STR NEW_LINE_STR,
        hal_get_chip_metal_id());
    hal_trace_output((unsigned char *)buf, len);
#endif

#ifdef SHOW_TIME_AT_TRACE_OPEN
    len = format_string(buf, sizeof(buf),
        "CurrentTime: %u ms" NEW_LINE_STR NEW_LINE_STR,
        TICKS_TO_MS(hal_sys_timer_get()));
    hal_trace_output((unsigned char *)buf, len);
#endif

#ifdef PROFILE_ENABLE
    hal_profile_open(HAL_PROFILE_MODE_OVERWRITE);
#endif

    return 0;
}

int hal_trace_switch(enum HAL_TRACE_TRANSPORT_T transport)
{
    int ret = 0;
    uint32_t lock;

    if (transport >= HAL_TRACE_TRANSPORT_QTY) {
        return 1;
    }

    lock = int_lock();

    if (trace_transport >= HAL_TRACE_TRANSPORT_QTY) {
        ret = 1;
        goto _exit;
    }
    if (trace_transport == transport) {
        goto _exit;
    }

#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
    hal_trace_transport_close();

    trace_transport = HAL_TRACE_TRANSPORT_QTY;

    ret = hal_trace_transport_open(transport);
    if (ret) {
        goto _exit;
    }
#endif

    trace_transport = transport;

_exit:
    int_unlock(lock);

    return ret;
}

int hal_trace_close(void)
{
    if (trace_transport >= HAL_TRACE_TRANSPORT_QTY) {
        goto _exit;
    }

#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
    hal_trace_transport_close();
#endif

_exit:
    trace_transport = HAL_TRACE_TRANSPORT_QTY;

    return 0;
}

enum HAL_TRACE_TRANSPORT_T hal_trace_get_transport(void)
{
    return trace_transport;
}

void hal_trace_output_enable(bool en)
{
    hal_trace_output_enabled = en;
}

bool hal_trace_get_output_enable(void)
{
    return hal_trace_output_enabled;
}

int hal_trace_enable_log_module(enum TR_MODULE_T module)
{
#if (TRACE_MODULE_LEVEL > 0)
    if (module >= TR_MODULE_QTY) {
        return 1;
    }

#if (TRACE_MODULE_LEVEL == 1)
    trace_mod_map[module >> 5] |= (1 << (module & 0x1F));
#else
    trace_mod_map[module] = TR_LEVEL_INFO;
#endif
#endif
    return 0;
}

int hal_trace_disable_log_module(enum TR_MODULE_T module)
{
#if (TRACE_MODULE_LEVEL > 0)
    if (module >= TR_MODULE_QTY) {
        return 1;
    }

#if (TRACE_MODULE_LEVEL == 1)
    trace_mod_map[module >> 5] &= ~(1 << (module & 0x1F));
#else
    trace_mod_map[module] = TR_LEVEL_CRITICAL;
#endif
#endif
    return 0;
}

int hal_trace_init_log_module(const void *map, uint32_t bytes)
{
#if (TRACE_MODULE_LEVEL > 0)
    if (map == NULL || bytes == 0) {
        return 1;
    }

    if (bytes > sizeof(trace_mod_map)) {
        bytes = sizeof(trace_mod_map);
    }
    memcpy(trace_mod_map, map, bytes);
#endif
    return 0;
}

int hal_trace_get_log_module(const void **map, uint32_t *bytes)
{
#if (TRACE_MODULE_LEVEL <= 0)
    return 1;
#else
    *map = trace_mod_map;
    *bytes = sizeof(trace_mod_map);
    return 0;
#endif
}

int hal_trace_set_log_module_level(enum TR_MODULE_T module, enum TR_LEVEL_T level)
{
#if (TRACE_MODULE_LEVEL > 0)
    if (module >= TR_MODULE_QTY) {
        return 1;
    }
    if (level >= TR_LEVEL_QTY) {
        return 2;
    }

#if (TRACE_MODULE_LEVEL == 1)
    trace_max_level = level;
#else
    trace_mod_map[module] = level;
#endif
#endif
    return 0;
}

enum TR_LEVEL_T hal_trace_get_log_module_level(enum TR_MODULE_T module)
{
#if (TRACE_MODULE_LEVEL <= 0)
    return TR_LEVEL_QTY;
#elif (TRACE_MODULE_LEVEL == 1)
    return trace_max_level;
#else
    if (module >= TR_MODULE_QTY) {
        return TR_LEVEL_QTY;
    }
    return trace_mod_map[module];
#endif
}

int hal_trace_set_log_level(enum TR_LEVEL_T level)
{
#if (TRACE_MODULE_LEVEL > 0)
    if (level >= TR_LEVEL_QTY) {
        return 2;
    }

#if (TRACE_MODULE_LEVEL == 1)
    trace_max_level = level;
#else
    for (int i = 0; i < ARRAY_SIZE(trace_mod_map); i++) {
        trace_mod_map[i] = level;
    }
#endif
#endif
    return 0;
}

void hal_trace_get_history_buffer(const uint8_t **buf1, uint32_t *len1, const uint8_t **buf2, uint32_t *len2)
{
    uint8_t *b1, *b2;
    uint32_t l1, l2;

    b1 = b2 = NULL;
    l1 = l2 = 0;

#if (TRACE_BUF_SIZE > 0)
    uint32_t lock;
    uint32_t wptr;

    lock = int_lock();

    wptr = trace.wptr;
    if (TRACE_BUF_SIZE > wptr) {
        if (trace.wrapped) {
            b1 = &trace.buf[wptr];
            l1 = TRACE_BUF_SIZE - wptr;
            b2 = &trace.buf[0];
            l2 = wptr;
        } else {
            b1 = &trace.buf[0];
            l1 = wptr;
            b2 = NULL;
            l2 = 0;
        }
    }

    int_unlock(lock);
#endif

    if (buf1) {
        *buf1 = b1;
    }
    if (len1) {
        *len1 = l1;
    }
    if (buf2) {
        *buf2 = b2;
    }
    if (len2) {
        *len2 = l2;
    }
}

int hal_trace_get_avail_buffer_size(uint32_t *avail)
{
#if (TRACE_BUF_SIZE > 0)
    uint32_t wptr, rptr;

    wptr = trace.wptr;
    rptr = trace.rptr;

    if (wptr >= rptr) {
        *avail = TRACE_BUF_SIZE - (wptr - rptr) - 1;
    } else {
        *avail = (rptr - wptr) - 1;
    }

    return 0;
#else
    return -1;
#endif
}

POSSIBLY_UNUSED static uint32_t hal_trace_print_unsigned(char *buf, uint32_t len, uint32_t val)
{
    const uint8_t base = 10;
    char digit[10];
    char *d;
    uint32_t cnt = 0;

    if (len == 0) {
        return 0;
    }

    d = &digit[0];
    do {
        *d++ = (val % base) + '0';
    } while (val /= base);

    do {
        *buf++ = *--d;
        if (++cnt >= len) {
            break;
        }
    } while (d > &digit[0]);

    return cnt;
}

#if (TRACE_BUF_SIZE > 0)
static uint32_t hal_trace_print_discards(uint32_t wptr, uint32_t discards)
{
    char *out;
    uint32_t len;
    uint32_t size;

    if (discards > max_discards) {
        discards = max_discards;
    }

    len = hal_trace_print_unsigned(&discards_buf[discards_digit_start], 5, discards);
    out = &discards_buf[discards_digit_start + len];
#ifdef TRACE_CRLF
    *out++ = '\r';
#endif
    *out++ = '\n';
    len = out - &discards_buf[0];

    size = TRACE_BUF_SIZE - wptr;
    if (size >= len) {
        size = len;
    }
    memcpy(&trace.buf[wptr], &discards_buf[0], size);
    if (size < len) {
        memcpy(&trace.buf[0], &discards_buf[size], len - size);
    }
    wptr += len;
    if (wptr >= TRACE_BUF_SIZE) {
        wptr -= TRACE_BUF_SIZE;
    }
    return wptr;
}

static inline uint32_t hal_trace_get_discards_str_len(void)
{
    return sizeof(discards_buf);
}
#endif

#ifdef AUDIO_DEBUG
static uint32_t hal_trace_print_head(uint32_t wptr)
{
    uint32_t len;
    uint32_t size;

    len = sizeof(trace_head_buf) - 1;

    size = TRACE_BUF_SIZE - wptr;
    if (size >= len) {
        size = len;
    }
    memcpy(&trace.buf[wptr], &trace_head_buf[0], size);
    if (size < len) {
        memcpy(&trace.buf[0], &trace_head_buf[size], len - size);
    }
    wptr += len;
    if (wptr >= TRACE_BUF_SIZE) {
        wptr -= TRACE_BUF_SIZE;
    }
    return wptr;
}

static inline uint32_t hal_trace_get_head_str_len(void)
{
    return sizeof(trace_head_buf) - 1;
}
#endif

#ifdef CP_TRACE_ENABLE
static void hal_trace_cp_lock(uint8_t cpu_id)
{
    // Avoid CPU hangup when the function is re-entered due to hal_trace_app_output_callback()
#ifdef CP_MEMSC_TIMEOUT_CHECK
    uint32_t start_time;
    const uint32_t timeout = MS_TO_TICKS(500);

    if (memsc_lock_cnt[cpu_id] == 0 && memsc_timeout[cpu_id] == 0) {
        start_time = hal_sys_timer_get();
        while (hal_memsc_lock(HAL_MEMSC_ID_SPINLOCK) == 0) {
            if (hal_sys_timer_get() - start_time >= timeout) {
                memsc_timeout[cpu_id] = 1;
                break;
            }
        }
    }
#else
    if (memsc_lock_cnt[cpu_id] == 0) {
        while (hal_memsc_lock(HAL_MEMSC_ID_SPINLOCK) == 0);
    }
#endif
    memsc_lock_cnt[cpu_id]++;
}

static void hal_trace_cp_unlock(uint8_t cpu_id)
{
    memsc_lock_cnt[cpu_id]--;
    if (memsc_lock_cnt[cpu_id] == 0) {
        hal_memsc_unlock(HAL_MEMSC_ID_SPINLOCK);
    }
}

static void hal_trace_cp_force_unlock(void)
{
    uint8_t cpu_id = get_cpu_id() ? 1 : 0;

    if (memsc_lock_cnt[cpu_id]) {
        memsc_lock_cnt[cpu_id] = 0;
        hal_memsc_unlock(HAL_MEMSC_ID_SPINLOCK);
    }
}
#endif

int hal_trace_output(const unsigned char *buf, unsigned int buf_len)
{
    int ret = 0;
    uint32_t lock;
    POSSIBLY_UNUSED uint32_t app_wptr = 0;
#ifdef CP_IN_SAME_EE
    uint8_t cpu_id = get_cpu_id() ? 1 : 0;

#ifndef CP_TRACE_ENABLE
    if (cpu_id) {
        return buf_len;
    }
#endif
#endif

    lock = int_lock();

#ifdef CP_TRACE_ENABLE
    hal_trace_cp_lock(cpu_id);
#endif

#ifdef TRACE_CPU_IMM_OUTPUT

    if (0) {
    } else if (hal_trace_is_uart_transport(trace_transport)) {
        for (uint32_t i = 0; i < buf_len; i++) {
            hal_uart_blocked_putc(trace_uart, buf[i]);
        }
    }

#elif (TRACE_BUF_SIZE > 0)
    // Avoid troubles when NMI occurs during trace
    if (!trace.in_trace) {
        uint32_t avail;
        uint32_t out_len;
        uint32_t size;
        uint32_t wptr, rptr;

        trace.in_trace = true;

        wptr = trace.wptr;
        rptr = trace.rptr;

        if (wptr >= rptr) {
            avail = TRACE_BUF_SIZE - (wptr - rptr) - 1;
        } else {
            avail = (rptr - wptr) - 1;
        }

        out_len = buf_len;
#ifdef AUDIO_DEBUG
        out_len += hal_trace_get_head_str_len();
#endif
        if (trace.discards) {
            out_len += hal_trace_get_discards_str_len();
        }

        if (avail < out_len) {
            ret = 1;
            if (trace.discards < (1 << (sizeof(trace.discards) * 8)) - 1) {
                trace.discards++;
            }
#ifdef CP_TRACE_ENABLE
#if defined(TRACE_UART_DMA_OUTPUT) || defined(TRACE_ON_USB)
            // CP might have filled up the whole buffer
            hal_trace_send();
#endif
#endif
        } else {
#ifdef AUDIO_DEBUG
            wptr = hal_trace_print_head(wptr);
#endif

            if (trace.discards) {
                wptr = hal_trace_print_discards(wptr, trace.discards);
                trace.discards = 0;
            }

            size = TRACE_BUF_SIZE - wptr;
            if (size >= buf_len) {
                size = buf_len;
            }
            memcpy(&trace.buf[wptr], &buf[0], size);
            if (size < buf_len) {
                memcpy(&trace.buf[0], &buf[size], buf_len - size);
            }
            wptr += buf_len;
            if (wptr >= TRACE_BUF_SIZE) {
                wptr -= TRACE_BUF_SIZE;
                trace.wrapped = true;
            }
            trace.wptr = wptr;
#if defined(TRACE_UART_DMA_OUTPUT) || defined(TRACE_ON_USB)
            hal_trace_send();
#endif
        }

        trace.in_trace = false;

#ifdef CP_TRACE_ENABLE
        if (cpu_id) {
            if (cp_buffer_cb && !cp_buffer_cb_running) {
                cp_buffer_cb_running = true;
                if (avail < out_len) {
                    cp_buffer_cb(HAL_TRACE_BUF_STATE_FULL);
                } else if (avail - out_len < TRACE_NEAR_FULL_THRESH) {
                    cp_buffer_cb(HAL_TRACE_BUF_STATE_NEAR_FULL);
                }
                cp_buffer_cb_running = false;
            }
        } else {
            app_wptr = wptr;
        }
#endif
    }
#endif // TRACE_BUF_SIZE > 0

#if defined(CP_TRACE_ENABLE) && (TRACE_BUF_SIZE > 0)
    hal_trace_cp_unlock(cpu_id);
#endif

#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP)
    bool app_output;

    app_output = app_output_cb_valid && app_output_enabled;
#if defined(CP_TRACE_ENABLE) && (TRACE_BUF_SIZE > 0)
    if (cpu_id) {
        // CP trace has been in buffer and will be output along with MCU trace
        app_output = false;
    }
#endif

    if (app_output) {
        app_output_enabled = false;
#if defined(CP_TRACE_ENABLE) && (TRACE_BUF_SIZE > 0)
        if (app_wptr < trace.app_rptr) {
            hal_trace_app_output_callback(&trace.buf[trace.app_rptr], TRACE_BUF_SIZE - trace.app_rptr);
            trace.app_rptr = 0;
        }
        if (app_wptr > trace.app_rptr) {
            hal_trace_app_output_callback(&trace.buf[trace.app_rptr], app_wptr - trace.app_rptr);
            trace.app_rptr = app_wptr;
        }
#else
        hal_trace_app_output_callback(buf, buf_len);
#endif
        app_output_enabled = true;
    }
#endif

#if defined(CP_TRACE_ENABLE) && !(TRACE_BUF_SIZE > 0)
    hal_trace_cp_unlock(cpu_id);
#endif

#if defined(CP_TRACE_ENABLE) && defined(CP_MEMSC_TIMEOUT_CHECK)
    if (memsc_timeout[cpu_id] == 1) {
        memsc_timeout[cpu_id] = 2;
        ASSERT(false, "TRACE-%u: Wait memsc timeout", cpu_id);
    }
#endif

    int_unlock(lock);

    return ret ? 0 : buf_len;
}

#ifdef USE_TRACE_ID
#include "hal_trace_id.h"

STATIC_ASSERT(TRACE_ID_STR_MAX_SIZE <= (1 << LOG_HDR_ADDR_BITS), "TRACE_ID_STR_MAX_SIZE too large");

extern uint8_t __rodata_str_start__[];
extern uint8_t __rodata_str_end__[];

struct LOG_FRAME_T {
    struct LOG_HDR_T hdr;
    uint32_t arg[TRACE_ID_MAX_ARG_NUM];
};

void hal_trace_set_tag(char *buf, uint32_t value)
{
    struct LOG_HDR_T *hdr = (struct LOG_HDR_T *)buf;
    hdr->tag = value;
}

uint32_t hal_trace_get_tag(char *buf)
{
    struct LOG_HDR_T *hdr = (struct LOG_HDR_T *)buf;
    return hdr->tag;
}

static int hal_trace_format_id(uint32_t seq, uint32_t attr, struct LOG_FRAME_T *log, const char *fmt, va_list ap)
{
    uint8_t num;
    POSSIBLY_UNUSED int is_cp = 0;

#ifdef CP_TRACE_ENABLE
    is_cp = get_cpu_id();
#endif

    num = GET_BITFIELD(attr, TR_ATTR_ARG_NUM);
    if (num > TRACE_ID_MAX_ARG_NUM) {
        num = TRACE_ID_MAX_ARG_NUM;
    }
    for (int i = 0; i < num; i++) {
        log->arg[i] = va_arg(ap, unsigned long);
    }

    memset(&log->hdr, 0, sizeof(log->hdr));
    log->hdr.magic = TRACE_ID_MAGIC;
    // Header length is not counting magic bytes
    log->hdr.len = sizeof(log->hdr) - OFFSETOF(struct LOG_HDR_T, len) + num * 4;
    //log->hdr.ver = 0;
    log->hdr.time = TRACE_GET_CUR_TIME();

#ifdef CP_TRACE_ENABLE
    if (is_cp) {
        log->hdr.tag = TAG_VAL_CPUID(1);
    } else
#endif
    {
#ifdef TRACE_GLOBAL_TAG
        uint8_t gbl_index = 0;

        while ((gbl_index < TRACE_MAX_TAG_CB) && gbl_tag_cb[gbl_index]) {
            gbl_tag_cb[gbl_index]((void *)&(log->hdr), 0);
            gbl_index++;
        }
#endif
    }

    log->hdr.attr =
        ATTR_VAL_LEVEL(GET_BITFIELD(attr, TR_ATTR_LEVEL)) |
        ATTR_VAL_MOD(GET_BITFIELD(attr, TR_ATTR_MOD)) |
        ((attr & TR_ATTR_NO_LF) ? ATTR_VAL_NO_LF : 0) |
        ((attr & TR_ATTR_NO_TS) ? ATTR_VAL_NO_TS : 0);

    log->hdr.seq = seq;

    if (in_isr()) {
        log->hdr.is_irq = 1;
        log->hdr.task = (uint8_t)NVIC_GetCurrentActiveIRQ();
#ifdef RTOS
    } else if (!is_cp) {
        log->hdr.task =
            osGetThreadIntId();
#endif
    }

#if defined(TRACE_STR_SECTION) && !(defined(ROM_BUILD) || defined(PROGRAMMER) || defined(FPGA))
    if ((uint32_t)fmt >= (uint32_t)TRACE_ID_STR_OFFSET) {
        log->hdr.addr = (uint32_t)fmt - (uint32_t)TRACE_ID_STR_OFFSET;
    } else
#endif
    {
        log->hdr.in_rodata = 1;
        log->hdr.addr = (uint32_t)fmt - (uint32_t)__rodata_str_start__;
    }

    return sizeof(log->hdr) + sizeof(log->arg[0]) * num;
}
#endif // USE_TRACE_ID

#if defined(__NuttX__) && defined(CONFIG_ARCH_CHIP_DEBUG_H)
WEAK
#endif
int hal_trace_print_time(uint32_t seq, enum TR_LEVEL_T level, enum TR_MODULE_T module, char *buf, unsigned int size)
{
#ifdef TRACE_TIME_STAMP
#ifdef CONFIG_SMP
#define PRINT_CPU_ID
#elif (TRACE_MODULE_LEVEL > 0)
#define PRINT_MODULE_LEVEL
#endif
#ifdef PRINT_MODULE_LEVEL
    static const char level_ch[] = {
#ifdef TRACE_LEVEL_LIST
        TRACE_LEVEL_LIST
#else
        'C', 'E', 'W', 'N', 'I', 'D', 'V', '-',
#endif
    };
    STATIC_ASSERT(ARRAY_SIZE(level_ch) == 8, "Bad trace level num in the list");
    const char *mod_name;
    int i;
#endif
    char ctx[10];
    int len;

#ifdef CRASH_DUMP_ENABLE
    if (in_crash_dump) {
        return 0;
    }
#endif

#ifdef SIMU
    // Avoid undefined value processing
    memset(ctx, 0, sizeof(ctx));
#endif

    len = 0;
    len += format_string(&buf[len], size - len, "%4u/%9u/", seq, (unsigned)TRACE_GET_CUR_TIME());
#ifdef TRACE_GLOBAL_TAG
    uint8_t gbl_index = 0;

    while ((gbl_index < TRACE_MAX_TAG_CB) && gbl_tag_cb[gbl_index] && (size > len)) {
#if defined(CP_TRACE_ENABLE) && !defined(CONFIG_SMP)
        if (get_cpu_id() == 0)
#endif
        {
            len += gbl_tag_cb[gbl_index](&buf[len], size - len);
        }
        gbl_index++;
    }
#endif
#ifdef PRINT_MODULE_LEVEL
    if (size > len + 2) {
        buf[len++] = level_ch[level];
        buf[len++] = '/';
    }
    if (size > len + 7) {
        mod_name = hal_trace_get_log_module_desc(module);
        if (mod_name) {
            for (i = 0; i < 6; i++) {
                if (mod_name[i] == '\0') {
                    break;
                }
                buf[len++] = mod_name[i];
            }
        } else {
            buf[len++] = 'M';
            i = hal_trace_print_unsigned(&buf[len], 5, module);
            len += i;
            i++;
        }
        for (; i < 6; i++) {
            buf[len++] = ' ';
        }
        buf[len++] = '/';
    }
#endif
#ifdef PRINT_CPU_ID
    if (size > len) {
        len += format_string(&buf[len], size - len, "C%u/", get_cpu_id());
    }
#endif
    if (size > len) {
        if (0) {
#if defined(CP_TRACE_ENABLE) && !defined(CONFIG_SMP)
        } else if (get_cpu_id()) {
            ctx[0] = ' ';
            ctx[1] = ' ';
            ctx[2] = 'C';
            ctx[3] = 'P';
            ctx[4] = '\0';
#endif
        } else if (in_isr()) {
            uint32_t ctx_len;

            ctx_len = format_string(ctx, sizeof(ctx), "%3d", NVIC_GetCurrentActiveIRQ());
            if (ctx_len + 1 < ARRAY_SIZE(ctx)) {
                ctx[ctx_len] = 'E';
                ctx[ctx_len + 1] = '\0';
            } else {
                ctx[ARRAY_SIZE(ctx) - 2] = '.';
                ctx[ARRAY_SIZE(ctx) - 1] = '\0';
            }
        } else {
#ifdef RTOS
            format_string(ctx, sizeof(ctx), "%4u", osGetThreadIntId());
#else
            ctx[0] = ' ';
            ctx[1] = ' ';
            ctx[2] = ' ';
            ctx[3] = '0';
            ctx[4] = '\0';
#endif
        }
        ctx[ARRAY_SIZE(ctx) - 1] = '\0';
        len += format_string(&buf[len], size - len, "%s | ", ctx);
    }
    return len;
#else // !TRACE_TIME_STAMP
    return 0;
#endif // !TRACE_TIME_STAMP
}

#if !(defined(__NuttX__) && !defined(CONFIG_ARCH_CHIP_DEBUG_H))
static inline
#endif
int hal_trace_format_va(uint32_t attr, char *buf, unsigned int size, const char *fmt, va_list ap)
{
    int len;

    len = vsnprintf(&buf[0], size, fmt, ap);
    if (len < 0) {
        len = 0;
    } else if (len >= size) {
        len = (size > 1) ? (size - 1) : 0;
    }
    if ((attr & TR_ATTR_NO_LF) == 0) {
#ifdef TRACE_CRLF
        if (size < 2) {
            len = 0;
        } else if (len + 2 > size && size >= 2) {
            len = size - 2;
        }
        if (len + 2 <= size) {
            buf[len++] = '\r';
            buf[len++] = '\n';
        }
#else
        if (len + 1 > size && size >= 1) {
            len = size - 1;
        }
        if (len + 1 <= size) {
            buf[len++] = '\n';
        }
#endif
    }
    return len;
}

__STATIC_FORCEINLINE int hal_trace_filter_log_module_level(enum TR_MODULE_T module, enum TR_LEVEL_T level)
{
#if (TRACE_MODULE_LEVEL > 0)
#ifdef CRASH_DUMP_ENABLE
    if (!in_crash_dump)
#endif
    {
#if (TRACE_MODULE_LEVEL == 1)
        if (level > trace_max_level) {
            return 0;
        }
        if (level > TR_LEVEL_CRITICAL && (trace_mod_map[module >> 5] & (1 << (module & 0x1F))) == 0) {
            return 0;
        }
#else
        if (level > trace_mod_map[module]) {
            return 0;
        }
#endif
    }
#endif
    return 1;
}

int hal_trace_printf_internal(uint32_t attr, const char *fmt, va_list ap)
{
#ifdef USE_TRACE_ID
    union LOG_BUF_T {
        char buf[TRACE_PRINTF_LEN];
        struct LOG_FRAME_T frame;
    };

    union LOG_BUF_T log_buf;
    char *buf = (char *)&log_buf;
    const uint32_t max_buf_len = sizeof(log_buf);
#else
    char buf[TRACE_PRINTF_LEN];
    const uint32_t max_buf_len = sizeof(buf);
#endif
    int len = 0;
    uint32_t lock;
    uint32_t seq;
    enum TR_LEVEL_T level;
    enum TR_MODULE_T module;

#if (TRACE_MODULE_LEVEL > 0)
    level = GET_BITFIELD(attr, TR_ATTR_LEVEL);
    module = GET_BITFIELD(attr, TR_ATTR_MOD);

    if (!hal_trace_filter_log_module_level(module, level)) {
        return 0;
    }
#else
    level = TR_LEVEL_INFO;
    module = TR_MODULE_NONE;
#endif

#ifdef CP_IN_SAME_EE
    uint8_t cpu_id = get_cpu_id() ? 1 : 0;

#ifndef CP_TRACE_ENABLE
    if (cpu_id) {
        return 0;
    }
#endif
#endif

    if (attr & TR_ATTR_NO_TS) {
        seq = 0;
    } else {
        lock = int_lock();
#if defined(CP_IN_SAME_EE) && defined(CP_TRACE_ENABLE)
        hal_trace_cp_lock(cpu_id);
#endif
#ifdef USE_TRACE_ID
        seq = trace_seq++;
#else
        seq = trace_seq + 1;
        if (seq > 9999) {
            seq = 0;
        }
        trace_seq = seq;
#endif
#if defined(CP_IN_SAME_EE) && defined(CP_TRACE_ENABLE)
        hal_trace_cp_unlock(cpu_id);
#endif
        int_unlock(lock);
    }

#ifdef SIMU
    // Avoid undefined value processing
    memset(buf, 0, max_buf_len);
#endif

#ifdef USE_TRACE_ID
    if (
#if defined(TRACE_STR_SECTION) && !(defined(ROM_BUILD) || defined(PROGRAMMER) || defined(FPGA))
            ((uint32_t)fmt >= (uint32_t)TRACE_ID_STR_OFFSET) ||
#endif
            ((attr & TR_ATTR_NO_ID) == 0 &&
            (uint32_t)fmt >= (uint32_t)__rodata_str_start__ &&
            (uint32_t)fmt < (uint32_t)__rodata_str_end__)
            ) {
        len = hal_trace_format_id(seq, attr, &log_buf.frame, fmt, ap);
    } else
#endif
    {
        len = 0;
        if ((attr & TR_ATTR_NO_TS) == 0) {
            len += hal_trace_print_time(seq, level, module, &buf[len], max_buf_len - len);
        }
        len += hal_trace_format_va(attr, &buf[len], max_buf_len - len, fmt, ap);
    }

    return hal_trace_output((unsigned char *)buf, len);
}

#if defined(__NuttX__) && !defined(CONFIG_ARCH_CHIP_DEBUG_H)
WEAK
#endif
int hal_trace_printf(uint32_t attr, const char *fmt, ...)
{
    int ret;
    va_list ap;

#if defined(CP_IN_SAME_EE) && !defined(CP_TRACE_ENABLE)
    if (get_cpu_id()) {
        return 0;
    }
#endif

    // In some test scenario, we need disable trace output
#ifdef CRASH_DUMP_ENABLE
    if (!in_crash_dump)
#endif
    {
        if (!hal_trace_output_enabled) {
            return 0;
        }
    }

    if (attr & TR_ATTR_IMM) {
        hal_trace_flush_buffer();
    }

    va_start(ap, fmt);
    ret = hal_trace_printf_internal(attr, fmt, ap);
    va_end(ap);

    if (attr & TR_ATTR_IMM) {
        hal_trace_flush_buffer();
    }

    return ret;
}

int hal_trace_dump_ex(uint32_t attr, const char *fmt, unsigned int size, unsigned int count, const void *buffer)
{
    char buf[TRACE_DUMP_LEN];
    int len = 0, n = 0, i = 0;

    if (!hal_trace_output_enabled) {
        return 0;
    }

#if (TRACE_MODULE_LEVEL > 0)
    enum TR_LEVEL_T level;
    enum TR_MODULE_T module;

    level = GET_BITFIELD(attr, TR_ATTR_LEVEL);
    module = GET_BITFIELD(attr, TR_ATTR_MOD);

    if (!hal_trace_filter_log_module_level(module, level)) {
        return 0;
    }
#endif

#if defined(CP_IN_SAME_EE) && !defined(CP_TRACE_ENABLE)
    if (get_cpu_id()) {
        return 0;
    }
#endif

    switch (size) {
    case sizeof(uint32_t):
        while(i < count && len < sizeof(buf)) {
            len += format_string(&buf[len], sizeof(buf) - len, fmt, *(uint32_t *)((uint32_t *)buffer + i));
            i++;
        }
        break;
    case sizeof(uint16_t):
        while(i < count && len < sizeof(buf)) {
            len += format_string(&buf[len], sizeof(buf) - len, fmt, *(uint16_t *)((uint16_t *)buffer + i));
            i++;
        }
        break;
    case sizeof(uint8_t):
    default:
        while(i < count && len < sizeof(buf)) {
            len += format_string(&buf[len], sizeof(buf) - len, fmt, *(uint8_t *)((uint8_t *)buffer + i));
            i++;
        }
        break;
    }

#ifdef TRACE_CRLF
    if (sizeof(buf) < 2) {
        len = 0;
    } else if (len + 2 > sizeof(buf) && sizeof(buf) >= 2) {
        len = sizeof(buf) - 2;
    }
    if (len + 2 <= sizeof(buf)) {
        buf[len++] = '\r';
        buf[len++] = '\n';
    }
#else
    if (len + 1 > sizeof(buf) && sizeof(buf) >= 1) {
        len = sizeof(buf) - 1;
    }
    if (len + 1 <= sizeof(buf)) {
        buf[len++] = '\n';
    }
#endif

    if (attr & TR_ATTR_IMM) {
        hal_trace_flush_buffer();
    }

    n = hal_trace_output((unsigned char *)buf, len);

    if (attr & TR_ATTR_IMM) {
        hal_trace_flush_buffer();
    }

    return n;
}

int hal_trace_dump(const char *fmt, unsigned int size, unsigned int count, const void *buffer)
{
    return hal_trace_dump_ex(0, fmt, size, count, buffer);
}

int hal_trace_busy(void)
{
#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
    if (hal_trace_is_uart_transport(trace_transport)) {
        if (hal_uart_opened(trace_uart)) {
            return hal_uart_busy(trace_uart);
        }
    }
#endif
    return 0;
}

int hal_trace_pause(void)
{
#if (TRACE_BUF_SIZE > 0)
    int ret = 0;
    uint32_t lock;

    lock = int_lock();
    if (trace.pause_cnt == 0) {
        if (0) {
        } else if (hal_trace_is_uart_transport(trace_transport)) {
#ifdef TRACE_UART_DMA_OUTPUT
            hal_trace_uart_stop_dma_send();
#endif
            hal_uart_pause(trace_uart, HAL_UART_XFER_TYPE_TX);
#ifdef TRACE_ON_USB
        } else if (trace_transport == HAL_TRACE_TRANSPORT_USB) {
            usb_serial_cancel_send(USB_TRACE_SERIAL_ID);
            usb_serial_init_xfer(USB_TRACE_SERIAL_ID, USB_SERIAL_XFER_TYPE_TX);
#endif
        }
    }
    trace.pause_cnt++;
    if (trace.pause_cnt == 0) {
        trace.pause_cnt--;
        ret = 1;
    }
    int_unlock(lock);

    return ret;
#else
    return 0;
#endif
}

int hal_trace_continue(void)
{
#if (TRACE_BUF_SIZE > 0)
    int ret = 0;
    uint32_t lock;

    lock = int_lock();
    if (trace.pause_cnt == 0) {
        ret = 1;
    } else {
        trace.pause_cnt--;
        if (trace.pause_cnt == 0) {
            if (hal_trace_is_uart_transport(trace_transport)) {
                hal_uart_continue(trace_uart, HAL_UART_XFER_TYPE_TX);
            }
#if defined(TRACE_UART_DMA_OUTPUT) || defined(TRACE_ON_USB)
            hal_trace_send();
#endif
        }
    }
    int_unlock(lock);

    return ret;
#else
    return 0;
#endif
}

static void hal_trace_force_continue(void)
{
#if (TRACE_BUF_SIZE > 0)
    if (trace.pause_cnt) {
        // Allow to flush buffer
        trace.pause_cnt = 0;
        if (hal_trace_is_uart_transport(trace_transport)) {
            hal_uart_continue(trace_uart, HAL_UART_XFER_TYPE_TX);
        }
#if defined(TRACE_UART_DMA_OUTPUT) || defined(TRACE_ON_USB)
        hal_trace_send();
#endif
    }
#endif
}

#if (TRACE_BUF_SIZE > 0)
static void hal_trace_uart_flush_buffer(void)
{
#ifdef TRACE_UART_DMA_OUTPUT
    enum HAL_DMA_RET_T dma_ret;

    while (hal_dma_chan_busy(dma_cfg.ch));
    dma_ret = hal_dma_irq_run_chan(dma_cfg.ch);
    if (dma_ret != HAL_DMA_OK) {
        hal_trace_send();
    }
#else
    hal_trace_send();
#endif
}

#ifdef TRACE_ON_USB
static int hal_trace_usb_flush_buffer(void)
{
    return usb_serial_irq_run(USB_TRACE_SERIAL_ID);
}
#endif
#endif // (TRACE_BUF_SIZE > 0)

int hal_trace_flush_buffer(void)
{
#if defined(CP_IN_SAME_EE) && !defined(CP_TRACE_ENABLE)
    if (get_cpu_id()) {
        return 0;
    }
#endif

    int ret = 0;
#if (TRACE_BUF_SIZE > 0)
    uint32_t lock;
    uint32_t time;
    bool uart_en;
    bool usb_en = false;
    uint32_t timeout = TRACE_FLUSH_TIMEOUT_UART;

    uart_en = hal_trace_is_uart_transport(trace_transport);
#ifdef TRACE_ON_USB
    usb_en = (trace_transport == HAL_TRACE_TRANSPORT_USB);
    if (usb_en) {
        timeout = TRACE_FLUSH_TIMEOUT_USB;
    }
#endif

    if (!uart_en && !usb_en) {
        ret = -1;
        goto _exit;
    }

#ifdef CP_TRACE_ENABLE
    if (get_cpu_id()) {
        if (cp_buffer_cb) {
            cp_buffer_cb(HAL_TRACE_BUF_STATE_FLUSH);
        }
        return 0;
    }
#endif

    lock = int_lock();

    if (trace.pause_cnt == 0) {
        time = hal_sys_timer_get();
        while ((ret = (trace.wptr != trace.rptr)) &&
                (hal_sys_timer_get() - time) < timeout) {
#ifdef TRACE_ON_USB
            if (usb_en) {
                int flush_ret;

                flush_ret = hal_trace_usb_flush_buffer();
                if (flush_ret) {
                    break;
                }
            } else
#endif
            {
                hal_trace_uart_flush_buffer();
            }
        }
    }

    int_unlock(lock);

_exit:;
#endif

#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP)
    bool flush_en = true;

    if (in_crash_dump) {
        flush_en = false;
    }
#ifdef CP_TRACE_ENABLE
    if (get_cpu_id()) {
        flush_en = false;
    }
#endif
    if (flush_en && app_flush_cb) {
        app_flush_cb();
    }
#endif

    return ret;
}

int hal_trace_flush_output(void)
{
#if defined(CP_IN_SAME_EE) && !defined(CP_TRACE_ENABLE)
    if (get_cpu_id()) {
        return 0;
    }
#endif

    int ret = 0;
#if (TRACE_BUF_SIZE > 0)
    uint32_t lock;
    uint32_t time;
    int busy;

#ifdef TRACE_ON_USB
    if (trace_transport == HAL_TRACE_TRANSPORT_USB) {
        return hal_trace_flush_buffer();
    }
#endif

    lock = int_lock();

    ret = hal_trace_flush_buffer();

    time = hal_sys_timer_get();
    while ((busy = hal_trace_busy()) && (hal_sys_timer_get() - time) < TRACE_FLUSH_TIMEOUT_UART);

    int_unlock(lock);

    ret = (ret || busy);
#endif

    return ret;
}

static bool hal_trace_is_call_inst(uint32_t addr)
{
    uint32_t ofs = addr % 4;
    uint32_t inst;
    uint32_t lo, hi;
    volatile uint32_t *ptr;

    if (ofs) {
        ptr = (uint32_t*)(addr - ofs);
        lo = *ptr;
        hi = *(ptr + 1);
        XT_SSA8L(ofs);
        inst = XT_SRC(hi, lo);
    } else {
        inst = *(uint32_t*)addr;
    }

    inst &= 0x00FFFFFF;

    // CALL Instruction
    // OFFSET: 23 22 21 20 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // VALUE :  -  -  -  -  -  -  -  -  -  -  -  -  -  -  -  -  -  -  -  -  0  1  0  1

    if ((inst & 0xF) == 0x5) {
        return true;
    }

    // CALLx Instruction
    // OFFSET: 23 22 21 20 19 18 17 16 15 14 13 12 11 10 09 08 07 06 05 04 03 02 01 00
    // VALUE :  0  0  0  0  0  0  0  0  0  0  0  0  -  -  -  -  1  1  -  -  0  0  0  0

    if ((inst & ~0xF30) == 0xC0) {
        return true;
    }

    return false;
}

uint32_t hal_trace_get_backtrace_addr(uint32_t addr)
{
    uint32_t mask = 0, cause = 0;

    if (addr & 0xC0000000) {
        /* Top two bits of a0 (return address) specify window increment.
            * Overwrite to map to address space.
            */
        if (cause != EXCCAUSE_INSTR_PROHIBITED) {
            addr = (addr & 0x3fffffff) | mask;
        } else {
            addr = (addr & 0x3fffffff) | 0x40000000;
        }
    }

    if (!hal_trace_address_executable(addr)) {
        return 0;
    }

    /* Minus 3 to get PC of previous instruction
        * (i.e. instruction executed before return address)
        */
    addr -= 3;

    if (!hal_trace_is_call_inst(addr)) {
        return 0;
    }

    return addr;
}

uint32_t hal_trace_get_next_backtrace_sp(uint32_t *cur_sp)
{
    uint32_t next_sp = 0;

    next_sp = *(cur_sp - 3);

    if(next_sp == (uint32_t)cur_sp) return 0;

    return next_sp;
}

#ifndef __ARM_ARCH_ISA_ARM
void hal_trace_print_special_stack_registers(struct ASSERT_INFO_T *info)
{
    int len;

    hal_trace_output_linefeed();

    len = format_string(crash_buf, sizeof(crash_buf), "NEXT SP   =%08X" NEW_LINE_STR, (unsigned)info->SP);
    hal_trace_output((unsigned char *)crash_buf, len);

#if XCHAL_HAVE_LOOPS
    len = format_string(crash_buf, sizeof(crash_buf), "LCOUNT=%08X, LBEG=%08X LEND=%08X" NEW_LINE_STR, (unsigned)info->LCOUNT, (unsigned)info->LBEG, (unsigned)info->LEND);
    hal_trace_output((unsigned char *)crash_buf, len);
#endif
}

#endif

static void hal_trace_print_common_registers(const uint32_t *regs, uint32_t regs_cnt)
{
    int len;
    int i;
    int index;
    const uint32_t dump_num = 4;
    const uint32_t dump_cnt = regs_cnt / dump_num;

    hal_trace_output_linefeed();

    for (i = 0; i < dump_cnt; i++) {
        index = i * dump_num;
        len = format_string(crash_buf, sizeof(crash_buf), "R%-2d=%08X, R%-2d=%08X, R%-2d=%08X, R%-2d=%08X" NEW_LINE_STR,
            index, (unsigned)regs[index], index + 1, (unsigned)regs[index + 1],
            index + 2, (unsigned)regs[index + 2], index + 3, (unsigned)regs[index + 3]);
        hal_trace_output((unsigned char *)crash_buf, len);
    }
}

void hal_trace_print_stack(uint32_t addr)
{
    static const char stack_title[] = "Stack:" NEW_LINE_STR;
    int len = 0;
    int i;
    int pos;
    uint32_t *stack;

    addr &= ~3;
    if (!hal_trace_address_writable(addr)) {
        return;
    }

#ifndef DUMP_SECURE_STACK
#if defined (__ARM_FEATURE_CMSE) && (__ARM_FEATURE_CMSE == 3U)
    // don't dump secure stack
    if (RAM_BASE < addr && addr < RAM_BASE + RAM_SIZE) {
        return;
    }
#endif
#endif

    hal_trace_output_linefeed();
    hal_trace_output((const unsigned char *)stack_title, sizeof(stack_title) - 1);

    stack = (uint32_t *)addr - STACK_DUMP_CNT_PREV;
    for (i = 0; i < (STACK_DUMP_CNT_PREV + STACK_DUMP_CNT); i++) {
        if (!hal_trace_address_writable((uint32_t)&stack[i])) {
            break;
        }
        pos = (i % STACK_DUMP_CNT_PER_LEN);
        if (pos == 0) {
            len = format_string(crash_buf, sizeof(crash_buf), "%c %08X: %08X",
                (i == STACK_DUMP_CNT_PREV) ? '*' : ' ', (unsigned)&stack[i], (unsigned)stack[i]);
        } else {
            len += format_string(crash_buf + len, sizeof(crash_buf) - len, " %08X", (unsigned)stack[i]);
            if (pos == (STACK_DUMP_CNT_PER_LEN - 1)) {
#ifdef TRACE_CRLF
                if (sizeof(crash_buf) < 2) {
                    len = 0;
                } else if (len + 2 > sizeof(crash_buf) && sizeof(crash_buf) >= 2) {
                    len = sizeof(crash_buf) - 2;
                }
                if (len + 2 <= sizeof(crash_buf)) {
                    crash_buf[len++] = '\r';
                    crash_buf[len++] = '\n';
                }
#else
                if (len + 1 > sizeof(crash_buf) && sizeof(crash_buf) >= 1) {
                    len = sizeof(crash_buf) - 1;
                }
                if (len + 1 <= sizeof(crash_buf)) {
                    crash_buf[len++] = '\n';
                }
#endif
                hal_trace_output((unsigned char *)crash_buf, len);
                hal_trace_flush_buffer();
            }
        }
    }
}

void hal_trace_print_irq_backtrace(uint32_t addr, uint32_t search_cnt, uint32_t print_cnt)
{
    int i, j;
    uint32_t *stack;
    uint32_t call_addr;
    const uint32_t ofs = addr % 16; // ref window overflow exception

    if (!hal_trace_address_writable(addr)) {
        return;
    }

    hal_trace_output_linefeed();
    hal_trace_output((const unsigned char *)bt_title, sizeof(bt_title) - 1);

    stack = (uint32_t *)(addr + 16 - ofs);
    for (i = 0, j = 0; i < search_cnt && j < print_cnt; i += 4) {
        if (!hal_trace_address_writable((uint32_t)&stack[i])) {
            break;
        }

        // stack[i + 1] may stores sp
        if (!hal_trace_address_writable(stack[i + 1])) {
            continue;
        }

        call_addr = hal_trace_get_backtrace_addr(stack[i]);
        if (call_addr) {
            REL_TRACE_NOCRLF_NOTS(0, "%8X ", (unsigned)call_addr);
            j++;
        }
    }
    hal_trace_output_linefeed();
}

void hal_trace_print_backtrace(uint32_t addr, uint32_t search_cnt, uint32_t print_cnt)
{
    int i, j;
    int len;
    uint32_t *stack;
    uint32_t call_addr;

    addr &= ~3;
    if (!hal_trace_address_writable(addr)) {
        return;
    }

    hal_trace_output_linefeed();
    hal_trace_output((const unsigned char *)bt_title, sizeof(bt_title) - 1);

    stack = (uint32_t *)addr;
    for (i = 0, j = 0; i < search_cnt && j < print_cnt && stack != 0; i++) {

        if (!hal_trace_address_writable((uint32_t)stack)) {
            break;
        }

        call_addr = hal_trace_get_backtrace_addr(*(uint32_t *)(stack - 4));
        if (call_addr) {
            len = format_string(crash_buf, sizeof(crash_buf), "%8X ", (unsigned)call_addr);
            hal_trace_output((unsigned char *)crash_buf, len);
            j++;
        }

        stack = (uint32_t *)hal_trace_get_next_backtrace_sp(stack);
    }
    hal_trace_output_linefeed();

}

uint32_t hal_trace_get_uart_id(void)
{
#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
    if (hal_trace_is_uart_transport(trace_transport)) {
        return trace_uart;
    }
#endif
    return HAL_UART_ID_QTY;
}

uint32_t hal_trace_get_uart_baudrate(void)
{
#if defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0)
    return uart_cfg.baud;
#else
    return 0;
#endif
}

bool hal_trace_in_crash_dump(void)
{
#ifdef CRASH_DUMP_ENABLE
    return in_crash_dump;
#else
    return false;
#endif
}

int hal_trace_crash_dump_register(enum HAL_TRACE_CRASH_DUMP_MODULE_T module, HAL_TRACE_CRASH_DUMP_CB_T cb)
{
#ifdef CRASH_DUMP_ENABLE
    ASSERT(module < HAL_TRACE_CRASH_DUMP_MODULE_END, "%s module %d", __func__, module);
    crash_dump_cb_list[module] = cb;
#endif
    return 0;
}

void hal_trace_crash_dump_callback(void)
{
#ifdef CRASH_DUMP_ENABLE
    int i;

    in_crash_dump = true;

    for (i = 0; i < ARRAY_SIZE(crash_dump_cb_list); i++) {
        if (crash_dump_cb_list[i]) {
            crash_dump_cb_list[i]();
        }
    }
#endif
}

#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP)
void hal_trace_app_notify_callback(enum HAL_TRACE_STATE_T state)
{
    if (state == HAL_TRACE_STATE_CRASH_ASSERT_START) {
        app_output_enabled = true;
    } else if (state == HAL_TRACE_STATE_CRASH_FAULT_START) {
        if (app_crash_custom_cb == NULL) {
            app_output_enabled = true;
        }
    }
    for (int i = 0; i < HAL_TRACE_APP_REG_ID_QTY; i++) {
        if (app_notify_cb[i]) {
            app_notify_cb[i](state);
        }
    }
}

static void hal_trace_app_output_callback(const unsigned char *buf, unsigned int buf_len)
{
    for (int i = 0; i < HAL_TRACE_APP_REG_ID_QTY; i++) {
        if (app_output_cb[i]) {
            app_output_cb[i](buf, buf_len);
        }
    }
}
#endif

int hal_trace_app_register(enum HAL_TRACE_APP_REG_ID_T id, HAL_TRACE_APP_NOTIFY_T notify_cb, HAL_TRACE_APP_OUTPUT_T output_cb)
{
    if (id >= HAL_TRACE_APP_REG_ID_QTY) {
        return 1;
    }
#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP)
    bool output_valid = false;
    uint32_t lock;

    lock = int_lock();

    app_notify_cb[id] = notify_cb;
    app_output_cb[id] = output_cb;

    for (int i = 0; i < HAL_TRACE_APP_REG_ID_QTY; i++) {
        if (app_output_cb[i]) {
            output_valid = true;
            break;
        }
    }
    app_output_cb_valid = output_valid;

    int_unlock(lock);
#endif
    return 0;
}

int hal_trace_app_flush_register(HAL_TRACE_APP_FLUSH_T flush_cb)
{
#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP)
    app_flush_cb = flush_cb;
#endif
    return 0;
}

void hal_trace_app_custom_register(enum HAL_TRACE_APP_REG_ID_T id, HAL_TRACE_APP_NOTIFY_T notify_cb, HAL_TRACE_APP_OUTPUT_T output_cb, HAL_TRACE_APP_OUTPUT_T crash_custom_cb)
{
#if defined(CRASH_DUMP_ENABLE) && defined(TRACE_TO_APP)
    hal_trace_app_register(id, notify_cb, output_cb);
    app_crash_custom_cb = crash_custom_cb;
#endif
}

void hal_trace_global_tag_register(HAL_TRACE_GLOBAL_TAG_CB_T tag_cb)
{
#ifdef TRACE_GLOBAL_TAG
    uint32_t empty_index = TRACE_MAX_TAG_CB;

    for (uint32_t i = 0; i < TRACE_MAX_TAG_CB; i++) {
        if (gbl_tag_cb[i] == tag_cb) {
            return;
        }
        if (empty_index >= TRACE_MAX_TAG_CB && gbl_tag_cb[i] == NULL) {
            empty_index = i;
        }
    }
    ASSERT(empty_index < TRACE_MAX_TAG_CB, "%s: Failed to regiser tag_cb=%p", __func__, tag_cb);
    gbl_tag_cb[empty_index] = tag_cb;
#endif
}

void hal_trace_global_tag_deregister(HAL_TRACE_GLOBAL_TAG_CB_T tag_cb)
{
#ifdef TRACE_GLOBAL_TAG
    for (uint32_t i = 0; i < TRACE_MAX_TAG_CB; i++) {
        if (gbl_tag_cb[i] == tag_cb) {
            gbl_tag_cb[i] = NULL;
            return;
        }
    }
#endif
}

int hal_trace_open_cp(HAL_TRACE_BUF_CTRL_T buf_cb, HAL_TRACE_APP_NOTIFY_T notify_cb)
{
#ifdef CP_TRACE_ENABLE
#if (TRACE_BUF_SIZE > 0)
    cp_buffer_cb = buf_cb;
#endif
#ifdef CRASH_DUMP_ENABLE
    cp_notify_cb = notify_cb;
#endif
#ifdef FAULT_DUMP
    NVIC_SetDefaultFaultHandler_cp(hal_trace_fault_handler);
#endif
#endif

    return 0;
}

int hal_trace_close_cp(void)
{
#ifdef CP_TRACE_ENABLE
#if (TRACE_BUF_SIZE > 0)
    cp_buffer_cb = NULL;
#endif
#ifdef CRASH_DUMP_ENABLE
    cp_notify_cb = NULL;
#endif
    memsc_lock_cnt[1] = 0;
    // Force to unlock CP trace memsc
    hal_memsc_unlock(HAL_MEMSC_ID_SPINLOCK);
#endif

    return 0;
}

#else // !(DEBUG || REL_TRACE_ENABLE)

int hal_trace_open(enum HAL_TRACE_TRANSPORT_T transport)
{
#ifdef FAULT_DUMP
    NVIC_SetDefaultFaultHandler(hal_trace_fault_handler);
#endif

#ifdef PROFILE_ENABLE
    hal_profile_open(HAL_PROFILE_MODE_OVERWRITE);
#endif

    return 0;
}

#endif // !(DEBUG || REL_TRACE_ENABLE)

int hal_trace_address_writable(uint32_t addr)
{
#if (RAM_REGION_SIZE > 0)
    if (RAM_REGION_BASE < addr && addr < RAM_REGION_BASE + RAM_REGION_SIZE) {
        return 1;
    }
#endif

#if defined(PSRAM_ENABLE) && (PSRAM_SIZE > 0)
#ifdef PSRAM_BASE
    if (PSRAM_BASE < addr && addr < PSRAM_BASE + PSRAM_SIZE) {
        return 1;
    }
#endif
#ifdef PSRAM_NC_BASE
    if (PSRAM_NC_BASE < addr && addr < PSRAM_NC_BASE + PSRAM_SIZE) {
        return 1;
    }
#endif
#endif

#if defined(PSRAMUHS_ENABLE) && (PSRAMUHS_SIZE > 0)
#ifdef PSRAMUHS_BASE
    if (PSRAMUHS_BASE < addr && addr < PSRAMUHS_BASE + PSRAMUHS_SIZE) {
        return 1;
    }
#endif
#ifdef PSRAMUHS_NC_BASE
    if (PSRAMUHS_NC_BASE < addr && addr < PSRAMUHS_NC_BASE + PSRAMUHS_SIZE) {
        return 1;
    }
#endif
#endif

#if defined(RAMRET_BASE) && (RAMRET_SIZE > 0)
    if (RAMRET_BASE < addr && addr < RAMRET_BASE + RAMRET_SIZE) {
        return 1;
    }
#endif

#if defined(RAMCP_BASE) && (RAMCP_SIZE > 0)
    if (RAMCP_BASE < addr && addr < RAMCP_BASE + RAMCP_SIZE) {
        return 1;
    }
#endif

#if defined (__ARM_FEATURE_CMSE) && (__ARM_FEATURE_CMSE == 3U) && (RAM_NS_SIZE > 0)
    if (RAM_NS_BASE < addr && addr < RAM_NS_BASE + RAM_NS_SIZE) {
        return 1;
    }
#endif

    return 0;
}

int hal_trace_address_executable(uint32_t addr)
{
// Avoid reading out of valid memory region when parsing instruction content
#define X_ADDR_OFFSET                   0x10

    // Check location
#if (X_ADDR_OFFSET < RAMX_SIZE)
    if ((RAMX_BASE + X_ADDR_OFFSET) < addr && addr < (RAMX_BASE + RAMX_SIZE)) {
        return 1;
    }
#endif
#if defined(PSRAM_ENABLE) && defined(PSRAMX_BASE) && (PSRAM_SIZE > 0)
    if ((PSRAMX_BASE + X_ADDR_OFFSET) < addr && addr < (PSRAMX_BASE + PSRAM_SIZE)) {
        return 1;
    }
#endif
#if defined(PSRAMUHS_ENABLE) && defined(PSRAMUHSX_BASE) && (PSRAMUHS_SIZE > 0)
    if ((PSRAMUHSX_BASE + X_ADDR_OFFSET) < addr && addr < (PSRAMUHSX_BASE + PSRAMUHS_SIZE)) {
        return 1;
    }
#endif
#if defined(RAMXRET_BASE) && (RAMXRET_SIZE > 0)
    if ((RAMXRET_BASE + X_ADDR_OFFSET) < addr && addr < (RAMXRET_BASE + RAMXRET_SIZE)) {
        return 1;
    }
#endif

    // Check flash location
#if defined(FLASH_CTRL_BASE) && !defined(NO_FLASH_BASE_ACCESS) && (X_ADDR_OFFSET < FLASH_SIZE)
    if ((FLASHX_BASE + X_ADDR_OFFSET) < addr && addr < (FLASHX_BASE + FLASH_SIZE)) {
        return 1;
    }
#endif

#if defined (__ARM_FEATURE_CMSE) && (__ARM_FEATURE_CMSE == 3U) && (X_ADDR_OFFSET < RAMX_NS_SIZE)
    if ((RAMX_NS_BASE + X_ADDR_OFFSET) < addr && addr < (RAMX_NS_BASE + RAMX_NS_SIZE)) {
        return 1;
    }
#if defined(FLASH_CTRL_BASE) && (NS_APP_START_OFFSET + X_ADDR_OFFSET < FLASH_SIZE)
    if ((FLASHX_BASE + NS_APP_START_OFFSET + X_ADDR_OFFSET) < addr && addr < (FLASHX_BASE + FLASH_SIZE)) {
        return 1;
    }
#endif
#endif

//#define CHECK_ROM_CODE
#if defined(CHECK_ROM_CODE) && ((NVIC_USER_IRQ_OFFSET * 4) < ROM_TOTAL_SIZE)
    if ((ROMX_BASE + (NVIC_USER_IRQ_OFFSET * 4)) < addr && addr < (ROMX_BASE + ROM_TOTAL_SIZE)) {
        return 1;
    }
#endif

    // TODO: Check FLASHX_NC_BASE/PSRAMX_NC_BASE/PSRAMUHSX_NC_BASE ?

    return 0;
}

int hal_trace_address_readable(uint32_t addr)
{
    if (hal_trace_address_writable(addr)) {
        return 1;
    }
    if (hal_trace_address_executable(addr)) {
        return 1;
    }
#if defined(FLASH_CTRL_BASE) && (FLASH_SIZE > 0)
    if (FLASH_BASE < addr && addr < FLASH_BASE + FLASH_SIZE) {
        return 1;
    }
    if (FLASH_NC_BASE < addr && addr < FLASH_NC_BASE + FLASH_SIZE) {
        return 1;
    }
#endif
#if defined(FLASH1_CTRL_BASE) && defined(USE_MULTI_FLASH) && (FLASH1_SIZE > 0)
    if (FLASH1_BASE < addr && addr < FLASH1_BASE + FLASH1_SIZE) {
        return 1;
    }
    if (FLASH1_NC_BASE < addr && addr < FLASH1_NC_BASE + FLASH1_SIZE) {
        return 1;
    }
#endif
#if defined(FLASH2_CTRL_BASE) && defined(USE_MULTI_FLASH) && (FLASH2_SIZE > 0)
    if (FLASH2_BASE < addr && addr < FLASH2_BASE + FLASH2_SIZE) {
        return 1;
    }
    if (FLASH2_NC_BASE < addr && addr < FLASH2_NC_BASE + FLASH2_SIZE) {
        return 1;
    }
#endif
#if defined(PSRAM_NC_BASE) && (PSRAM_SIZE > 0)
    if (PSRAM_NC_BASE < addr && addr < PSRAM_NC_BASE + PSRAM_SIZE) {
        return 1;
    }
#endif
#if defined(PSRAMUHS_NC_BASE) && (PSRAMUHS_SIZE > 0)
    if (PSRAMUHS_NC_BASE < addr && addr < PSRAMUHS_NC_BASE + PSRAMUHS_SIZE) {
        return 1;
    }
#endif
    return 0;
}

int format_string(char *buf, size_t size, const char *fmt, ...)
{
    int len;
    va_list ap;

    va_start(ap, fmt);
    len = vsnprintf(&buf[0], size, fmt, ap);
    va_end(ap);

    if (len < 0) {
        len = 0;
    } else if (len >= size) {
        len = (size > 1) ? (size - 1) : 0;
    }
    return len;
}

static void NORETURN hal_trace_crash_end(void)
{
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))
    hal_trace_output_linefeed();
    hal_trace_flush_buffer();
    hal_sys_timer_delay(MS_TO_TICKS(5));
#endif

#ifdef SIMU
    // Tag failure for simulation environment
    hal_cmu_simu_fail();
#endif

#ifndef CHIP_AS_SUBSYS
#ifdef CRASH_REBOOT
    hal_sw_bootmode_set(HAL_SW_BOOTMODE_REBOOT|HAL_SW_BOOTMODE_REBOOT_FROM_CRASH);
    pmu_reboot();
#else
    // TODO: Skip debug interfaces in secure state?
    hal_iomux_set_jtag();
    hal_cmu_jtag_clock_enable();
    // Prefer i2c mode if i2c iomux conflicts with jtag iomux
    hal_iomux_set_analog_i2c();
#endif
#endif

#ifdef MAIN_RAM_USE_SYS_RAM
    __DSB();
    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);
#endif

    SAFE_PROGRAM_STOP();
}

__STATIC_FORCEINLINE uint32_t get_cpu_id_tag(void)
{
    uint32_t cpu_id;
#ifdef CP_TRACE_ENABLE
    cpu_id = get_cpu_id();
#elif defined(__ARM_ARCH_ISA_ARM)
    cpu_id = 0xAAAA0000 | (get_cpu_id() & 0xFFFF);
#else
    cpu_id = 0;
#endif
    return cpu_id;
}

bool crash_occurs[2];

void NORETURN USED hal_trace_assert_dump_internal(ASSERT_DUMP_ARGS)
{
    const uint32_t *p_regs;
    struct ASSERT_INFO_T info;
    int i;
    uint8_t cpu_id = 0;

#ifdef CP_TRACE_ENABLE
    cpu_id = get_cpu_id() ? 1 : 0;
#endif

    crash_occurs[cpu_id] = true;

    int_lock_global();

    p_regs = (const uint32_t *)crash_buf;
    for (i = 0; i < ARRAY_SIZE(info.R); i++) {
        info.R[i] = p_regs[i];
    }

    info.SP = p_regs[21];

#if XCHAL_HAVE_LOOPS
    info.LCOUNT = p_regs[ARRAY_SIZE(info.R) + 2];
    info.LBEG   = p_regs[ARRAY_SIZE(info.R) + 3];
    info.LEND   = p_regs[ARRAY_SIZE(info.R) + 4];
#endif

    info.ID = HAL_TRACE_ASSERT_ID;
    info.CPU_ID = get_cpu_id_tag();
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FILE_FUNC)
    info.FILE = file;
#elif (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FILE)
    info.FILE = scope;
#else
    info.FILE = NULL;
#endif
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FILE_FUNC)
    info.FUNC = func;
#elif (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && defined(ASSERT_SHOW_FUNC)
    info.FUNC = scope;
#else
    info.FUNC = NULL;
#endif
#if (defined(DEBUG) || defined(REL_TRACE_ENABLE)) && (defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FILE) || defined(ASSERT_SHOW_FUNC))
    info.LINE = line;
#else
    info.LINE = 0;
#endif
    info.FMT = fmt;

    *(volatile uint32_t *)RAM_BASE = (uint32_t)&info;

#ifdef ASSERT_MUTE_CODEC
    bool crash_mute = true;
#ifdef CP_TRACE_ENABLE
    if (cpu_id) {
        // Forbid CP to access CODEC
        crash_mute = false;
    }
#endif
    if (crash_mute) {
        // hal_codec_crash_mute();
    }
#endif

#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))

    static const char POSSIBLY_UNUSED desc_file[] = "FILE    : ";
    static const char POSSIBLY_UNUSED desc_func[] = "FUNCTION: ";
    static const char POSSIBLY_UNUSED desc_line[] = "LINE    : ";
    int len;
    va_list ap;

#ifdef CP_TRACE_ENABLE
    // Release all the possible trace locks
    hal_trace_cp_force_unlock();
#endif
    // Continue the trace
    hal_trace_force_continue();

#ifdef CRASH_DUMP_ENABLE
    bool full_dump = true;

#ifdef CP_TRACE_ENABLE
    if (cpu_id) {
        full_dump = false;
        if (cp_notify_cb) {
            cp_notify_cb(HAL_TRACE_STATE_CRASH_ASSERT_START);
        }
    }
#endif

    if (full_dump) {
#ifdef TRACE_TO_APP
        hal_trace_app_notify_callback(HAL_TRACE_STATE_CRASH_ASSERT_START);
#endif
    }
#endif

    hal_trace_flush_buffer();

    //hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);

    len = hal_trace_print_time(trace_seq, TR_LEVEL_CRITICAL, TR_MODULE_NONE, &crash_buf[0], sizeof(crash_buf));
    if (len > 0) {
        hal_trace_output_linefeed();
        hal_trace_output((unsigned char *)crash_buf, len);
    }
    len = format_string(&crash_buf[0], sizeof(crash_buf), NEW_LINE_STR "### ASSERT @ 0x%08X ###" NEW_LINE_STR,
            (unsigned)hal_trace_get_backtrace_addr(info.R[0]));
    hal_trace_output((unsigned char *)crash_buf, len);

#if defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FILE) || defined(ASSERT_SHOW_FUNC)
    const char separate_line[] = "----------------------------------------" NEW_LINE_STR;
#ifdef ASSERT_SHOW_FILE
    const char *file = scope;
#elif defined(ASSERT_SHOW_FUNC)
    const char *func = scope;
#endif

#if defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FILE)
    hal_trace_output((const unsigned char *)desc_file, sizeof(desc_file) - 1);
    hal_trace_output((const unsigned char *)file, strlen(file));
    hal_trace_output_linefeed();
#endif

#if defined(ASSERT_SHOW_FILE_FUNC) || defined(ASSERT_SHOW_FUNC)
    hal_trace_output((const unsigned char *)desc_func, sizeof(desc_func) - 1);
    hal_trace_output((const unsigned char *)func, strlen(func));
    hal_trace_output_linefeed();
#endif

    hal_trace_output((const unsigned char *)desc_line, sizeof(desc_func) - 1);
    len = format_string(crash_buf, sizeof(crash_buf), "%u", line);
    hal_trace_output((const unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();

    hal_trace_output((unsigned char *)separate_line, sizeof(separate_line) - 1);

    hal_trace_flush_buffer();
#endif

    va_start(ap, fmt);
    len = hal_trace_format_va(0, crash_buf, sizeof(crash_buf), fmt, ap);
    va_end(ap);

    hal_trace_output((unsigned char *)crash_buf, len);

    hal_trace_flush_buffer();

#ifdef ASSERT_VERBOSE_DUMP
    hal_trace_print_common_registers(info.R, 16);
    hal_trace_print_special_stack_registers(&info);

#ifdef NO_MPU_DEFAULT_MAP
    // TODO: Setup a safer map for crash dump (e.g., uncached trace buffer)
    mpu_close();
#endif

    hal_trace_print_stack(info.R[1]);

    hal_trace_print_backtrace(info.R[1], TRACE_BACKTRACE_SEARCH_WORD, TRACE_BACKTRACE_NUM);

    hal_trace_output_linefeed();

    hal_trace_flush_buffer();
#endif

#ifdef CPU_PC_DUMP
    bool pc_dump_valid = true;

#ifdef CP_TRACE_ENABLE
#ifdef CP_CPU_PC_DUMP
    pc_dump_valid = !!cpu_id;
#else
    pc_dump_valid = !cpu_id;
#endif
#endif

    if (pc_dump_valid) {
        hal_cpudump_dump_pc(HAL_CPUDUMP_ID_0);
#if (DUMPLR_TOTAL_NUM > 0)
        hal_cpudump_dump_lr(HAL_CPUDUMP_ID_0);
#endif
        hal_trace_output_linefeed();
    }
#endif

#ifdef CRASH_DUMP_ENABLE
    if (full_dump) {
        hal_trace_crash_dump_callback();
        hal_trace_flush_buffer();
        hal_sys_timer_delay(MS_TO_TICKS(5));

#ifdef DYN_LIB_LOADER_ENABLE
        //dyn_lib_pc_info_dump((unsigned)info.R[14]);
        //dyn_lib_ctrl_blk_dump();
#endif

#ifdef PROFILE_ENABLE
        hal_profile_dump();
#endif

#ifdef CORE_DUMP
        {
            static CrashCatcherAssertRegisters regs;

            regs.msp = info.MSP;
            regs.psp = info.PSP;
            regs.assertPSR = __get_xPSR();
            regs.R.r0 = info.R[0];
            regs.R.r1 = info.R[1];
            regs.R.r2 = info.R[2];
            regs.R.r3 = info.R[3];
            regs.R.r4 = info.R[4];
            regs.R.r5 = info.R[5];
            regs.R.r6 = info.R[6];
            regs.R.r7 = info.R[7];
            regs.R.r8 = info.R[8];
            regs.R.r9 = info.R[9];
            regs.R.r10 = info.R[10];
            regs.R.r11 = info.R[11];
            regs.R.r12 = info.R[12];
            regs.R.sp = info.R[13];
            regs.R.lr = info.R[14];
            /*
             * ASSERT's pc is not important, but who calling it is more important,
             * and just setting it to lr as normal assert dump.
             */
            regs.R.pc = info.R[14];
            regs.R.psr = regs.assertPSR;

            AssertCatcher_Entry(&regs);
        }
        hal_sys_timer_delay(MS_TO_TICKS(5));
#endif

#ifdef TRACE_TO_APP
        hal_trace_app_notify_callback(HAL_TRACE_STATE_CRASH_END);
#endif
    }

#ifdef CP_TRACE_ENABLE
    if (cpu_id) {
        if (cp_notify_cb) {
            cp_notify_cb(HAL_TRACE_STATE_CRASH_END);
        }
        SAFE_PROGRAM_STOP();
    }
#endif
#endif // CRASH_DUMP_ENABLE

#endif // DEBUG || REL_TRACE_ENABLE

    hal_trace_crash_end();
}

#if 0
// void NORETURN hal_trace_assert_dump(ASSERT_DUMP_ARGS)
// {
// #if defined (__ARM_FEATURE_CMSE) && (__ARM_FEATURE_CMSE == 3U) && !defined(DEBUG)
//     // No way to read out the debug information. Just stop here
//     SAFE_PROGRAM_STOP();
// #define ASSERT_DUMP_DONE
// #endif

// #if !defined(ASSERT_DUMP_DONE) && (defined(CHIP_BEST1501SIMU) || defined(CHIP_BEST1600SIMU) ||defined(HOST_SIMU))
//     hal_cmu_simu_set_val(0xffffffff);
// #if defined( FPGA) || defined(HOST_SIMU)
//     while(1);
// #define ASSERT_DUMP_DONE
// #endif
// #endif

// #if !defined(ASSERT_DUMP_DONE) && defined(NUTTX_BUILD) && !defined(CONFIG_ARCH_CHIP_DEBUG_H)
// __asm__ volatile (
// ifdef ASSERT_SHOW_FILE_FUNC
//         "mov a6, a4;"
// #elif defined(ASSERT_SHOW_FILE)
//         "mov a6, a3;"
// #elif defined(ASSERT_SHOW_FUNC)
//         "mov a6, a2;"
// #endif
//         "mov a7, 1;"
//         "movi a8, _assert;"
//         "callx4 a8;"
//         "j .;"
// );
// #define ASSERT_DUMP_DONE
// #endif

// #ifndef ASSERT_DUMP_DONE

//     __asm__ volatile(
//         "call8    xthal_window_spill;"
//         "movi a10, crash_buf;"
//         "l32i  a1, a1, 4;"
//         "s32i  a1, a10, 4;"
//         "s32i  a1, a10, 8;"
//         "s32i  a1, a10, 12;"
//         "s32i  a1, a10, 16;"
//     );

//     hal_trace_assert_dump_internal(ASSERT_DUMP_ARGS);
// #endif
// }
#endif

#ifdef FAULT_DUMP
static void hal_trace_fill_exception_info(struct EXCEPTION_INFO_T *info, const uint32_t *regs, const uint32_t *extra, uint32_t extra_len)
{
    info->ID = HAL_TRACE_EXCEPTION_ID;
    info->CPU_ID = get_cpu_id_tag();
    info->REGS = regs;

    info->SP = regs[0];
    info->PC = extra[0];
    info->PS = extra[1];
    info->SP = extra[2];
    info->SAR = extra[3];
    info->VPRI = extra[4];
    info->EXCCAUSE = extra[5];

#if XCHAL_HAVE_LOOPS
    info->LCOUNT = extra[6];
    info->LBEG = extra[7];
    info->LEND = extra[8];
#endif

#ifdef RTOS
    info->TMP[0] = extra[9];
    info->TMP[1] = extra[10];
    info->TMP[2] = extra[11];
#else
#if XCHAL_HAVE_MAC16
    info->ACCLO = extra[9];
    info->ACCHI = extra[10];
    info->MR[0] = extra[11];
    info->MR[1] = extra[12];
    info->MR[2] = extra[13];
    info->MR[3] = extra[14];
#endif
#endif
}

#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))
static char* hal_trace_get_vector_mode_str(uint32_t PS)
{
    const uint32_t user_mode = PS & PS_UM_MASK;
    if (user_mode == 0) {
        return "Kernel Vector Mode";
    } else {
        return "User Vector Mode";
    }
}

static void hal_trace_printf_ps_info_xt(uint32_t PS)
{
    int len;
    len = snprintf(crash_buf, sizeof(crash_buf), "(INTLEVEL   =%02X, EXCM   =%02X, UM   =%02X, RING   =%02X",
        (unsigned)(PS & PS_INTLEVEL_MASK) >> PS_INTLEVEL_SHIFT, (unsigned)(PS & PS_EXCM_MASK) >> PS_EXCM_SHIFT,
        (unsigned)(PS & PS_UM_MASK) >> PS_UM_SHIFT, (unsigned)(PS & PS_RING_MASK) >> PS_RING_SHIFT);
    hal_trace_output((unsigned char *)crash_buf, len);

    hal_trace_output_linefeed();

    len = snprintf(crash_buf, sizeof(crash_buf), "OWB   =%02X, CALLINC   =%02X, WOE   =%02X) = PS  =%08X" NEW_LINE_STR,
        (unsigned)(PS & PS_OWB_MASK) >> PS_OWB_SHIFT, (unsigned)(PS & PS_CALLINC_MASK) >> PS_CALLINC_SHIFT,
        (unsigned)(PS & PS_WOE_MASK) >> PS_WOE_SHIFT, (unsigned)(PS));

    hal_trace_output((unsigned char *)crash_buf, len);
}

static void hal_trace_print_fault_info_xt(const struct EXCEPTION_INFO_T *info)
{
    const uint32_t *regs;
    int len = 0;

    regs = info->REGS;

    len = snprintf(crash_buf, sizeof(crash_buf), "PC =%08X, %s, EXC_RETURN=%08X" NEW_LINE_STR,
        (unsigned)info->PC, hal_trace_get_vector_mode_str(info->PS), regs[0]);

    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_print_common_registers(regs, 16);

    hal_trace_output_linefeed();

    hal_trace_printf_ps_info_xt(info->PS);

    len = snprintf(&crash_buf[0], sizeof(crash_buf), "LCOUNT  =%08X, LBEG  =%08X, LEND  =%08X",
        (unsigned)info->LCOUNT, (unsigned)info->LBEG, (unsigned)info->LEND);

    hal_trace_output((unsigned char *)crash_buf, len);

    hal_trace_output_linefeed();

    len = snprintf(&crash_buf[0], sizeof(crash_buf), "EXCVADDR  =%08X, EXCSAV1  =%08X, ",
        (unsigned)regs[14], (unsigned)regs[15]);

    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_flush_buffer();


    len = snprintf(crash_buf, sizeof(crash_buf), "SAR  =%08X, CAUSE =%08X" NEW_LINE_STR,(unsigned)info->SAR, (unsigned)info->EXCCAUSE);
    hal_trace_output((unsigned char *)crash_buf, len);

    len = snprintf(crash_buf, sizeof(crash_buf), "VPRI  =%08X" NEW_LINE_STR,(unsigned)info->VPRI);
    hal_trace_output((unsigned char *)crash_buf, len);
#ifdef RTOS
    len = snprintf(crash_buf, sizeof(crash_buf), "DEPC  =%08X, TMP1 =%08X, TMP2 =%08X" NEW_LINE_STR,
        (unsigned)info->TMP[0], (unsigned)info->TMP[1], (unsigned)info->TMP[2]);
    hal_trace_output((unsigned char *)crash_buf, len);
#else
#if XCHAL_HAVE_MAC16
    len = snprintf(crash_buf, sizeof(crash_buf), "ACCHI  =%08X, ACCLO =%08X" NEW_LINE_STR, (unsigned)info->ACCHI, (unsigned)info->ACCLO);
    len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, "MR = %08X, %08X, %08X, %08X" NEW_LINE_STR,
        (unsigned)info->MR[0], (unsigned)info->MR[1], (unsigned)info->MR[2], (unsigned)info->MR[3]);
    hal_trace_output((unsigned char *)crash_buf, len);
#endif
#endif

    hal_trace_output_linefeed();
    hal_trace_flush_buffer();

    len = snprintf(crash_buf, sizeof(crash_buf), "FaultInfo    :");
    switch(info->EXCCAUSE){
        case 1:
        case 4:
        case 5:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (no error)");
            break;
        case 0:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (IllegalInstruction)");
            break;
        case 2:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstructionFetchError)");
            break;
        case 3:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStoreError)");
            break;
        case 6:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (IntegerDivideByZero)");
            break;
        case 7:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Speculation)");
            break;
        case 8:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Privileged)");
            break;
        case 9:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Unaligned)");
            break;
        case 10:
        case 11:
        case 19:
        case 21:
        case 22:
        case 23:
        case 27:
        case 30:
        case 31:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (reserved for Tensilica)");
            break;
        case EXCCAUSE_INSTR_DATA_ERROR:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF data error on fetch)");
            break;
        case EXCCAUSE_LOAD_STORE_DATA_ERROR:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF data error on ld/st)");
            break;
        case 14:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF address error on fetch)");
            break;
        case 15:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (PIF address error on ld/st)");
            break;
        case 16:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstTLBMiss)");
            break;
        case 17:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstTLBMultiHit)");
            break;
        case 18:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstFetchPrivilege)");
            break;
        case 20:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (InstFetchProhibited)");
            break;
        case 24:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStoreTLBMiss)");
            break;
        case 25:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStoreTLBMultiHit)");
            break;
        case 26:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadStorePrivilege)");
            break;
        case 28:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (LoadProhibited)");
            break;
        case 29:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (StoreProhibited)");
            break;
        default:
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Unknown err)");
            break;
    }

    if ((info->EXCCAUSE) == 1) {
        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (syscall)");
    } else {
        if (info->EXCCAUSE & (1 << 0)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (MemFault)");
        }
        if (info->EXCCAUSE & (1 << 1)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (BusFault)");
        }
        if (info->EXCCAUSE & (1 << 3)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (UsageFault)");
        }
        if (info->EXCCAUSE & (1 << 8)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Monitor)");
        }
    }
    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();

#if 0
    len = snprintf(crash_buf, sizeof(crash_buf), "DebugEvent   :");
    if (info->DFSR == 0) {
        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (None)");
    } else {
        if (info->DFSR & (1 << 0)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Halted)");
        }
        if (info->DFSR & (1 << 2)) {
            len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Data Watchpoint Match)");
        }
        /*scan the all dwt functions*/
        volatiSPle uint32_t *func = &DWT->FUNCTION0;
        uint32_t func_num = (DWT->CTRL >> 28) & 0xf;

        for (int i = 0; i < func_num; i++) {
            if (*func & DWT_FUNCTION_MATCHED_Msk) {
                len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, " (Function %d matched)", i);
            }
            func += 4;
        }
    }

    hal_trace_output((unsigned char *)crash_buf, len);
    hal_trace_output_linefeed();
#endif
}

static void hal_trace_print_fault_info(const struct EXCEPTION_INFO_T *info)
{
    hal_trace_print_fault_info_xt(info);
}
#endif // DEBUG || REL_TRACE_ENABLE

void hal_trace_fault_dump(const uint32_t *regs, const uint32_t *extra, uint32_t extra_len)
{
    struct EXCEPTION_INFO_T info;
    uint8_t cpu_id = 0;

#ifdef CP_TRACE_ENABLE
    cpu_id = get_cpu_id() ? 1 : 0;
#endif

    crash_occurs[cpu_id] = true;

#if defined(CHIP_BEST1501SIMU) || defined(CHIP_BEST1600SIMU) || defined(HOST_SIMU)
    hal_cmu_simu_set_val(0xdddddddd);
    while(1);
#endif

    int_lock_global();

#ifdef CPU_PC_DUMP
    hal_cpudump_disable(HAL_CPUDUMP_ID_0);
#endif

    hal_trace_fill_exception_info(&info, regs, extra, extra_len);

    *(volatile uint32_t *)RAM_BASE = (uint32_t)&info;

#if defined(CP_IN_SAME_EE) && !defined(CP_TRACE_ENABLE)
    if (cpu_id) {
        SAFE_PROGRAM_STOP();
    }
#endif

#if (defined(DEBUG) || defined(REL_TRACE_ENABLE))

    static const char title[] = NEW_LINE_STR "### EXCEPTION ###" NEW_LINE_STR;
    int len;

#ifdef CP_TRACE_ENABLE
    // Release all the possible trace locks
    hal_trace_cp_force_unlock();
#endif
    // Continue the trace
    hal_trace_force_continue();

#ifdef CRASH_DUMP_ENABLE
    bool full_dump = true;

#ifdef CP_TRACE_ENABLE
    if (cpu_id) {
        full_dump = false;
        if (cp_notify_cb) {
            cp_notify_cb(HAL_TRACE_STATE_CRASH_FAULT_START);
        }
    }
#endif

    if (full_dump) {
#ifdef TRACE_TO_APP
        hal_trace_app_notify_callback(HAL_TRACE_STATE_CRASH_FAULT_START);
#endif
    }
#endif

    hal_trace_flush_buffer();

    // hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_52M);

    len = hal_trace_print_time(trace_seq, TR_LEVEL_CRITICAL, TR_MODULE_NONE, &crash_buf[0], sizeof(crash_buf));
    if (len > 0) {
        hal_trace_output_linefeed();
        hal_trace_output((unsigned char *)crash_buf, len);
    }
    hal_trace_output((unsigned char *)title, sizeof(title) - 1);

    hal_trace_print_fault_info(&info);

    hal_trace_flush_buffer();

#ifdef NO_MPU_DEFAULT_MAP
    // TODO: Setup a safer map for crash dump (e.g., uncached trace buffer)
    mpu_close();
#endif

    hal_trace_print_stack(extra[2]);

    hal_trace_print_backtrace(extra[2], TRACE_BACKTRACE_SEARCH_WORD, TRACE_BACKTRACE_NUM);

    hal_trace_output_linefeed();

    hal_trace_flush_buffer();

#ifdef CPU_PC_DUMP
    bool pc_dump_valid = true;

#ifdef CP_TRACE_ENABLE
#ifdef CP_CPU_PC_DUMP
    pc_dump_valid = !!cpu_id;
#else
    pc_dump_valid = !cpu_id;
#endif
#endif

    if (pc_dump_valid) {
        hal_cpudump_dump_pc(HAL_CPUDUMP_ID_0);
#if (DUMPLR_TOTAL_NUM > 0)
        hal_cpudump_dump_lr(HAL_CPUDUMP_ID_0);
#endif
        hal_trace_output_linefeed();
    }
#endif

#ifdef CRASH_DUMP_ENABLE
    if (full_dump) {
        hal_trace_crash_dump_callback();
        hal_trace_flush_buffer();

#ifdef PROFILE_ENABLE
        hal_profile_dump();
#endif

#ifndef __ARM_ARCH_ISA_ARM
#if 0 //def TRACE_TO_APP
        // Crash-Dump "Lite-Version"
        if (app_crash_custom_cb) {
            uint32_t *stack;
            app_crash_custom_cb((unsigned char *)regs,
                           CRASH_DUMP_REGISTERS_NUM_BYTES);
            stack =  (uint32_t *)(__get_MSP() & ~3);
            app_crash_custom_cb((unsigned char *)stack,
                           ((CRASH_DUMP_STACK_NUM_BYTES)/2));
            stack =  (uint32_t *)(__get_PSP() & ~3);
            app_crash_custom_cb((unsigned char *)stack,
                          ((CRASH_DUMP_STACK_NUM_BYTES)/2));
        }
#endif

#ifdef CORE_DUMP
        {
            static CrashCatcherExceptionRegisters eregs;

            eregs.msp = info.SP;
            eregs.psp = info.SP;
            eregs.exceptionPSR = regs[16] & 0x0700FE00;
            eregs.r4 = regs[4];
            eregs.r5 = regs[5];
            eregs.r6 = regs[6];
            eregs.r7 = regs[7];
            eregs.r8 = regs[8];
            eregs.r9 = regs[9];
            eregs.r10 = regs[10];
            eregs.r11 = regs[11];
            eregs.exceptionLR = regs[19];
            CrashCatcher_Entry( &eregs);
        }
#endif
#endif // !__ARM_ARCH_ISA_ARM

#ifdef TRACE_TO_APP
        hal_trace_app_notify_callback(HAL_TRACE_STATE_CRASH_END);
#endif
    }

#ifdef CP_TRACE_ENABLE
    if (cpu_id) {
        if (cp_notify_cb) {
            cp_notify_cb(HAL_TRACE_STATE_CRASH_END);
        }
        SAFE_PROGRAM_STOP();
    }
#endif
#endif // CRASH_DUMP_ENABLE

#endif // DEBUG || REL_TRACE_ENABLE

    hal_trace_crash_end();
}

static void hal_trace_fault_exc_frame_analyze(void *p_stk, uint32_t* ar, uint32_t* special_ar)
{
#ifdef RTOS
    XtExcFrame *stk_frame = (XtExcFrame *)p_stk;
    ar[0] = stk_frame->a0;
    ar[1] = stk_frame->a1;
    ar[2] = stk_frame->a2;
    ar[3] = stk_frame->a3;
    ar[4] = stk_frame->a4;
    ar[5] = stk_frame->a5;
    ar[6] = stk_frame->a6;
    ar[7] = stk_frame->a7;
    ar[8] = stk_frame->a8;
    ar[9] = stk_frame->a9;
    ar[10] = stk_frame->a10;
    ar[11] = stk_frame->a11;
    ar[12] = stk_frame->a12;
    ar[13] = stk_frame->a13;
    ar[14] = stk_frame->a14;
    ar[15] = stk_frame->a15;

    special_ar[0] = stk_frame->pc;
    special_ar[1] = stk_frame->ps;
    special_ar[2] = (uint32_t)stk_frame;
    special_ar[3] = stk_frame->sar;
#ifdef XT_USE_SWPRI
    special_ar[4] = stk_frame->vpri;
#endif
    special_ar[5] = stk_frame->exccause;
#if XCHAL_HAVE_LOOPS
    special_ar[6] = stk_frame->lcount;
    special_ar[7] = stk_frame->lbeg;
    special_ar[8] = stk_frame->lend;
#endif
#ifndef __XTENSA_CALL0_ABI__
    special_ar[9] = stk_frame->tmp0;
    special_ar[10] = stk_frame->tmp1;
    special_ar[11] = stk_frame->tmp2;
#endif
#else
    UserFrame *stk_frame = (UserFrame *)p_stk;
    ar[0] = stk_frame->pc;
    ar[1] = (uint32_t)stk_frame;
    ar[2] = stk_frame->a2;
    ar[3] = stk_frame->a3;
    ar[4] = stk_frame->a4;
    ar[5] = stk_frame->a5;

    special_ar[0] = stk_frame->pc;
    special_ar[1] = stk_frame->ps;
    special_ar[2] = (uint32_t)stk_frame;
    special_ar[3] = stk_frame->sar;
    special_ar[4] = stk_frame->vpri;
    special_ar[5] = stk_frame->exccause;
#if XCHAL_HAVE_LOOPS
    special_ar[6] = stk_frame->lcount;
    special_ar[7] = stk_frame->lbeg;
    special_ar[8] = stk_frame->lend;
#endif

#if XCHAL_HAVE_MAC16
    special_ar[9] = stk_frame->acclo;
    special_ar[10] = stk_frame->acchi;
    special_ar[11] = stk_frame->mr[0];
    special_ar[12] = stk_frame->mr[1];
    special_ar[13] = stk_frame->mr[2];
    special_ar[14] = stk_frame->mr[3];
#endif
#endif

}

static void hal_trace_fault_handler(void *p_stk)
{
    uint32_t ar[16];
    uint32_t special_ar[15];

    hal_trace_fault_exc_frame_analyze(p_stk, ar, special_ar);

    // TODO: Save FP registers (and check lazy floating-point context preservation)
    // TRACE(0,"%p", stk_frame);
    // Push all Registers to SP
    // R0-R15 PS SAR LOOPS EXCCAUSE
#ifndef __XTENSA_CALL0_ABI__
    __asm__ volatile ("call8    xthal_window_spill\n");
#endif
    hal_cache_sync_all(HAL_CACHE_ID_D_CACHE);

    hal_trace_fault_dump(ar, special_ar, sizeof(special_ar));
}
#endif

#if defined(RTOS) && !defined(__NuttX__)
void hal_trace_print_thread_sol_info_xt(XtSolFrame * frame)
{
    int len;
    const uint32_t PS = (uint32_t)frame->ps;

    REL_TRACE_NOTS(0, "--- Solicited Thread");
#ifdef __XTENSA_CALL0_ABI__
    len = snprintf(crash_buf, sizeof(crash_buf), "    PC =%08X, %s, RETURN=%08X" NEW_LINE_STR,
        (unsigned)frame->pc, hal_trace_get_vector_mode_str(PS), (unsigned)frame->a12);
#else
    len = snprintf(crash_buf, sizeof(crash_buf), "    PC =%08X, %s, RETURN=%08X" NEW_LINE_STR,
        (unsigned)frame->pc, hal_trace_get_vector_mode_str(PS), (unsigned)frame->a0);
#endif
    len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, "    EXIT =%08X, NEXT=%08X" NEW_LINE_STR,
        (unsigned)frame->exit, (unsigned)frame->next);

    hal_trace_output((unsigned char *)crash_buf, len);
#ifdef __XTENSA_CALL0_ABI__
    hal_trace_print_common_registers((const uint32_t *)&frame->a12, 4);
#else
    hal_trace_print_common_registers((const uint32_t *)&frame->a0, 4);
#endif
    hal_trace_printf_ps_info_xt(PS);

}

static bool hal_trace_is_exit_from_int(long exit)
{
    extern void _xt_user_exit();
    extern void _xt_medint2_exit();
    extern void _xt_medint3_exit();

    const static void* int_exit_array[] = {
        _xt_user_exit,
        _xt_medint2_exit,
        _xt_medint3_exit,
    };

    for (uint32_t i = 0 ; i < ARRAY_SIZE(int_exit_array); i++) {
        if (int_exit_array[i] == (void*)exit) {
            return true;
        }
    }
    return false;
}

void hal_trace_print_thread_exce_info_xt(XtExcFrame *frame)
{
    uint32_t ar[16];
    uint32_t special_ar[15];
    struct EXCEPTION_INFO_T info;
    int len;
    const long EXIT = frame->exit;

    REL_TRACE_NOCRLF_NOTS(0, "--- Exception Thread");

    if (hal_trace_is_exit_from_int(EXIT)) {
        const uint32_t PS = (uint32_t)frame->ps;
        REL_TRACE_NOTS(0, "--- interrupted by low or mid level interrupt");

        len = snprintf(crash_buf, sizeof(crash_buf), "    PC =%08X, %s, EXIT =%08X" NEW_LINE_STR,
            (unsigned)frame->pc, hal_trace_get_vector_mode_str(PS), (unsigned)EXIT);

        len += snprintf(&crash_buf[len], sizeof(crash_buf) - len, "    LR =%08X, SP =%08X" NEW_LINE_STR,
            (unsigned)frame->a0, (unsigned)frame->a1);

        hal_trace_output((unsigned char *)crash_buf, len);

        hal_trace_printf_ps_info_xt(PS);
    } else {
        REL_TRACE_NOTS(0, "--- interrupted by exception");

        hal_trace_fault_exc_frame_analyze(frame, ar, special_ar);

        hal_trace_fill_exception_info(&info, ar, special_ar, sizeof(special_ar));

        hal_trace_print_fault_info_xt(&info);
    }
}
#endif

//==============================================================================
// TRACE RX
//==============================================================================

#if 0 //(defined(DEBUG) || defined(REL_TRACE_ENABLE))

enum HAL_TRACE_RX_STATE_T {
    HAL_TRACE_RX_STATE_CLOSED = 0,
    HAL_TRACE_RX_STATE_OPENED,
    HAL_TRACE_RX_STATE_SLEEP,
};

#ifdef UART0_BASE
static enum HAL_TRACE_RX_STATE_T trace_rx_state;
static uint8_t *trace_rx_buf;
static uint32_t trace_rx_len;
static HAL_TRACE_RX_CALLBACK_T trace_rx_cb;

static void hal_trace_rx_start(void)
{
    uint32_t desc_cnt = 1;
    union HAL_UART_IRQ_T mask;
    struct HAL_DMA_DESC_T dma_desc_rx;
    int ret;

    mask.reg = 0;
    mask.BE = 0;
    mask.FE = 0;
    mask.OE = 0;
    mask.PE = 0;
    mask.RT = 1;

    // TODO: Use stream mode
    ret = hal_uart_dma_recv_mask(trace_uart, trace_rx_buf, trace_rx_len, &dma_desc_rx, &desc_cnt, &mask);
    ASSERT(ret == 0, "%s: Failed to start dma rx: %d", __func__, ret);
}

static void hal_trace_rx_stop(void)
{
    union HAL_UART_IRQ_T mask;

    hal_uart_stop_dma_recv(trace_uart);

    mask.reg = 0;
    hal_uart_irq_set_mask(trace_uart, mask);
}

static void hal_trace_rx_irq_handler(uint32_t xfer_size, int dma_error, union HAL_UART_IRQ_T status)
{
    POSSIBLY_UNUSED int res = 0;

    if (trace_rx_cb == NULL) {
        return;
    }

    if (xfer_size) {
        res = trace_rx_cb(trace_rx_buf, xfer_size);
        //TRACE(0, "%s: trace_rx_cb (%p) prase data error: %d", __func__, trace_rx_cb, res);
    }
    if (xfer_size || status.RT) {
        if (trace_rx_state == HAL_TRACE_RX_STATE_OPENED) {
            hal_trace_rx_start();
        }
    }
}
#endif

int hal_trace_rx_open(unsigned char *buf, unsigned int len, HAL_TRACE_RX_CALLBACK_T rx_callback)
{
    if (buf == NULL || len == 0 || rx_callback == NULL) {
        return 1;
    }

#ifdef UART0_BASE
    if (!hal_trace_is_uart_transport(trace_transport)) {
        return 2;
    }

#if !(defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0))
    int ret;

    trace_uart = HAL_UART_ID_0 + (trace_transport - HAL_TRACE_TRANSPORT_UART0);
    ret = hal_uart_open(trace_uart, &uart_cfg);
    if (ret) {
        return ret;
    }
#endif

    trace_rx_buf = buf;
    trace_rx_len = len;
    trace_rx_cb = rx_callback;

    hal_uart_irq_set_dma_handler(trace_uart, hal_trace_rx_irq_handler, NULL);

    if (trace_rx_state != HAL_TRACE_RX_STATE_OPENED) {
        trace_rx_state = HAL_TRACE_RX_STATE_OPENED;
        hal_trace_rx_start();
    }
#endif

    return 0;
}

int hal_trace_rx_close(void)
{
#ifdef UART0_BASE
    uint32_t lock;

    if (!hal_trace_is_uart_transport(trace_transport)) {
        return 2;
    }

    lock = int_lock();
    hal_trace_rx_stop();
    trace_rx_state = HAL_TRACE_RX_STATE_CLOSED;
    int_unlock(lock);

    trace_rx_buf = NULL;
    trace_rx_len = 0;
    trace_rx_cb = NULL;

#if !(defined(TRACE_CPU_IMM_OUTPUT) || (TRACE_BUF_SIZE > 0))
    hal_uart_close(trace_uart);
#endif
#endif

    return 0;
}

int hal_trace_rx_sleep(void)
{
#ifdef UART0_BASE
    uint32_t lock;

    if (trace_rx_state != HAL_TRACE_RX_STATE_OPENED) {
        return 1;
    }

    lock = int_lock();
    hal_trace_rx_stop();
    trace_rx_state = HAL_TRACE_RX_STATE_SLEEP;
    int_unlock(lock);
#endif

    return 0;
}

int hal_trace_rx_wakeup(void)
{
#ifdef UART0_BASE
    if (trace_rx_state != HAL_TRACE_RX_STATE_SLEEP) {
        return 1;
    }

    if (trace_rx_buf == NULL || trace_rx_len == 0 || trace_rx_cb == NULL) {
        return 2;
    }

    trace_rx_state = HAL_TRACE_RX_STATE_OPENED;
    hal_trace_rx_start();
#endif

    return 0;
}

#endif
