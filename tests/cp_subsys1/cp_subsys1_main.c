/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "cp_subsys1.h"
#include "cp_subsys1_core.h"
#include "cp_subsys1_msg.h"
#include "cp_subsys1_trc_to_mcu.h"
#include "cp_subsys1_msg_test.h"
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
#include "hal_analogif.h"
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

#ifdef DMA_POLLING
#include "dma_polling_srv.h"
#include "dma_polling_algo.h"
#endif

#ifdef MCX_ENABLE
#include "mcx.h"
#include "mcx_example.h"
#endif

#ifdef OPENAMP_ENABLE
#include "open-amp/apps/rpmsg_app.h"
#ifdef USE_BES_RPCHAN
#include "rpchan/bes_rpchan.h"
#endif
#ifdef RPMSG_FACTORY
#include "factory_section.h"
#endif
#endif

#ifdef APP_RPC_ENABLE
#include "app_rpc_api.h"
#endif

#ifdef APP_RPC_MCU_CP_EN
#include "rpc_mcu_cp.h"
#endif

#if defined(UTILS_ESHELL_EN)
#include "eshell.h"
#endif

#ifdef NET_EN
extern void net_system_init(void);
#endif

#ifdef A2DP_DECODER_CROSS_CORE
#include "a2dp_decoder_cc_off_bth.h"
#endif
#ifdef GAF_CODEC_CROSS_CORE
#include "gaf_codec_cc_common.h"
#endif
#if defined(RPMSG_SYSFREQ)
#include "rpmsg_app.h"
#endif

#ifdef ETHOSU_TEST
#include "ethosu_test.h"
#elif defined(TFLITE_IF_TEST)
#include "tflite_if_test.h"
#endif

static cp_subsys1_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY]={0,};
static cp_subsys1_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY]={0,};
POSSIBLY_UNUSED static cp_subsys1_core_set_sys_freq_cb core_sys_freq_cb;

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

int cp_subsys1_open(CP_SUBSYS1_RX_IRQ_HANDLER rx_hdlr, CP_SUBSYS1_TX_IRQ_HANDLER tx_hdlr)
{
    int ret;

    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE0, HAL_RMT_IPC_CHAN_0, rx_hdlr, tx_hdlr, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

#if defined(CP_SUBSYS1_TRC_TO_MCU) && defined(CP_SUBSYS1_RMT_TRC_IN_MSG_CHAN)
    cp_subsys1_trace_session_register();
#endif

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);

    return 0;
}

int cp_subsys1_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int cp_subsys1_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int cp_subsys1_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}

int cp_subsys1_close(void)
{
    return hal_rmt_ipc_close(rmt_ipc_ep);
}

void cp_subsys1_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, cp_subsys1_core_rx_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id %d", __func__, id);
    core_rx_handler[id] = irqHandler;
}

void cp_subsys1_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, cp_subsys1_core_tx_done_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "[%s]: Bad id %d", __func__, id);
    core_tx_handler[id] = irqHandler;
}

#if !defined(RPMSG_SYSFREQ)
void cp_subsys1_core_register_sys_freq_cb(cp_subsys1_core_set_sys_freq_cb cb)
{
    core_sys_freq_cb = cb;
    if (cb && hal_sysfreq_get_top_user() < HAL_SYSFREQ_USER_QTY) {
        cb(hal_sysfreq_get());
    }
}
#endif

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
    static struct CP_SUBSYS1_MSG_T msg;
    int ret;
    uint32_t seq;

    msg.hdr.id = CP_SUBSYS1_MSG_ID_SET_FREQ;
    msg.hdr.reply = 0;
    msg.seq = 0;
    msg.param[0] = freq;

    ret = cp_subsys1_send_seq(&msg, sizeof(msg), &seq);
    ASSERT(ret == 0, "Failed to send SET_FERQ msg: %d", ret);
    while (cp_subsys1_tx_active(seq)) {
        hal_rmt_ipc_tx_irq_run(rmt_ipc_ep);
    }
}

#if !defined(RTOS)
#if defined(SLEEP_TEST) && !defined(NO_TIMER)
static HWTIMER_ID wakeup_timer;
static uint32_t wakeup_cnt;
static const uint32_t timer_ms =
#ifdef SIMU
    7;
#else
    1000;
#endif

static void timer_handler(void *param)
{
    uint32_t ticks;

#ifndef SIMU
    TRACE(0, "%s: param=%p", __func__, param);
#endif

    if (wakeup_cnt < 20) {
        cp_subsys1_msg_test_send(&wakeup_cnt, sizeof(wakeup_cnt));
    }
    wakeup_cnt++;

    sleep_test_exec_timer_callback(param);

    ticks = MS_TO_TICKS(timer_ms);
#ifdef RANDOM_WAKEUP_INTVL
    ticks = rand() % ticks;
#endif
    hwtimer_start(wakeup_timer, ticks);
}
#endif
#endif
#endif

POSSIBLY_UNUSED static unsigned int rx_handler(const void *data, unsigned int len)
{
    uint32_t ret_len = -1;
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
                return ret_len;
            }
        }
    }
#else
    if (core_rx_handler[i]) {
        return core_rx_handler[i](data, len);
    }
#endif

    return ret_len;
}

POSSIBLY_UNUSED static void tx_handler(const void *data, unsigned int len)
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

#if !defined(RTOS)
    cp_subsys1_msg_release(data, len);
#endif
}

#if !defined(RPMSG_SYSFREQ)
static int cp_subsys1_set_sys_freq(enum HAL_CMU_FREQ_T freq)
{
    //TRACE(0, "%s: Req sys freq: %u (cb=%p)", __func__, freq, core_sys_freq_cb);

    if (core_sys_freq_cb) {
        core_sys_freq_cb(freq);
    }
    return 0;
}
#endif

#if !defined(RTOS) && defined(MCU2CP_MSG_TEST)
static void mcu2cp_msg_test_client(void)
{
    cp_subsys1_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_rx_handler);
    cp_subsys1_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_tx_handler);
    rmt_msg_test(true, cp_subsys1_msg_test_send, cp_subsys1_get_msg_test_data);
}
#endif

#ifdef BT_WATCH_APP
static osThreadId_t main_thread_tid = NULL;

int signal_send_to_main_thread(uint32_t signals)
{
    osThreadFlagsSet(main_thread_tid, signals);
    return 0;
}

WEAK int system_shutdown(void)
{
    TR_INFO(TR_MOD(MAIN), "system_shutdown!!");
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x4);
    while (1) {
        TRACE(0, "system_shutdown");
        osDelay(1000);
    }
    return 0;
}

WEAK int system_reset(void)
{
    osThreadSetPriority(main_thread_tid, osPriorityRealtime);
    osSignalSet(main_thread_tid, 0x8);
    while (1) {
        TRACE(0, "system_reset");
        osDelay(1000);
    }
    return 0;
}
#else // !BT_WATCH_APP
static void cp_subsys1_test_modules_init(void)
{
    POSSIBLY_UNUSED int ret = 0;

#if defined(SLEEP_TEST) || !defined(NOAPP)
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
#endif
    hal_sysfreq_print_user_freq();

#if defined(RTOS)
#ifdef NET_EN
    net_system_init();
#endif
#else // !RTOS
#ifdef MCU2CP_MSG_TEST
    mcu2cp_msg_test_client();
#endif

#ifdef MCU2CP_COMM_DEMO_TEST
    sleep_test_register_loop_callback(cp_subsys1_data_process_handle);
    cp_subsys1_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu2cp_msg_test_rx_handler);
    cp_subsys1_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu2cp_msg_test_tx_done_handler);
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
#endif // !RTOS

#ifdef ETHOSU_TEST
    ethosu_test(96); // 96: u55 freq
#elif defined(TFLITE_IF_TEST)
    tflite_if_test();
#endif
}
#endif // !BT_WATCH_APP

int MAIN_ENTRY(void)
{
    POSSIBLY_UNUSED int ret;
    POSSIBLY_UNUSED int unique_id = 0;

    hwtimer_init();
    hal_dma_open();
#ifndef NO_ISPI
    hal_analogif_open();
    hal_iomux_ispi_access_init();
#endif

#if defined(AON_MAILBOX_SIZE) && (AON_MAILBOX_SIZE > 0)
    aon_mbx_heap_init();
#endif

#ifdef CP_SUBSYS1_TRC_TO_MCU
    cp_subsys1_trace_to_mcu();
#endif

#ifdef DEBUG
    enum HAL_TRACE_TRANSPORT_T transport;

#ifdef CP_SUBSYS1_TRC_TO_MCU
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

#ifdef MCX_ENABLE
    mcx_init();
#endif

#ifdef APP_MCPP_SRV
    extern void mcpp_srv_open(void);
    mcpp_srv_open();
#endif

#if defined(OPENAMP_ENABLE) && defined(USE_BES_RPCHAN)
    bes_rpchan_init_all();
    bes_rpchan_register_callback(HAL_RMT_IPC_CORE_CORE0, BES_RPCHAN_CB_LV0, BES_RPCHAN_RX_MASK, (void *)rx_handler);
    bes_rpchan_register_callback(HAL_RMT_IPC_CORE_CORE0, BES_RPCHAN_CB_LV0, BES_RPCHAN_TX_MASK, (void *)tx_handler);
#if defined(RPMSG_SYSFREQ)
    extern int rpmsg_sysfreq_init(void);
    rpmsg_sysfreq_init();
#endif

#ifdef RPMSG_PMU
    extern void pmu_rpmsg_init(void);
    pmu_rpmsg_init();
#endif
#ifdef RPMSG_FACTORY
    factory_rpmsg_init();
#endif
#ifdef RPMSG_NVRECORD
    extern void nvrecord_rpmsg_init(void);
    nvrecord_rpmsg_init();
#endif
#ifdef FLASH_NV_FACTORY
    factory_section_init();
#endif
#else
#ifdef APP_RPC_MCU_CP_EN
    cp_subsys1_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu_cp_data_received);
    cp_subsys1_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, mcu_cp_data_tx_done);
#endif
#ifdef APP_RPC_ENABLE
    dsp_m55_core_app_init();
#endif
    cp_subsys1_open(rx_handler, tx_handler);
#endif

#if defined(SUBSYS_FLASH_BOOT) && !defined(NO_FLASH_INIT)
    hal_norflash_show_id_state(HAL_FLASH_ID_0, true);
#endif

    hal_sleep_start_stats(10000, 10000);

#ifdef DMA_POLLING
    dma_polling_srv_core_init();
    dma_polling_algo_user_init();
#endif

#ifdef ANC_ASSIST_DSP
    voice_assist_user_init();
    anc_assist_dsp_open();
#endif

#ifdef DMA_AUDIO_APP
    dma_audio_app_init(true);
#endif

#ifdef NOAPP
    ret = hal_rmt_ipc_send(rmt_ipc_ep, handshake_msg, (sizeof(handshake_msg) - 1));
    ASSERT(ret == 0, "hal_rmt_ipc_send failed: %d", ret);

    cp_subsys1_core_register_sys_freq_cb(set_sys_freq_test);
#endif

#if !defined(RPMSG_SYSFREQ)
    hal_sysfreq_subsys_set_freq_register(cp_subsys1_set_sys_freq);
#endif

#if defined(UTILS_ESHELL_EN)
    eshell_open(0, true);
#endif
#ifdef BT_WATCH_APP
    extern int app_init(void);
    main_thread_tid = osThreadGetId();
    app_init();
#else // !BT_WATCH_APP
    cp_subsys1_test_modules_init();
#endif // !BT_WATCH_APP

#ifdef SMF_PLAYER_EN
#if defined(APP_RPC_ENABLE) && defined(APP_RPC_MCU_CP_EN)
    app_rpc_ctx_init(APP_RPC_CORE_MCU_CP);
#endif
    extern bool smf_msg_service_open();smf_msg_service_open();
#endif

#if !defined(RPMSG_SYSFREQ)
    cp_subsys1_core_register_sys_freq_cb(app_dsp_m55_core_set_sys_freq);
#endif

#if defined(A2DP_DECODER_CROSS_CORE) || defined(GAF_CODEC_CROSS_CORE)
    dsp_m55_core_app_init();

#ifdef GAF_CODEC_CROSS_CORE
#ifdef GAF_ENCODER_CROSS_CORE_USE_M55
    gaf_codec_encoder_m55_init();
#endif
#ifdef GAF_DECODER_CROSS_CORE_USE_M55
    gaf_codec_decoder_m55_init();
#endif
#endif

#ifdef A2DP_DECODER_CROSS_CORE
    a2dp_decoder_cc_off_bth_init();
#endif
#endif

#if defined(MCX_ENABLE)
    mcx_example_init();
#if defined(MCX_DEMO)
    mcx_example_main();
#endif
#endif

    while (1) {
#if defined(APP_MCPP_SRV) && !defined(RTOS)
        mcpp_server_baremetal_main();
#endif

#if defined(MCX_ENABLE)
        mcx_run();
#endif

#ifdef DMA_AUDIO_APP
        dma_audio_app_thread();
#endif
        sleep_test_exec_loop_callback();
#ifdef NOAPP
#ifdef RTOS
#if defined(OPENAMP_ENABLE)
        static int cnt = 0;
#if defined(CHIP_SUBSYS_BTH)
        TRACE(0, "bthcp alive/%d", cnt++);
#else
        TRACE(0, "cp alive/%d", cnt++);
#endif
        osDelay(3000);
#else
        osDelay(2);
#endif
#else
        hal_sleep_enter_sleep();
#endif
#else
#if defined(OPENAMP_ENABLE)
        static int cnt = 0;
#if defined(CHIP_SUBSYS_BTH)
        TRACE(0, "bthcp alive/%d", cnt++);
#else
        TRACE(0, "cp alive/%d", cnt++);
#endif
        osDelay(3000);
#else
        osSignalWait(0x0, osWaitForever);
#endif
#endif
    }

    return 0;
}

