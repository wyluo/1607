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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "cp_subsys.h"
#include "cp_subsys_core.h"
#include "cp_subsys_msg.h"
#include "cp_subsys_trc_to_mcu.h"
#include "cp_subsys_msg_test.h"
#include "dsp_m55_core_app.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#if defined(SUBSYS_FLASH_BOOT) && !defined(NO_FLASH_INIT)
#include "hal_norflash.h"
#endif
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hwtimer_list.h"
#include "main_entry.h"
#include "heap_api.h"
#if defined(NOAPP) && defined(MCU2CP_MSG_TEST)
#include "rmt_msg_test.h"
#endif
#ifdef MCU2CP_COMM_DEMO_TEST
#include "mcu2cp_comm_test.h"
#endif
#ifdef HWTEST
#include "hwtest.h"
#endif
#ifdef DMA_AUDIO_APP
#include "dma_audio_app.h"
#endif
#ifdef ANC_ASSIST_DSP
#include "anc_assist_dsp.h"
#include "app_voice_assist.h"
#endif
#if defined(APP_MCPP_SRV) && !defined(RTOS)
#include "mcpp_cmd.h"
extern void mcpp_server_baremetal_main(void);
#endif
#ifdef SENSOR_TEST
#include "sensor_test.h"
#endif

#ifdef MCX_ENABLE
#include "mcx.h"
#include "mcx_example.h"
#endif

#ifdef DMA_POLLING
#include "dma_polling_srv.h"
#include "dma_polling_algo.h"
#endif

#if defined(SENSOR_HUB)
#include "sensor_hub_core_app.h"
#endif

#ifdef A2DP_DECODER_CROSS_CORE
#include "a2dp_decoder_cc_off_bth.h"
#endif
// #ifdef GAF_CODEC_CROSS_CORE
// #include "gaf_codec_cc_common.h"
// #endif

#ifdef ETHOSU_TEST
#include "ethosu_test.h"
#elif defined(TFLITE_IF_TEST)
#include "tflite_if_test.h"
#endif

static cp_subsys_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY]={0,};
static cp_subsys_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY]={0,};
static cp_subsys_core_set_sys_freq_cb core_sys_freq_cb;

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

int cp_subsys_open(CP_SUBSYS_RX_IRQ_HANDLER rx_hdlr, CP_SUBSYS_TX_IRQ_HANDLER tx_hdlr)
{
    int ret;

    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE0, HAL_RMT_IPC_CHAN_0, rx_hdlr, tx_hdlr, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);

    return 0;
}

int cp_subsys_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int cp_subsys_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int cp_subsys_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}

void cp_subsys_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, cp_subsys_core_rx_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id %d", __func__, id);
    core_rx_handler[id] = irqHandler;
}

void cp_subsys_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, cp_subsys_core_tx_done_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id %d", __func__, id);
    core_tx_handler[id] = irqHandler;
}

#if defined(SENSOR_HUB)
int sensor_hub_send_seq(const void *data, unsigned int len, unsigned int *seq) __attribute__((alias("cp_subsys_send_seq")));
int sensor_hub_send(const void *data, unsigned int len) __attribute__((alias("cp_subsys_send")));
int sensor_hub_tx_active(unsigned int seq) __attribute__((alias("cp_subsys_tx_active")));
void sensor_hub_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, cp_subsys_core_tx_done_irq_handler_t irqHandler) __attribute__((alias("cp_subsys_core_register_rx_irq_handler")));
void sensor_hub_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, cp_subsys_core_tx_done_irq_handler_t irqHandler) __attribute__((alias("cp_subsys_core_register_tx_done_irq_handler")));
#endif

void cp_subsys_core_register_sys_freq_cb(cp_subsys_core_set_sys_freq_cb cb)
{
    core_sys_freq_cb = cb;
    if (cb) {
        cb(hal_sysfreq_get());
    }
}

static HWTIMER_CALLBACK_T timer_cb[3];
static void (*loop_cb[3])(void);

void sleep_test_register_timer_callback(HWTIMER_CALLBACK_T cb)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(timer_cb); i++) {
        if (!timer_cb[i]) {
            timer_cb[i] = cb;
            return;
        }
    }

    ASSERT(false, "%s: failed", __func__);
}

POSSIBLY_UNUSED
static void sleep_test_exec_timer_callback(void *param)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(timer_cb); i++) {
        if (timer_cb[i]) {
            timer_cb[i](param);
        }
    }
}

void sleep_test_register_loop_callback(void (*cb)(void))
{
    for (uint32_t i = 0; i < ARRAY_SIZE(loop_cb); i++) {
        if (!loop_cb[i]) {
            loop_cb[i] = cb;
            return;
        }
    }

    ASSERT(false, "%s: failed", __func__);
}

POSSIBLY_UNUSED
static void sleep_test_exec_loop_callback(void)
{
    for (uint32_t i = 0; i < ARRAY_SIZE(loop_cb); i++) {
        if (loop_cb[i]) {
            loop_cb[i]();
        }
    }
}

#ifdef NOAPP
static const uint8_t handshake_msg[] = "Hi";

static void set_sys_freq_test(unsigned int freq)
{
    static struct CP_SUBSYS_MSG_T msg;
    int ret;
    uint32_t seq;

    msg.hdr.id = CP_SUBSYS_MSG_ID_SET_FREQ;
    msg.hdr.reply = 0;
    msg.seq = 0;
    msg.param[0] = freq;

    ret = cp_subsys_send_seq(&msg, sizeof(msg), &seq);
    ASSERT(ret == 0, "Failed to send SET_FERQ msg: %d", ret);
    while (cp_subsys_tx_active(seq)) {
        hal_rmt_ipc_tx_irq_run(rmt_ipc_ep);
    }
}

#if defined(SLEEP_TEST) && !defined(NO_TIMER)
static HWTIMER_ID wakeup_timer;
static uint32_t wakeup_cnt;
static const uint32_t timer_ms = 9;

static void timer_handler(void *param)
{
    cp_subsys_msg_test_send(&wakeup_cnt, sizeof(wakeup_cnt));
    wakeup_cnt++;

    sleep_test_exec_timer_callback(param);

    hwtimer_start(wakeup_timer, MS_TO_TICKS(timer_ms));
}
#endif
#endif

static unsigned int rx_handler(const void *data, unsigned int len)
{
    uint32_t ret_len = len;
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#if defined(APP_MCPP_SRV) && !defined(RTOS)
    if (mcpp_check_rpc_cmd(data, len)) {
        mcpp_baremetal_received_data_handler(data, len);
        return len;
    }
#endif

#if defined(MCX_ENABLE)
    if (mcx_is_valid_message_buffer(data, len)) {
        mcx_received_handler(data, len);
        return len;
    }
#endif

#ifdef DMA_AUDIO_APP
    for (i = 0; i < CORE_IRQ_HDLR_ID_QTY; i++) {
        if (core_rx_handler[i]) {
            ret_len = core_rx_handler[i](data, len);
            if (ret_len == len) {
                break;
            }
        }
    }
#else
    if (core_rx_handler[i]) {
        ret_len = core_rx_handler[i](data, len);
    }
#endif

    return ret_len;
}

static void tx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#if defined(APP_MCPP_SRV) && !defined(RTOS)
    if (mcpp_check_rpc_cmd(data, len)) {
        mcpp_baremetal_send_data_done_handler(data, len);
        return;
    }
#endif

#if defined(MCX_ENABLE)
    if (mcx_is_valid_message_buffer(data, len)) {
        mcx_send_done_handler(data, len);
        return;
    }
#endif

#ifdef DMA_AUDIO_APP
    for (i = 0; i < CORE_IRQ_HDLR_ID_QTY; i++)
#endif
    {
        if (core_tx_handler[i]) {
            core_tx_handler[i](data, len);
        }
    }

#ifdef NOAPP
    cp_subsys_msg_release(data, len);
#endif
}

static int cp_subsys_set_sys_freq(enum HAL_CMU_FREQ_T freq)
{
    // TRACE(0, "%s: Req sys freq: %u (cb=%p)", __func__, freq, core_sys_freq_cb);

    if (core_sys_freq_cb) {
        core_sys_freq_cb(freq);
    }
    return 0;
}

#if defined(NOAPP) && defined(MCU2CP_MSG_TEST)
static void mcu2cp_msg_test_client(void)
{
    cp_subsys_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_rx_handler);
    cp_subsys_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_tx_handler);
    rmt_msg_test(true, cp_subsys_msg_test_send, cp_subsys_get_msg_test_data);
}
#endif

POSSIBLY_UNUSED
static void cp_subsys_test_modules_init(void)
{
    POSSIBLY_UNUSED int ret = 0;

#if defined(SLEEP_TEST) || !defined(NOAPP)
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
#endif
    hal_sysfreq_print_user_freq();

#ifdef NOAPP
#ifdef MCU2CP_MSG_TEST
    mcu2cp_msg_test_client();
#endif

#ifdef MCU2CP_COMM_DEMO_TEST
    sleep_test_register_loop_callback(cp_subsys_data_process_handle);
    cp_subsys_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu2cp_msg_test_rx_handler);
    cp_subsys_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu2cp_msg_test_tx_done_handler);
#endif

#ifdef CPU_MAX_POWER_TEST
    cpu_max_power_test();
#endif

#ifdef COREMARK_TEST
    coremark_test();
#endif

#ifdef DHRYSTONE_TEST
    dhrystone_test();
#endif

#ifdef SBC_TEST
    sbc_test();
#endif

#ifdef SENSOR_TEST
    sensor_test();
#endif

#ifdef BECO_TEST
    beco_test();
#endif

#if defined(SLEEP_TEST) && !defined(NO_TIMER)
    wakeup_timer = hwtimer_alloc(timer_handler, NULL);
    ASSERT(wakeup_timer, "Failed to alloc wakeup_timer");

    ret = hwtimer_start(wakeup_timer, MS_TO_TICKS(timer_ms));
#endif
#endif
}

int MAIN_ENTRY(void)
{
    POSSIBLY_UNUSED int ret;

    hwtimer_init();
    hal_dma_open();

#if defined(AON_MAILBOX_SIZE) && (AON_MAILBOX_SIZE > 0)
    aon_mbx_heap_init();
#endif

#ifdef CP_SUBSYS_TRC_TO_MCU
    cp_subsys_trace_to_mcu();
#endif

#ifdef DEBUG
    enum HAL_TRACE_TRANSPORT_T transport;

#ifdef CP_SUBSYS_TRC_TO_MCU
    transport = HAL_TRACE_TRANSPORT_NULL;
#elif (DEBUG_PORT == 1)
    hal_iomux_set_uart0();

    transport = HAL_TRACE_TRANSPORT_UART0;
#elif (DEBUG_PORT == 2)
    hal_iomux_set_uart1();

    transport = HAL_TRACE_TRANSPORT_UART1;
#else
    transport = HAL_TRACE_TRANSPORT_QTY;
#endif
    hal_trace_open(transport);
#endif

    cp_subsys_open(rx_handler, tx_handler);

#if !defined(CHIP_SUBSYS_BTH)
    cp_subsys_core_register_sys_freq_cb(app_dsp_m55_core_set_sys_freq);
#endif
    hal_sysfreq_subsys_set_freq_register(cp_subsys_set_sys_freq);
    TRACE(0,"hal_sysfreq_subsys_set_freq_register");

#if defined(SUBSYS_FLASH_BOOT) && !defined(NO_FLASH_INIT)
    hal_norflash_show_id_state(HAL_FLASH_ID_0, true);
#endif

    hal_sleep_start_stats(10000, 10000);

#ifdef MCX_ENABLE
    mcx_init();
#endif

#ifdef APP_MCPP_SRV
    extern void mcpp_srv_open(void);
    mcpp_srv_open();
#endif

#ifdef NOAPP
    ret = hal_rmt_ipc_send(rmt_ipc_ep, handshake_msg, (sizeof(handshake_msg) - 1));
    ASSERT(ret == 0, "hal_rmt_ipc_send failed: %d", ret);

    cp_subsys_core_register_sys_freq_cb(set_sys_freq_test);
#else
#if defined(SENSOR_HUB)
#ifdef CUSTOM_SENSOR
    sensor_hub_core_custom_app_init();
#else
    sensor_hub_core_app_init();
#endif
#endif

#if defined(APP_RPC_ENABLE)
    dsp_m55_core_app_init();
#endif

#ifdef A2DP_DECODER_CROSS_CORE
    a2dp_decoder_cc_off_bth_init();
#endif
#endif

    //cp_subsys_test_modules_init();

#ifdef ANC_ASSIST_DSP
    voice_assist_user_init();
    anc_assist_dsp_open();
#endif

#ifdef DMA_AUDIO_APP
    dma_audio_app_init(true);
#endif

#ifdef DMA_POLLING
    dma_polling_srv_core_init();
    dma_polling_algo_user_init();
#endif

#if defined(MCX_ENABLE)
    mcx_example_init();
#if defined(MCX_DEMO)
    mcx_example_main();
#endif
#endif

#ifdef ETHOSU_TEST
    ethosu_test(96); // 96: u55 freq
#elif defined(TFLITE_IF_TEST)
    tflite_if_test();
#endif

    while (1) {
#if defined(APP_MCPP_SRV) && !defined(RTOS)
        mcpp_server_baremetal_main();
#endif
#ifdef DMA_AUDIO_APP
        dma_audio_app_thread();
#endif
        sleep_test_exec_loop_callback();
#ifdef NOAPP
#ifdef RTOS
        osDelay(2);
#else
        hal_sleep_enter_sleep();
#endif
#else
        osSignalWait(0x0, 10000);
        TRACE(0, "cp subsys alive");
#endif
    }

    return 0;
}
