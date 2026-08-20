/***************************************************************************
 * Copyright 2015-2024 BES.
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
 ***************************************************************************/
#include "hal_trace.h"
#include "app_cross_core.h"
#ifdef CROSS_CORE_DSP_M55
#include "dsp_m55.h"
#include "dsp_m55_core.h"
#endif
#ifdef CROSS_CORE_DSP_M55C1
#include "dsp_m55c1.h"
#include "dsp_m55_core.h"
#endif
#ifdef CROSS_CORE_CP_SUBSYS
#include "cp_subsys.h"
#include "cp_subsys_core.h"
#endif
#ifdef CROSS_CORE_DSP_HIFI4
#include "dsp_hifi4_ipc.h"
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
#include "cp_subsys1.h"
#include "cp_subsys1_core.h"
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
#include "cp_subsys2.h"
#include "cp_subsys2_core.h"
#endif

int app_cross_core_send(APP_CROSS_CORE_E core, const void *data, unsigned int len)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        return dsp_m55_send(data, len);
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        return dsp_m55c1_send(data, len);
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if (core == APP_CROSS_CORE_HIFI4) {
        return dsp_hifi4_send(data, len);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_M55) {
        return cp_subsys_send(data, len);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if (core == APP_CROSS_CORE_M55C1) {
        return cp_subsys1_send(data, len);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
    if (core == APP_CROSS_CORE_M55C2) {
        return cp_subsys2_send(data, len);
    } else
#endif
    {
        ASSERT(0, "app_cross_core_send core is invalid");
    }

    return 0;
}

void app_cross_core_register_tx_done_irq_handler(APP_CROSS_CORE_E core, \
                                                enum CROSS_CORE_IRQ_HDLR_ID_T id, \
                                                cross_core_tx_done_irq_handler_t irqHandler)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        dsp_m55_core_register_tx_done_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        dsp_m55c1_core_register_tx_done_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_CP_SUBSYS || core == APP_CROSS_CORE_M55) {
        // bthc1 & m55c1
        cp_subsys_core_register_tx_done_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if (core == APP_CROSS_CORE_CP_SUBSYS1 || core == APP_CROSS_CORE_M55C1) {
        cp_subsys1_core_register_tx_done_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
    if (core == APP_CROSS_CORE_CP_SUBSYS2 || core == APP_CROSS_CORE_M55C2) {
        cp_subsys2_core_register_tx_done_irq_handler(id, irqHandler);
    } else
#endif
    {
        ASSERT(0, "app_cross_core rx irq handler core is invalid");
    }
}

void app_cross_core_register_rx_irq_handler(APP_CROSS_CORE_E core, \
                                            enum CROSS_CORE_IRQ_HDLR_ID_T id, \
                                            cross_core_rx_irq_handler_t irqHandler)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        dsp_m55_core_register_rx_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        dsp_m55c1_core_register_rx_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_CP_SUBSYS || core == APP_CROSS_CORE_M55) {
        // bthc1 & m55c1
        cp_subsys_core_register_rx_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if (core == APP_CROSS_CORE_CP_SUBSYS1 || core == APP_CROSS_CORE_M55C1) {
        cp_subsys1_core_register_rx_irq_handler(id, irqHandler);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
    if (core == APP_CROSS_CORE_CP_SUBSYS2 || core == APP_CROSS_CORE_M55C2) {
        cp_subsys2_core_register_rx_irq_handler(id, irqHandler);
    } else
#endif
    {
        ASSERT(0, "app_cross_core rx irq handler core is invalid");
    }
}
