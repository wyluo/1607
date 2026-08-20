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

#include "plat_types.h"
#ifdef CHIP_HAS_RPMSG_MBOX

#include "plat_addr_map.h"
#include "cmsis_nvic.h"
#include "hal_intersys.h"
#include "hal_sleep.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"
#include <stdio.h>
#include "cmsis.h"
#include "rpmsg_mbox.h"
#include "hal_cmu.h"
#include "hal_chipid.h"
#include "stdbool.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#ifdef CONFIG_BEST2003_RPMSG_MBOX
#include "reg_transq.h"
#include "hal_transq.h"
#endif // End of CONFIG_BEST2003_RPMSG_MBOX

#define TRUE                         1
#define FALSE                        0
#define EINVAL                       1
#define ENOMEM                       2
#define BES_MB_CHANS                 2
#define ERR_PTR(err)                 ((void *)((long)(err)))
#define PTR_ERR(ptr)                 ((long)(ptr))
#define IS_ERR(ptr)                  ((unsigned long)(ptr) > (unsigned long)(-1000))
#define MODULE_DEVICE_TABLE(...)

#ifdef RPMSG_MBOX_DEBUG
#define dev_info(...)                TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_reginfo(...)             TR_INFO( TR_MOD(NONE), __VA_ARGS__)
#define dev_rep(...)                 TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_warn(...)                TR_WARN( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_err(...)                 TR_ERROR( TR_MOD(NONE), "//" __VA_ARGS__)
#else
#define dev_info(...)                TR_DUMMY(TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_reginfo(...)             TR_DUMMY(TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_rep(...)                 TR_DUMMY(TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_warn(...)                TR_DUMMY(TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_err(...)                 TR_DUMMY(TR_MOD(NONE), "//" __VA_ARGS__)
#endif
// CTRL
#define CTRL_REMOTE_IRQ_EN           (1 << 0)
#define CTRL_LOCAL_DONE_IRQ_EN       (1 << 1)
#define CTRL_LOCAL_ERR_IRQ_EN        (1 << 2)

/* TX0/RX0[0-1] */
#ifdef CONFIG_BEST2003_RPMSG_MBOX
#define    TRANSQM_LCL_IRQn          RANSQD_LCL_IRQn
#define    TRANSQM_RMT_IRQn          TRANSQD_RMT_IRQn
#endif //End of CONFIG_BEST2003_RPMSG_MBOX

#ifdef CONFIG_BEST2009_RPMSG_MBOX
#define    MCU2SYS_DATA_DONE_CLR_OFFSET     8
#define    MCU2SYS_DATA_IND_SET_OFFSET      8
#define    MCU2SYS_DATA_MSK_SET_OFFSET      16
#define    MCU2SYS_DATA_MSK_CLR_OFFSET      16
#define    MCU2SYS_DATA_INTR_MSK_OFFSET     8
#define    MCU2SYS_DATA_IND_CLR_OFFSET      8
#define    MCU2CASYS_DATA_MSK_SET_OFFSET    8

#define    SYS2MCU_DATA_MSK_SET_OFFSET      24
#define    CASYS2MCU_DATA_IND_CLR_OFFSET    4
#define    SYS2MCU_DATA_DONE_SET_OFFSET     0
#define    SYS2MCU_DATA_MSK_CLR_OFFSET      24
#define    SYS2MCU_DATA_DONE_CLR_OFFSET     0
#define    SYS2MCU_DATA_INTR_OFFSET         16
#define    SYS2MCU_DATA_INTR_MSK_OFFSET     0
#define    CASYS2MCU_DATA_MSK_SET_OFFSET    2
#endif //End of CONFIG_BEST2009_RPMSG_MBOX

volatile static uint8_t tx_nums, rx_nums;

#ifdef NO_MBOX_FW
struct device {
	char name[BES_MB_CHAN_NAME_SIZE];
	struct bes_mb_priv *mb;
	void (*rx_isr) (void);
	void (*txd_isr) (void);
};

/*
 * Struct used for matching a device
 */
struct of_device_id {
	char name[32];
	char type[32];
	char compatible[128];
	const void *data;
};

#endif //End of NO_MBOX_FW

struct bes_mb_priv {
	struct device *dev;
	uint32_t base;
	uint32_t base_peer;
	//spinlock_t xcr_lock;  /* control register lock */

	struct mbox_controller mbox;
	struct mbox_chan mbox_chans[BES_MB_CHANS];

	struct bes_mb_con_priv con_priv[BES_MB_CHANS];
	const struct bes_mb_dcfg *dcfg;
	int txd_irq;// casys to bth data done irq
	int rx_irq; //bth to casys data indication irq
	bool suspend;
	u32 index;
	u32 ctrlr;  // control register for transq
	u32 txsr;   // set register for send data ind to remote
	u32 txdsr;  // set register for send data ind ack to remote
	u32 txcr;   // clear register for send data ind to remote
	u32 rxcr;   // clear register for send data ind ack to remote
	u32 txmr;   // mask  register
	u32 rxmr;   // mask  register
	u32 intr;   // mask  register
};

/*
 * includes property form device tree node
*/
struct platform_device {
	char *name;
	int type;
	int index;
	int rx_irq;
	int txd_irq;
	uint32_t reg;
	uint32_t reg_peer;
	struct device dev;
	struct bes_mb_priv data;
};

struct bes_mb_dcfg {
	int (*tx) (struct bes_mb_priv * priv, struct bes_mb_con_priv * cp, void *data);
	int (*rx) (struct bes_mb_priv * priv, struct bes_mb_con_priv * cp);
	int (*cb) (struct bes_mb_priv * priv, struct bes_mb_con_priv * cp);
	void (*init) (struct bes_mb_priv * priv);
	void (*clear_irq) (struct mbox_chan * p);
	void (*set_tx_mask) (struct mbox_chan * p);
	void (*set_rx_mask) (struct mbox_chan * p);
	void (*open) (struct mbox_chan * p);
	u32 CTRLR[2];  // TRANSQ control Registers
	u32 TXSR[2];   // Set send indication Registers
	u32 TXDSR[2];  // Set remote tx done Registers
	u32 TXCR[2];   // clear remote tx done irq  Registers
	u32 RXCR[2];   // clear remote indication irq  Registers
	u32 TXMR[2];   // set data ind out mask Register
	u32 RXMR[2];   // set data ind out mask Register
	u32 INTR[2];   // set data ind out mask Register
};

/**
 * Private Functions
 */
#define getreg32(a)                     (*(volatile uint32_t *)(a))

#define putreg32(v,a)                   do { \
                                            dev_info("putreg32(0x%x,0x%x);",(unsigned int)(v), (unsigned int)(a)) ; \
                                            *(volatile uint32_t *)(a) = (v); \
                                        } while(0)

#define container_of(ptr, type, member) ({ \
                                            const typeof( ((type *)0)->member )*__mptr = (ptr); \
                                            (type *)( (char *)__mptr - (char *)(&(((type *)0)->member)) );})

struct dev_pm_ops {
	int (*prepare) (struct device * dev);
	void (*complete) (struct device * dev);
	int (*suspend) (struct device * dev);
	int (*resume) (struct device * dev);
	int (*freeze) (struct device * dev);
	int (*thaw) (struct device * dev);
	int (*poweroff) (struct device * dev);
	int (*restore) (struct device * dev);
	int (*suspend_late) (struct device * dev);
	int (*resume_early) (struct device * dev);
	int (*freeze_late) (struct device * dev);
	int (*thaw_early) (struct device * dev);
	int (*poweroff_late) (struct device * dev);
	int (*restore_early) (struct device * dev);
	int (*suspend_noirq) (struct device * dev);
	int (*resume_noirq) (struct device * dev);
	int (*freeze_noirq) (struct device * dev);
	int (*thaw_noirq) (struct device * dev);
	int (*poweroff_noirq) (struct device * dev);
	int (*restore_noirq) (struct device * dev);
	int (*runtime_suspend) (struct device * dev);
	int (*runtime_resume) (struct device * dev);
	int (*runtime_idle) (struct device * dev);
};

#ifdef CONFIG_PM_SLEEP
#define SET_NOIRQ_SYSTEM_SLEEP_PM_OPS(suspend_fn, resume_fn) \
	.suspend_noirq = suspend_fn, \
	.resume_noirq = resume_fn, \
	.freeze_noirq = suspend_fn, \
	.thaw_noirq = resume_fn, \
	.poweroff_noirq = suspend_fn, \
	.restore_noirq = resume_fn,
#else
#define SET_NOIRQ_SYSTEM_SLEEP_PM_OPS(suspend_fn, resume_fn)
#endif // End of CONFIG_PM_SLEEP

#ifdef CONFIG_PM
#define SET_RUNTIME_PM_OPS(suspend_fn, resume_fn, idle_fn) \
	.runtime_suspend = suspend_fn, \
	.runtime_resume = resume_fn, \
	.runtime_idle = idle_fn,
#else
#define SET_RUNTIME_PM_OPS(suspend_fn, resume_fn, idle_fn)
#endif //End of CONFIG_PM

/**
 * pm_runtime_get_sync - Bump up usage counter of a device and resume it.
 * @dev: Target device.
 *
 * Bump up the runtime PM usage counter of @dev and carry out runtime-resume of
 * it synchronously.
 *
 * The possible return values of this function are the same as for
 * pm_runtime_resume() and the runtime PM usage counter of @dev remains
 * incremented in all cases, even if it returns an error code.
 * Consider using pm_runtime_resume_and_get() instead of it, especially
 * if its return value is checked by the caller, as this is likely to result
 * in cleaner code.
 */
static int pm_runtime_get_sync(struct device *dev)
{
	return 0;
}

/**
 * pm_runtime_put - Drop device usage counter and queue up "idle check" if 0.
 * @dev: Target device.
 *
 * Decrement the runtime PM usage counter of @dev and if it turns out to be
 * equal to 0, queue up a work item for @dev like in pm_request_idle().
 */
static inline int pm_runtime_put(struct device *dev)
{
	return 0;
}

/**
 * pm_runtime_put_sync - Drop device usage counter and run "idle check" if 0.
 * @dev: Target device.
 *
 * Decrement the runtime PM usage counter of @dev and if it turns out to be
 * equal to 0, invoke the "idle check" callback of @dev and, depending on its
 * return value, set up autosuspend of @dev or suspend it (depending on whether
 * or not autosuspend has been enabled for it).
 *
 * The possible return values of this function are the same as for
 * pm_runtime_idle() and the runtime PM usage counter of @dev remains
 * decremented in all cases, even if it returns an error code.
 */
static inline int pm_runtime_put_sync(struct device *dev)
{
	return 0;
}

/**
 * pm_runtime_disable - Disable runtime PM for a device.
 * @dev: Target device.
 *
 * Prevent the runtime PM framework from working with @dev (by incrementing its
 * "blocking" counter).
 *
 * For each invocation of this function for @dev there must be a matching
 * pm_runtime_enable() call in order for runtime PM to be enabled for it.
 */
static inline void pm_runtime_disable(struct device *dev)
{
	return;
}

static inline void pm_runtime_enable(struct device *dev)
{
	return;
}

/**
 * pm_runtime_put_noidle - Drop runtime PM usage counter of a device.
 * @dev: Target device.
 *
 * Decrement the runtime PM usage counter of @dev unless it is 0 already.
 */
static inline void pm_runtime_put_noidle(struct device *dev)
{
	return;
}

static void pm_system_wakeup(void)
{
	return;
}

struct bes_mb_priv *to_bes_mb_priv(struct mbox_controller *mbox)
{
	return container_of(mbox, struct bes_mb_priv, mbox);
}

static void bes_mb_write(struct bes_mb_priv *priv, u32 val, u32 offs)
{
	dev_info("%s:read value = %x form address = %p",
			__func__, *(volatile u32 *) (priv->base + offs),
			(void *) priv->base + offs);
	putreg32(val, priv->base + offs);
	dev_info ("%s:after write,the value = %x ", __func__,
			*(volatile u32 *) (priv->base + offs));
}

static u32 bes_mb_read(struct bes_mb_priv *priv, u32 offs)
{
	u32 val = getreg32 (priv->base + offs);
	dev_info("%s:get val=%x from address = %p", __func__, val,
			(void *) priv->base + offs);
	return val;
}

POSSIBLY_UNUSED
static void bes_mb_write_peer(struct bes_mb_priv *priv, u32 val, u32 offs)
{
	dev_info("%s:read value = %x form address = %p",
			__func__, *(u32 *) (priv->base_peer + offs),
			(void *) (priv->base_peer + offs));
	putreg32(val, priv->base_peer + offs);
	dev_info("%s:after write,the value = %x ", __func__,
			*(u32 *) (priv->base_peer + offs));
}

POSSIBLY_UNUSED
static u32 bes_mb_read_peer(struct bes_mb_priv *priv, u32 offs)
{
	u32 val = getreg32(priv->base_peer + offs);
	dev_info("%s:get val=%x from address = %p", __func__, val,
			(void *) priv->base_peer + offs);
	return val;
}

POSSIBLY_UNUSED
static int rx_idx_to_txmbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = idx % 8;
	return bit;
}

POSSIBLY_UNUSED
static int txd_idx_to_txmbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = idx % 8;
	return bit;
}

static bool mbox_opened = false;
void bes2009_mbox_open(struct mbox_chan * p);

int mbox_chan_received_data(struct mbox_chan *chan);
/**
 * bes_mb_generic_rx() - receive remote event
 * @priv: bes mbox object
 * @cp:   connect channel
 *
 */
static int bes_mb_generic_rx(struct bes_mb_priv *priv, struct bes_mb_con_priv *cp)
{
	dev_info ("%s", __func__);

	mbox_chan_received_data (cp->chan);

	return 0;
}

static void bes_mb_init_generic(struct bes_mb_priv *priv)
{
	unsigned int i;

	for (i = 0; i < BES_MB_CHANS; i++) {
		struct bes_mb_con_priv *cp = &priv->con_priv[i];

		cp->type = i;				// 0：TX 1：RX
		cp->chan = &priv->mbox_chans[i];
		cp->chan->mbox = &priv->mbox;
		dev_info("%s mbox chan_[%d]:%p", __func__, i, cp->chan);

		cp->rx_callback = NULL;
		priv->mbox_chans[i].cp = cp;
		dev_info("%s mbox chan_[%d]:%p cp:%p", __func__, i, cp->chan, cp);
		snprintf(cp->irq_desc, sizeof (cp->irq_desc), "bes_mb_chan[%i]", cp->type);
	}

	priv->mbox.num_chans = BES_MB_CHANS;
}


#ifdef CONFIG_BEST2003_RPMSG_MBOX

static int bes2003_txd_idx_to_txbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = 0;
	return bit;
}

POSSIBLY_UNUSED
static int bes2003_rx_idx_to_crbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = 0;
	return bit;
}

POSSIBLY_UNUSED
static int bes2003_txd_idx_to_txmbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = 0;
	return bit;
}

POSSIBLY_UNUSED
static int bes2003_rx_idx_to_rxmbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = 0;
	return bit;
}

POSSIBLY_UNUSED
static int bes2003_txd_idx_to_crbits(const struct bes_mb_dcfg *dcfg, int idx)
{
	int bit = 0;
	return bit;
}

/**
 * bes2003_mb_generic_tx() - notify remote
 * @priv: bes mbox object
 * @cp:   connect channel
 * @data： data, ignored
 *
 */
static int bes2003_mb_generic_tx(struct bes_mb_priv *priv,
					   struct bes_mb_con_priv *cp, void *data)
{
	u32 val = 0;
	dev_info ("%s cp:%p type:%d", __func__, cp, cp->type);

	switch (cp->type) {
	case BES_MB_TYPE_TX:		//ca to cm bth data ind
		val = bes_mb_read(priv, priv->txsr);
		val |= 0x01 << bes2003_txd_idx_to_txbits(priv->dcfg, cp->idx);
		bes_mb_write(priv, val, priv->txsr);
		break;
	case BES_MB_TYPE_RX:		// bth 2 ca data done
		val = bes_mb_read_peer(priv, priv->txdsr);
		val |= 0x01 << bes2003_txd_idx_to_txbits (priv->dcfg, cp->idx);
		bes_mb_write_peer(priv, val, priv->txdsr);
		break;
	default:
		dev_warn("Send data on wrong channel type: %d\n", cp->type);
		return -EINVAL;
	}

	return 0;
}

static void bes2003_mb_clear_irq(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	struct bes_mb_con_priv *cp = chan->cp;
	u32 val = 0;
	dev_info("%s chan:%p ", __func__, p);

	if (cp->type == BES_MB_TYPE_TX) {
		//tx done irq
		val = bes_mb_read(priv, priv->txcr);
		val |= 0x01 << bes2003_txd_idx_to_crbits(priv->dcfg, cp->idx);
		bes_mb_write(priv, val, priv->txcr);
	} else if (cp->type == BES_MB_TYPE_RX) {
		// rx irq
		val = bes_mb_read(priv, priv->rxmr);
		val |= (0x01 << bes2003_rx_idx_to_crbits(priv->dcfg, cp->idx));
		bes_mb_write_peer(priv, val, priv->rxmr);
	} else {
		dev_warn("Not handled interrupt\n");
	}
}

static void bes2003_mb_set_tx_mask(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	u32 val = 0;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	struct bes_mb_con_priv *cp = chan->cp;
	val = bes_mb_read (priv, priv->txmr);
	val |= 0x01 << (bes2003_txd_idx_to_txmbits(priv->dcfg, cp->idx));
	bes_mb_write(priv, val, priv->txmr);
}

static void bes2003_mb_set_rx_mask(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	u32 val = 0;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	struct bes_mb_con_priv *cp = chan->cp;
	dev_info("%s chan:%p ", __func__, p);

	val = bes_mb_read(priv, priv->rxmr);
	val |= 0x01 << (bes2003_rx_idx_to_rxmbits(priv->dcfg, cp->idx));
	bes_mb_write(priv, val, priv->rxmr);
}

static void bes2003_mb_open(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	u32 val = 0;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	/*
	*open transq clk,reset transq. do these actions at cortex-m side
	*hal_cmu_clock_enable();
	*hal_cmu_reset_clear();
	*/
	dev_info("%s chan:%p ", __func__, p);

	val = ~(0);
	bes_mb_write(priv, val, 0x200);
	bes_mb_write(priv, val, 0x10);
	bes_mb_write(priv, val, 0x18);

	val = CTRL_REMOTE_IRQ_EN | CTRL_LOCAL_DONE_IRQ_EN | CTRL_LOCAL_ERR_IRQ_EN;

	bes_mb_write(priv, val, priv->ctrlr);
}
#endif // End of CONFIG_BEST2003_RPMSG_MBOX

#ifdef CONFIG_BEST2009_RPMSG_MBOX
POSSIBLY_UNUSED
static uint8_t get_tx_nums(void)
{
	return tx_nums;
}

POSSIBLY_UNUSED
static uint8_t get_rx_nums(void)
{
  return rx_nums;
}

static void bes2009_mb_set_tx(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;
	u32 lock;

	ch = priv->index % 4;
	dev_info("%s,address:%p ch %d", __func__, (void *) (priv->base + priv->txsr), ch);
	lock = int_lock();
	val = 0x01 << (MCU2SYS_DATA_IND_SET_OFFSET + ch);
	bes_mb_write(priv, val, priv->txsr);
	int_unlock(lock);
}

POSSIBLY_UNUSED
static void bes2009_mb_ind_clr(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;

	ch = priv->index % 4;

	dev_info ("%s,address:%p ch %d", __func__, (void *) (priv->base + priv->rxcr), ch);
	val = 0x01 << (CASYS2MCU_DATA_IND_CLR_OFFSET + ch);
	bes_mb_write_peer(priv, val, priv->rxcr);
	bes_mb_read_peer(priv, priv->rxcr);
}

static void bes2009_mb_done_clr(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;

	ch = priv->index % 4;

	dev_info ("%s,address:%p ch %d", __func__, (void *) (priv->base + priv->txcr), ch);
	val = 0x01 << (SYS2MCU_DATA_DONE_CLR_OFFSET + ch);
	bes_mb_write(priv, val, priv->txcr);
}

POSSIBLY_UNUSED
static void bes2009_mb_ind_msk_set(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;

	ch = priv->index % 4;

	dev_info ("%s,address:%p ch %d", __func__, (void *)(priv->base + priv->txmr), ch);
	val = 0x01 << (SYS2MCU_DATA_MSK_SET_OFFSET + ch);
	bes_mb_write(priv, val, priv->txmr);
}

POSSIBLY_UNUSED
static void bes2009_mb_done_msk_set(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;

	ch = priv->index % 4;

	dev_info("%s,address:%p ch %d", __func__, (void *) (priv->base + priv->txmr), ch);
	val = 0x01 << (MCU2SYS_DATA_MSK_SET_OFFSET + ch);
	bes_mb_write(priv, val, priv->txmr);
}

POSSIBLY_UNUSED
static void bes2009_mb_ind_msk_clr(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;

	ch = priv->index % 4;

	dev_info("%s,address:%p ch %d", __func__, (void *) (priv->base + priv->txcr), ch);
	val = 0x01 << (SYS2MCU_DATA_MSK_CLR_OFFSET + ch);
	bes_mb_write(priv, val, priv->txcr);
}

POSSIBLY_UNUSED
static void bes2009_mb_done_msk_clr(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0, ch = 0;

	ch = priv->index % 4;

	dev_info("%s,address:%p ch %d", __func__, (void *) (priv->base + priv->txmr), ch);
	val = 0x01 << (MCU2SYS_DATA_MSK_CLR_OFFSET + ch);
	bes_mb_write(priv, val, priv->txmr);
}

POSSIBLY_UNUSED
static int bes2009_mb_irq_pending(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	return bes_mb_read(priv, priv->intr);
}

POSSIBLY_UNUSED
static int bes2009_mb_ind_irq_active(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	return bes_mb_read(priv, priv->intr);
}

POSSIBLY_UNUSED
static int bes2009_mb_done_irq_active(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	return bes_mb_read(priv, priv->intr);
}

static int bes2009_mb_tx(struct bes_mb_priv *priv,
						   struct bes_mb_con_priv *cp, void *data)
{
	u32 val = 0;
	u32 ch = priv->index % 4;
	struct mbox_chan *chan;

	chan = bes_mbox_get_chan("mbbth", BES_MB_TYPE_TX);
	switch (cp->type)
	{
		case BES_MB_TYPE_TX:
		//ca to cm bth data ind
		//   val = 1 << (MCU2CASYS_DATA_IND_SET_OFFSET + ch);
		//   bes_mb_write(priv, val, priv->txsr);
			bes2009_mb_set_tx(chan);
			break;
		case BES_MB_TYPE_RX:
			// bth to ca data done
			val = 0x01 << (CASYS2MCU_DATA_IND_CLR_OFFSET + ch);
			bes_mb_write_peer(priv, val, priv->rxcr);
			val = 0x01 << (SYS2MCU_DATA_MSK_SET_OFFSET + ch);
			bes_mb_write(priv, val, priv->txmr);
			break;
		default:
			dev_err("%p Send data on wrong channel type: %x\n", priv, cp->type);
			return -EINVAL;
	}
	dev_info("finish dcfg tx,and the type = %d", cp->type);
	return 0;
}

static void bes2009_mb_clear_irq(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	struct bes_mb_con_priv *cp = chan->cp;

	if (cp->type == BES_MB_TYPE_TX) {
		//tx done irq
		if (!(NVIC_GetEnableIRQ(priv->txd_irq) && bes2009_mb_done_irq_active(chan))) {
			return;
		}
		bes2009_mb_done_clr(chan);

	} else if (cp->type == BES_MB_TYPE_RX) {
		// // rx irq done
		if (!(NVIC_GetEnableIRQ(priv->rx_irq) && bes2009_mb_ind_irq_active(chan))) {
			return;
		}
		bes2009_mb_ind_msk_clr(chan);
		//mask set
		// priv->dcfg->rx (priv, cp);
		// bes2009_mb_ind_clr(chan);
		// bes2009_mb_ind_msk_set(chan);
	} else {
		dev_warn ("Not handled interrupt\n");
	}
}

static void bes2009_mb_set_tx_mask(struct mbox_chan *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0;
	u32 ch = priv->index % 4;

	dev_info ("%s,address:%p ch %d", __func__, (void *)(priv->base + priv->txmr), ch);

	val = 0x01 << (MCU2SYS_DATA_MSK_SET_OFFSET + ch);
	bes_mb_write (priv, val, priv->txmr);
	val = 0x01 << (SYS2MCU_DATA_MSK_SET_OFFSET + ch);
	bes_mb_write(priv, val, priv->txmr);
}

static void bes2009_mb_set_rx_mask(struct mbox_chan *p)
{
  struct mbox_chan *chan = p;
  u32 val = 0;
  struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);

  dev_info("%s:addr:%p", __func__, (void *)(priv->base_peer + priv->rxmr));
  val = bes_mb_read_peer(priv, priv->rxmr);
  val |= 0x01 << (CASYS2MCU_DATA_MSK_SET_OFFSET + (priv->index % 4));
  val |= 0x01 << (MCU2CASYS_DATA_MSK_SET_OFFSET + (priv->index % 4));
  bes_mb_write_peer(priv, val, priv->rxmr);
}
#endif //End of CONFIG_BEST2009_RPMSG_MBOX

static int bes_mb_isr(int irq, void *p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	struct bes_mb_con_priv *cp = chan->cp;
	dev_info ("%s irq:%d chan:%p", __func__, irq, p);
	if (cp->type == BES_MB_TYPE_TX) {
		priv->dcfg->clear_irq(p);							//tx done irq
		priv->dcfg->rx(priv, cp);
	} else if (cp->type == BES_MB_TYPE_RX) {
		priv->dcfg->clear_irq(p);
		priv->dcfg->rx(priv, cp);
		priv->dcfg->tx(priv, cp, 0);

		// bes2009_mb_ind_clr(chan);
		// bes2009_mb_ind_msk_set(chan);

	} else {
		dev_warn ("Not handled interrupt");
		return -1;
	}

	if (priv->suspend)
		pm_system_wakeup();

	return 0;
}

static int bes_mb_send_data(struct mbox_chan *chan, void *data)
{
  struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
  struct bes_mb_con_priv *cp = chan->cp;

  return priv->dcfg->tx(priv, cp, data);
}

static int bes_mb_startup(struct mbox_chan *chan)
{
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	dev_info("%s chan:%p type:%d ", __func__, chan, chan->cp->type);

	pm_runtime_get_sync(priv->dev);

	if (priv->dcfg->open) {
		priv->dcfg->open(chan);
	}

	// dev_info ("%s mb rx_irq: %d txd_irq:%d", __func__, priv->rx_irq,
	// 		priv->txd_irq);
	// dev_info ("%s mb rx_isr: %p txd_isr:%p", __func__, priv->dev->rx_isr,
	// 		priv->dev->txd_isr);

	if (chan->cp->type == BES_MB_TYPE_RX) {
		NVIC_ClearPendingIRQ(priv->rx_irq);
		NVIC_EnableIRQ(priv->rx_irq);
		__DSB();
		dev_info("%s chan:%p %d rxisr:%p", __func__, chan, __LINE__,
				priv->dev->rx_isr);
	}

	// if (chan->cp->type == BES_MB_TYPE_TX) {
	// 	NVIC_ClearPendingIRQ(priv->txd_irq);
	// 	NVIC_EnableIRQ(priv->txd_irq);
	// 	__DSB();
	// 	dev_info("%s chan:%p %d txdisr:%p", __func__, chan, __LINE__,
	// 			priv->dev->txd_isr);
	// }

	return 0;
}

static void bes_mb_shutdown(struct mbox_chan *chan)
{
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val = 0;
	/*
	*hal_cmu_clock_disable();
	*/
	bes_mb_write(priv, val, priv->ctrlr);

	pm_runtime_put_sync(priv->dev);

	mbox_opened = false;
}

static const struct mbox_chan_ops bes_mb_ops = {
	.send_data = bes_mb_send_data,
	.startup = bes_mb_startup,
	.shutdown = bes_mb_shutdown,
};

void *of_device_get_match_data(struct platform_device *pdev);

static const struct bes_mb_dcfg bes2009_mb_cfg = {
#ifdef CONFIG_BEST2009_RPMSG_MBOX
	.tx = bes2009_mb_tx,
	.rx = bes_mb_generic_rx,
	.init = bes_mb_init_generic,
	.clear_irq = bes2009_mb_clear_irq,
	.set_tx_mask = bes2009_mb_set_tx_mask,
	.set_rx_mask = bes2009_mb_set_rx_mask,
	.open = bes2009_mbox_open,

	/*
	* bes mbox is based on intersys irqs controller
	*/

	.TXSR = {0x160},
	.TXDSR = {0x17c},
	.TXCR = {0x164},
	.RXCR = {0x17c},
	.TXMR = {0x160},
	.RXMR = {0x178},
	.INTR = {0x15C},
#endif //End of CONFIG_BEST2009_RPMSG_MBOX
};

static int bes_mb_probe(struct platform_device *pdev)
{
	struct device *dev = &pdev->dev;

	struct bes_mb_priv *priv;
	const struct bes_mb_dcfg *dcfg;
	int ret;

	priv = &pdev->data;
	memset(priv, 0, sizeof(struct bes_mb_priv));

	priv->dev = dev;
	dev->mb = priv;
	//get local controller register
	priv->base = pdev->reg;

	if (IS_ERR(priv->base))
		return PTR_ERR(priv->base);

	priv->rx_irq = pdev->rx_irq;
	if (priv->rx_irq < 0)
		return priv->rx_irq;
	priv->txd_irq = pdev->txd_irq;
	if (priv->txd_irq < 0)
		return priv->txd_irq;
	dev_info("rx_irq:%d,txd_irq:%d", priv->rx_irq, priv->txd_irq);

	dcfg = (const struct bes_mb_dcfg *)of_device_get_match_data(pdev);

	if (!dcfg)
		return -EINVAL;

	if (dcfg == &bes2009_mb_cfg) {
		priv->base_peer = pdev->reg_peer;
		if (IS_ERR(priv->base_peer))
			return PTR_ERR(priv->base_peer);
		dev_info("%s:get the 2009 dcfg", __func__);
		priv->txsr = dcfg->TXSR[0];
		priv->txdsr = dcfg->TXDSR[0];
		priv->txcr = dcfg->TXCR[0];
		priv->rxcr = dcfg->RXCR[0];
		priv->txmr = dcfg->TXMR[0];
		priv->rxmr = dcfg->RXMR[0];
		priv->intr = dcfg->INTR[0];
	} else {		//bes2003
		//get peer controller register
		priv->base_peer = pdev->reg_peer;
		if (IS_ERR(priv->base_peer))
			return PTR_ERR(priv->base_peer);

		dev_info("%s:get the 2003 dcfg", __func__);
		priv->ctrlr = dcfg->CTRLR[0];
		priv->txsr = dcfg->TXSR[0];
		priv->txdsr = dcfg->TXDSR[0];
		priv->txcr = dcfg->TXCR[0];
		priv->rxcr = dcfg->RXCR[0];
		priv->txmr = dcfg->TXMR[0];
		priv->rxmr = dcfg->RXMR[0];
	}

	priv->index = pdev->index;
	priv->dcfg = dcfg;
	priv->dcfg->init(priv);
	priv->mbox.ops = &bes_mb_ops;
	dev_info("%s:base reg address:%p,base_peer address:%p", __func__,
				(void *)priv->base, (void *)priv->base_peer);

	pm_runtime_enable(dev);

	ret = pm_runtime_get_sync(dev);
	if (ret < 0) {
		pm_runtime_put_noidle(dev);
		goto disable_runtime_pm;
	}

	ret = pm_runtime_put_sync(dev);
	if (ret < 0)
		goto disable_runtime_pm;

	dev_info("%s done", __func__);

	return 0;

disable_runtime_pm:
		pm_runtime_disable(dev);
	return ret;
}

static int bes_mbox_add_device(struct platform_device *pdev)
{
  return bes_mb_probe(pdev);
}

POSSIBLY_UNUSED
static int bes_mb_remove(struct platform_device *pdev)
{
  pm_runtime_disable(&pdev->dev);

  return 0;
}

#ifdef CONFIG_BEST2003_RPMSG_MBOX
static const struct bes_mb_dcfg bes2003_mb_cfg = {
  .tx = bes2003_mb_generic_tx,
  .rx = bes_mb_generic_rx,
  .init = bes_mb_init_generic,
  .clear_irq = bes2003_mb_clear_irq,
  .set_tx_mask = bes2003_mb_set_tx_mask,
  .set_rx_mask = bes2003_mb_set_rx_mask,
  .open = bes2003_mb_open,

  /*
   * bes2003 mbox is based on transq controller
   */

  .CTRLR = {0x0,},				// CTRL
  .TXSR = {0x8,},				// INTSET
  .TXDSR = {0x200,},			// DONEINTSET
  .TXCR = {0x10,},				// INTCLR:TX
  .RXCR = {0x200,},				// INTCLR:RX
  .TXMR = {0xc,},				// INTMASK
  .RXMR = {0x4,},				// INTMASK
};

#endif //End of CONFIG_BEST2003_RPMSG_MBOX

#ifdef CONFIG_BEST2009_RPMSG_MBOX

static void bes2009_mb0_rx_isr(void)
{
	struct mbox_chan *chan = bes_mbox_get_chan("mbbth", BES_MB_TYPE_RX);
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	bes_mb_isr(priv->rx_irq, chan);
}

static void bes2009_mb0_txd_isr(void)
{
	struct mbox_chan *chan = bes_mbox_get_chan("mbbth", BES_MB_TYPE_TX);
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	bes_mb_isr(priv->txd_irq, chan);
}

struct platform_device pdev_2009[] = {
	{
		.name = "mbbth",
		.index = 2,
		.rx_irq = CAISDATA2_IRQn,
		.txd_irq = CAISDONE2_IRQn,
		.reg = CMU_BASE,
		.reg_peer = DSP_CMU_BASE,
		.dev.rx_isr = bes2009_mb0_rx_isr,
		.dev.txd_isr = bes2009_mb0_txd_isr,
	},
};

int bes2009_mbox_init(void)
{
	int devices = ARRAY_SIZE(pdev_2009);

	for (int i = 0; i < devices; i++) {
		bes_mbox_add_device(&pdev_2009[i]);
	}
	return 0;
}

void bes2009_mbox_open(struct mbox_chan * p)
{
	struct mbox_chan *chan = p;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	u32 val, ch = 0;

	if (mbox_opened == false) {
		// Stop IRQs by default
		NVIC_DisableIRQ(priv->rx_irq);
		NVIC_DisableIRQ(priv->txd_irq);

		NVIC_SetVector(priv->rx_irq, (uint32_t) priv->dev->rx_isr);
		NVIC_SetPriority(priv->rx_irq, IRQ_PRIORITY_NORMAL);

		// NVIC_SetVector(priv->txd_irq, (uint32_t) priv->dev->txd_isr);
		// NVIC_SetPriority(priv->txd_irq, IRQ_PRIORITY_NORMAL);

		ch = priv->index % 4;

		val = 0x01 << (MCU2SYS_DATA_IND_CLR_OFFSET + ch);
		val |= 0x01 << (SYS2MCU_DATA_DONE_CLR_OFFSET + ch);
		dev_info("%s,address:%p ch %d v %08x", __func__, (void *) (priv->base + priv->txcr), ch, val);
		bes_mb_write(priv, val, priv->txcr);

		priv->dcfg->set_tx_mask(chan);

		// bes2009_mb_ind_msk_set(p);
		// bes2009_mb_done_msk_set(p);

		mbox_opened = true;
	}

	return;
}

#endif //End of CONFIG_BEST2009_RPMSG_MBOX

static const struct of_device_id bes_mb_dt_ids[] = {
#ifdef CONFIG_BEST2009_RPMSG_MBOX
	{.name = "mbbth",.data = &bes2009_mb_cfg},
#endif // End of CONFIG_BEST2009_RPMSG_MBOX
#ifdef CONFIG_BEST2003_RPMSG_MBOX
	{.name = "mb2003_bth2ca",.data = &bes2003_mb_cfg},
#endif // End of CONFIG_BEST2003_RPMSG_MBOX
	{},
};

MODULE_DEVICE_TABLE (of, bes_mb_dt_ids);

POSSIBLY_UNUSED
static int bes_mb_suspend_noirq(struct device *dev)
{
	return 0;
}

POSSIBLY_UNUSED
static int bes_mb_resume_noirq(struct device *dev)
{
	return 0;
}

POSSIBLY_UNUSED
static int bes_mb_runtime_suspend(struct device *dev)
{
	return 0;
}

POSSIBLY_UNUSED
static int bes_mb_runtime_resume(struct device *dev)
{
	int ret = 0;

	return ret;
}


struct mbox_chan *bes_mbox_get_chan(char *name, enum bes_mb_chan_type type);

#ifdef NO_MBOX_FW
void *of_device_get_match_data(struct platform_device *pdev)
{
	const struct of_device_id *device_id;
	int devices = ARRAY_SIZE(bes_mb_dt_ids);
	for (int i = 0; i <= devices; i++) {
		device_id = &bes_mb_dt_ids[i];
		dev_info("%s deviceid[%s]: pdev[%s]", __func__, device_id->name,
				pdev->name);

		if (!strcmp(device_id->name, pdev->name)) {
			return (void *)device_id->data;
		}
	}
	return PTR_ERR(0);
}

int bes_mbox_notify(struct mbox_chan *chan)
{
	return chan->mbox->ops->send_data(chan, 0);
}

int mbox_chan_received_data(struct mbox_chan *chan)
{
	struct bes_mb_con_priv *cp = chan->cp;
	cp->rx_callback(cp->cl, (void *) 0);
	return 0;
}

void bes_mbox_register_callback(struct mbox_chan *chan,
							void (*cb)(void *cl, void *msg), void *cl)
{
	struct bes_mb_con_priv *cp = chan->cp;
	dev_info("%s cp:%p ", __func__, cp);

	cp->rx_callback = cb;
	cp->cl = cl;
}

static void chan_tx_irq_handler(void *cl, void *msg)
{
	struct mbox_chan *chan = (struct mbox_chan *) cl;
	++tx_nums;
	dev_info("%s mbox chan_tx:%p msg:%p", __func__, chan, msg);
}

static void chan_rx_irq_handler(void *cl, void *msg)
{
	struct mbox_chan *chan = (struct mbox_chan *) cl;
	++rx_nums;
	struct bes_mb_con_priv *cp = chan->cp;
	struct bes_mb_priv *priv = to_bes_mb_priv(chan->mbox);
	priv->dcfg->tx(priv, cp, 0);
	dev_info("%s mbox chan_rx:%p msg:%p", __func__, chan, msg);
}

#ifdef CONFIG_BEST2003_RPMSG_MBOX

static void bes2003_mb0_rx_isr()
{
	struct mbox_chan *chan =
		bes_mbox_get_chan("mb2003_bth2ca", BES_MB_TYPE_RX);
	dev_info ("%s irq:%d", __func__, TRANSQM_RMT_IRQn);
	bes_mb_isr(TRANSQM_RMT_IRQn, chan);
}

static void bes2003_mb0_txd_isr()
{
	struct mbox_chan *chan =
		bes_mbox_get_chan("mb2003_bth2ca", BES_MB_TYPE_TX);
	dev_info("%s irq:%d", __func__, TRANSQM_LCL_IRQn);
	bes_mb_isr(TRANSQM_LCL_IRQn, chan);
}

struct platform_device pdev_2003[] = {
	{
		.name = "mb2003_bth2ca",
		.index = 0,
		.rx_irq = TRANSQM_RMT_IRQn,
		.txd_irq = TRANSQM_LCL_IRQn,
		.reg = TRANSQD_BASE,
		.reg_peer = DSP_TRANSQM_BASE,
		.dev.rx_isr = bes2003_mb0_rx_isr,
		.dev.txd_isr = bes2003_mb0_txd_isr,
	},
};

int bes2003_mbox_init(void)
{
	int devices = ARRAY_SIZE (pdev_2003);
	for (int i = 0; i < devices; i++){
		bes_mbox_add_device (&pdev_2003[i]);
	}
	return 0;
}

static void bes_rpmsg_mbox_test(void *argument)
{
	struct mbox_chan *chan_tx;
	struct mbox_chan *chan_rx;

	hal_cmu_clock_enable (HAL_CMU_MOD_P_TRANSQ1);
	hal_cmu_reset_clear (HAL_CMU_MOD_P_TRANSQ1);

	bes2003_mbox_init ();
	chan_tx = bes_mbox_get_chan ("mb2003_bth2ca", BES_MB_TYPE_TX);
	chan_rx = bes_mbox_get_chan ("mb2003_bth2ca", BES_MB_TYPE_RX);
	dev_info ("%s mbox chan_tx:%p chan_rx:%p", __func__, chan_tx, chan_rx);
	bes_mbox_register_callback (chan_tx, chan_tx_irq_handler, chan_tx);
	bes_mbox_register_callback (chan_rx, chan_rx_irq_handler, chan_rx);
	if (chan_tx->mbox->active != TRUE) {
		chan_tx->mbox->ops->startup (chan_tx);
		chan_rx->mbox->ops->startup (chan_rx);
		chan_tx->mbox->active = TRUE;
	}

	osDelay(15000);
	bes_mbox_notify(chan_tx);

	while (1) {
		osDelay (5000);
		bes_mbox_notify (chan_tx);
	}
}
#endif //End of CONFIG_BEST2003_RPMSG_MBOX

#ifdef CONFIG_BEST2009_RPMSG_MBOX
static void bes2009_rpmsg_mbox_test(void *argument)
{
	struct mbox_chan *chan_tx;
	struct mbox_chan *chan_rx;
	dev_info ("begin %s", __func__);
	bes2009_mbox_init ();
	chan_tx = bes_mbox_get_chan("mbbth", BES_MB_TYPE_TX);
	chan_rx = bes_mbox_get_chan("mbbth", BES_MB_TYPE_RX);
	dev_info ("%s mbox chan_tx:%p chan_rx:%p", __func__, chan_tx, chan_rx);
	bes_mbox_register_callback(chan_tx, chan_tx_irq_handler, chan_tx);
	bes_mbox_register_callback(chan_rx, chan_rx_irq_handler, chan_rx);
	if (chan_tx->mbox->active != TRUE) {
		chan_tx->mbox->ops->startup(chan_tx);
		chan_rx->mbox->ops->startup(chan_rx);
		chan_tx->mbox->active = TRUE;
	}
	// while(1);
	/* for example ,here is the mailbox test code */
	dev_info("**************************************");
	dev_info("            begin Rx test            *");
	dev_info("**************************************");
	while(1) {
		if (get_rx_nums() >= 9)
			break;
		osDelay(100);
	}
	osDelay(5000);
	dev_info("**************************************");
	dev_info("            begin tx test            *");
	dev_info("**************************************");
	while(1) {
		if (get_tx_nums() == 10)
			break;
		dev_info("tx test,tx_num=%d,bth------------>", get_tx_nums());
		bes_mbox_notify(chan_tx);
		osDelay(50);
	}
	dev_info("**************************************");
	dev_info("            end mailbox test          *");
	dev_info("**************************************");

}
#endif //End of CONFIG_BEST2009_RPMSG_MBOX

struct mbox_chan * bes_mbox_get_chan(char *name, enum bes_mb_chan_type type)
{
#ifdef CONFIG_BEST2003_RPMSG_MBOX
  int devices = ARRAY_SIZE(pdev_2003);
  for(int i = 0; i < devices; i++)
  {
	  if (!strcmp (pdev_2003[i].name, name))
      {
		  return &pdev_2003[i].dev.mb->mbox_chans[type];
      }
  }
#endif // End of CONFIG_BEST2003_RPMSG_MBOX

#ifdef CONFIG_BEST2009_RPMSG_MBOX
	int devices = ARRAY_SIZE(pdev_2009);
	for (int i = 0; i < devices; i++) {
		if (!strcmp (pdev_2009[i].name, name)) {
			return &pdev_2009[i].dev.mb->mbox_chans[type];
		}
	}
#endif // End of CONFIG_BEST2009_RPMSG_MBOX

  return PTR_ERR(0);
}

int rpmsg_mbox_test(void)
{
	// osThreadId_t thread_tid;
#if CONFIG_BEST2003_RPMSG_MBOX
	bes_rpmsg_mbox_test(NULL);
#endif // End of CONFIG_BEST2003_RPMSG_MBOX

#if CONFIG_BEST2009_RPMSG_MBOX
	bes2009_rpmsg_mbox_test(NULL);
#endif // End of CONFIG_BEST2009_RPMSG_MBOX

  return 0;
}

#endif // End of NO_MBOX_FW

#endif // End of CHIP_HAS_RPMSG_MBOX
