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
#include "cp_subsys1.h"
#include "cmsis.h"
#include "system_utils.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_rmt_ipc.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "rx_cp_subsys1_trc.h"
#include "string.h"
#include "system_subsys.h"
#include "hal_overlay_subsys.h"

#ifndef CP_SUBSYS1_FLASH_BOOT_STRUCT_ADDR
#define CP_SUBSYS1_FLASH_BOOT_STRUCT_ADDR    FLASH1_NC_BASE
#endif

#ifdef MULTI_BIN_SUPPORT
static uint32_t code_addr = 0;
static uint32_t code_size = 0;

#if (CP_SUBSYS1_ID0 == 1)
extern uint32_t __cp_subsys1_id0_code_start_flash[];
extern uint32_t __cp_subsys1_id0_code_end_flash[];
#endif

#if (CP_SUBSYS1_ID1 == 1)
extern uint32_t __cp_subsys1_id1_code_start_flash[];
extern uint32_t __cp_subsys1_id1_code_end_flash[];
#endif

void cp_subsys1_bin_select(uint8_t id)
{
    if (id > MULTI_BIN_SUPPORT - 1) {
        ASSERT(false, "%s id:%d is invalid", __func__, id);
    }

    if (id == 0) {
        code_addr = (uint32_t)__cp_subsys1_id0_code_start_flash;
        code_size = (uint32_t)__cp_subsys1_id0_code_end_flash - code_addr;
    } else {
        code_addr = (uint32_t)__cp_subsys1_id1_code_start_flash;
        code_size = (uint32_t)__cp_subsys1_id1_code_end_flash - code_addr;
    }
}
#else
extern uint32_t __cp_subsys1_code_start_flash[];
extern uint32_t __cp_subsys1_code_end_flash[];
#endif

static HAL_RMT_IPC_EP_T rmt_ipc_ep;

int cp_subsys1_open(CP_SUBSYS1_RX_IRQ_HANDLER rx_hdlr, CP_SUBSYS1_TX_IRQ_HANDLER tx_hdlr)
{
    uint32_t code_start;
    POSSIBLY_UNUSED int ret;
    uint32_t entry;
    uint32_t sp;

    sp = CP_SUBSYS1_MAILBOX_BASE;
    hal_cmu_cp_subsys1_enable(sp);

#ifdef CP_SUBSYS1_FLASH_BOOT
    ret = subsys_check_boot_struct(CP_SUBSYS1_FLASH_BOOT_STRUCT_ADDR, &code_start);
    if (ret) {
        ASSERT(false, "%s: Bad subsys boot struct: %d", __func__, ret);
        return 1;
    }
#else // !CP_SUBSYS1_FLASH_BOOT
    uint32_t addr;
    uint32_t len;
    int check_magic;
    SUBSYS_EXEC_ADDR_CONV_CB conv_cb = NULL;

#ifdef CP_SUBSYS1_LOAD_FLASH_ADDR
    addr = CP_SUBSYS1_LOAD_FLASH_ADDR;
    len = CP_SUBSYS1_LOAD_FLASH_SIZE;
    check_magic = true;
#else

#ifdef MULTI_BIN_SUPPORT
    addr = code_addr;
    len  = code_size;
#else
    addr = (uint32_t)__cp_subsys1_code_start_flash;
    len = (uint32_t)__cp_subsys1_code_end_flash - addr;
#endif
    check_magic = false;
#endif

#ifdef CP_ADDR_CPU_TO_DEV
    conv_cb = cp1_addr_cpu_to_dev;
#endif

    ret = subsys_loader_load_image(addr, len, check_magic, conv_cb, &code_start);
    if (ret) {
        ASSERT(false, "%s: Failed to load subsys image: %d", __func__, ret);
        return 2;
    }

#ifndef NO_OVERLAY
    hal_overlay_subsys_init(addr, OVERLAY_M55, conv_cb);
#endif
#endif // !CP_SUBSYS1_FLASH_BOOT

#ifndef NO_CP_SUBSYS1_IPC_WHEN_OPEN
    ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_CORE2, HAL_RMT_IPC_CHAN_0, rx_hdlr, tx_hdlr, false, &rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

#ifdef CP_SUBSYS1_TRC_TO_MCU
    cp_subsys1_trace_server_open();
#endif

    ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
    ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);
#endif

    entry = code_start;
    hal_cmu_cp1_start_cpu(sp, entry);

    return 0;
}

int cp_subsys1_opened(void)
{
    return hal_rmt_ipc_opened(rmt_ipc_ep);
}

int cp_subsys1_close(void)
{
    TR_INFO(0, "%s", __FUNCTION__);

#ifdef CP_SUBSYS1_TRC_TO_MCU
    cp_subsys1_trace_server_close();
#endif

    hal_rmt_ipc_close(rmt_ipc_ep);

    hal_cmu_cp_subsys1_disable();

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
