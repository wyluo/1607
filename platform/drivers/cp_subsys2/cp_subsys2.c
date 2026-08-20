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
#include "cp_subsys2.h"
#include "cmsis.h"
#include "system_utils.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "rx_cp_subsys2_trc.h"
#include "string.h"
#include "system_subsys.h"
#include "hal_overlay_subsys.h"
#include "cp_subsys2_msg.h"

#ifndef CP_SUBSYS2_FLASH_BOOT_STRUCT_ADDR
#define CP_SUBSYS2_FLASH_BOOT_STRUCT_ADDR    FLASH1_NC_BASE
#endif

extern uint32_t __cp_subsys2_code_start_flash[];
extern uint32_t __cp_subsys2_code_end_flash[];

static HAL_RMT_IPC_EP_T rmt_ipc_ep;
static const uint8_t handshake_msg[] = "Hi";
static bool handshake_done;

extern unsigned int dma_audio_rx_data_handler(const void *data, unsigned int len);
static unsigned int rx_handler(const void *data, unsigned int len)
{
    if (!handshake_done) {
        if (data && len == (sizeof(handshake_msg) - 1) &&
                memcmp(data, handshake_msg, len) == 0) {
            TR_INFO(0, "cp_subsys2 alive!");
            handshake_done = true;
            return len;
        }
    }

    if (len == sizeof(struct CP_SUBSYS2_MSG_T)) {
        const struct CP_SUBSYS2_MSG_T *msg = (const struct CP_SUBSYS2_MSG_T *)data;
        if (msg->hdr.id == CP_SUBSYS2_MSG_ID_SET_FREQ && !msg->hdr.reply) {
            TRACE(0, "CP_SUBSYS2: Req sys freq: %u", msg->param[0]);
            // TODO: Add a freq user for CP_SUBSYS2
#ifdef SUBSYS_INDEPENDENT_FREQ
            hal_subsysfreq_req(HAL_CMU_CP_SUBSYS_ID_2, (enum HAL_CMU_FREQ_T)msg->param[0]);
#else
            hal_sysfreq_req(HAL_SYSFREQ_USER_APP_0, (enum HAL_CMU_FREQ_T)msg->param[0]);
#endif
            return len;
        }
    }

#ifdef MCU2CP_MSG_TEST
    return rmt_msg_test_rx_handler(data, len);
#endif

#ifdef DMA_AUDIO_APP
    unsigned int rlen = len;
    rlen = dma_audio_rx_data_handler(data, len);
    if (rlen == len) {
        return len;
    }
#endif

    return len;
}

static void tx_handler(const void *data, unsigned int len)
{
#ifdef NOAPP
#ifdef MCU2CP_MSG_TEST
    rmt_msg_test_tx_handler(data, len);
#endif

#ifdef DMA_AUDIO_APP
    dma_audio_tx_data_handler(data, len);
#endif

    cp_subsys2_msg_release(data, len);
#endif
}

int cp_subsys2_open(CP_SUBSYS2_RX_IRQ_HANDLER rx_hdlr, CP_SUBSYS2_TX_IRQ_HANDLER tx_hdlr)
{
    uint32_t code_start;
    POSSIBLY_UNUSED int ret;
    uint32_t entry;
    uint32_t sp;

    sp = CP_SUBSYS2_MAILBOX_BASE;
    hal_cmu_cp_subsys2_enable(sp);

#ifdef CP_SUBSYS2_FLASH_BOOT
    ret = subsys_check_boot_struct(CP_SUBSYS2_FLASH_BOOT_STRUCT_ADDR, &code_start);
    if (ret) {
        ASSERT(false, "%s: Bad subsys boot struct: %d", __func__, ret);
        return 1;
    }
#else // !CP_SUBSYS2_FLASH_BOOT
    uint32_t addr;
    uint32_t len;
    int check_magic;
    SUBSYS_EXEC_ADDR_CONV_CB conv_cb = NULL;

#ifdef CP_SUBSYS2_LOAD_FLASH_ADDR
    addr = CP_SUBSYS2_LOAD_FLASH_ADDR;
    len = CP_SUBSYS2_LOAD_FLASH_SIZE;
    check_magic = true;
#else
    addr = (uint32_t)__cp_subsys2_code_start_flash;
    len = (uint32_t)__cp_subsys2_code_end_flash - addr;
    check_magic = false;
#endif

#ifdef CP2_ADDR_CPU_TO_DEV
    conv_cb = cp2_addr_cpu_to_dev;
#endif

    ret = subsys_loader_load_image(addr, len, check_magic, conv_cb, &code_start);
    if (ret) {
        ASSERT(false, "%s: Failed to load subsys image: %d", __func__, ret);
        return 2;
    }

#ifndef NO_OVERLAY
    hal_overlay_subsys_init(addr, OVERLAY_M55, conv_cb);
#endif
#endif // !CP_SUBSYS2_FLASH_BOOT

#ifndef NO_CP_SUBSYS2_IPC_WHEN_OPEN
    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE3,
                           HAL_RMT_IPC_CHAN_0,
                           rx_hdlr?rx_hdlr:rx_handler,
                           tx_hdlr?tx_hdlr:tx_handler,
                           false,
                           &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

#ifdef CP_SUBSYS2_TRC_TO_MCU
    cp_subsys2_trace_server_open();
#endif

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);
#endif

    entry = code_start;
    hal_cmu_cp2_start_cpu(sp, entry);

    return 0;
}

int cp_subsys2_opened(void)
{
    return hal_rmt_ipc_opened(rmt_ipc_ep);
}

int cp_subsys2_close(void)
{
    TR_INFO(0, "%s", __FUNCTION__);

#ifdef CP_SUBSYS2_TRC_TO_MCU
    cp_subsys2_trace_server_close();
#endif

    hal_rmt_ipc_close(rmt_ipc_ep);

    hal_cmu_cp_subsys2_disable();

    return 0;
}

int cp_subsys2_send_seq(const void *data, unsigned int len, unsigned int *seq)
{
    return hal_rmt_ipc_send_seq(rmt_ipc_ep, data, len, seq);
}

int cp_subsys2_send(const void *data, unsigned int len)
{
    return hal_rmt_ipc_send(rmt_ipc_ep, data, len);
}

int cp_subsys2_tx_active(unsigned int seq)
{
    return hal_rmt_ipc_tx_active(rmt_ipc_ep, seq);
}
