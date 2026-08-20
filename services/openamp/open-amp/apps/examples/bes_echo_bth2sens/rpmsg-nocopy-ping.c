/*
 * SPDX-License-Identifier: BSD-3-Clause
 *
 * Copyright (c) 2020, Xiaomi Inc. All rights reserved.
 * Copyright (c) 2020, STMicroelectronics
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <openamp/open_amp.h>
#include <metal/alloc.h>
#include "platform_info.h"
#include "rpmsg-echo.h"

#include "cmsis_os.h"
#include <metal/irq.h>
#include <rptun/rptun_openamp.h>
#include "rptun_internel.h"

/* #define LPRINTF(format, ...) printf(format, ##__VA_ARGS__) */
/* #define LPERROR(format, ...) LPRINTF("ERROR: " format, ##__VA_ARGS__) */
#define NO_ATOMIC 0xEC70

#define LPRINTF(format, ...) TRACE(0, "bth-sens " format, ##__VA_ARGS__)
#define LPERROR(format, ...) LPRINTF("ERROR: " format, ##__VA_ARGS__)

struct _payload {
	unsigned long num;
	unsigned long size;
	unsigned char data[];
};

struct rpmsg_rcv_msg {
	struct _payload *payload;
	size_t len;
	struct rpmsg_endpoint *ept;
};

struct ping_dev {
	char name[RPMSG_NAME_SIZE];
};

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
	struct _payload      payload;
};
#endif

static int err_cnt;
static struct rpmsg_rcv_msg rcv_msg;

#define PAYLOAD_MIN_SIZE	1

/* Globals */
static struct rpmsg_endpoint lept;
static int rnum;
static int err_cnt;
static int ept_deleted;

static int rpmsg_check_rcv_msg(struct rpmsg_rcv_msg *rcv_msg, uint32_t exp_num)
{
	int i, ret = RPMSG_SUCCESS;
	struct _payload *r_payload = rcv_msg->payload;

	if (r_payload->num != exp_num) {
		LPERROR("Invalid message number received %ld, expected %d\r\n",
			r_payload->num, exp_num);
		ret = RPMSG_ERR_PARAM;
		goto out;
	}

	if (r_payload->size == 0) {
		LPERROR(" Invalid size of package is received.\r\n");
		ret = RPMSG_ERR_PARAM;
		goto out;
	}

	/* Validate data buffer integrity. */
	for (i = 0; i < (int)r_payload->size; i++) {
		if (r_payload->data[i] != 0xA5) {
			LPRINTF("Data corruption at index %d\r\n", i);
			ret = RPMSG_ERR_PARAM;
			goto out;
		}
	}
out:
	rpmsg_release_rx_buffer(rcv_msg->ept, r_payload);

	return ret;
}

static atomic_int ipi_nokick;

#ifdef NO_ATOMIC
static int rpmsgecho_default_handler(struct rpmsg_endpoint *ept,
				     void *data, size_t len,
				     uint32_t src, void *priv)
{
	struct rpmsg_echo_header *header = data;
	struct rpmsg_echo_cookie *cookie =
		(struct rpmsg_echo_cookie *)(uintptr_t)header->cookie;

	if (header->result == 0 && header->command == NO_ATOMIC) {
		rpmsg_post(ept, &cookie->sem);
		// LPRINTF("Post command %08x\r\n", header->command);
	} else {
		LPRINTF("Invalid command %d\r\n", header->command);
	}
	return 0;
}
#endif

static int rpmsg_endpoint_cb(struct rpmsg_endpoint *ept, void *data, size_t len,
				 uint32_t src, void *priv)
{
	(void)src;
	(void)priv;

	rpmsg_hold_rx_buffer(ept, data);
	rcv_msg.ept = ept;
#ifdef NO_ATOMIC
	struct rpmsg_echo_header *header = data;
	rcv_msg.payload = (struct _payload *)&header->payload;
#else
	rcv_msg.payload = (struct _payload *)data;
#endif

	rcv_msg.len = len;

	LPRINTF(" received payload number %lu of size %lu \r\n",
		rcv_msg.payload->num, (unsigned long)len);

	rnum = rcv_msg.payload->num + 1;
#ifndef NO_ATOMIC
	atomic_flag_clear(&ipi_nokick);
#else
	rpmsgecho_default_handler(ept, data, len, src, priv);
#endif
	return RPMSG_SUCCESS;
}

static void rpmsg_service_unbind(struct rpmsg_endpoint *ept)
{
	(void)ept;
	rpmsg_destroy_ept(&lept);
	LPRINTF("echo test: service is destroyed\r\n");
	ept_deleted = 1;
}

#ifndef NO_ATOMIC
static void poll_ept_evt(void *priv)
{
	/* struct remoteproc *rproc = priv; */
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
#endif

static int app(void *priv)
{
	int ret;
	int i, num_payloads;
	uint32_t size, max_size;
	int expect_rnum = 0;
	struct rpmsg_device *rdev;

	while (!is_rpmsg_ept_ready(&lept))
		hal_sys_timer_delay(MS_TO_TICKS(10));

	rdev = lept.rdev;
	LPRINTF(" 1 - Send data to remote core, retrieve the echo");
	LPRINTF(" and validate its integrity ..\r\n");

	max_size = rpmsg_virtio_get_buffer_size(rdev);
	if ((int32_t) max_size < 0) {
		LPERROR("No available buffer size.\r\n");
		return -1;
	}
#ifdef NO_ATOMIC
	struct rpmsg_echo_cookie cookie;
	memset(&cookie, 0, sizeof(cookie));
	cookie.sem = osSemaphoreNew(1, 0, NULL);

	if (cookie.sem == NULL) {
		LPERROR("Failed init cookie...\r\n");
	}

	max_size -= sizeof(struct rpmsg_echo_header);
	num_payloads = max_size - PAYLOAD_MIN_SIZE + 1;
#else
	max_size -= sizeof(struct _payload);
	num_payloads = max_size - PAYLOAD_MIN_SIZE + 1;

	LPRINTF("RPMSG endpoint is binded with remote.\r\n");
#endif

	for (i = 0, size = PAYLOAD_MIN_SIZE; i < num_payloads; i++, size++) {
#ifndef NO_ATOMIC
		struct _payload *i_payload;

		i_payload = rpmsg_get_tx_payload_buffer(&lept, &max_size, 1);
		if (!i_payload) {
			LPERROR("Failed to get payload...\r\n");
			break;
		}

		i_payload->num = i;
		i_payload->size = size;

		/* Mark the data buffer. */
		memset(&i_payload->data[0], 0xA5, size);

		metal_sleep_usec(100 * 1000);
		ret = rpmsg_send_nocopy(&lept, i_payload,
					(2 * sizeof(unsigned long)) + size);

		if (ret < 0) {
			LPERROR("Failed to send data...\r\n");
			break;
		}
		LPRINTF("echo test: sent : %lu\r\n",
			(unsigned long)(2 * sizeof(unsigned long)) + size);

		expect_rnum++;
		do {
			/* platform_poll(priv); */
			poll_ept_evt(priv);
		} while ((rnum < expect_rnum) && !ept_deleted);

		if (ept_deleted)
			break;
		if (rpmsg_check_rcv_msg(&rcv_msg, expect_rnum - 1))
			err_cnt++;
#else
		struct rpmsg_echo_header *msg;

		msg = rpmsg_get_tx_payload_buffer(&lept, &max_size, 1);
		if (msg == NULL) {
			ret = -ENOMEM;
		}

		msg->command = NO_ATOMIC;
		msg->result  = -1;
		msg->cookie  = (uintptr_t)&cookie;

		msg->payload.num = i;
		msg->payload.size = size;
		// LPRINTF("RPMSG send %d / %d = %p %d.\r\n", i, size, &msg->payload, max_size);
		/* Mark the data buffer. */
		memset(&msg->payload.data[0], 0xA5, size);

		ret = rpmsg_send_nocopy(&lept, msg, sizeof(struct rpmsg_echo_header) + size);

		if (ret < 0) {
			LPERROR("Failed to send data...\r\n");
		}

		ret = rpmsg_wait(&lept, &cookie.sem);
		if (ret >= 0) {
			ret = cookie.result;
		}
		LPRINTF("echo test: sent : %d\r\n", sizeof(struct rpmsg_echo_header) + size);

		expect_rnum++;

		if (ept_deleted)
			break;
		if (rpmsg_check_rcv_msg(&rcv_msg, expect_rnum - 1))
			err_cnt++;
#endif
	}

	LPRINTF("**********************************\r\n");
	LPRINTF(" Test Results: Error count = %d \r\n", err_cnt);
	LPRINTF("**********************************\r\n");
#ifdef NO_ATOMIC
	osSemaphoreDelete(cookie.sem);
#endif
	/* Destroy the RPMsg endpoint */
	rpmsg_destroy_ept(&lept);
	LPRINTF("Quitting application .. Echo test end\r\n");

	return 0;
}

static bool rpmsg_ping_device_ns_match(struct rpmsg_device *rdev,
				       void *priv,
				       const char *name, uint32_t dest)
{
	struct ping_dev *dev = priv;

	LPRINTF("ns match %s dev name %s dest %d", name, dev->name, dest);
	return !strcmp(name, dev->name);
}

static void rpmsg_ping_device_ns_bind(struct rpmsg_device *rdev,
				      void *priv,
				      const char *name, uint32_t dest)
{
	int ret;
	LPRINTF("ns bind %s %d", name, dest);
	/* Create RPMsg endpoint */
	ret = rpmsg_create_ept(&lept, rdev, RPMSG_SERVICE_NAME,
			RPMSG_ADDR_ANY, RPMSG_ADDR_ANY,
			rpmsg_endpoint_cb, rpmsg_service_unbind);

	if (ret) {
		LPERROR("Failed to create RPMsg endpoint.\r\n");
		return;
	}
}

/* int rpmsg_demo_start_master(int argc, char *argv[]) */
    /* __attribute__((alias("rpmsg_nocopy_ping_main"))); */

int rpmsg_echo_bth2sens_master(int argc, char *argv[])
{
	static struct ping_dev ping_dev;

	atomic_init(&ipi_nokick, 1);

	strncpy(&ping_dev.name[0], RPMSG_SERVICE_NAME, sizeof(ping_dev.name));
	LPRINTF("Starting application... %s", __func__);

	rpmsg_register_callback(&ping_dev,
				NULL,
				NULL,
				rpmsg_ping_device_ns_match,
				rpmsg_ping_device_ns_bind);

	app(&ping_dev);

	LPRINTF("Stopping application %s ...\r\n", __func__);

	return 0;
}
