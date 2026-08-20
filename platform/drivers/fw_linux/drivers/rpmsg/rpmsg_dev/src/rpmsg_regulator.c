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

#include <stdio.h>
#include <openamp/open_amp.h>
#include <metal/alloc.h>
#include "rpmsg_api.h"
#include "regulator.h"
#include "bes_platform.h"
#include "hal_trace.h"
#include "rpmsg_workqueue.h"

#define dev_info(...)  TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_reginfo(...)  TR_INFO( TR_MOD(NONE), __VA_ARGS__)
#define dev_rep(...)  TR_INFO( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_warn(...)   TR_WARN( TR_MOD(NONE), "//" __VA_ARGS__)
#define dev_err(...)   TR_ERROR( TR_MOD(NONE), "//" __VA_ARGS__)
#define REGULATOR_STACK_SIZE ROUND_UP(2048,8)

static struct rpmsg_endpoint ept;

enum besrpmsg_cmd {
	BES_ENABLE,
	BES_DISABLE,
	BES_IS_ENABLED,
	BES_SET_VOL,
	BES_GET_VOL,
	BES_GET_REG,
	BES_SET_REG,
};

enum bes_resp {
	BES_SUCCESS,
	BES_FAILED,
	BES_UNSURPPORT,
};

enum bes_status {
	BES_DISABLED,
	BES_ENABLED,
};

/* bes_regulator_rpmsg
 *
*/
struct bes_rpmsg_head {
	u32 type;
	u32 cmd;
};

struct bes_regulator_rpmsg {
	/* common head */
	struct bes_rpmsg_head header;
	/* pmic structure */
	union {
		u8 regulator;
		u8 reg;
	};
	u8 response;
	u8 status;
	union {
		u32 voltage;	/* uV */
		u32 val;
	};
} __attribute__((packed));

extern void pmu_module_set_volt(unsigned char module, unsigned short sleep_v,
				unsigned short normal_v);

/* @rpmsg_endpoint_cb_
 *  regualtor event handler
 */
static int rpmsg_endpoint_cb_(struct rpmsg_endpoint *ept, void *data,
			      size_t len, uint32_t src, void *priv)
{
	int ret = BES_UNSURPPORT;
	struct bes_regulator_rpmsg *msg = (struct bes_regulator_rpmsg *)data;
	struct regulator_rpmsg_device *rdev =
	    (struct regulator_rpmsg_device *)ept->priv;
	uint32_t val;
	dev_info("%s get from%d: cmd:%d, reg:%d\n", __func__, src,
		 msg->header.cmd, msg->regulator);

	rdev->dev.desc.id = msg->regulator;
	switch (msg->header.cmd) {
	case BES_ENABLE:
		ret = rdev->ops->enable(&rdev->dev);
		if (!ret)
			msg->response = BES_SUCCESS;
		break;
	case BES_DISABLE:
		ret = rdev->ops->disable(&rdev->dev);
		if (!ret)
			msg->response = BES_SUCCESS;
		break;
	case BES_IS_ENABLED:
		msg->status = rdev->ops->is_enabled(&rdev->dev);
		msg->response = BES_SUCCESS;
		break;
	case BES_SET_VOL:
		ret = rdev->ops->set_voltage(&rdev->dev, msg->voltage, 0, NULL);
		if (!ret)
			msg->response = BES_SUCCESS;
		break;
	case BES_GET_VOL:
		msg->voltage = rdev->ops->get_voltage(&rdev->dev);
		msg->response = BES_SUCCESS;
		break;
	case BES_GET_REG:
		rdev->ops->get_reg(&rdev->dev, &val);
		msg->val = val;
		msg->response = BES_SUCCESS;
		break;
	case BES_SET_REG:
		ret = rdev->ops->set_reg(&rdev->dev, msg->val);
		if (!ret)
			msg->response = BES_SUCCESS;
		break;
	default:
		dev_err("%s invalid regulator command:%x", __func__,
			msg->header.cmd);
	}

	rpmsg_send(ept, msg, len);

	return 0;
}

struct regulator_event {
	struct rpmsg_endpoint *ept;
	void *data;
	size_t len;
	uint32_t src;
	void *priv;
};

static struct rpmsg_work_queue *work;

static void event_poll_handler(void *rproc)
{
	dev_info("%s", __func__);
	struct regulator_event *event;
	work = create_work_queue(3, sizeof(struct regulator_event));

	while (work->wait_event(work)) {
		event = (struct regulator_event *)work->peek_event(work);
		if (event) {
			rpmsg_endpoint_cb_(event->ept, event->data,
					   event->len, event->src, event->priv);
			work->dequeue(work);

		}
	}
}

//#define ROUND_UP(x, align)  (((uint32_t)(x) + (align - 1)) & ~(align - 1))

static uint64_t os_thread_def_stack_reg_thread[REGULATOR_STACK_SIZE  /
					       sizeof(uint64_t)];

static const osThreadAttr_t ThreadAttr = {
	.name = "rpmsg_regulator_task",
	.attr_bits = osThreadDetached,
	.cb_mem = NULL,
	.cb_size = 0U,
	.stack_mem = os_thread_def_stack_reg_thread,
	.stack_size = REGULATOR_STACK_SIZE ,
	.priority = osPriorityHigh,
	.tz_module = 1U,	// indicate calls to secure mode
	.reserved = 0U,
};

int regulator_poll_start(void *platform)
{
	osThreadId_t thread_tid;
	thread_tid = osThreadNew(event_poll_handler, NULL, &ThreadAttr);

	if (thread_tid == NULL) {
		dev_err("Failed to Create rproc poll thread\n");
		return -1;
	}
	return 0;
}

/* @rpmsg_endpoint_cb
 * called by rpmsg core to handle remote event
*/
static int rpmsg_endpoint_cb(struct rpmsg_endpoint *ept, void *data, size_t len,
			     uint32_t src, void *priv)
{
	struct regulator_event event;
	event.ept = ept;
	event.data = data;
	event.len = len;
	event.src = src;
	event.priv = priv;
	work->enqueue(work, &event);
	work->event_notify(work);
	return 0;
}

static void rpmsg_service_unbind(struct rpmsg_endpoint *ept)
{
	(void)ept;
	dev_info("unexpected Remote endpoint destroy\r\n");
	//shutdown_req = 1;
}

/*-----------------------------------------------------------------------------
 *  Application
 *-----------------------------------------------------------------------------
 */
int rpmsg_regulator_probe(struct regulator_rpmsg_device *dev)
{
	int ret;

	/* Initialize RPMSG framework */
	dev_info("Try to create regulator rpmsg endpoint.\r\n");
	ret = regulator_poll_start(dev);
	if (ret) {
		dev_err("Failed to create regulator event poll task.\r\n");
		return -1;
	}
	ret = rpmsg_create_ept(&ept, dev->rdev, RPMSG_REGULATOR_SERVICE_NAME,
			       RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
			       rpmsg_endpoint_cb, rpmsg_service_unbind);
	if (ret) {
		dev_err("Failed to create endpoint.\r\n");
		return -1;
	}
	ept.priv = dev;
	return 0;
}

/*-----------------------------------------------------------------------------
 *  Application entry point
 *-----------------------------------------------------------------------------
 */

void rpmsg_regulator_driver_init(void)
{
	struct regulator_rpmsg_device *dev = get_regulator_rpmsg_device();
	rpmsg_regulator_probe(dev);
}
