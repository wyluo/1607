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
/****************************************************************************
 * Include Headers
 ****************************************************************************/

#include <stdio.h>
#include <stdlib.h>

#include <cmsis.h>
#include <cmsis_os.h>
#include <hal_trace.h>

#include <openamp/open_amp.h>
#include <rptun/rptun_openamp.h>
/****************************************************************************
 * Macro Definations
 ****************************************************************************/

//#define SYSLOG_RPMSG_MAXLEN             256
#define BES_SYSLOG_RPMSG_EPT_NAME       "rpmsg-syslog"

#define BES_SYSLOG_RPMSG_TRANSFER       0
#define BES_SYSLOG_RPMSG_SUSPEND        1
#define BES_SYSLOG_RPMSG_RESUME         2
#define BES_SYSLOG_RPMSG_SYNC           3

#define BES_SYSLOG_RPMSG_COUNT(p)       ((p)->head - (p)->tail)
#define BES_SYSLOG_RPMSG_SPACE(p)       ((p)->size - 1 - BES_SYSLOG_RPMSG_COUNT(p))
#define BES_SYSLOG_RPMSG_HEADOFF(p)     ((p)->head & ((p)->size -1))
#define BES_SYSLOG_RPMSG_TAILOFF(p)     ((p)->tail & ((p)->size -1))
#define BES_SYSLOG_RPMSG_FLUSHOFF(p)    ((p)->flush & ((p)->size -1))

#define BES_SYSLOG_BUFFER_SIZE          0x100
/****************************************************************************
 * Private Types
 ****************************************************************************/

struct syslog_rpmsg_header_s {
    uint32_t command;
    int32_t  result;
};

struct syslog_rpmsg_transfer_s {
    struct syslog_rpmsg_header_s header;
    int32_t                      count;
    char                         data[0];
};

struct syslog_rpmsg_sync_s {
    struct syslog_rpmsg_header_s header;
    uint64_t                     cookie;
};

struct syslog_rpmsg_s {
    size_t                head;       /* The head index (where data is added) */
    size_t                tail;       /* The tail index (where data is removed) */
    size_t                flush;      /* The tail index of flush (where data is removed) */
    size_t                size;       /* Size of the RAM buffer */
    char                 *buffer;     /* Circular RAM buffer */

    struct rpmsg_endpoint ept;
    bool                  suspend;
};

struct syslog_rpmsg_server_s {
    struct rpmsg_endpoint ept;
    char                 *tmpbuf;
    unsigned int          nextpos;
    unsigned int          alloced;
};

struct syslog_buffer_s {
    char buffer[BES_SYSLOG_BUFFER_SIZE];
};
/****************************************************************************
 * Private Datas
 ****************************************************************************/

static struct syslog_rpmsg_server_s g_syslog_rpmsg_server;

osPoolDef(buffer_pool, 8, struct syslog_buffer_s);
static osPoolId buffer_pool;
/****************************************************************************
 * Private Functions
 ****************************************************************************/

static bool syslog_rpmsg_ns_match(struct rpmsg_device *rdev,
                                  void *priv_, const char *name,
                                  uint32_t dest);
static void syslog_rpmsg_ns_bind(struct rpmsg_device *rdev,
                                 void *priv_, const char *name,
                                 uint32_t dest);
static void syslog_rpmsg_ns_unbind(struct rpmsg_endpoint *ept);
static int  syslog_rpmsg_ept_cb(struct rpmsg_endpoint *ept,
                                void *data, size_t len, uint32_t src,
                                void *priv_);
static void syslog_rpmsg_write(const char *buf1, size_t len1,
                               const char *buf2, size_t len2);
static void syslog_write(const char *str, size_t len);

static bool syslog_rpmsg_ns_match(struct rpmsg_device *rdev,
                                  void *priv_, const char *name,
                                  uint32_t dest)
{
    TRACE_IMM(0, "%s, %d name/%s dest/0x%x", __func__, __LINE__, name, dest);
    return !strcmp(name, BES_SYSLOG_RPMSG_EPT_NAME);
}

static void syslog_rpmsg_ns_bind(struct rpmsg_device *rdev,
                                 void *priv_,  const char *name,
                                 uint32_t dest)
{
    int ret;
    struct syslog_rpmsg_server_s *priv;

    TRACE_IMM(0, "syslog_rpmsg_ns_bind name:%s ", name);

    priv           = &g_syslog_rpmsg_server;
    priv->ept.priv = priv;

    buffer_pool    = osPoolCreate(osPool(buffer_pool));

    ret = rpmsg_create_ept(&priv->ept, rdev, BES_SYSLOG_RPMSG_EPT_NAME,
                           RPMSG_ADDR_ANY, dest,
                           syslog_rpmsg_ept_cb, syslog_rpmsg_ns_unbind);

    ASSERT(ret == 0, "rpmsg_create_ept failed: %d", ret);
}

static void syslog_rpmsg_ns_unbind(struct rpmsg_endpoint *ept)
{
    struct syslog_rpmsg_server_s *priv = ept->priv;

    if (priv->nextpos) {
        syslog_rpmsg_write(priv->tmpbuf, priv->nextpos, "\n", 1);
    }

    rpmsg_destroy_ept(ept);

    free(priv->tmpbuf);

    TRACE_IMM(0, "%s, %d", __func__, __LINE__);
}

static void syslog_write(const char *str, size_t len)
{
    TRACE_IMM(0, "%s", (const unsigned char *)str);
}

static void syslog_rpmsg_write(const char *buf1, size_t len1,
                               const char *buf2, size_t len2)
{
    const char *nl;
    size_t len;

    nl = memchr(buf2, '\n', len2);
    ASSERT(nl != NULL, "syslog_rpmsg_write error");
    len = nl + 1 - buf2;

    if (len1 + len <= BES_SYSLOG_BUFFER_SIZE) {
        char tmpbuf[BES_SYSLOG_BUFFER_SIZE];

        /* Ensure each syslog_write's buffer end with '\n' */

        memcpy(tmpbuf, buf1, len1);
        memcpy(tmpbuf + len1, buf2, len);
        syslog_write(tmpbuf, len1 + len);

        if (len < len2) {
            syslog_write(nl + 1, len2 - len);
        }
    } else {
        /* Give up, the merge buffer is too big */

        syslog_write(buf1, len1);
        syslog_write(buf2, len2);
    }
}

static inline void reverse_str(char *dest, char *src, size_t len)
{
    for (int i = 0; i < (len / 2); i++) {
        dest[i]          = src[len - i];
        dest[len - i]      = src[i];
    }
    if (len % 2) {
        dest [len / 2 + 1] = src [len / 2 + 1];
    }
}

static int syslog_rpmsg_ept_cb(struct rpmsg_endpoint *ept,
                               void *data, size_t len,
                               uint32_t src, void *priv_)
{
    struct syslog_rpmsg_server_s *priv   = priv_;
    struct syslog_rpmsg_header_s *header = data;

    if (header->command == BES_SYSLOG_RPMSG_TRANSFER) {
        struct syslog_rpmsg_transfer_s *msg = data;
        unsigned int  copied                = msg->count;
        unsigned int printed                = 0;
        const char *nl;
        uint32_t off;

        /**
         * instead of memrchr()
         * {
         */
        unsigned int  revrs_len = msg->count;
        char        *revrs_data = (char *)osPoolAlloc(buffer_pool);
        ASSERT(revrs_data, "revrs_data alloc failed!");

        reverse_str(revrs_data, msg->data, revrs_len);
        nl = memchr(revrs_data, '\n', revrs_len);
        if (nl != NULL) {
            off = (&revrs_data[revrs_len - 1] - nl) / sizeof(char);
            nl  = &(msg->data[off + 1]);
        }
        osPoolFree(buffer_pool, revrs_data);
        /**
         * }
         */

        if (nl != NULL) {
            printed = nl + 1 - msg->data;
            copied  = msg->count - printed;

            if (priv->nextpos) {
                syslog_rpmsg_write(priv->tmpbuf, priv->nextpos,
                                   msg->data, printed);
                priv->nextpos = 0;
            } else {
                syslog_write(msg->data, printed);
            }
        }

        if (copied != 0) {
            unsigned int newsize = priv->nextpos + copied;
            if (newsize > priv->alloced) {
                char *newbuf = realloc(priv->tmpbuf, newsize);
                if (newbuf != NULL) {
                    priv->tmpbuf  = newbuf;
                    priv->alloced = newsize;
                } else {
                    copied = priv->alloced - priv->nextpos;
                }
            }

            memcpy(priv->tmpbuf + priv->nextpos, msg->data + printed, copied);
            priv->nextpos += copied;
        }
    }

    return 0;
}
/****************************************************************************
 * Public Functions
 ****************************************************************************/

int syslog_rpmsg_server_init(void)
{
    return rpmsg_register_callback(NULL,
                                   NULL,
                                   NULL,
                                   syslog_rpmsg_ns_match,
                                   syslog_rpmsg_ns_bind);
}
