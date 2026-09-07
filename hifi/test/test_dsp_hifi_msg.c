#ifdef HIFI4_MSG_TEST
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include "hal_location.h"
#include "hal_cmu.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_dma.h"
#include "dsp_hifi4_ipc.h"
#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>
#include "main_entry.h"
#include "test.h"
#ifdef MCU2DSP_HIFI4_MSG_TEST
#include "rmt_msg_test.h"
#endif
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "dsp_hifi_core.h"
#ifdef DMA_AUDIO_APP
#include "dma_audio_app.h"
#endif

#ifndef BTH_AS_MAIN_MCU
//#define M55_RPC_TEST
#endif

static dsp_core_rx_irq_handler_t core_rx_handler[CORE_IRQ_HDLR_ID_QTY];
static dsp_core_tx_done_irq_handler_t core_tx_handler[CORE_IRQ_HDLR_ID_QTY];

void dsp_core_register_rx_irq_handler(enum CORE_IRQ_HDLR_ID_T id, dsp_core_rx_irq_handler_t irqHandler)
{
    core_rx_handler[id] = irqHandler;
}

void dsp_core_register_tx_done_irq_handler(enum CORE_IRQ_HDLR_ID_T id, dsp_core_tx_done_irq_handler_t irqHandler)
{
    core_tx_handler[id] = irqHandler;
}

static unsigned int rx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;
    uint32_t ret = len;

#ifdef DMA_AUDIO_APP
    for (i = 0; i < CORE_IRQ_HDLR_ID_QTY; i++) {
        if (core_rx_handler[i]) {
            ret = core_rx_handler[i](data, len);
            if (ret == len) {
                break;
            }
        }
    }
#else
    if (core_rx_handler[i]) {
        ret = core_rx_handler[i](data, len);
    }
#endif

#if defined(RTOS) && defined(M55_RPC_TEST)
    static const char m55_str[] = "M55 RECV OK";

    if (len >= sizeof(m55_str) &&
            memcmp(data, m55_str, sizeof(m55_str) - 1) == 0) {
        TRACE(0, "[%s] recv: %s", __func__, (char *)data);
    }
#endif

    return ret;
}

static void tx_handler(const void *data, unsigned int len)
{
    uint32_t i = CORE_IRQ_HDLR_PRIO_LOW;

#ifdef DMA_AUDIO_APP
    for (i = 0; i < CORE_IRQ_HDLR_ID_QTY; i++)
#endif
    {
        if (core_tx_handler[i]) {
            core_tx_handler[i](data, len);
        }
    }
}

#if defined(RTOS) && defined(M55_RPC_TEST)
static osTimerId xTimer = NULL;
static void m55_rpc_test_timer_handler(void const *param);
osTimerDef(rpc_timer, m55_rpc_test_timer_handler);

static int m55_rpc_send(const void *data, uint32_t len)
{
    TRACE(0, "[%s] send: %s", __func__, (char *)data);
    return dsp_hifi4_send(data, len);
}

static void m55_rpc_test_timer_handler(void const *param)
{
    const static char str[] = "DSP READY! this is dsp2m55 demo cmd! ";
    m55_rpc_send((uint8_t *)str, sizeof(str));
}

void m55_rpc_test(void)
{
    int32_t status;

    if (xTimer == NULL) {
        xTimer = osTimerCreate(osTimer(rpc_timer), osTimerPeriodic, NULL);
    }
    if (xTimer != NULL) {
        status = osTimerStart(xTimer, 5000);
        if(status == osOK){
            TRACE_IMM(0, "osTimerStart success! \r\n" );
        }else{
            TRACE_IMM(0, "osTimerStart fail %d!\r\n",  status);
        }
    }
}
#endif

#ifdef MCU2DSP_HIFI4_MSG_TEST
static void mcu2dsp_hifi4_msg_test_client(void)
{
    dsp_core_register_rx_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_rx_handler);
    dsp_core_register_tx_done_irq_handler(CORE_IRQ_HDLR_PRIO_LOW, rmt_msg_test_tx_handler);
    rmt_msg_test(true, dsp_hifi4_send, NULL);
}
#endif

int dsp_hifi_msg_test(void)
{
    int ret;

    ret = dsp_hifi4_ipc_open(rx_handler, tx_handler);
    ASSERT(ret == 0, "dsp_hifi4_ipc_open failed: %d", ret);

#ifdef MCU2DSP_HIFI4_MSG_TEST
    mcu2dsp_hifi4_msg_test_client();
#endif

#ifndef BTH_AS_MAIN_MCU
#if defined(RTOS) && defined(M55_RPC_TEST)
    m55_rpc_test();
#endif
#endif

    return 0;
}

#endif
