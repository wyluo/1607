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
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "rptun/rptun_openamp.h"
#include <openamp/open_amp.h>
#include "stdio.h"

struct syslog_rpmsg_s {
    struct rpmsg_endpoint ept;
};

static struct syslog_rpmsg_s g_syslog_rpmsg;

#define DSPLOG_RPMSG_SERVER_NAME "ap"
#define DSPLOG_RPMSG_EPT_NAME "rpmsg-dsplog"

static bool syslog_rpmsg_ept_is_bound(struct rpmsg_endpoint *ept)
{
    if (ept->dest_addr == 0xffffffff)
        return false;
    else
        return true;
}

int syslog_rpmsg_send(const void *data, unsigned int len)
{
    uint8_t *msg;
    uint32_t space;

    msg = rpmsg_get_tx_payload_buffer(&g_syslog_rpmsg.ept, &space, true);
    if (!msg) {
        return -1;
    }

    memset(msg, 0, sizeof(*msg));

    space = space - sizeof(*msg);

    if (len > space) {
        len = space;
    }

    memcpy(msg, data, len);

    rpmsg_send_nocopy(&g_syslog_rpmsg.ept, msg, sizeof(*msg) + len);
    return 0;
}

static char dsp_trc_tag[] = " DSP/";
static uint8_t trc_tag_len = 5;
static int rpmsg_global_tag_handler(char *buf, unsigned int buf_len)
{
    unsigned int len;

    if (buf_len && trc_tag_len) {
        len = (buf_len <= trc_tag_len) ? buf_len : trc_tag_len;
        memcpy(buf, dsp_trc_tag, len);
        return len;
    }

    return 0;
}

static void rpmsg_trace_notify_handler(enum HAL_TRACE_STATE_T state)
{
    char temp_buf[20];
    memset(temp_buf, 0, sizeof(temp_buf));
    sprintf(temp_buf, "Crash(%d)!!!!", state);
    syslog_rpmsg_send(temp_buf, strlen(temp_buf));
}

static uint8_t trc_buf[10 * 1024];
static void rpmsg_trace_output_handler(const unsigned char *buf,
                                       unsigned int buf_len)
{
    uint32_t len = buf_len;
    memset(trc_buf, 0, len + 1);
    memcpy(trc_buf, buf, len);
    syslog_rpmsg_send(trc_buf, len + 1);
}

static int syslog_rpmsg_ept_cb(struct rpmsg_endpoint *ept, void *data,
                               size_t len, uint32_t src, void *priv_)
{
    return 0;
}

static void syslog_rpmsg_device_created(struct rpmsg_device *rdev,
                                        void *priv_)
{
    struct syslog_rpmsg_s *priv = priv_;
    int ret;

    // if (priv->buffer && strcmp(DSPLOG_RPMSG_SERVER_NAME,
    //                           rpmsg_get_cpuname(rdev)) == 0)
    {
        priv->ept.priv = priv;

        ret = rpmsg_create_ept(&priv->ept, rdev, DSPLOG_RPMSG_EPT_NAME,
                               RPMSG_ADDR_ANY, RPMSG_ADDR_ANY, syslog_rpmsg_ept_cb,
                               NULL);

        ASSERT(ret == 0, "rpmsg_create_ept failed: %d", ret);
    }
}

static void syslog_rpmsg_device_destroy(struct rpmsg_device *rdev,
                                        void *priv_)
{
    struct syslog_rpmsg_s *priv = priv_;

    // if (priv->buffer && strcmp(DSPLOG_RPMSG_SERVER_NAME,
    //                           rpmsg_get_cpuname(rdev)) == 0)
    {
        rpmsg_destroy_ept(&priv->ept);
    }
}

int syslog_rpmsg_init(void)
{
    rpmsg_register_callback(&g_syslog_rpmsg, syslog_rpmsg_device_created,
                            syslog_rpmsg_device_destroy, NULL, NULL);
    while (!syslog_rpmsg_ept_is_bound(&g_syslog_rpmsg.ept)) {
        hal_sys_timer_delay_us(1000000);
    }
    hal_trace_global_tag_register(rpmsg_global_tag_handler);
    hal_trace_app_register(HAL_TRACE_APP_REG_ID_1, rpmsg_trace_notify_handler, rpmsg_trace_output_handler);
    return 0;
}
