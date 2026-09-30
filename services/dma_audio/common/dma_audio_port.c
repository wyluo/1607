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
#include "plat_types.h"
#include "string.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_trace.h"
#include "hal_dma.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "audioflinger.h"
#include "stream_dma_rpc.h"
#include "dma_audio_def.h"
#include "dma_audio_port.h"

#ifdef DMA_RPC_SVR
#include "dma_audio.h"
#include "dma_audio_stream.h"
#endif

#ifdef DMA_RPC_CLI
#include "dma_audio_host.h"
#ifndef NOAPP
#include "app_utils.h"
#endif
#endif

#ifdef AUDIO_DSP_ACCEL_CP_SUBSYS
#include "mcpp_cmd.h"
#endif

#if defined(DMA_RPC_SVR_CORE_CP)
#include "cp_subsys.h"
#ifdef DMA_RPC_CLI
#include "dsp_m55_core.h"
#else
#include "cp_subsys_core.h"
#endif
#include "cp_subsys_msg.h"
#ifndef NOAPP
#include "app_dsp_m55.h"
#include "mcu_dsp_m55_app.h"
#endif
#elif defined(DMA_RPC_SVR_CORE_CP1)
#include "cp_subsys1.h"
#include "cp_subsys1_core.h"
#include "cp_subsys_msg.h"
#include "mcu_dsp_m55c1_app.h"
#elif defined(DMA_RPC_SVR_CORE_CP2)
#include "cp_subsys2.h"
#include "cp_subsys2_core.h"
#include "cp_subsys_msg.h"
#elif defined(DMA_RPC_SVR_CORE_SENS)
#include "sensor_hub.h"
#include "sensor_hub_core.h"
#ifndef NOAPP
#include "app_sensor_hub.h"
#include "mcu_sensor_hub_app.cpp"
#endif
#elif defined(DMA_RPC_SVR_CORE_M55)
#include "dsp_m55_core.h"
#include "dsp_m55.h"
#ifndef NOAPP
#include "app_dsp_m55.h"
#include "mcu_dsp_m55_app.h"
#endif
#elif defined(DMA_RPC_SVR_CORE_M55C1)
#include "dsp_m55_core.h"
#include "dsp_m55c1.h"
#ifndef NOAPP
#include "app_dsp_m55.h"
#include "mcu_dsp_m55_app.h"
#endif
#elif defined(DMA_RPC_SVR_CORE_BTH)
#include "bt_host_core.h"
#include "bt_host.h"
#elif defined(DMA_RPC_SVR_CORE_HIFI4)
#include "dsp_loader.h"
#include "mcu_dsp_hifi4_app.h"
#include "cp_subsys_core.h"
#include "cp_subsys_msg.h"
#else
#error "ERROR0: Invalid DMA rpc server CORE type !"
#endif

/*
 * Public local varibles
 */
static uint8_t daud_cpu_role = DAUD_CPU_ROLE_NONE;
static uint8_t daud_dsp_core = DAUD_DSP_CORE_NONE;

static uint8_t daud_freq_user_map = 0;

/*
 * RPC server local varibles for DSP role
 */
#ifdef DMA_RPC_SVR
#ifdef DMA_RPC_SVR_CORE_BTH
static uint8_t codec_clk_user_map = 0;
#endif

void daud_dma_rpc_event_handler(enum DMA_RPC_EVT_T evt, void *param);

void daud_dma_irq_handler(uint8_t chan, uint32_t remain_tsize,
                          uint32_t error, struct HAL_DMA_DESC_T *lli);
#endif /* DMA_RPC_SVR */

/*
 * RPC client local varibles for APP role
 */
#ifdef DMA_RPC_CLI

#define BTPCM_STREAM_ID                AUD_STREAM_ID_1
#define SCO_STREAM_ID                  AUD_STREAM_ID_0

#define DMA_AUD_RSP_CMD(cmd)           (0x8000|(cmd))

#define DMA_AUDIO_MAX_WAIT_TIME_MS     100
#define DMA_AUDIO_DLY_TIME_MS          1

static POSSIBLY_UNUSED int dsp_core_opened = 0;

#if defined(CHIP_BEST1702)
static bool handshake_done;
static const uint8_t handshake_msg[] = "Hi";
#endif

#if (defined(DMA_RPC_SVR_CORE_M55) || defined(DMA_RPC_SVR_CORE_M55C1)) && !defined(NOAPP)
bool app_dsp_m55_msg_id_check(void)
{
    uint32_t i;
    uint16_t cmd_code[] = {DMA_MSG_ID_RPC, DMA_AUD_RSP_CMD(DMA_MSG_ID_RPC)};
    app_dsp_m55_bridge_instant_cmd_instance_t *inst_i = NULL;
    app_dsp_m55_bridge_task_cmd_instance_t *inst_t = NULL;

    for (i = 0; i < ARRAY_SIZE(cmd_code); i++) {
        inst_i = app_dsp_m55_bridge_find_instant_cmd_entry(cmd_code[i]);
        ASSERT(inst_i == NULL, "%s: inst cmd 0x%x conflict", __func__, cmd_code[i]);
        inst_t = app_dsp_m55_bridge_find_task_cmd_entry(cmd_code[i]);
        ASSERT(inst_t == NULL, "%s: task cmd 0x%x conflict", __func__, cmd_code[i]);
    }
    return true;
}
#endif

#if defined(DMA_RPC_SVR_CORE_SENS) && !defined(NOAPP)
bool app_sensor_hub_msg_id_check(void)
{
    uint32_t i;
    uint16_t cmd_code[] = {DMA_MSG_ID_RPC, DMA_AUD_RSP_CMD(DMA_MSG_ID_RPC)};
    app_core_bridge_instant_cmd_instance_t *inst_i = NULL;
    app_core_bridge_task_cmd_instance_t *inst_t = NULL;

    for (i = 0; i < ARRAY_SIZE(cmd_code); i++) {
        inst_i = app_core_bridge_find_instant_cmd_entry(cmd_code[i]);
        ASSERT(inst_i == NULL, "%s: inst cmd 0x%x conflict", __func__, cmd_code[i]);
        inst_t = app_core_bridge_find_task_cmd_entry(cmd_code[i]);
        ASSERT(inst_t == NULL, "%s: task cmd 0x%x conflict", __func__, cmd_code[i]);
    }
    return true;
}
#endif
#endif /* DMA_RPC_CLI */

void daud_cpu_role_init(void)
{
#ifdef DMA_RPC_SVR
    daud_cpu_role = DAUD_CPU_ROLE_DSP;
#else
    daud_cpu_role = DAUD_CPU_ROLE_APP;
#endif
}

void daud_dsp_core_type_init(void)
{
#if defined(DMA_RPC_SVR_CORE_CP)
    daud_dsp_core = DAUD_DSP_CORE_CP;
#elif defined(DMA_RPC_SVR_CORE_CP1)
    daud_dsp_core = DAUD_DSP_CORE_CP1;
#elif defined(DMA_RPC_SVR_CORE_CP2)
    daud_dsp_core = DAUD_DSP_CORE_CP2;
#elif defined(DMA_RPC_SVR_CORE_SENS)
    daud_dsp_core = DAUD_DSP_CORE_SENS;
#elif defined(DMA_RPC_SVR_CORE_M55)
    daud_dsp_core = DAUD_DSP_CORE_M55;
#elif defined(DMA_RPC_SVR_CORE_M55C1)
    daud_dsp_core = DAUD_DSP_CORE_M55C1;
#elif defined(DMA_RPC_SVR_CORE_BTH)
    daud_dsp_core = DAUD_DSP_CORE_BTH;
#elif defined(DMA_RPC_SVR_CORE_HIFI4)
    daud_dsp_core = DAUD_DSP_CORE_HIFI4;
#else
#error "Unknown dsp core type !!"
#endif
}

enum DAUD_CPU_ROLE_T daud_cpu_role_get(void)
{
    return daud_cpu_role;
}

enum DAUD_DSP_CORE_T daud_dsp_core_get(void)
{
    return daud_dsp_core;
}

void dma_audio_request_freq(enum DAUD_FREQ_USER_T user)
{
#ifdef DMA_RPC_SVR
    if (daud_dsp_core_get() == DAUD_DSP_CORE_CP) {
        TRACE(0, "[%s]", __func__);
        // CP core share same clock source with Main MCU, no need operate clock
        /*Need to do*/
        hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, DAUD_FREQ_CLOCK);

        return;
    }
    if (daud_freq_user_map == 0) {
        hal_sysfreq_req(DAUD_FREQ_USER, DAUD_FREQ_CLOCK);
    }
    daud_freq_user_map |= (1 << user);
#endif /* DMA_RPC_SVR */

#ifdef DMA_RPC_CLI
    if (daud_freq_user_map == 0) {
#ifdef NOAPP
        hal_sysfreq_req(DAUD_HOST_FREQ_USER, DAUD_HOST_FREQ_CLOCK);

#else /* !NOAPP */
        // request freq for main CPU
        if(hal_sysfreq_get() < DAUD_HOST_FREQ_CLOCK){
            app_sysfreq_req(DAUD_HOST_FREQ_USER, (enum APP_SYSFREQ_FREQ_T)DAUD_HOST_FREQ_CLOCK);
        }
#if defined(CHIP_BEST1600) || defined(CHIP_BEST1603) || defined(CHIP_BEST1700)
#if !defined(DMA_RPC_SVR_CORE_BTH)
        // request freq for DSP core
        hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_M55, (enum HAL_CMU_AXI_FREQ_T)DAUD_FREQ_CLOCK);
#endif /* DMA_RPC_SVR_CORE_BTH */
#endif

#endif /* NOAPP */
    }
    TRACE(0, "[%s] FREQ:%d", __func__, hal_cmu_sys_get_freq());
    daud_freq_user_map |= (1 << user);
#endif /* DMA_RPC_CLI */
}

void dma_audio_release_freq(enum DAUD_FREQ_USER_T user)
{
#ifdef DMA_RPC_SVR
    if (daud_dsp_core_get() == DAUD_DSP_CORE_CP) {
        // CP core share same clock source with Main MCU, no need operate clock
        return;
    }
    if (daud_freq_user_map != 0) {
        daud_freq_user_map &= ~(1 << user);
        if (daud_freq_user_map == 0) {
            hal_sysfreq_req(DAUD_FREQ_USER, HAL_CMU_FREQ_32K);
        }
    }
#endif /* DMA_RPC_SVR */

#ifdef DMA_RPC_CLI
    /*
     * DMA AUDIO APP core freq
     */
    if (daud_freq_user_map != 0) {
        daud_freq_user_map &= ~(1 << user);
        if (daud_freq_user_map == 0) {
#ifdef NOAPP
            hal_sysfreq_req(DAUD_HOST_FREQ_USER, HAL_CMU_FREQ_32K);
#else /* !NOAPP */
            app_sysfreq_req(DAUD_HOST_FREQ_USER, APP_SYSFREQ_32K);
#if defined(CHIP_BEST1600) || defined(CHIP_BEST1603) || defined(CHIP_BEST1700)
#if !defined(DMA_RPC_SVR_CORE_BTH)
            hal_cmu_axi_freq_req(HAL_CMU_AXI_FREQ_USER_M55, (enum HAL_CMU_AXI_FREQ_T)HAL_CMU_FREQ_32K);
#endif /* DMA_RPC_SVR_CORE_BTH */
#endif
#endif /* NOAPP */
        }
    }
#endif /*  DMA_RPC_CLI */
}

void dma_audio_rpc_port_init(daud_rpcif_rx_hdlr_t rx_handler, daud_rpcif_tx_hdlr_t tx_handler)
{
    POSSIBLY_UNUSED enum CORE_IRQ_HDLR_ID_T id = CORE_IRQ_HDLR_PRIO_HIGH;

    daud_cpu_role_init();
    daud_dsp_core_type_init();

#ifdef DMA_RPC_SVR
    if (daud_cpu_role_get() == DAUD_CPU_ROLE_DSP) {
        DMA_RPC_SEND_CMD_HANDLER_T send_handler = NULL;

#if defined(DMA_RPC_SVR_CORE_CP)
        // CP
        cp_subsys_core_register_rx_irq_handler(id, rx_handler);
        cp_subsys_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = cp_subsys_send;
        TRACE(1, "SVR: CP server port init done");
#elif defined(DMA_RPC_SVR_CORE_SENS)
        // sensor hub
        sensor_hub_core_register_rx_irq_handler(id, rx_handler);
        sensor_hub_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = sensor_hub_send;
        TRACE(1, "SVR: SENSOR-HUB server port init done");
#elif defined(DMA_RPC_SVR_CORE_CP1)
        // CP1
        cp_subsys1_core_register_rx_irq_handler(id, rx_handler);
        cp_subsys1_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = cp_subsys1_send;
        TRACE(1, "SVR: CP1 server port init done");
#elif defined(DMA_RPC_SVR_CORE_CP2)
        // CP2
        cp_subsys2_core_register_rx_irq_handler(id, rx_handler);
        cp_subsys2_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = cp_subsys2_send;
        TRACE(1, "SVR: CP2 server port init done");
#elif defined(DMA_RPC_SVR_CORE_M55)
        // M55
        dsp_m55_core_register_rx_irq_handler(id, rx_handler);
        dsp_m55_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = dsp_m55_send;
        TRACE(1, "SVR: DSP-M55 server port init done");
#elif defined(DMA_RPC_SVR_CORE_M55C1)
        // M55C1
        dsp_m55c1_core_register_rx_irq_handler(id, rx_handler);
        dsp_m55c1_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = dsp_m55c1_send;
        TRACE(1, "SVR: DSP-M55C1 server port init done");
#elif defined(DMA_RPC_SVR_CORE_BTH)
        // BTH
        bt_host_core_register_rx_irq_handler(id, rx_handler);
        bt_host_core_register_tx_done_irq_handler(id, tx_handler);
        send_handler = bt_host_send;
        TRACE(1, "SVR: BTH server port init done");
#else
#error "ERROR1: Invalid DMA RPC SERVER CORE !!"
#endif

        // dma rpc stream driver layer
        dma_rpcif_setup_send_cmd_handler(send_handler);
        dma_rpc_setup_evt_handler(daud_dma_rpc_event_handler);
        dma_rpc_setup_irq_handler(DMA_RPC_IRQ_HDLR_ID_0, daud_dma_irq_handler);
    }
#endif /* DMA_RPC_SVR */

#ifdef DMA_RPC_CLI
    if (daud_cpu_role_get() == DAUD_CPU_ROLE_APP) {
        DMA_RPC_SEND_CMD_HANDLER_T send_handler = NULL;

#if defined(DMA_RPC_SVR_CORE_CP)
        // CP
        send_handler = cp_subsys_send;
#ifndef NOAPP
        app_dsp_m55_register_rx_irq_handler(id, dma_audio_rx_data_handler);
        app_dsp_m55_register_tx_irq_handler(id, dma_audio_tx_data_handler);
#endif
        TRACE(1, "CLI: CP server port init done");
#elif defined(DMA_RPC_SVR_CORE_CP1)
        // CP1
        send_handler = cp_subsys1_send;
        TRACE(1, "CLI: CP1 server port init done");
#elif defined(DMA_RPC_SVR_CORE_CP2)
        // CP2
        send_handler = cp_subsys2_send;
        TRACE(1, "CLI: CP2 server port init done");
#elif defined(DMA_RPC_SVR_CORE_SENS)
        // SENSOR HUB
        send_handler = sensor_hub_send;
#ifndef NOAPP
        app_sensor_hub_msg_id_check();
        app_sensor_hub_register_rx_irq_handler(id, dma_audio_rx_data_handler);
        app_sensor_hub_register_tx_irq_handler(id, dma_audio_tx_data_handler);
#endif
        TRACE(1, "CLI: SENSOR-HUB server port init done");
#elif defined(DMA_RPC_SVR_CORE_HIFI4)
        // HIFI4
        send_handler = dsp_hifi4_send;
        TRACE(1, "CLI: HIFI4 server port init done");
#elif defined(DMA_RPC_SVR_CORE_M55)
        // M55
        send_handler = dsp_m55_send;
#ifndef NOAPP
        app_dsp_m55_msg_id_check();
        app_dsp_m55_register_rx_irq_handler(id, dma_audio_rx_data_handler);
        app_dsp_m55_register_tx_irq_handler(id, dma_audio_tx_data_handler);
#endif
        TRACE(1, "CLI: DSP-M55 server port init done");
#elif defined(DMA_RPC_SVR_CORE_M55C1)
        // M55 CORE1
        send_handler = dsp_m55c1_send;
#ifndef NOAPP
        app_dsp_m55_msg_id_check();
        app_dsp_m55_register_rx_irq_handler(id, dma_audio_rx_data_handler);
        app_dsp_m55_register_tx_irq_handler(id, dma_audio_tx_data_handler);
#endif
        TRACE(1, "CLI: DSP-M55C1 server port init done");
#elif defined(DMA_RPC_SVR_CORE_BTH)
        // BTH
        send_handler = bt_host_send;
        TRACE(1, "CLI: BTH server port init done");
#else
#error "ERROR2: Invalid DMA RPC SERVER CORE !!"
#endif
        dma_rpcif_setup_send_cmd_handler(send_handler);
    }
#endif /* DMA_RPC_CLI */
}

#ifdef DMA_RPC_SVR
void app_codec_bth_clock_enable(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream, bool enable)
{
    /*
     * WORKAROUHND FOR CODEC CLOCK!
     * When BTH as DSP core to process audio data, CODEC hardware need
     * BTH subsys clock source. Other subsys(M55,CP,HIFI4) does not need
     * this operation.
     */
#ifdef DMA_RPC_SVR_CORE_BTH
    enum HAL_CMU_MOD_ID_T mod_id = HAL_CMU_MOD_H_CODEC;

    if (enable) {
        if (codec_clk_user_map == 0) {
            hal_cmu_clock_enable(mod_id);
            hal_cmu_reset_clear(mod_id);
        }
        codec_clk_user_map |= (1 << stream);
    } else {
        codec_clk_user_map &= ~(1 << stream);
        if (codec_clk_user_map == 0) {
            hal_cmu_reset_set(mod_id);
            hal_cmu_clock_disable(mod_id);
        }
    }
#endif
}

#endif /* DMA_RPC_SVR */

#if defined(DMA_RPC_CLI) && !defined(NOAPP)

#if defined(DMA_RPC_SVR_CORE_CP) || defined(DMA_RPC_SVR_CORE_SENS)
void dma_audio_forward_stream_open(enum AUD_STREAM_T stream)
{
    int i;

    for (i = 0; i < AUD_STREAM_ID_NUM; i++) {
        if (i == DAUD_STREAM_ID || i == BTPCM_STREAM_ID) {
            continue;
        }
        dma_rpcif_forward_stream_open(i, stream);
        TRACE(0, "enable audio forward stream: id=%d, stream=%d", i, stream);
    }
}

void dma_audio_forward_stream_close(enum AUD_STREAM_T stream)
{
    int i;

    for (i = 0; i < AUD_STREAM_ID_NUM; i++) {
        if (i == DAUD_STREAM_ID || i == BTPCM_STREAM_ID) {
            continue;
        }
        dma_rpcif_forward_stream_close(i, AUD_STREAM_CAPTURE);
        TRACE(0, "disable audio forward stream: id=%d, stream=%d", i, stream);
    }
}
#endif

static POSSIBLY_UNUSED unsigned int mcu_rx_cp_data_handler(const void *data, unsigned int len)
{
    TRACE(0, "[%s]", __func__);
    unsigned int rlen = len;

#if defined(CHIP_BEST1702)
    if (!handshake_done) {
        if (data && len == (sizeof(handshake_msg) - 1) &&
                memcmp(data, handshake_msg, len) == 0) {
            TRACE(0, "cp_subsys alive!");
            handshake_done = true;
            return len;
        }
    }

    if (len == sizeof(struct CP_SUBSYS_MSG_T)) {
        const struct CP_SUBSYS_MSG_T *msg = (const struct CP_SUBSYS_MSG_T *)data;
        TRACE(0, "[%s] id:%d reply:%d", __func__, msg->hdr.id, msg->hdr.reply);
        if (msg->hdr.id == CP_SUBSYS_MSG_ID_SET_FREQ && !msg->hdr.reply) {
            // TODO: Add a freq user for CP_SUBSYS
#ifdef SUBSYS_INDEPENDENT_FREQ
#ifdef DMA_RPC_SVR_CORE_CP
            TRACE(0, "CP_SUBSYS: Req sys freq: %u", msg->param[0]);
            hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_0, (enum HAL_CMU_FREQ_T)msg->param[0]);
#elif DMA_RPC_SVR_CORE_CP1
            TRACE(0, "CP_SUBSYS1: Req sys freq: %u", msg->param[0]);
            hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_1, (enum HAL_CMU_FREQ_T)msg->param[0]);
#endif
#else
            hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, (enum HAL_CMU_FREQ_T)msg->param[0]);
#endif
            return len;
        }
    }
#endif

    rlen = dma_audio_rx_data_handler(data, len);
    if (rlen != len) {
        TRACE(0, "[%s]: not dma audio msg, len=%d", __func__, len);
    }
    return len;
}

static POSSIBLY_UNUSED void mcu_tx_cp_data_handler(const void *data, unsigned int len)
{
    dma_audio_tx_data_handler(data, len);
}

#if defined(DMA_RPC_SVR_CORE_CP)
static int dma_audio_cp_svr_open(void)
{
    volatile int tmcnt = DMA_AUDIO_MAX_WAIT_TIME_MS / DMA_AUDIO_DLY_TIME_MS;

    if (!dsp_core_opened) {
        // app_cross_core_first_init(APP_CROSS_CORE_M55);
        app_cross_core_init(APP_CROSS_CORE_M55_USER_DMA_AUDIO);

        TRACE(1, "[%s]: wait DSP boot ...", __func__);
        while (!app_dsp_m55_is_running()) {
            osDelay(DMA_AUDIO_DLY_TIME_MS);
            tmcnt--;
            if (tmcnt == 0) {
                TRACE(1, "[%s]: WARNING: wait timeout", __func__);
                return -1;
            }
        }
        dsp_core_opened = 1;
    }
    osDelay(100);
    TRACE(0, "[%s]: done", __func__);
    return 0;
}

static int dma_audio_cp_svr_close(void)
{
    if (dsp_core_opened) {
        app_cross_core_deinit(APP_CROSS_CORE_M55_USER_DMA_AUDIO);
        dsp_core_opened = 0;
    }
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_CP */

#if defined(DMA_RPC_SVR_CORE_CP1)
static int dma_audio_cp1_svr_open(void)
{
    volatile int tmcnt = DMA_AUDIO_MAX_WAIT_TIME_MS / DMA_AUDIO_DLY_TIME_MS;
    TRACE(0, "[%s]", __func__);
    if (!dsp_core_opened) {
        // app_cross_core_first_init(APP_CROSS_CORE_M55);
        app_cross_core_init(APP_CROSS_CORE_M55C1_USER_DMA_AUDIO);

        TRACE(1, "[%s]: wait DSP boot ...", __func__);
        while (!app_cross_core_is_running(APP_CROSS_CORE_CP_SUBSYS1)) {
            osDelay(DMA_AUDIO_DLY_TIME_MS);
            tmcnt--;
            if (tmcnt == 0) {
                TRACE(1, "[%s]: WARNING: wait timeout", __func__);
                return -1;
            }
        }
        dsp_core_opened = 1;
    }
    TRACE(0, "[%s]: done", __func__);

    return 0;
}

static int dma_audio_cp1_svr_close(void)
{
    if (dsp_core_opened) {
        app_cross_core_deinit(APP_CROSS_CORE_M55C1_USER_DMA_AUDIO);

        dsp_core_opened = 0;
    }
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_CP1 */

#if defined(DMA_RPC_SVR_CORE_CP2)
static int dma_audio_cp2_svr_open(void)
{
    int r = 0;
    TRACE(0, "[%s]", __func__);
    if (!dsp_core_opened) {
        r = cp_subsys2_open(NULL, NULL);
        ASSERT(r == 0, "[%s]: cp_subsys2_open failed, r=%d", __func__, r);
        osDelay(100);
        dsp_core_opened = 1;
    }
    TRACE(0, "[%s]: done", __func__);

    return 0;
}

static int dma_audio_cp2_svr_close(void)
{
    int r = 0;

    if (dsp_core_opened) {
        r = cp_subsys2_close();
        ASSERT(r == 0, "[%s]: cp_subsys2_close failed, r=%d", __func__, r);

        dsp_core_opened = 0;
    }
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_CP2 */

#if defined(DMA_RPC_SVR_CORE_SENS)
static int dma_audio_sens_svr_open(void)
{
    if (!dsp_core_opened) {
        app_sensor_hub_init();
#if defined(DMA_AUDIO_CAP_USE_ADC1)
        dma_audio_forward_stream_open(AUD_STREAM_CAPTURE);
#endif
        dsp_core_opened = 1;
    }
    return 0;
}

static int dma_audio_sens_svr_close(void)
{
    if (dsp_core_opened) {
        app_sensor_hub_deinit();
#if defined(DMA_AUDIO_CAP_USE_ADC1)
        dma_audio_forward_stream_close(AUD_STREAM_CAPTURE);
#endif
        dsp_core_opened = 0;
    }
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_SENS */

#if defined(DMA_RPC_SVR_CORE_M55)
static int dma_audio_m55_svr_open(void)
{
    volatile int tmcnt = DMA_AUDIO_MAX_WAIT_TIME_MS / DMA_AUDIO_DLY_TIME_MS;

    if (!dsp_core_opened) {
        app_cross_core_first_init(APP_CROSS_CORE_M55);
        app_cross_core_init(APP_CROSS_CORE_M55_USER_DMA_AUDIO);

        TRACE(1, "[%s]: wait DSP boot ...", __func__);
        while (!app_dsp_m55_is_running()) {
            osDelay(DMA_AUDIO_DLY_TIME_MS);
            tmcnt--;
            if (tmcnt == 0) {
                TRACE(1, "[%s]: WARNING: wait timeout", __func__);
                return -1;
            }
        }
        dsp_core_opened = 1;
    }
    TRACE(0, "[%s]: done", __func__);
    return 0;
}

static int dma_audio_m55_svr_close(void)
{
    if (dsp_core_opened) {
        app_cross_core_deinit(APP_CROSS_CORE_M55_USER_DMA_AUDIO);
        dsp_core_opened = 0;
    }
    TRACE(0, "[%s]: done", __func__);
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_M55 */

#if defined(DMA_RPC_SVR_CORE_M55C1)
static int dma_audio_m55c1_svr_open(void)
{
    volatile int tmcnt = DMA_AUDIO_MAX_WAIT_TIME_MS / DMA_AUDIO_DLY_TIME_MS;

    if (!dsp_core_opened) {
        app_cross_core_first_init(APP_CROSS_CORE_M55);
        app_cross_core_init(APP_CROSS_CORE_M55C1_USER_DMA_AUDIO);

        TRACE(1, "[%s]: wait DSP boot ...", __func__);
        while (!app_dsp_m55_is_running()) {
            osDelay(DMA_AUDIO_DLY_TIME_MS);
            tmcnt--;
            if (tmcnt == 0) {
                TRACE(1, "[%s]: WARNING: wait timeout", __func__);
                return -1;
            }
        }
        dsp_core_opened = 1;
    }
    TRACE(0, "[%s]: done", __func__);

    return 0;
}

static int dma_audio_m55c1_svr_close(void)
{
    if (dsp_core_opened) {
        app_cross_core_deinit(APP_CROSS_CORE_M55C1_USER_DMA_AUDIO);
        dsp_core_opened = 0;
    }
    TRACE(0, "[%s]: done", __func__);
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_M55C1 */

#if defined(DMA_RPC_SVR_CORE_HIFI4)
#ifndef APP_RPC_ENABLE
#error "APP_RPC_ENABLE should be defined for DMA_RPC_SVR_CORE_HIFI !!"
#endif
#ifndef DSP_COMBINE_BIN
#error "DSP_COMBINE_BIN should be defined for DMA_RPC_SVR_CORE_HIFI !!"
#endif

static int dma_audio_hifi4_svr_open(void)
{
    if (!dsp_core_opened) {
        app_dsp_hifi4_init(APP_DSP_HIFI4_USER_DMA_AUDIO);
        int32_t wait_cnt = 0;
        while (app_dsp_hifi4_is_running() == false) {
            hal_sys_timer_delay_us(10);
            if (wait_cnt++ > 300000) {    // 3s
                ASSERT(0, "%s: hifi4 is hung", __func__);
            }
        }
        dsp_core_opened = 1;
    }
    TRACE(0, "[%s]: done", __func__);
    return 0;
}

static int dma_audio_hifi4_svr_close(void)
{
    if (dsp_core_opened) {
        app_dsp_hifi4_deinit(APP_DSP_HIFI4_USER_DMA_AUDIO);
        dsp_core_opened = 0;
    }
    TRACE(0, "[%s]: done", __func__);
    return 0;
}
#endif /* DMA_RPC_SVR_CORE_HIFI4 */

#if defined(DMA_RPC_SVR_CORE_BTH)
static unsigned int mcu_rx_bth_data_handler(const void *data, unsigned int len)
{
    unsigned int rlen = 0;

    rlen = dma_audio_rx_data_handler(data, len);
    if (rlen == len) {
        return len;
    }

    return rlen;
}

static void mcu_tx_bth_data_handler(const void *data, unsigned int len)
{
    dma_audio_tx_data_handler(data, len);
}

static int dma_audio_bth_svr_open(void)
{
    int ret = 0;

#if 0
    //FIXME: core bridge app

#else
    ret = bt_host_open(mcu_rx_bth_data_handler, mcu_tx_bth_data_handler);
    ASSERT(ret == 0, "[%s]: open failed: %d", __func__, ret);
#endif
    return 0;
}

static int dma_audio_bth_svr_close(void)
{
    int ret = 0;
#if 0
    //FIXME: core bridge app

#else
    ret = bt_host_close();
    ASSERT(ret == 0, "[%s]: open failed: %d", __func__, ret);
#endif

    return ret;
}
#endif /* DMA_RPC_SVR_CORE_BTH */

int dma_audio_svr_start(enum DAUD_DSP_CORE_T dsp_core, int start)
{
    int r = 0;

    if (start) {
#if defined(DMA_RPC_SVR_CORE_CP)
        r = dma_audio_cp_svr_open();
#elif defined(DMA_RPC_SVR_CORE_CP1)
        r = dma_audio_cp1_svr_open();
#elif defined(DMA_RPC_SVR_CORE_CP2)
        r = dma_audio_cp2_svr_open();
#elif defined(DMA_RPC_SVR_CORE_SENS)
        r = dma_audio_sens_svr_open();
#elif defined(DMA_RPC_SVR_CORE_BTH)
        r = dma_audio_bth_svr_open();
#elif defined(DMA_RPC_SVR_CORE_HIFI4)
        r = dma_audio_hifi4_svr_open();
#elif defined(DMA_RPC_SVR_CORE_M55)
        r = dma_audio_m55_svr_open();
#elif defined(DMA_RPC_SVR_CORE_M55C1)
        r = dma_audio_m55c1_svr_open();
#endif
    } else {
#if defined(DMA_RPC_SVR_CORE_CP)
        r = dma_audio_cp_svr_close();
#elif defined(DMA_RPC_SVR_CORE_CP1)
        r = dma_audio_cp1_svr_close();
#elif defined(DMA_RPC_SVR_CORE_CP2)
        r = dma_audio_cp2_svr_close();
#elif defined(DMA_RPC_SVR_CORE_SENS)
        r = dma_audio_sens_svr_close();
#elif defined(DMA_RPC_SVR_CORE_BTH)
        r = dma_audio_bth_svr_close();
#elif defined(DMA_RPC_SVR_CORE_HIFI4)
        r = dma_audio_hifi4_svr_close();
#elif defined(DMA_RPC_SVR_CORE_M55)
        r = dma_audio_m55_svr_close();
#elif defined(DMA_RPC_SVR_CORE_M55C1)
        r = dma_audio_m55c1_svr_close();
#endif
    }
    return r;
}

#endif /* defined(DMA_RPC_CLI) && !defined(NOAPP) */
