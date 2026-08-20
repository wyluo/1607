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
#include "hal_trace.h"
#include "plat_types.h"
#include "rpmsg_api.h"
#include "bes_platform.h"
#include "cmsis_os2.h"
#include "rpmsg_workqueue.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#define SHUTDOWN_MSG	0xEF56A55A
#define RPMSG_DEV_NUM	2

#define LPRINTF(format, ...) TRACE(0, format, ##__VA_ARGS__)
#define LPERROR(format, ...) TRACE(0, "ERROR: " format, ##__VA_ARGS__)

static void *platform = NULL;
static struct rpmsg_device *prpdev[RPMSG_DEV_NUM] = {NULL};
static uint32_t rpmsg_devmem[4*1024];

// #define RPMSG_DEMO_TEST
/*-----------------------------------------------------------------------------
 *  Application entry point
 *-----------------------------------------------------------------------------
 */
#ifdef RPMSG_DEMO_TEST
static struct rpmsg_endpoint lept[RPMSG_DEV_NUM + 2];

#ifdef RTOS
static osSemaphoreId_t sem_data_rx;
static osSemaphoreId_t sem_ept;
#endif
static int shutdown_req;

struct rpmsg_rcv_msg {
	void *data;
	size_t len;
	struct rpmsg_endpoint *ept;
	struct rpmsg_rcv_msg *next;
};

static struct rpmsg_rcv_msg *rpmsg_list;

static int rpmsg_data_record(struct rpmsg_endpoint *ept, void *data, uint32_t len)
{
	struct rpmsg_rcv_msg *rpmsg_node, *p_msg;

	rpmsg_node = metal_allocate_memory(sizeof(*rpmsg_node));
	if (!rpmsg_node) {
		LPERROR("rpmsg_node allocation failed\r\n");
		return -1;
	}
	rpmsg_hold_rx_buffer(ept, data);
	rpmsg_node->ept = ept;
	rpmsg_node->data = data;
	rpmsg_node->len = len;
	rpmsg_node->next = NULL;

	if (!rpmsg_list)
		rpmsg_list = rpmsg_node;
	else {
		p_msg = rpmsg_list;
		while (p_msg->next)
			p_msg = p_msg->next;
		p_msg->next = rpmsg_node;
	}
	return 0;
}

static void rpmsg_data_sendback(const void *priv)
{
	int ret;
	struct rpmsg_rcv_msg *rpmsg_node;
	char tmp_char[512];

	while (1) {
		LPRINTF("Loop rpmsg msg.\r\n");
#ifdef RTOS
		osSemaphoreAcquire(sem_data_rx, osWaitForever);
#else
		platform_poll(priv);
#endif
		/* we got a shutdown request, exit */
		if (shutdown_req) {
			LPRINTF("rpmsg shut down.\r\n");
			break;
		}
		while (rpmsg_list) {
			snprintf(tmp_char, rpmsg_list->len + 1 , "%s ", (char *)rpmsg_list->data);
			TRACE(0, "get rpmsg %s %d.\r\n", (char *)tmp_char, rpmsg_list->len);
			/* Send data back to master */
			ret = rpmsg_send(rpmsg_list->ept, rpmsg_list->data,
					 rpmsg_list->len);
			if (ret < 0) {
				LPERROR("rpmsg_send failed\r\n");
				break;
			}
			rpmsg_release_rx_buffer(rpmsg_list->ept,
						rpmsg_list->data);
			rpmsg_node = rpmsg_list;
			rpmsg_list = rpmsg_list->next;
			metal_free_memory(rpmsg_node);
		}
	}
	rpmsg_destroy_ept(rpmsg_list->ept);
}
/*-----------------------------------------------------------------------------
 *  RPMSG endpoint callbacks
 *-----------------------------------------------------------------------------
 */
static int rpmsg_endpoint_cb(struct rpmsg_endpoint *ept, void *data, size_t len,
			     uint32_t src, void *priv)
{
	(void)src;
	(void)priv;

	// LPRINTF("rpmsg_node cb successful !\r\n");

	/* On reception of a shutdown we signal the application to terminate */
	if ((*(unsigned int *)data) == SHUTDOWN_MSG) {
		LPRINTF("shutdown message is received.\r\n");
		shutdown_req = 1;
		return RPMSG_SUCCESS;
	}

	rpmsg_data_record(ept, data, len);

	osSemaphoreRelease(sem_data_rx);

	return RPMSG_SUCCESS;
}

static void rpmsg_service_unbind(struct rpmsg_endpoint *ept)
{
	(void)ept;
	LPRINTF("unexpected Remote endpoint destroy\r\n");
	shutdown_req = 1;
}

#ifdef RTOS
osThreadId rpmsg_test_thread_id = NULL;
osThreadDef(rpmsg_data_sendback, osPriorityHigh, 1, (4*1024), "rpmsg_test");
#endif

static int app_test(struct rpmsg_device *rdev, void *priv, uint16_t dev_id)
{
	int ret;
#ifdef RTOS
	sem_ept = osSemaphoreNew(1, 0, NULL);
	sem_data_rx = osSemaphoreNew(1, 0, NULL);
#endif
	/* Initialize RPMSG framework */
	LPRINTF("Try to create rpmsg endpoint.\r\n");

	rpmsg_list = NULL;
	ret = rpmsg_create_ept(&lept[dev_id], rdev, RPMSG_SERVICE_NAME,
			       RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
			       rpmsg_endpoint_cb,
			       rpmsg_service_unbind);
	if (ret) {
		LPERROR("Failed to create endpoint.\r\n");
		return -1;
	}

	ret = rpmsg_create_ept(&lept[dev_id + 1], rdev, "rpmsg-char-demo-channel",
						   24, 1,
						   rpmsg_endpoint_cb,
						   rpmsg_service_unbind);
	if (ret)
	{
		LPERROR("Failed to create endpoint.\r\n");
		return -1;
	}

#ifdef RTOS
	rpmsg_test_thread_id = osThreadCreate(osThread(rpmsg_data_sendback), priv);
	if (rpmsg_test_thread_id == NULL)
	{
		TRACE(0, "%s %d fail to create rpmsg poll task",__func__,__LINE__);
		return -1;
	}
#else
	rpmsg_data_sendback(&lept[dev_id], priv);
	LPRINTF("Successfully created rpmsg endpoint.\r\n");
#endif

	return 0;
}
#endif
/*-----------------------------------------------------------------------------
 *  RPMSG DEVICE
 *-----------------------------------------------------------------------------
 */

/**
 * rpmsg_plat_init                  - Creat remoteproc platform for rpmsg
 *                                    used to
 *
 * @param platform                  - platform for creating
 *
 * @return                          - Function status
 */
int rpmsg_plat_init(void **platform)
{
	int ret;
	/* Initialize platform */
	ret = platform_init(1, 0, platform);

	if (ret) {
		platform_cleanup(*platform);
		LPERROR("Failed to initialize platform.\r\n");
		ret = -1;
	} else {
		ret = 0;
	}
	return ret;
}

/**
 * rpmsg_get_dev                    - Returns rpmsg device instance for rpmsg to
 *                                    use such as to creat endpoints
 *
 * @param rproc_id                  - platform id for reserved
 * @param vdev_id                   - rpmsg device id which has created
 *
 * @return                          - Pointer to rpmsg device instance
 */
struct rpmsg_device * rpmsg_get_dev(int rproc_id, int vdev_id)
{
	(void)rproc_id;

	struct rpmsg_device * rdev = NULL;
	if (NULL == prpdev[vdev_id]) {
		ASSERT(!prpdev[vdev_id], "%s invaild rpmsg device id %d!!!", __func__, vdev_id);
	}
	rdev = prpdev[vdev_id];
	return rdev;
}

/**
 * rpmsg_get_dev                    - Returns rpmsg device instance for rpmsg to
 *                                    use such as to creat endpoints
 *
 * @param rproc_id                  - platform id for reserved
 * @param vdev_id                   - rpmsg device id which has created
 *
 * @return                          - Pointer to rpmsg device instance
 */
struct rpmsg_device * rpmsg_dev_creat(void *platform, unsigned int role,
										uint32_t dev_id, rpmsg_ns_bind_cb ns_bind_cb)
{
	struct rpmsg_device *rpdev;

	rpdev = platform_create_rpmsg_vdev(platform, dev_id, role, NULL, ns_bind_cb);
	if (!rpdev) {
		LPERROR("Failed to create rpmsg virtio device.\r\n");
	}

	return rpdev;
}

/**
 * rpmsg_dev_clean                  - Clean rpmsg device instance or remoteproc
 *                                    platform
 *
 * @param platform                  - remoteproc platform
 * @param rpdev                     - rpmsg device for clean
 * @param flag                      - flag indicate if should to clean platform
 *
 * @return                          - Function status
 */
int rpmsg_dev_clean(void *platform, struct rpmsg_device *rpdev, bool flag)
{
	if (!platform || !rpdev) {
		return -1;
	}

	platform_release_rpmsg_vdev(rpdev, platform);

	if (flag) {
		platform_cleanup(platform);
	}
	return 0;
}

/**
 * rpmsg_dev_slave_creat            - create remoteproc platform and rpmsg device
 *                                    be modified by dev_id
 *
 * @param dev_id                    - rpmsg device id which should to be created
 *
 * @return                          - Function status
 */
int rpmsg_dev_slave_creat(uint32_t dev_id)
{
	if (!platform) {
		rpmsg_devmem_setup(rpmsg_devmem, sizeof(rpmsg_devmem) );

		rpmsg_plat_init(&platform);
	}

	if (RPMSG_DEV_NUM < dev_id) {
		return -1;
	}

	if(platform) {
		prpdev[dev_id] = rpmsg_dev_creat(platform,  VIRTIO_DEV_DEVICE, dev_id, NULL);
	} else {
		return -2;
	}

#ifdef RPMSG_DEMO_TEST
	app_test(prpdev[dev_id], platform, dev_id);
#endif
	return 0;
}
