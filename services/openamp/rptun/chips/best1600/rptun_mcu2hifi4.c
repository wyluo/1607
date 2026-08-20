
/****************************************************************************
 * arch/arm/src/bea/up_rptun_bth.c
 *
 *   Copyright (C) 2019 Xiaomi Inc. All rights reserved.
 *   Author: Chao An <anchao@pinecone.net>
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * 1. Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 * 2. Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in
 *    the documentation and/or other materials provided with the
 *    distribution.
 * 3. Neither the name NuttX nor the names of its contributors may be
 *    used to endorse or promote products derived from this software
 *    without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS
 * "AS IS" AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT
 * LIMITED TO, THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS
 * FOR A PARTICULAR PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE
 * COPYRIGHT OWNER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT,
 * INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
 * BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS
 * OF USE, DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED
 * AND ON ANY THEORY OF LIABILITY, WHETHER IN CONTRACT, STRICT
 * LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE) ARISING IN
 * ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE
 * POSSIBILITY OF SUCH DAMAGE.
 *
 ****************************************************************************/

/****************************************************************************
 * Included Files
 ****************************************************************************/

#include <rptun/rptun_internel.h>
#include "hal_trace.h"
#include "dsp_loader.h"
#include "system_subsys.h"
#include "hal_rmt_ipc.h"
#include "../bes_shmem.h"
#include "rptun_shmem_config.h"

/****************************************************************************
 * Pre-processor Definitions
 ****************************************************************************/
// !!! Change bt_host.c also
/* #define USE_SYS2BTH_1_SLIM */

#ifdef DEBUG
#define rpwarn(fmt,...) hal_trace_printf(0,"bth-hifi4 " fmt,##__VA_ARGS__)
#define rperr(fmt,...) hal_trace_printf(0, "bth-hifi4 " fmt,##__VA_ARGS__)
#define rpinfo(fmt,...) hal_trace_printf(0,"bth-hifi4 " fmt,##__VA_ARGS__)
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

/* static unsigned int bes_bth2hifi_rx_handler(const void *param, uint32_t len) */
unsigned int bes_mcu2hifi4_rx_handler(const void *param, uint32_t len)
{
    struct bes_rptun_dev_s *priv = get_bes_rptun_dev();

    if ((priv != NULL) && (priv->callback != NULL))
        priv->callback(priv->arg, RPTUN_NOTIFY_ALL);

    return len;
}

/* static void bes_bth2hifi_tx_handler(const void *param, uint32_t len) */
void bes_mcu2hifi4_tx_handler(const void *param, uint32_t len)
{
    /* rpinfo("####bth tx done\n"); */
}

POSSIBLY_UNUSED static const char *bes_rptun_get_cpuname(struct rptun_dev_s *dev)
{
#if defined(RPTUN_MCU2HIFI4_MASTER)
    return "mcu2hifi4";
#else
    return "dsp_hifi4";
#endif
}

static const char *bes_rptun_get_firmware(struct rptun_dev_s *dev)
{
    return NULL;
}

static const struct rptun_addrenv_s *bes_rptun_get_addrenv(struct rptun_dev_s
                                                           *dev)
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

#if defined(CONFIG_BES_RPTUN_DELAY_BOOT)
typedef unsigned int (*BT_HOST_RX_IRQ_HANDLER)(const void *data, unsigned int len);
typedef void (*BT_HOST_TX_IRQ_HANDLER)(const void *data, unsigned int len);
int bt_host_open(BT_HOST_RX_IRQ_HANDLER rx_hdlr, BT_HOST_TX_IRQ_HANDLER tx_hdlr);
int bt_host_close(void);
/* int bt_host_send(const void *data, unsigned int len); */
#endif

static int bth_dsp_hifi_send(const void *data, unsigned int len)
{
    return dsp_hifi4_send(data, len);
}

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
    rpinfo("bth2hifi4 notify vqid:%d\n", vqid);

    ret = bth_dsp_hifi_send(&vqid, 0);

    if (ret != 0) {
        rpinfo("bth2hifi4 send fail, ret=%d", ret);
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

static const struct rptun_ops_s g_bth2hifi4_rptun_ops = {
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

static struct bes_rptun_dev_s g_mcu2hifi4_dev = {
    .rptun.ops = &g_bth2hifi4_rptun_ops
};

static struct bes_rptun_dev_s *get_bes_rptun_dev(void)
{
    return &g_mcu2hifi4_dev;
}

#ifdef RPTUN_MCU2HIFI4_SLAVE
static uint32_t __ALIGNED(8) rpmsg_vring_slave[8 * 1024];

#define __section_t(S)          __attribute__((__section__(#S)))
#define __resource              __section_t(.resource_table)

__resource struct rptun_rsc_s mcu2hifi4_resouce_table = {
    .rsc_tbl_hdr = {
        .ver = 1,
        .num = 1,
    },
    .rpmsg_vring1 = {
        .da = (uint32_t)&rpmsg_vring_slave[0],
    },
    .config = {
        .rptun_chan_id = RPTUN_CHAN_MCU2HIFI4,
    }
};
#endif

#ifdef RPTUN_MCU2HIFI4_MASTER
static uint32_t __ALIGNED(8) rpmsg_vring_master[8 * 1024];
#endif

/****************************************************************************
 * Public Functions
 ****************************************************************************/

int rptun_init_mcu2hifi4(int role, void *hw_ep)
{
    uint32_t rptun_shmem_base;

#ifdef RPTUN_MCU2HIFI4_MASTER
    uint32_t rsc_addr, rsc_sz;

    hal_rmt_ipc_get_rsc_table((HAL_RMT_IPC_EP_T)hw_ep, &rsc_addr, &rsc_sz);
    rpinfo("%s rsc table addr %x, size %d", __func__, rsc_addr, rsc_sz);
    rptun_shmem_base = bes_shmem_get_rptun_rsc_table_addr(RPTUN_CHAN_MCU2HIFI4,
                                                            rsc_addr, rsc_sz);
    ASSERT(rptun_shmem_base != 0, "rptun rsc table error");
    bes_shmem_setup_ipc_buffer(role, rptun_shmem_base, (uint32_t)&rpmsg_vring_master[0]);
#else
    rptun_shmem_base = (uint32_t)&mcu2hifi4_resouce_table;
    bes_shmem_setup_ipc_buffer(role, rptun_shmem_base, (uint32_t)&rpmsg_vring_slave[0]);
#endif

    g_mcu2hifi4_dev.rptun.ops = &g_bth2hifi4_rptun_ops;

    g_mcu2hifi4_dev.shmem = (void *)(uintptr_t) rptun_shmem_base;

    /* slave open ipc (master open ipc in start intf) */

    return rptun_initialize(&g_mcu2hifi4_dev.rptun);
}
