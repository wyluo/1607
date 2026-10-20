/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#include <stdlib.h>
#include <stdint.h>
#include <stdbool.h>
#include <unistd.h>
#include <string.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <netdb.h>
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_timer.h"

/* icmp related */
#define PBUF_IP4_HLEN 20 //IPv4
#define PING_ID 0xAFAF
#define ICMP_HEAD_SIZE (sizeof(struct icmp_echo_hdr))
#define HEAD_SIZE (ICMP_HEAD_SIZE + PBUF_IP4_HLEN)
#define ICMP_ER 0	/* echo reply */
#define ICMP_DUR 3	/* destination unreachable */
#define ICMP_SQ 4	/* source quench */
#define ICMP_RD 5	/* redirect */
#define ICMP_ECHO 8 /* echo */

struct icmp_echo_hdr
{
	uint8_t type;
	uint8_t code;
	uint16_t chksum;
	uint16_t id;
	uint16_t seqno;
} __attribute__((packed));

/* private */
#define BUFSIZE 1500
struct ping_ctx
{
	uint32_t interval, total_count, reply_count, echo_level, over_count;
	uint16_t data_size, seqno, last_seqno;
	uint32_t time, max_time, min_time, avg_time, total_time;
	struct sockaddr_in addr;
	struct sockaddr_in src_addr;
	osTimerId_t timerId;
	osThreadId_t threadId;
	int sockfd;
	char txbuf[BUFSIZE];
	char rxbuf[BUFSIZE];
	volatile bool processing;
};

#define PING_PRINT(fmt, ...)            \
	do                                  \
	{                                   \
		if ((ctx != NULL) && (ctx->echo_level >= 1))       \
		{                               \
			printf(fmt, ##__VA_ARGS__); \
		}                               \
	} while (0)

static uint16_t lwip_standard_chksum(const void *dataptr, int len)
{
#define FOLD_U32T(u) ((uint32_t)(((u) >> 16) + ((u)&0x0000ffffUL)))
#define SWAP_BYTES_IN_WORD(w) (((w)&0xff) << 8) | (((w)&0xff00) >> 8)
	const uint8_t *pb = (const uint8_t *)dataptr;
	const uint16_t *ps;
	uint16_t t = 0;
	uint32_t sum = 0;
	int odd = ((unsigned int)pb & 1);

	/* Get aligned to u16_t */
	if (odd && len > 0)
	{
		((uint8_t *)&t)[1] = *pb++;
		len--;
	}

	/* Add the bulk of the data */
	ps = (const uint16_t *)(const void *)pb;
	while (len > 1)
	{
		sum += *ps++;
		len -= 2;
	}

	/* Consume left-over byte, if any */
	if (len > 0)
	{
		((uint8_t *)&t)[0] = *(const uint8_t *)ps;
	}

	/* Add end bytes */
	sum += t;

	/* Fold 32-bit sum to 16 bits
     calling this twice is probably faster than if statements... */
	sum = FOLD_U32T(sum);
	sum = FOLD_U32T(sum);

	/* Swap if alignment was odd */
	if (odd)
	{
		sum = SWAP_BYTES_IN_WORD(sum);
	}

	return (uint16_t)sum;
}

static uint16_t inet_chksum(const void *dataptr, uint16_t len)
{
	return (uint16_t) ~(unsigned int)lwip_standard_chksum(dataptr, len);
}

static void ping_prepare_echo(struct icmp_echo_hdr *iecho, uint16_t len, uint16_t seqno, uint16_t id)
{
	uint16_t i, data_len;
	uint8_t *payload = NULL;
	iecho->type = ICMP_ECHO;
	iecho->code = 0;
	iecho->chksum = 0;
	iecho->id = id;
	iecho->seqno = htons(seqno);

	data_len = len - sizeof(struct icmp_echo_hdr);
	payload = (uint8_t *)(iecho + 1);
	for (i = 0; i < data_len; i++)
		payload[i] = (uint8_t)i;

	iecho->chksum = inet_chksum(iecho, len);
}

static void ping_send(struct ping_ctx *ctx)
{
	ASSERT(ctx, "%s: ctx must not be null", __func__);
	struct icmp_echo_hdr *iecho;
	size_t ping_size = sizeof(struct icmp_echo_hdr) + ctx->data_size;

	memset(ctx->txbuf, 0, BUFSIZE);
	iecho = (struct icmp_echo_hdr *)ctx->txbuf;
	ping_prepare_echo(iecho, (uint16_t)ping_size, ++ctx->seqno, (uint16_t)(uint32_t)(ctx->threadId));
	sendto(ctx->sockfd, ctx->txbuf, ping_size, 0, (struct sockaddr *)&ctx->addr, sizeof(struct sockaddr_in));

	ctx->time = GET_CURRENT_MS();
	PING_PRINT("ping:send %d bytes icmp_seq=%d %s\r\n",
			   ctx->data_size, ctx->seqno, inet_ntoa(ctx->addr.sin_addr));
}

static void ping_timeout(void *arg)
{
	struct ping_ctx *ctx = (struct ping_ctx *)arg;
	ASSERT(ctx, "%s: ctx must not be null", __func__);
	if (ctx->over_count + ctx->seqno < ctx->total_count)
	{
		ping_send(ctx); // seqno will inc
	}
	else if (ctx->over_count + ctx->seqno == ctx->total_count)
	{
		ctx->over_count += ctx->seqno;
		PING_PRINT("ping finish: send:%u, recv:%u, lose:%u, max ping:%u(ms), min pin:%u(ms), avg pin: %d(us)\r\n",
			   ctx->over_count, ctx->reply_count, ctx->over_count - ctx->reply_count,
			   ctx->max_time, ctx->min_time, ((ctx->total_time *1000) / ctx->over_count));
		osTimerDelete(ctx->timerId);
		ctx->timerId = NULL;
		ctx->seqno = 0;
		ctx->over_count = 0;
		ctx->max_time = 0;
		ctx->min_time = 0;
		ctx->avg_time = 0;
		ctx->total_time = 0;
		ctx->processing = false;
		ctx->last_seqno = 0;
	}
}

static void ping_recv(struct ping_ctx *ctx)
{
	uint32_t ping_time = 0;
	ASSERT(ctx, "%s: ctx must not be null", __func__);
	memset(ctx->rxbuf, 0, BUFSIZE);
	int n = recvfrom(ctx->sockfd, ctx->rxbuf, BUFSIZE, 0, NULL, NULL);
	if (n >= (PBUF_IP4_HLEN + sizeof(struct icmp_echo_hdr)))
	{
		struct icmp_echo_hdr *iecho = (struct icmp_echo_hdr *)(&ctx->rxbuf[PBUF_IP4_HLEN]);
		if ((iecho->type == ICMP_ER) && (iecho->id == (uint16_t)(uint32_t)(ctx->threadId)))
		{
			ctx->reply_count++;
			if (iecho->seqno == htons(ctx->seqno))
			{
				ping_time = (uint32_t)(GET_CURRENT_MS() - ctx->time);
				if (ctx->max_time < ping_time) {
					ctx->max_time = ping_time;
				} else if (ctx->min_time > ping_time) {
					ctx->min_time = ping_time;
				}
				ctx->total_time += ping_time;

				PING_PRINT("%d bytes from %s: icmp_seq=%d time=%u ms\r\n",
					   n - HEAD_SIZE, inet_ntoa(ctx->addr.sin_addr),
					   ctx->seqno, ping_time);
				if (ctx->seqno == 65535) {
					ctx->over_count += 65535;
					ctx->seqno = 0;
					PING_PRINT("the icmp packet seq overflow %d times\r\n",
						   ctx->over_count / 65535);
				}
				if (ctx->seqno == ctx->last_seqno) {
					PING_PRINT("duplicate icmp reply, icmp_seq=%d\r\n",
						   ctx->seqno);
					ctx->reply_count--;
				}
				ctx->last_seqno = ctx->seqno;
			}
			else
			{
				PING_PRINT("unordered icmp reply. %d bytes from %s: icmp_seq=%d\r\n",
					   n - HEAD_SIZE, inet_ntoa(ctx->addr.sin_addr),
					   ntohs(iecho->seqno));
				if (ntohs(iecho->seqno) > ctx->seqno) {
					PING_PRINT("unexpected icmp reply, current icmp_seq=%d, received icmp_seq=%d\r\n",
						   ctx->seqno, ntohs(iecho->seqno));
					ctx->reply_count--;
				}
			}
		}
	}
}

void ping(void *arg)
{
	struct ping_ctx *ctx = (struct ping_ctx *)arg;
	ASSERT(ctx, "%s: ctx must not be null", __func__);

	struct timeval tv;
	fd_set readfds;

	ctx->sockfd = socket(AF_INET, SOCK_RAW, IPPROTO_ICMP);
	if (ctx->sockfd < 0)
	{
		PING_PRINT("socket error\n");
		goto free;
	}

	PING_PRINT("bind netif to %s\n", inet_ntoa(ctx->src_addr.sin_addr));
	if (bind(ctx->sockfd, (struct sockaddr*) &ctx->src_addr, sizeof(struct sockaddr_in)) < 0)
	{
		PING_PRINT("bind netif error\n");
		goto free;
	}

	tv.tv_sec = ctx->interval / 1000;
	tv.tv_usec = (ctx->interval % 1000) * 1000;
	if (setsockopt(ctx->sockfd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv)) == -1)
	{
		PING_PRINT("setsockopt error\n");
		goto out;
	}
	ctx->timerId = osTimerNew(ping_timeout, osTimerPeriodic, ctx, NULL);
	if (!ctx->timerId)
	{
		PING_PRINT("osTimerCreate error\n");
		goto out;
	}
	osTimerStart(ctx->timerId, ctx->interval);
	ctx->processing = true;

	while (ctx->processing)
	{
		FD_ZERO(&readfds);
		FD_SET(ctx->sockfd, &readfds);
		if (select(ctx->sockfd + 1, &readfds, NULL, NULL, &tv) < 0)
		{
			PING_PRINT("select error\n");
			goto out;
		}
		if (FD_ISSET(ctx->sockfd, &readfds))
		{
			ping_recv(ctx);
		}
	}
out:
	if (ctx->timerId) {
		osTimerDelete(ctx->timerId);
		ctx->timerId = NULL;
	}
	close(ctx->sockfd);
free:
	PING_PRINT("ping exit\r\n");
	free(ctx);
	ctx = NULL;
	osThreadExit();
}

void ping_init(const in_addr_t *ping_dst, uint32_t count, uint32_t interval, uint32_t len, uint32_t echo_level, const in_addr_t *ping_src)
{
	struct ping_ctx *ctx = (struct ping_ctx *)malloc(sizeof(struct ping_ctx));
	if (!ctx)
	{
		PING_PRINT("malloc failed\r\n");
		return;
	}
	memset(ctx, 0, sizeof(struct ping_ctx));
	ctx->interval = interval;
	ctx->data_size = len;
	ctx->total_count = count;
	ctx->echo_level = echo_level;
	ctx->reply_count = 0;
	ctx->over_count = 0;
	ctx->last_seqno = 0;
	ctx->max_time = 0;
	ctx->min_time = 9999;
	ctx->addr.sin_family = AF_INET;
	ctx->addr.sin_addr.s_addr = *ping_dst;
	ctx->src_addr.sin_family = AF_INET;
	ctx->src_addr.sin_addr.s_addr = *ping_src;

	osThreadAttr_t attr = {0};
	attr.name = "ping";
	attr.stack_size = 4096;
	attr.priority = osPriorityNormal;

	ctx->threadId = osThreadNew((osThreadFunc_t)ping, ctx, &attr);
	if (!ctx->threadId)
	{
		PING_PRINT("create ping thread failed\r\n");
	}
}
