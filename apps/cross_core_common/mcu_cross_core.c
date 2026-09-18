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
#if (defined(CHIP_SUBSYS_BTH) || defined(__SYS_AS_MAIN__))
#include "hal_trace.h"
#include "mcu_cross_core.h"

#ifdef CROSS_CORE_DSP_M55
#include "dsp_m55.h"
#include "dsp_m55_core.h"
#include "mcu_dsp_m55_app.h"
#endif
#ifdef CROSS_CORE_DSP_M55C1
#include "dsp_m55c1.h"
#include "mcu_dsp_m55c1_app.h"
#endif
#ifdef CROSS_CORE_CP_SUBSYS
#include "cp_subsys.h"
#include "cp_subsys_core.h"
#include "mcu_dsp_m55_app.h"
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
#include "cp_subsys1.h"
#include "cp_subsys1_core.h"
#include "mcu_dsp_m55c1_app.h"
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
#include "cp_subsys2.h"
#include "cp_subsys2_core.h"
#include "mcu_dsp_m55c2_app.h"
#endif
#ifdef CROSS_CORE_DSP_HIFI4
#include "dsp_hifi4_ipc.h"
#include "mcu_dsp_hifi4_app.h"
#endif

// mcu call this func
int app_cross_core_open(APP_CROSS_CORE_E core, CROSS_CORE_RX_IRQ_HANDLER rx_hdlr, CROSS_CORE_TX_IRQ_HANDLER tx_hdlr)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        return dsp_m55_open(rx_hdlr, tx_hdlr);
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        return dsp_m55c1_open(rx_hdlr, tx_hdlr);
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if (core == APP_CROSS_CORE_HIFI4) {
        return dsp_hifi4_ipc_open(rx_hdlr, tx_hdlr);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_CP_SUBSYS || core == APP_CROSS_CORE_M55) {
        TRACE(0, "%s cpsubsys core=%d", __func__, core);
        // bthc1 & m55c1
        return cp_subsys_open(rx_hdlr, tx_hdlr);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
        if (core == APP_CROSS_CORE_CP_SUBSYS1 || core == APP_CROSS_CORE_M55C1) {
            TRACE(0, "%s cpsubsys core=%d", __func__, core);
            return cp_subsys1_open(rx_hdlr, tx_hdlr);
        } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
        if (core == APP_CROSS_CORE_CP_SUBSYS2 || core == APP_CROSS_CORE_M55C2) {
            TRACE(0, "%s cpsubsys core=%d", __func__, core);
            return cp_subsys2_open(rx_hdlr, tx_hdlr);
        } else
#endif

    {
        ASSERT(0, "open core is invalid");
    }

    return 0;
}

// mcu call this func
int app_cross_core_close(APP_CROSS_CORE_E core)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        return dsp_m55_close();
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        return dsp_m55c1_close();
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if (core == APP_CROSS_CORE_HIFI4) {
        return dsp_hifi4_ipc_close();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if ((core == APP_CROSS_CORE_CP_SUBSYS) || (core == APP_CROSS_CORE_M55)) {
        // bthc1 & m55c1
        return cp_subsys_close();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
        if ((core == APP_CROSS_CORE_CP_SUBSYS1) || (core == APP_CROSS_CORE_M55C1)) {
            return cp_subsys1_close();
        } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
        if ((core == APP_CROSS_CORE_CP_SUBSYS2) || (core == APP_CROSS_CORE_M55C2)) {
            return cp_subsys2_close();
        } else
#endif

    {
        ASSERT(0, "close core is invalid");
    }

    return 0;
}

void app_cross_core_first_init(APP_CROSS_CORE_E core)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        app_dsp_m55_first_init();
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        app_dsp_m55c1_first_init();
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if (core == APP_CROSS_CORE_HIFI4) {
        app_dsp_hifi4_first_init();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_CP_SUBSYS) {
        // TODO
        // bthc1
    } else if (core == APP_CROSS_CORE_M55) {
        // m55c1
        app_dsp_m55_first_init();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if (core == APP_CROSS_CORE_CP_SUBSYS1) {
    } else if (core == APP_CROSS_CORE_M55C1) {
        app_dsp_m55c1_first_init();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
        if (core == APP_CROSS_CORE_CP_SUBSYS2) {
        } else if (core == APP_CROSS_CORE_M55C2) {
            app_dsp_m55c2_first_init();
        } else
#endif

    {
        ASSERT(0, "first_init core is invalid");
    }
}

void app_cross_core_init(APP_CROSS_CORE_USER_E user)
{
#ifdef CROSS_CORE_DSP_M55
    if ((user >= APP_CROSS_CORE_M55_USER_INIT) && \
        (user < APP_CROSS_CORE_M55_USER_END)) {
        app_dsp_m55_init(user - APP_CROSS_CORE_M55_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if ((user >= APP_CROSS_CORE_M55C1_USER_INIT) && \
        (user < APP_CROSS_CORE_M55C1_USER_END)) {
        app_dsp_m55c1_init(user - APP_CROSS_CORE_M55C1_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if ((user >= APP_CROSS_CORE_HIFI4_USER_INIT) && \
        (user < APP_CROSS_CORE_HIFI4_USER_END)) {
        app_dsp_hifi4_init(user - APP_CROSS_CORE_HIFI4_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    /* if ((user >= APP_CROSS_CORE_CP_SUBSYS_USER_INIT) && \
        (user <= APP_CROSS_CORE_CP_SUBSYS_USER_XXX)) {
        // bthc1
        // TODO
    } else  */if ((user >= APP_CROSS_CORE_M55_USER_INIT) && \
                (user < APP_CROSS_CORE_M55_USER_END)) {
        // m55c1
        app_dsp_m55_init(user - APP_CROSS_CORE_M55_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if ((user >= APP_CROSS_CORE_M55C1_USER_INIT) && \
                (user < APP_CROSS_CORE_M55C1_USER_END)) {
        app_dsp_m55c1_init(user - APP_CROSS_CORE_M55C1_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
    if ((user >= APP_CROSS_CORE_M55C2_USER_INIT) && \
                (user < APP_CROSS_CORE_M55C2_USER_END)) {
        app_dsp_m55c2_init(user - APP_CROSS_CORE_M55C2_USER_INIT);
    } else
#endif

    {
        TRACE(0, "init user is invalid:%d", user);
    }
}

void app_cross_core_deinit(APP_CROSS_CORE_USER_E user)
{
#ifdef CROSS_CORE_DSP_M55
    if ((user >= APP_CROSS_CORE_M55_USER_INIT) && \
        (user < APP_CROSS_CORE_M55_USER_END)) {
        app_dsp_m55_deinit(user - APP_CROSS_CORE_M55_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if ((user >= APP_CROSS_CORE_M55C1_USER_INIT) && \
        (user < APP_CROSS_CORE_M55C1_USER_END)) {
        app_dsp_m55c1_deinit(user - APP_CROSS_CORE_M55C1_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if ((user >= APP_CROSS_CORE_HIFI4_USER_INIT) && \
        (user < APP_CROSS_CORE_HIFI4_USER_END)) {
        app_dsp_hifi4_deinit(user - APP_CROSS_CORE_HIFI4_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    /* if ((user >= APP_CROSS_CORE_CP_SUBSYS_USER_INIT) && \
        (user <= APP_CROSS_CORE_CP_SUBSYS_USER_XXX)) {
        // bthc1
        // TODO
    } else  */if ((user >= APP_CROSS_CORE_M55_USER_INIT) && \
                (user < APP_CROSS_CORE_M55_USER_END)) {
        // m55c1
        app_dsp_m55_deinit(user - APP_CROSS_CORE_M55_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if ((user >= APP_CROSS_CORE_M55C1_USER_INIT) && \
                (user < APP_CROSS_CORE_M55C1_USER_END)) {
        app_dsp_m55c1_deinit(user - APP_CROSS_CORE_M55C1_USER_INIT);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
    if ((user >= APP_CROSS_CORE_M55C2_USER_INIT) && \
                (user < APP_CROSS_CORE_M55C2_USER_END)) {
        app_dsp_m55c2_deinit(user - APP_CROSS_CORE_M55C2_USER_INIT);
    } else
#endif
    {
        ASSERT(0, "deinit user is invalid");
    }
}

void app_cross_core_force_deinit(APP_CROSS_CORE_E core)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        app_dsp_m55_force_deinit();
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        app_dsp_m55c1_force_deinit();
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if (core == APP_CROSS_CORE_HIFI4) {
        // app_dsp_hifi4_force_deinit(user);
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_CP_SUBSYS) {
        // bthc1
        // TODO
    } else if (core == APP_CROSS_CORE_M55) {
        // m55c1
        app_dsp_m55_force_deinit();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
    if (core == APP_CROSS_CORE_CP_SUBSYS1) {
        // bthc1
        // TODO
    } else if (core == APP_CROSS_CORE_M55C1) {
        // m55c1
        app_dsp_m55c1_force_deinit();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
    if (core == APP_CROSS_CORE_CP_SUBSYS2) {
        // bthc1
        // TODO
    } else if (core == APP_CROSS_CORE_M55C2) {
        // m55c1
        app_dsp_m55c2_force_deinit();
    } else
#endif
    {
        ASSERT(0, "force_deinit core is invalid");
    }
}

bool app_cross_core_is_running(APP_CROSS_CORE_E core)
{
#ifdef CROSS_CORE_DSP_M55
    if (core == APP_CROSS_CORE_M55) {
        return app_dsp_m55_is_running();
    } else
#endif
#ifdef CROSS_CORE_DSP_M55C1
    if (core == APP_CROSS_CORE_M55C1) {
        return app_dsp_m55c1_is_running();
    } else
#endif
#ifdef CROSS_CORE_DSP_HIFI4
    if (core == APP_CROSS_CORE_HIFI4) {
        return app_dsp_hifi4_is_running();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS
    if (core == APP_CROSS_CORE_CP_SUBSYS) {
        // bthc1
        return true;
    } else if (core == APP_CROSS_CORE_M55) {
        // m55c1
        return app_dsp_m55_is_running();
    } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS1
        if (core == APP_CROSS_CORE_CP_SUBSYS1) {
            return true;
        } else if (core == APP_CROSS_CORE_M55C1) {
            return app_dsp_m55c1_is_running();
        } else
#endif
#ifdef CROSS_CORE_CP_SUBSYS2
        if (core == APP_CROSS_CORE_CP_SUBSYS2) {
            return true;
        } else if (core == APP_CROSS_CORE_M55C2) {
            return app_dsp_m55c2_is_running();
        } else
#endif

    {
        ASSERT(0, "running core is invalid");
    }

    return true;
}

#endif
