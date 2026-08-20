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
#ifndef __RPMSG_MBOX_H__
#define __RPMSG_MBOX_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "stdbool.h"

#define BES_MB_CHAN_NAME_SIZE 20

	enum bes_mb_chan_type {
		BES_MB_TYPE_TX,	/* Tx */
		BES_MB_TYPE_RX,	/* Rx */
	};

	struct mbox_controller {
		char name[BES_MB_CHAN_NAME_SIZE];
		const struct mbox_chan_ops *ops;
		int num_chans;
		bool active;
	};

	struct mbox_chan;

	struct bes_mb_con_priv {
		unsigned int idx;
		char irq_desc[BES_MB_CHAN_NAME_SIZE];
		enum bes_mb_chan_type type;
		struct mbox_chan *chan;

		void (*rx_callback)(void *cl, void *mssg);
		void *cl;
	};

	struct mbox_chan {
		char name[BES_MB_CHAN_NAME_SIZE];
		struct bes_mb_con_priv *cp;
		struct mbox_controller *mbox;
	};

	struct mbox_chan_ops {
		int (*send_data)(struct mbox_chan * chan, void *data);
		int (*flush)(struct mbox_chan * chan, unsigned long timeout);
		int (*startup)(struct mbox_chan * chan);
		void (*shutdown)(struct mbox_chan * chan);
		int (*last_tx_done)(struct mbox_chan * chan);
		int (*peek_data)(struct mbox_chan * chan);
	};

/**
 * bes2003_mbox_init - mbox initialize
 *
 * Returns: ok/fail
 */
	int bes2003_mbox_init(void);

/**
 * bes2009_mbox_init - mbox initialize
 *
 * Returns: ok/fail
 */
	int bes2009_mbox_init(void);

/**
 * bes_mbox_get_chan - get mbox channel
 * @name  : mbox name
 * @type      : BES_MB_TYPE_TX/BES_MB_TYPE_RX
 *
 * Returns:   pointer of mbox channel object
 *
 */
	struct mbox_chan *bes_mbox_get_chan(char *name,
					    enum bes_mb_chan_type type);

/**
 * bes_mbox_notify - send notify signal to peer
 * @chan  : mbox channel
 * Returns: ok/fail
 */
	int bes_mbox_notify(struct mbox_chan *chan);

/**
 * bes_mbox_register_callback - register cb to channel
 * @chan  : mbox channel
 * @cb      : cb called by channel's irq handler
 * @cl      : caller's private data
 */
	void bes_mbox_register_callback(struct mbox_chan *chan,
					void (*cb)(void *cl, void *msg),
					void *cl);

/**
 * rpmsg_mbox_test - start a rpmsg mbox test task
 * Returns: ok/fail
 */
	int rpmsg_mbox_test(void);

#ifdef __cplusplus
}
#endif
#endif
