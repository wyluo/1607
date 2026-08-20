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
#include "dsp_hifi4_ipc.h"
#include "hal_trace.h"
#include "system_subsys.h"
#include "../bes_shmem.h"
#include <rptun/rptun_internel.h>

#if 0 //def DEBUG
#define rpwarn(fmt, ...) hal_trace_printf(0, "m55c0_2_dspc0 " fmt, ##__VA_ARGS__)
#define rperr(fmt, ...)  hal_trace_printf(0, "m55c0_2_dspc0 " fmt, ##__VA_ARGS__)
#define rpinfo(fmt, ...) hal_trace_printf(0, "m55c0_2_dspc0 " fmt, ##__VA_ARGS__)
#else
#define rpwarn(fmt, ...)
#define rperr(fmt, ...)
#define rpinfo(fmt, ...)
#endif

/****************************************************************************
 * Private Types
 ****************************************************************************/

struct bes_rptun_dev_s {
    struct rptun_dev_s rptun;
    rptun_callback_t callback;
    void *arg;
    void *shmem;
};

static struct bes_rptun_dev_s *get_bes_rptun_dev(void);

/****************************************************************************
 * Private Functions
 ****************************************************************************/

/* static unsigned int bes_m55c0_2_dspc0_rx_handler(const void *param, uint32_t
 * len) */
unsigned int bes_m55c0_2_dspc0_rx_handler(const void *param, uint32_t len)
{
    struct bes_rptun_dev_s *priv = get_bes_rptun_dev();
    /* rpinfo("##### enter bes_m55c0_2_dspc0_rx_handler param=%p\n",param); */

    if ((priv != NULL) && (priv->callback != NULL))
        priv->callback(priv->arg, RPTUN_NOTIFY_ALL);

    return len;
}

/* static void bes_m55c0_2_dspc0_tx_data_done_handler(const void *param,
 * uint32_t len) */
void bes_m55c0_2_dspc0_tx_data_done_handler(const void *param, uint32_t len)
{
    /* rpinfo("####bth tx done\n"); */
}

POSSIBLY_UNUSED static const char *bes_rptun_get_cpuname(struct rptun_dev_s *dev)
{
#if defined(RPTUN_MCU2HIFI4_MASTER)
    return "audio";
#else
    return "ap";
#endif
}

static const char *bes_rptun_get_firmware(struct rptun_dev_s *dev)
{
    return NULL;
}

static const struct rptun_addrenv_s *bes_rptun_get_addrenv(struct rptun_dev_s *dev)
{
    return NULL;
}

static struct rptun_rsc_s *bes_rptun_get_resource(struct rptun_dev_s *dev)
{
    struct bes_rptun_dev_s *priv = (struct bes_rptun_dev_s *)dev;

    return priv->shmem;
}

#define CONFIG_BES_RPTUN_DELAY_BOOT

static bool bes_rptun_is_autostart(struct rptun_dev_s *dev)
{
#if defined(RPTUN_MCU2HIFI4_MASTER) && defined(CONFIG_BES_RPTUN_DELAY_BOOT)
    return true;
#else
    return true;
#endif
}

static bool bes_rptun_is_master(struct rptun_dev_s *dev)
{
#if defined(RPTUN_MCU2HIFI4_MASTER)
    return true;
#else
    return false;
#endif
}

#if !defined(CONFIG_BES_RPTUN_DELAY_BOOT)
#error "CONFIG_BES_RPTUN_DELAY_BOOT must be defined!"
#endif

static int bes_rptun_start(struct rptun_dev_s *dev)
{
    return 0;
}

static int bes_rptun_stop(struct rptun_dev_s *dev)
{
    return 0;
}

static int bes_rptun_notify(struct rptun_dev_s *dev, uint32_t vqid)
{
    int ret = 0;

    ret = dsp_hifi4_send((const void *)vqid, 0);

    if (ret != 0) {
        TRACE(0, "[%d] %s fail, ret=%d\n", __LINE__, __func__, ret);
    }

    return ret;
}

static int bes_rptun_register_callback(struct rptun_dev_s *dev,
                                       rptun_callback_t callback, void *arg)
{
    struct bes_rptun_dev_s *priv = (struct bes_rptun_dev_s *)dev;
    rpinfo("bes_rptun_register_callback cb:%p arg:%p\n", callback, arg);
    priv->callback = callback;
    priv->arg = arg;

    return 0;
}

static int bes_rptun_config(struct rptun_dev_s *dev, void *data)
{
    return 0;
}

static void bes_rptun_reset(FAR struct rptun_dev_s *dev, int value)
{
#ifdef CONFIG_BES1600_AP
    bes_rptun_reset_cpu(BES_RPTUN_COMM_REGISTER, BES_CPU_CP, value);
#elif defined(CONFIG_BES1600_CP)
    bes_rptun_reset_cpu(BES_RPTUN_COMM_REGISTER, BES_CPU_AP, value);
#endif
    bes_rptun_notify(dev, RPTUN_NOTIFY_ALL);
}

static void bes_rptun_panic(FAR struct rptun_dev_s *dev)
{
#ifdef CONFIG_BES1600_AP
    bes_rptun_panic_cpu(BES_RPTUN_COMM_REGISTER, BES_CPU_CP);
#elif defined(CONFIG_BES1600_CP)
    bes_rptun_panic_cpu(BES_RPTUN_COMM_REGISTER, BES_CPU_AP);
#endif
    bes_rptun_notify(dev, RPTUN_NOTIFY_ALL);
}

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct rptun_ops_s g_m55c0_2_dspc0_rptun_ops = {
    .get_cpuname = bes_rptun_get_cpuname,
    .get_firmware = bes_rptun_get_firmware,
    .get_addrenv = bes_rptun_get_addrenv,
    .get_resource = bes_rptun_get_resource,
    .is_autostart = bes_rptun_is_autostart,
    .is_master = bes_rptun_is_master,
    .config = bes_rptun_config,
    .start = bes_rptun_start,
    .stop = bes_rptun_stop,
    .notify = bes_rptun_notify,
    .register_callback = bes_rptun_register_callback,
    .reset = bes_rptun_reset,
    .panic = bes_rptun_panic,
};

static struct bes_rptun_dev_s g_m55c0_2_dspc0_dev = {
    .rptun.ops = &g_m55c0_2_dspc0_rptun_ops
};

static struct bes_rptun_dev_s *get_bes_rptun_dev(void)
{
    return &g_m55c0_2_dspc0_dev;
}

#ifdef RPTUN_MCU2HIFI4_SLAVE

static unsigned int __ALIGNED(8) rpmsg_vring_slave[8 * 1024];

#define __section_t(S) __attribute__((__section__(#S)))
#define __resource __section_t(.resource_table)

__resource const struct rptun_rsc_s m55c0_2_dspc0_resouce_table = {
    .rsc_tbl_hdr =
    {
        .ver = 1,
        .num = 1,
    },
    .rpmsg_vring1 =
    {
        .da = (unsigned int)& rpmsg_vring_slave[0],
    },
};
#endif

#if 0 //def RPTUN_MCU2HIFI4_MASTER
static unsigned int __ALIGNED(8) rpmsg_vring_master[8 * 1024];
#endif

/****************************************************************************
 * Public Functions
 ****************************************************************************/
int rptun_init_mcu2hifi4(int role, void *hw_ep)
{
    int ret;
    uint32_t rptun_shmem_base;

    ret = dsp_hifi4_ipc_open(bes_m55c0_2_dspc0_rx_handler,
                             bes_m55c0_2_dspc0_tx_data_done_handler);
    ASSERT(ret == 0, "dsp_hifi4_ipc_open failed: %d", ret);

#ifdef RPTUN_MCU2HIFI4_MASTER
    //rptun_shmem_base = bes_shmem_get_resouce_table_addr(image_addr);
    //bes_shmem_setup_ipc_buffer(rptun_shmem_base,
    //                           (uint32_t)&rpmsg_vring_master[0]);
    extern int bes_global_shmem_get_ap2dsp_shmem(unsigned int *addr, unsigned int *len);
    bes_global_shmem_get_ap2dsp_shmem((unsigned int *)&rptun_shmem_base, NULL);
    //bes_shmem_setup_ipc_buffer(rptun_shmem_base,
    //                           (uint32_t)&rpmsg_vring_master[0]);
    TRACE(0, "[%d] %s : rptun_shmem_base - %08x", __LINE__, __func__, rptun_shmem_base);
#else
#ifdef RPTUN_M55C0_2_DSPC0_SHMEM_BASE
    rptun_shmem_base = (uint32_t)(RPTUN_M55C0_2_DSPC0_SHMEM_BASE);
    //bes_shmem_setup_ipc_buffer(rptun_shmem_base,
    // (uint32_t)&rpmsg_vring_slave[0]);
#else
    rptun_shmem_base = (uint32_t)&m55c0_2_dspc0_resouce_table;
    bes_shmem_setup_ipc_buffer(rptun_shmem_base,
                               (uint32_t)&rpmsg_vring_slave[0]);
#endif
    TRACE(0, "[%d] %s : %p - %08x", __LINE__, __func__, __resource_table_start__,
          rptun_shmem_base);
#endif

    g_m55c0_2_dspc0_dev.rptun.ops = &g_m55c0_2_dspc0_rptun_ops;

    g_m55c0_2_dspc0_dev.shmem = (void *)(uintptr_t)rptun_shmem_base;

    /* slave open ipc (master open ipc in start intf) */
    return rptun_initialize(&g_m55c0_2_dspc0_dev.rptun);
}
