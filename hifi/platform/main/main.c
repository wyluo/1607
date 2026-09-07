/*
 * main.c
 *
 *  Created on: 2021.10.4
 *      Author: DELL
 */
#include <stdbool.h>
#include <stdio.h>
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
#include "hal_location.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include "hal_sysfreq.h"
#include "hwtimer_list.h"
#include "dsp_hifi4_msg.h"
#include "dsp_hifi4_ipc.h"
#include "dsp_trc_to_mcu.h"
#include "main_entry.h"
#include "test.h"
#include "heap_api.h"
#include "mpu.h"

#ifdef RTOS
#include "cmsis_os.h"
#endif

#ifdef TFLITE_IF_TEST
#include "tflite_if_test.h"
#endif

#ifdef TEST_SPEECH_RPC
#include "speech_dc_filter_backend.h"
#endif

#ifdef ANC_ASSIST_DSP
#include "anc_assist_dsp.h"
#include "app_voice_assist.h"
#endif

#ifdef APP_RPC_ENABLE
#include "app_rpc.h"
#include "app_rpc_loop.h"
#elif defined(APP_IPC_ENABLE)
#include "app_ipc_api.h"
#endif

#ifdef OPENAMP_ENABLE
#ifdef USE_BES_RPCHAN
#include "rpchan/bes_rpchan.h"
#endif
#endif

#ifdef DMA_AUDIO_APP
#include "dma_audio_app.h"
#endif

#ifdef DMA_POLLING
#include "dma_polling_srv.h"
#include "dma_polling_algo.h"
#endif

#ifdef MCX_ENABLE
#include "mcx.h"
#include "mcx_example.h"
#endif

#ifdef APP_MCPP_CLI
#include "app_mcpp.h"
#endif

#if defined(APP_MCPP_SRV) && !defined(RTOS)
#include "mcpp_cmd.h"
extern void mcpp_server_baremetal_main(void);
#endif

#ifdef A2DP_DECODER_CROSS_CORE
#include "a2dp_decoder_cc_off_bth.h"
#endif
#ifdef GAF_CODEC_CROSS_CORE
#include "gaf_hifi_stream.h"
#endif

const int16_t FLASH_RODATA_LOC test_sin_at_flash [] = {
#include "1k_2ch_48k_16bit.txt"
};

static uint32_t g_cpu_freq = 0;

static HWTIMER_ID timer_id = NULL;

static const uint32_t timer_interval_ms =
#ifdef SIMU
    5;
#else
    1000;
#endif

typedef void (*dsp_hifi4_core_set_sys_freq_cb)(unsigned int);

static dsp_hifi4_core_set_sys_freq_cb core_sys_freq_cb;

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

void FLASH_TEXT_LOC xip_test(void)
{
    uint32_t i;
    for (i = 0; i<3; i++){
        TRACE(0, "\n hifi4 xip alive:%d\n", i);
        hal_sys_timer_delay(MS_TO_TICKS(timer_interval_ms));
        TRACE(0, "dump_test %p", test_sin_at_flash);
        DUMP16("%04x ", test_sin_at_flash, 10);
        TRACE(0, "dump_test end");
    }
}

static void timer_callback(void *param)
{
    TRACE(0, "%s", __func__);
    hwtimer_start(timer_id, MS_TO_TICKS(timer_interval_ms));
}

POSSIBLY_UNUSED
void time_test(void)
{
#ifndef DSP_DEEP_SLEEP
    uint32_t sys_stime;
    uint32_t sys_etime;
    uint32_t aon_stime;
    uint32_t aon_etime;
    uint32_t fast_stime;
    uint32_t fast_etime;
    uint32_t ccount_stime;
    uint32_t ccount_etime;
#endif

    if (timer_id == NULL) {
        timer_id = hwtimer_alloc(timer_callback, NULL);
        ASSERT(timer_id, "%s: Failed to alloc timer id", __func__);
        hwtimer_start(timer_id, MS_TO_TICKS(timer_interval_ms));
    }

#ifdef DSP_DEEP_SLEEP
    hal_sleep_enter_sleep();
#else
    ccount_stime = xthal_get_ccount();
    sys_stime = hal_sys_timer_get();
    aon_stime = hal_aco_timer_get();
    fast_stime = hal_fast_sys_timer_get();

    XT_WAITI(0);
    XT_RSYNC();
    hal_sys_timer_delay(MS_TO_TICKS(timer_interval_ms));

    sys_etime = hal_sys_timer_get();
    aon_etime = hal_aco_timer_get();
    fast_etime = hal_fast_sys_timer_get();
    ccount_etime = xthal_get_ccount();

    TRACE(0, "hifi4 sys timer delay_us:%d stime:%d, etime:%d", TICKS_TO_US(sys_etime - sys_stime), sys_stime, sys_etime);
    TRACE(0, "hifi4 aon timer delay_us:%d stime:%d, etime:%d", TICKS_TO_US(aon_etime - aon_stime), aon_stime, aon_etime);
    TRACE(0, "hifi4 fast timer delay_us:%d diff_cnt:%d stime:%d, etime:%d", FAST_TICKS_TO_US(fast_etime - fast_stime),
                                                                            fast_etime - fast_stime,
                                                                            fast_stime, fast_etime);
    TRACE(0, "hifi4 ccount delay_us:%d diff_cnt:%d stime:%d, etime:%d", FAST_TICKS_TO_US(ccount_etime - ccount_stime),
                                                                ccount_etime - ccount_stime,
                                                                ccount_stime, ccount_etime);
#endif
}

extern uint32_t __stack[];
extern uint32_t _stack_sentry[];
extern const unsigned int __xt_mpu_init_table_size;
extern const struct xthal_MPU_entry __xt_mpu_init_table[];

POSSIBLY_UNUSED
void mpu_cfg(void)
{
    uint16_t i, cnt=0;
    volatile mpu_as_t * region_ar;
    volatile mpu_at_t * region_at;
    uint32_t region_num = __xt_mpu_init_table_size;
    TRACE(0, "mpu[algin] : %d bytes", XCHAL_MPU_ALIGN);
    for (i = 0; i < region_num; i++) {
        region_ar = (volatile mpu_as_t *)&__xt_mpu_init_table[i].as;
        region_at = (volatile mpu_at_t *)&__xt_mpu_init_table[i].at;

        TRACE(0, "mpu[%s]: addr=0x%08X valid=%d mem_attr=%d mem_type=%d",
            (cnt > (MPU_ID_QTY - 1)) ? "KO" : "OK",
            (region_ar->vaddr << 2), region_ar->vaild, region_at->access, region_at->memtype );
#ifdef MPU_DEBUG
            TRACE(0, "mpu[check] %s : %s \r\n",mpu_type_to_str(region_at->memtype), mpu_attr_to_str(region_at->access));
#endif
        cnt ++;
    }

}

#if defined(TEST_BENCH_MARK) && defined(RTOS)
void dhry_thread(void const *pvParameters);

osThreadDef(dhry_thread, osPriorityNormal+5, 1,
    (configMINIMAL_STACK_SIZE * 4), "dhry_thread");

void dhry_thread(void const *pvParameters)
{
    ( void ) pvParameters;
    for(;;){
        dhry_main(0, NULL);
        osDelay(1000);
    }
}
#endif

static void set_sys_freq_test(unsigned int freq)
{
#if defined(MASTER_CTRL_DSP_HIFI_SYSFREQ) && defined(APP_RPC_ENABLE)
#if defined(BTH_AS_MAIN_MCU)
    enum HAL_CMU_AXI_FREQ_T real_freq = (enum HAL_CMU_AXI_FREQ_T)freq;

    app_rpc_send_cmd(APP_RPC_CORE_BTH_DSP, \
                        BTH_DSP_TASK_CMD_AXI_SYSFREQ_REQ, \
                        (uint8_t*)&real_freq, \
                        sizeof(enum HAL_CMU_AXI_FREQ_T));
#else
    enum HAL_CMU_FREQ_T real_freq = (enum HAL_CMU_FREQ_T)freq;

    app_rpc_send_cmd(APP_RPC_CORE_BTH_M55, \
                        M55_DSP_TASK_CMD_AXI_SYSFREQ_REQ, \
                        (uint8_t*)&real_freq, \
                        sizeof(enum HAL_CMU_FREQ_T));
#endif
#elif defined(NOAPP) && defined(HIFI4_MSG_TEST)
    static struct DSP_HIFI4_MSG_T msg;
    int ret;
    uint32_t seq;

    msg.hdr.id = DSP_HIFI4_MSG_ID_SET_FREQ;
    msg.hdr.reply = 0;
    msg.seq = 0;
    msg.param[0] = freq;

    ret = dsp_hifi4_send_seq(&msg, sizeof(msg), &seq);
    ASSERT(ret == 0, "Failed to send SET_FERQ msg: %d", ret);
    while (dsp_hifi4_tx_active(seq)) {
        dsp_hifi4_tx_irq_run();
    }
#else
    TRACE(0, "%s:WARNING: Cannot send SET_FREQ msg", __func__);
#endif
}

void dsp_hifi4_core_register_sys_freq_cb(dsp_hifi4_core_set_sys_freq_cb cb)
{
    core_sys_freq_cb = cb;
    if (cb && hal_sysfreq_get_top_user() < HAL_SYSFREQ_USER_QTY) {
        cb(hal_sysfreq_get());
    }
}

POSSIBLY_UNUSED static unsigned int rx_handler(const void *data, unsigned int len)
{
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

    return len;
}

POSSIBLY_UNUSED static void tx_handler(const void *data, unsigned int len)
{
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
}

static int dsp_hifi4_set_sys_freq(enum HAL_CMU_FREQ_T freq)
{
#if 0
    TRACE(0, "%s: Req sys freq: %u (cb=%p)", __func__, freq, core_sys_freq_cb);
#endif

    if (core_sys_freq_cb) {
        core_sys_freq_cb(freq);
    }
    return 0;
}

#if defined(OPENAMP_ENABLE) && defined(USE_BES_RPCHAN)
static unsigned int rx_handler(const void *data, unsigned int len)
{
    return -1;
}

static void tx_handler(const void *data, unsigned int len)
{
}
#endif

int MAIN_ENTRY(void)
{
    uint32_t count = 0;

    hwtimer_init();

#if defined(DMA_APPLIED_ON_HIFI)
    hal_gpdma_open();
#endif

#if defined(AON_MAILBOX_SIZE) && (AON_MAILBOX_SIZE > 0)
    aon_mbx_heap_init();
#endif

#if defined(DSP_HIFI4_TRC_TO_MCU) && !defined(APP_IPC_ENABLE)
    dsp_trace_to_sys();
#endif

#ifdef DSP_USE_SYS_PERIPH
#ifdef DEBUG
#if (DEBUG_PORT == 1)
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#elif (DEBUG_PORT == 2)
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#elif (DEBUG_PORT == 3)
    hal_iomux_set_uart2();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART2);
#elif (DEBUG_PORT == DUMMY)
    hal_trace_open(HAL_TRACE_TRANSPORT_DUMMY);
#endif
#endif /* DEBUG */
#else /* !DSP_USE_SYS_PERIPH */
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif

#if defined(OPENAMP_ENABLE) && defined(USE_BES_RPCHAN)
    bes_rpchan_init_all();
    bes_rpchan_register_callback((RPCHAN_CORE_ID_T)HAL_RMT_IPC_CORE_MCU,
                                    RPCHAN_CB_L0, RPCHAN_CB_RX, rx_handler);
    bes_rpchan_register_callback((RPCHAN_CORE_ID_T)HAL_RMT_IPC_CORE_MCU,
                                    RPCHAN_CB_L0, RPCHAN_CB_TX, tx_handler);
    bes_rpchan_start_all();
#endif

#ifdef HIFI4_MSG_TEST
    dsp_hifi_msg_test();
#endif

    dsp_hifi4_core_register_sys_freq_cb(set_sys_freq_test);

    hal_sysfreq_subsys_set_freq_register(dsp_hifi4_set_sys_freq);

#ifdef DMA_AUDIO_APP
    dma_audio_app_init(true);
#ifndef DMA_AUDIO_APP_DYN_ON
    dma_audio_app_on(true);
#endif
#endif

#ifdef MCX_ENABLE
    mcx_init();
#endif

#if defined(APP_MCPP_CLI) && defined(RTOS)
    app_mcpp_init();
#endif

#ifdef APP_MCPP_SRV
    extern void mcpp_srv_open(void);
    mcpp_srv_open();
#endif
    
#if defined(APP_RPC_ENABLE)
#ifdef BTH_AS_MAIN_MCU
    app_rpc_ctx_init(APP_RPC_CORE_BTH_DSP);
#else
    app_rpc_ctx_init(APP_RPC_CORE_DSP_M55);
#endif
#elif defined(SPEECH_ALGO_DSP_TEST)
    extern void dsp_core_open(void);
    dsp_core_open();
#elif defined(APP_IPC_ENABLE)
    app_ipc_init();
    app_ipc_dsp2bth_port_open();
#else
    dsp_hifi4_ipc_open(rx_handler, tx_handler);
#endif

#ifdef APP_RPC_ENABLE
#ifndef RTOS
    app_rpc_event_loop();
#else
    app_rpc_event_thread_init();
#endif
#endif

#ifdef DMA_POLLING
    dma_polling_srv_core_init();
    dma_polling_algo_user_init();
#endif

#ifdef GAF_CODEC_CROSS_CORE
    gaf_hifi_cc_stream_init();
#endif

#ifdef A2DP_DECODER_CROSS_CORE
    a2dp_decoder_cc_off_bth_init();
#endif

#ifdef TEST_HIFI_NNLIB
    test_hifi_nnlib();
#endif

#ifdef TEST_HIFI_DSPLIB
    test_hifi_dsplib();
#endif

#ifdef TFLITE_IF_TEST
    tflite_if_test();
#endif

    (void) count;
    hal_sleep_start_stats(10000, 10000);

    TRACE(0, "[%d] %s : [%p]", __LINE__, __func__, __func__);
    TRACE(0, "[%d] stack [sp/share size : %p/%d]", __LINE__, __stack, \
        (uint32_t)__stack - (uint32_t)_stack_sentry);

    mpu_cfg();

    //hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_96M);

    g_cpu_freq = hal_sys_timer_calc_cpu_freq(5, 0);
#ifdef SIMU
    TRACE(0, "calc_cpu_freq(5ms) = %d", g_cpu_freq);
#else
    TRACE(0, "calc_cpu_freq(10ms) = %d calc_cpu_freq(5ms) = %d", \
        hal_sys_timer_calc_cpu_freq(10, 0), g_cpu_freq);
#endif

#ifdef TEST_SMF
	void smf_test_entry();smf_test_entry();
#endif

#ifdef SMF
    bool smf_msg_service_open();smf_msg_service_open();
#endif
    /* hal_ipc_notify_sys_bth(); */
    /* hal_ipc_notify_sys_btc(); */

/* Need move to Acore, if Acore doesn't do it, do it at Dcore. */
#if (defined(TEST_I2S) || defined(TEST_TDM)) && !defined(I2S_MCLK_IN)
    //hal_cmu_pll_enable(HAL_CMU_PLL_BB, HAL_CMU_PLL_USER_SYS);
#endif

#ifdef TEST_I2S
    hal_iomux_set_i2s0();
    i2s_test();
#endif

#ifdef TEST_TDM
    hal_iomux_set_tdm1();
    tdm_test();
#endif

#ifdef TEST_SPEECH_RPC
    speech_dc_filter_open_rpc();
#endif

#ifdef TEST_SPEECH_SCO_3RD_RPC
    speech_sco_chain_3rd_open_rpc();
#endif

#ifdef TEST_CODEC
    internal_codec_test_adda_loop();
#endif

#if defined(RTOS_TEST)
    main_freertos();
#endif

#ifdef ANC_ASSIST_DSP
    voice_assist_dsp_init();
    anc_assist_dsp_open();
#endif

#if defined(TEST_SPEECH_ALGO)
    test_speech_algo_loop();
#endif

#if defined(SPEECH_ALGO_DSP_TEST)
    extern void speech_algo_dsp_test_loop(void);
    speech_algo_dsp_test_loop();
#endif

#if defined(TEST_BENCH_MARK) && defined(RTOS)
    osThreadCreate(osThread(dhry_thread), NULL);
#endif

#ifdef SBC_TEST
    sbc_test();
#endif

#ifdef COREMARK_TEST
    coremark_test();
#endif

    // hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);

#if defined(MCX_ENABLE)
    mcx_example_init();
#if defined(MCX_DEMO)
    mcx_example_main();
#endif
#endif

#if defined(APP_MCPP_SRV) && !defined(RTOS)
    while(1) {
        mcpp_server_baremetal_main();
    }
#endif

#if APP_AIRPLAY_ALGORITHM_SUPPORT
    extern void airplay_algorithm_init(void);
    airplay_algorithm_init();
#endif

    while (1) {

#ifdef DMA_AUDIO_APP
        dma_audio_app_thread();
#endif

#if defined(MCX_ENABLE)
        mcx_run();
#endif

#ifndef DSP_UART_QUIET
        TRACE(0, "hifi4 alive:%d", count++);
#endif

#if !defined(RTOS) && !defined(TEST_BENCH_MARK)
        time_test();
#elif defined(TEST_BENCH_MARK) && !defined(RTOS)
        dhry_main(0, NULL);
#else
#ifdef MAIN_TASK_SLEEP
        osSignalWait(0x0, osWaitForever);
#else
        osDelay(1000);
#endif
#endif
    }

    return 0;
}
