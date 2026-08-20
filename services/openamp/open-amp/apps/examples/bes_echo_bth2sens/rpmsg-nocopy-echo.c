/*
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Copyright (c) 2020, STMicroelectronics
 */

/*
 * This is a sample demonstration application that showcases usage of rpmsg
 * This application is meant to run on the remote CPU running baremetal code.
 * This application echoes back data that was sent to it by the host core.
 */

#include <stdio.h>
#include "cmsis_os.h"
#include <openamp/open_amp.h>
#include <metal/alloc.h>
#include "platform_info.h"
#include "rpmsg-echo.h"

#include <metal/irq.h>
#include "rptun/rptun_openamp.h"

#define SHUTDOWN_MSG	0xEF56A55A
#define NO_ATOMIC		0xec70

#define LPRINTF(format, ...) TRACE(0, "sens-bth " format, ##__VA_ARGS__)
#define LPERROR(format, ...) LPRINTF("ERROR: " format, ##__VA_ARGS__)

static struct rpmsg_endpoint lept;
static int shutdown_req;

struct rpmsg_rcv_msg {
	void *data;
	size_t len;
	struct rpmsg_endpoint *ept;
	struct rpmsg_rcv_msg *next;
};

static struct rpmsg_rcv_msg *rpmsg_list;

#ifdef NO_ATOMIC
struct rpmsg_echo_cookie
{
	osSemaphoreId_t     sem;     /* Semaphore used fo rpmsg */
	int                 result;  /* The return value of the remote call */
};

struct rpmsg_echo_header
{
	uint32_t             command;
	int32_t              result;
	uint32_t             cookie;
};

static int rpmsgecho_default_handler(struct rpmsg_endpoint *ept,
				     void *data, size_t len,
				     uint32_t src, void *priv)
{
	struct rpmsg_echo_header *header = data;
	uint32_t command = header->command;
	/* cookie != 0 indicate the data has been sent complete, so send back
	* the total written bytes.
	*/
	if (header->cookie != 0) {
		header->result = 0;
	}
	if (command != NO_ATOMIC) {
		LPERROR("rpmsg_node command error\r\n");
	}
	return 0;
}
#endif

/*-----------------------------------------------------------------------------
 *  RPMSG endpoint callbacks
 *-----------------------------------------------------------------------------
 */
static atomic_int ipi_nokick;
static uint32_t ep_handled;

static int rpmsg_endpoint_cb(struct rpmsg_endpoint *ept, void *data, size_t len,
			     uint32_t src, void *priv)
{
	(void)src;
	(void)priv;
	struct rpmsg_rcv_msg *rpmsg_node, *p_msg;

	/* On reception of a shutdown we signal the application to terminate */
	if ((*(unsigned int *)data) == SHUTDOWN_MSG) {
		LPRINTF("shutdown message is received.\r\n");
		shutdown_req = 1;
		return RPMSG_SUCCESS;
	}

#ifdef NO_ATOMIC
	rpmsgecho_default_handler(ept, data, len, src, priv);
#endif

	ep_handled++;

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

	atomic_flag_clear(&ipi_nokick);

	return RPMSG_SUCCESS;
}

static void rpmsg_service_unbind(struct rpmsg_endpoint *ept)
{
	(void)ept;
	LPRINTF("unexpected Remote endpoint destroy\r\n");
	shutdown_req = 1;
	atomic_flag_clear(&ipi_nokick);
}

static void poll_ept_evt(void *priv)
{
	unsigned int flags;

	while (1) {
		flags = metal_irq_save_disable();
		if (!(atomic_flag_test_and_set(&ipi_nokick))) {
			metal_irq_restore_enable(flags);
			return;
		}
		asm volatile ("wfi");
		metal_irq_restore_enable(flags);
	}

}

/*-----------------------------------------------------------------------------
 *  Application
 *-----------------------------------------------------------------------------
 */
static int app(void *priv)
{
	int ret;
	struct rpmsg_rcv_msg *rpmsg_node;
	/* struct rpmsg_device *rdev; */

	/* Initialize RPMSG framework */
	LPRINTF("Waiting for rpmsg endpoint ready...\r\n");

	while (!is_rpmsg_ept_ready(&lept))
		hal_sys_timer_delay(MS_TO_TICKS(10));

	LPRINTF("Successfully binding rpmsg endpoint.\r\n");

	while (1) {
		poll_ept_evt(priv);

		/* we got a shutdown request, exit */
		if (shutdown_req) {
			break;
		}

		uint32_t flags = metal_irq_save_disable();
		while (rpmsg_list) {
			/* Send data back to host */
			ret = rpmsg_send(rpmsg_list->ept, rpmsg_list->data,
					 rpmsg_list->len);
			if (ret < 0) {
				LPERROR("rpmsg_send failed\r\n");
				return ret;
			}
			rpmsg_release_rx_buffer(rpmsg_list->ept,
						rpmsg_list->data);

			rpmsg_node = rpmsg_list;
			rpmsg_list = rpmsg_list->next;

			metal_free_memory(rpmsg_node);
		}
		metal_irq_restore_enable(flags);
	}
	rpmsg_destroy_ept(&lept);

	return 0;
}

struct echo_dev {
	char name[RPMSG_NAME_SIZE];
};

static void rpmsg_echo_device_created(struct rpmsg_device *rdev, void *priv)
{
	int ret;
	LPRINTF("%s annouce the serice", __func__);
	ret = rpmsg_create_ept(&lept, rdev, RPMSG_SERVICE_NAME,
			       RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
			       rpmsg_endpoint_cb, rpmsg_service_unbind);
	if (ret) {
		LPERROR("Failed to create endpoint.\r\n");
		return;
	}
	//remoteproc
	lept.priv = priv;
	return;
}

static void rpmsg_echo_device_destroy(struct rpmsg_device *rdev, void *priv)
{
	LPRINTF("%s", __func__);
}

static bool rpmsg_echo_device_ns_match(struct rpmsg_device *rdev,
				       void *priv,
				       const char *name, uint32_t dest)
{
	struct echo_dev *dev = priv;

	LPRINTF("echo ns match %s dev name %s dest %d", name, dev->name, dest);
	return !strcmp(name, dev->name);
}

static void rpmsg_echo_device_ns_bind(struct rpmsg_device *rdev,
				      void *priv,
				      const char *name, uint32_t dest)
{
	LPRINTF("echo ns bind %s %d", name, dest);
}

/*-----------------------------------------------------------------------------
 *  Application entry point
 *-----------------------------------------------------------------------------
 */

int rpmsg_echo_bth2sens_slave(int argc, char *argv[])
{
	static struct echo_dev echo_dev;

	atomic_init(&ipi_nokick, 1);
	rpmsg_list = NULL;

	strncpy(&echo_dev.name[0], RPMSG_SERVICE_NAME, sizeof(echo_dev.name));

	LPRINTF("Starting application...\r\n");

	rpmsg_register_callback(&echo_dev,
				rpmsg_echo_device_created,
				rpmsg_echo_device_destroy,
				rpmsg_echo_device_ns_match,
				rpmsg_echo_device_ns_bind);
	app(&echo_dev);

	LPRINTF("Stopping application...\r\n");

	return 0;
}
