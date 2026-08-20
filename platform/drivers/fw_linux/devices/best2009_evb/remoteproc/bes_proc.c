/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#include <metal/atomic.h>
#include <metal/assert.h>
#include <metal/device.h>
#include <metal/irq.h>
#include <metal/utilities.h>
#include <openamp/rpmsg_virtio.h>
#include "cmsis_os2.h"
#include "hal_cmu.h"
#include "hal_transq.h"
#include "plat_types.h"
#include "reg_transq.h"
#include "hal_trace.h"
#include "cmsis_nvic.h"
#include "bes_platform.h"
#include "hal_rmt_ipc.h"
#include "hal_rmt_ipc_pri.h"
#include "rpmsg_mbox.h"

// #define IPC_ENABLE   1

void WEAK lock_init(void)
{
	return;
}
uint32_t WEAK irq_lock(void)
{
	return int_lock();
}
void WEAK irq_unlock(uint32_t cpsr)
{
	int_unlock(cpsr);
}
#if !IPC_ENABLE
POSSIBLY_UNUSED
static struct mbox_chan *chan_tx;
POSSIBLY_UNUSED
static struct mbox_chan *chan_rx;
#else
static HAL_RMT_IPC_EP_T rmt_ipc_ep;
static struct HAL_RMT_IPC_CFG_T *sys2mcu_cfg;
static struct HAL_RMT_IPC_CH_CFG_T *priv_chan_cfg;
static struct HAL_RMT_IPC_CH_CFG_T *sys2mcu_chan_cfg;
static struct HAL_RMT_IPC_SEND_RECORD_T *sys2mcu_send_record;
#endif

static struct remoteproc_priv *rproc_priv;

#if IPC_ENABLE
static unsigned int bth_proc_rx_irq_handler(const void *data, unsigned int len)
#else
static void bth_proc_rx_irq_handler(void *cl, void *msg)
#endif
{
	struct remoteproc_priv *prproc;

	prproc = rproc_priv;

#ifdef RTOS
	osSemaphoreRelease(prproc->sem_notify);
#else
	atomic_flag_clear(&prproc->ipi_nokick);
#endif
	// TRACE(0, "%s out ", __func__);
#if IPC_ENABLE
	return IPC_ENABLE;
#endif
}

#if IPC_ENABLE
static void bth_proc_tx_irq_handler(const void *data, unsigned int len)
#else
static void bth_proc_tx_irq_handler(void *cl, void *msg)
#endif
{
	struct remoteproc_priv *prproc;

	prproc = rproc_priv;
	(void)prproc;
	// TRACE(0, "%s out ", __func__);
	return ;
}

static int bth_mailbox_init(struct remoteproc *rproc)
{
#if IPC_ENABLE
	int ret;
	struct HAL_RMT_IPC_CFG_T *cfg;
	struct HAL_RMT_IPC_CH_CFG_T *chan_cfg;

	ret = hal_rmt_ipc_open(HAL_RMT_IPC_CORE_SYS_C0, HAL_RMT_IPC_CHAN_2, bth_proc_rx_irq_handler, bth_proc_tx_irq_handler, false, &rmt_ipc_ep);
	ASSERT(ret == 0, "hal_rmt_ipc_open failed: %d", ret);

	ret = hal_rmt_ipc_start_recv(rmt_ipc_ep);
	ASSERT(ret == 0, "hal_rmt_ipc_start_recv failed: %d", ret);

	sys2mcu_cfg = metal_allocate_memory(sizeof(struct HAL_RMT_IPC_CFG_T));
	sys2mcu_chan_cfg = metal_allocate_memory(sizeof(struct HAL_RMT_IPC_CH_CFG_T) * HAL_RMT_IPC_CHAN_QTY);
	sys2mcu_send_record = metal_allocate_memory(sizeof(struct HAL_RMT_IPC_SEND_RECORD_T) * HAL_RMT_IPC_CHAN_QTY * 3);

	cfg = sys2mcu_cfg;
	chan_cfg = (struct HAL_RMT_IPC_CH_CFG_T *) (*(&rmt_ipc_ep));
	memcpy(cfg, *chan_cfg->cfg->local_cfg_pp, sizeof(struct HAL_RMT_IPC_CFG_T));

	cfg->chan_cfg = sys2mcu_chan_cfg;
	priv_chan_cfg = &cfg->chan_cfg[HAL_RMT_IPC_CHAN_2];
	memset(priv_chan_cfg, 0, sizeof(cfg->chan_cfg[HAL_RMT_IPC_CHAN_2]));

	cfg->name = "CASYS2MCU";
	priv_chan_cfg->cfg = cfg;
	priv_chan_cfg->send_record = sys2mcu_send_record + HAL_RMT_IPC_CHAN_2 * cfg->rec_num_per_chan;
	priv_chan_cfg->send_rec_num = cfg->rec_num_per_chan;

	cfg->local_cfg_pp = chan_cfg->cfg->peer_cfg_pp;
	cfg->peer_cfg_pp = chan_cfg->cfg->local_cfg_pp;
	*cfg->local_cfg_pp = cfg;

	TR_INFO(0, "%s-OPEN:%d: peer=%p (n/a) local=%p (%p)",
		cfg->name, HAL_RMT_IPC_CHAN_2, cfg->peer_cfg_pp, cfg->local_cfg_pp, *cfg->local_cfg_pp);
	TRACE(0, "%s txRtr %p", __func__, &priv_chan_cfg->send_msg_list_p);
#else
	bes2009_mbox_init();

	chan_tx = bes_mbox_get_chan("mbbth", BES_MB_TYPE_TX);
	chan_rx = bes_mbox_get_chan("mbbth", BES_MB_TYPE_RX);
	TRACE(0, "%s mbox chan_tx:%p chan_rx:%p", __func__, chan_tx, chan_rx);
	bes_mbox_register_callback(chan_tx, bth_proc_tx_irq_handler, chan_tx);
	bes_mbox_register_callback(chan_rx, bth_proc_rx_irq_handler, chan_rx);
	if (chan_tx->mbox->active != true) {
		chan_tx->mbox->ops->startup(chan_tx);
		chan_rx->mbox->ops->startup(chan_rx);
		chan_tx->mbox->active = true;
	}
#endif
	return 0;
}

static struct remoteproc *
bth_proc_init(struct remoteproc *rproc,
            const struct remoteproc_ops *ops, void *arg)
{
	int ret;
	struct remoteproc_priv *prproc = arg;

	if (!rproc || !ops)
		return NULL;

	rproc->priv = prproc;
	rproc->ops = ops;

	ret = bth_mailbox_init(rproc);

	TRACE(0, "%s", __func__);

	(void) ret;

	rproc_priv = rproc->priv;
	return rproc;
}

static void bth_proc_remove(struct remoteproc *rproc)
{
	if (!rproc)
		return;
	// prproc = rproc->priv;
#if IPC_ENABLE
	metal_free_memory(sys2mcu_cfg);
	metal_free_memory(sys2mcu_chan_cfg);
	metal_free_memory(sys2mcu_send_record);
#endif
	return;
}

static void *
bth_proc_mmap(struct remoteproc *rproc, metal_phys_addr_t *pa,
			metal_phys_addr_t *da, size_t size,
			unsigned int attribute, struct metal_io_region **io)
{
	struct remoteproc_mem *mem;
	metal_phys_addr_t lpa, lda;
	struct metal_io_region *tmpio;

	lpa = *pa;
	lda = *da;

	if (lpa == METAL_BAD_PHYS && lda == METAL_BAD_PHYS)
		return NULL;
	if (lpa == METAL_BAD_PHYS)
		lpa = lda;
	if (lda == METAL_BAD_PHYS)
		lda = lpa;

	if (!attribute)
		attribute = NORM_SHARED_NCACHE | PRIV_RW_USER_RW;
	mem = metal_allocate_memory(sizeof(*mem));
	if (!mem)
		return NULL;
	tmpio = metal_allocate_memory(sizeof(*tmpio));
	if (!tmpio) {
		metal_free_memory(mem);
		return NULL;
	}
	remoteproc_init_mem(mem, NULL, lpa, lda, size, tmpio);
	/* va is the same as pa in this platform */
	metal_io_init(tmpio, (void *)lpa, &mem->pa, size,
		      sizeof(metal_phys_addr_t) << 3, attribute, NULL);
	remoteproc_add_mem(rproc, mem);
	*pa = lpa;
	*da = lda;
	if (io)
		*io = tmpio;

	TRACE(0, "%s io %p mem %p", __func__, tmpio, mem);

	return metal_io_phys_to_virt(tmpio, mem->pa);
}

static int bth_proc_notify(struct remoteproc *rproc, uint32_t id)
{
	(void)id;
	int retry_cnt = 0;

	if (!rproc)
		return -1;

#if IPC_ENABLE
	priv_chan_cfg->send_record->msg.next = NULL;
	priv_chan_cfg->send_record->msg.data = NULL;
	priv_chan_cfg->send_record->msg.len  = 0;
	priv_chan_cfg->send_msg_list_p = &priv_chan_cfg->send_record->msg;
	TRACE(0, "%s %p", __func__, priv_chan_cfg->send_msg_list_p);
	while (hal_rmt_ipc_send(rmt_ipc_ep, NULL, 0)) {
		retry_cnt ++;
		if	(retry_cnt > 3) {
			return -2;
		}
		osDelay(1);
	}
#else
	while (bes_mbox_notify(chan_tx)) {
		retry_cnt ++;
		if (retry_cnt > 3) {
			return -2;
		}
		osDelay(1);
	}
#endif

	// TRACE(0, "%s %d", __func__, retry_cnt);
	return 0;
}

/* processor operations from r5 to a53. It defines
 * notification operation and remote processor managementi operations. */
struct remoteproc_ops bth_proc_ops = {
	.init     = bth_proc_init,
	.remove   = bth_proc_remove,
	.mmap     = bth_proc_mmap,
	.notify   = bth_proc_notify,
	.start    = NULL,
	.stop     = NULL,
	.shutdown = NULL,
};
