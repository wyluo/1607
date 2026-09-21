/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#include "plat_addr_map.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "dsp_m55.h"
#include "dsp_m55_comp_test.h"
#include "dsp_m55_core.h"
#include "dsp_m55_core_app.h"
#include "dsp_m55_msg.h"
#include "dsp_m55_trc_to_mcu.h"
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
#include "heap_api.h"
#include "hal_sleep.h"
#ifdef HWTEST
#include "hwtest.h"
#endif
#include "hwtimer_list.h"
#include "main_entry.h"
#ifdef MCU2DSP_M55_MSG_TEST
#include "rmt_msg_test.h"
#endif
#if defined(DSP_M55_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
#include "rmt_trace_client.h"
#endif

#ifdef DMA_AUDIO_APP
#include "dma_audio_app.h"
#endif

#ifdef CORE_BRIDGE_MULTI_HDLR
#include "stream_dma_rpc.h"
#endif

#ifdef ANC_ASSIST_DSP
#include "anc_assist_dsp.h"
#include "app_voice_assist.h"
#endif

#ifdef A2DP_DECODER_CROSS_CORE
#include "a2dp_decoder_cc_off_bth.h"
#endif


#ifdef OPENAMP_ENABLE
#include <rptun/chips/rptun_chips.h>
#endif

#define DSP_M55_CPU_WAKE_USER              HAL_CPU_WAKE_LOCK_USER_3

#ifdef MCX_ENABLE
#include "mcx.h"
#include "mcx_example.h"
#endif

#ifdef ETHOSU_TEST
#include "ethosu_test.h"
#elif defined(TFLITE_IF_TEST)
#include "tflite_if_test.h"
#endif

static dsp_m55_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY] = { 0, };
static dsp_m55_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY] = { 0, };
static dsp_m55_core_set_sys_freq_cb core_sys_freq_cb;

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

int dsp_m55_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int dsp_m55_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int dsp_m55_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}

static uint32_t g_cpu_freq = 96 * 1000000;

uint32_t get_cpu_freq_MHz(void)
{
    return (g_cpu_freq / 1000000);
}

int32_t set_cpu_freq_MHz(uint32_t freq)
{
    TRACE(2, "[%s] freq: %d", __func__, freq);
    g_cpu_freq = freq;

    return 0;
}

void dsp_m55_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, dsp_m55_core_rx_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "%s: invalid id %d", __func__, id);
    core_rx_handler[id] = irqHandler;
}

void dsp_m55_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, dsp_m55_core_tx_done_irq_handler_t irqHandler)
{
    ASSERT(id < CORE_IRQ_HDLR_ID_QTY, "%s: invalid id %d", __func__, id);
    core_tx_handler[id] = irqHandler;
}

void dsp_m55_core_register_sys_freq_cb(dsp_m55_core_set_sys_freq_cb cb)
{
    core_sys_freq_cb = cb;
    if (cb) {
        cb(hal_sysfreq_get());
    }
}

#ifdef NOAPP
static const uint8_t handshake_msg[] = "Hi";

static void set_sys_freq_test(unsigned int freq)
{
    static struct DSP_M55_MSG_T msg;
    int ret;
    uint32_t seq;

    msg.hdr.id = DSP_M55_MSG_ID_SET_FREQ;
    msg.hdr.reply = 0;
    msg.seq = 0;
    msg.param[0] = freq;

    ret = dsp_m55_send_seq(&msg, sizeof(msg), &seq);
    ASSERT(ret == 0, "Failed to send SET_FERQ msg: %d", ret);
    while (dsp_m55_tx_active(seq)) {
        hal_rmt_ipc_tx_irq_run(rmt_ipc_ep);
    }
}
#endif

#if defined(SLEEP_TEST) && !defined(NO_TIMER)
static HWTIMER_ID wakeup_timer;
static uint32_t wakeup_cnt;
static const uint32_t timer_ms = 7;

static void timer_handler(void *param)
{
    dsp_m55_send(&wakeup_cnt, sizeof(wakeup_cnt));
    wakeup_cnt++;
    hwtimer_start(wakeup_timer, MS_TO_TICKS(timer_ms));
}
#endif

static unsigned int rx_handler(const void *data, unsigned int len)
{
    uint32_t rlen = 0;
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#if defined(DSP_M55_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
    if (rmt_trace_client_rx_handler(data, len)) {
        return len;
    }
#endif

#ifdef CORE_BRIDGE_MULTI_HDLR
    if (dma_rpc_msg_check(data, len)) {
        i = CORE_IRQ_HDLR_PRIO_HIGH;
    }
#endif

    if (core_rx_handler[i]) {
        rlen = core_rx_handler[i](data, len);
    }
    return rlen;
}

static void tx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#if defined(DSP_M55_TRC_TO_MCU) && defined(RMT_TRC_IN_MSG_CHAN)
    if (rmt_trace_client_tx_handler_ext(data, len)) {
        return;
    }
#endif

#ifdef CORE_BRIDGE_MULTI_HDLR
    if (dma_rpc_msg_check(data, len)) {
        i = CORE_IRQ_HDLR_PRIO_HIGH;
    }
#endif

    if (core_tx_handler[i]) {
        core_tx_handler[i](data, len);
    }
}

#ifdef MCU2DSP_M55_MSG_TEST
static void mcu2dsp_m55_msg_test_client(void)
{
    dsp_m55_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_rx_handler);
    dsp_m55_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_tx_handler);
    rmt_msg_test(true, dsp_m55_send, NULL);
}
#endif

//#define TEST_FREQ_CURRENT
#ifdef TEST_FREQ_CURRENT
#include "string.h"

#define MAT_M 16
#define MAT_N 16
#define MAT_K 32

static uint16_t A[MAT_M*MAT_K];
static uint16_t B[MAT_K*MAT_N];
static uint32_t Cn[MAT_M*MAT_N];
//static uint32_t Cb[MAT_M*MAT_N];

void naive_mmult_aTb(const uint16_t *A, const uint16_t *B, uint32_t *C, int M, int N, int K)
{
    int i,j,p;
    uint32_t dot_p;

    for (i = 0; i < M; i++) {
      for (j = 0; j < N; j++) {
        // Calculate the dot product between A.column and B.column:
        dot_p = 0;
        for (p = 0; p < K; p++) {
           dot_p += A[i+p*M] * B[p*N+j]; // A[M][K] * B[K][N]
        }
        C[i*N+j] = dot_p;
      }
    }
}

void matrix_test(void)
{
    memset(A, 0, sizeof(A));
    memset(B, 0, sizeof(B));
    // 0 0...    4500 4501 4502 ...         0    0    0 ...
    // 1 0... x     0    0    0 ...    = 4500 4501 4502 ...
    // 2 0...                            9000 ...
    for(int i=0; i< 16; i++) { A[i] = i; B[i] = i+4500; }

    for (int k = 0; k < 1000; k++) {
        naive_mmult_aTb(A, B, Cn, MAT_M, MAT_N, MAT_K);
    }
}
#endif

#ifdef TEST_SINGLE_WIRE_COM
#include "communication_svr.h"
uint8_t test_buf[]={1,2,3,4,5,6,7,8,9};
#endif

static int dsp_m55_set_sys_freq(enum HAL_CMU_FREQ_T freq)
{
    // TRACE(0, "%s: Req sys freq: %u (cb=%p)", __func__, freq, core_sys_freq_cb);

    if (core_sys_freq_cb) {
        core_sys_freq_cb(freq);
    }
    return 0;
}

int MAIN_ENTRY(void)
{
    int ret;

    hwtimer_init();
#if defined(DMA_APPLIED_ON_M55)
    hal_dma_open();
#endif

#if defined(AON_MAILBOX_SIZE) && (AON_MAILBOX_SIZE > 0)
    aon_mbx_heap_init();
#endif

#ifdef DSP_M55_TRC_TO_MCU
    dsp_m55_trace_to_mcu();
#endif

#ifdef DEBUG
    enum HAL_TRACE_TRANSPORT_T transport;

#ifdef DSP_M55_TRC_TO_MCU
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

    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_BTH_C0, HAL_RMT_IPC_CHAN_0, rx_handler, tx_handler, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);

#if defined(SUBSYS_FLASH_BOOT) && !defined(NO_FLASH_INIT)
    hal_norflash_show_id_state(HAL_FLASH_ID_0, true);
#endif

    hal_sleep_start_stats(10000, 10000);

#ifdef MCX_ENABLE
    mcx_init();
#endif

#ifdef NOAPP
    ret = hal_rmt_ipc_send(rmt_ipc_ep, handshake_msg, (sizeof(handshake_msg) - 1));
    ASSERT(ret == 0, "hal_rmt_ipc_send failed: %d", ret);

    dsp_m55_core_register_sys_freq_cb(set_sys_freq_test);
#else
    hal_bus_wake_lock(DSP_M55_CPU_WAKE_USER);


#ifdef A2DP_DECODER_CROSS_CORE
    a2dp_decoder_cc_off_bth_init();
#endif
    dsp_m55_core_app_init();
    dsp_m55_core_register_sys_freq_cb(app_dsp_m55_core_set_sys_freq);
#endif

    hal_sysfreq_subsys_set_freq_register(dsp_m55_set_sys_freq);

#ifdef OPENAMP_ENABLE
    rptun_init_bth2m55(RPTUN_ROLE_SLAVE, rmt_ipc_ep);

#ifdef OPENAMP_ECHO_EXAMPLE
    int rpmsg_echo_bth2m55_slave(int argc, char *argv[]);
    rpmsg_echo_bth2m55_slave(0, NULL);
#endif
#endif

#ifdef ANC_ASSIST_DSP
    voice_assist_user_init();
    anc_assist_dsp_open();
#endif

#ifdef DMA_AUDIO_APP
    dma_audio_app_init(true);
#endif

#ifdef APP_MCPP_CLI
    extern void app_mcpp_init(void);
    app_mcpp_init();
#endif

#ifdef APP_MCPP_SRV
    extern void mcpp_srv_open(void);
    mcpp_srv_open();
#endif

#ifdef SMF_RPC_M55
   extern void smf_test_entry(); smf_test_entry();
#endif

#ifdef MCU2DSP_M55_MSG_TEST
    mcu2dsp_m55_msg_test_client();
#endif

#if defined(SLEEP_TEST) && !defined(NO_TIMER)
    wakeup_timer = hwtimer_alloc(timer_handler, NULL);
    ASSERT(wakeup_timer, "Failed to alloc wakeup_timer");

    ret = hwtimer_start(wakeup_timer, MS_TO_TICKS(timer_ms));
#endif

#if defined(SLEEP_TEST) || !defined(NOAPP)
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
#endif
    hal_sysfreq_print_user_freq();

#ifdef TEST_SINGLE_WIRE_COM
    communication_init();
#endif

#ifdef TEST_FREQ_CURRENT
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
    while (1) {
        matrix_test();
    }
#endif /* TEST_FREQ_CURRENT */

#ifdef COREMARK_TEST
    coremark_test();
#endif

#ifdef DHRYSTONE_TEST
    dhrystone_test();
#endif

#ifdef SBC_TEST
    sbc_test();
#endif

#ifdef AF_TEST
    af_test();
#endif

#ifdef SDEMMC_TEST
    sdemmc_test();
#endif

#ifdef ETHOSU_TEST
    ethosu_test(96); // 96: u55 freq
#elif defined(TFLITE_IF_TEST)
    tflite_if_test();
#endif

#if defined(MCX_ENABLE)
    mcx_example_init();
#if defined(MCX_DEMO)
    mcx_example_main();
#endif
#endif

    while (1) {
#ifdef DMA_AUDIO_APP
        dma_audio_app_thread();
#endif /* DMA_AUDIO_APP */

#ifdef TEST_SINGLE_WIRE_COM
        communication_send_buf(test_buf, sizeof(test_buf));
        osSignalWait(0x0, 5000);
#endif /* TEST_SINGLE_WIRE_COM */

#if (defined(SLEEP_TEST) && (SLEEP_TEST)) && !defined(RTOS)
        hal_sleep_enter_sleep();
#elif defined(RTOS)
#if (osCMSIS < 0x20000)
        osSignalWait(0x0, osWaitForever);
#else
        osThreadFlagsWait(CMSIS_V1_SIGNAL_ANY, osFlagsWaitAny, osWaitForever);
#endif
#endif
    }

    return 0;
}
