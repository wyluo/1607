#include "alsa_config.h"
#include "alsa_extra.h"
#include "hal_trace.h"

#ifdef ALSA_DUMP_EN
#include "alsa.h"
#include "alsa_dump_ftp.h"
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

struct alsa_dump_handle
{
    alsa_dump_callback_t cb;
    bool enable;
    bool ready;
    void *user_arg;
};

static alsa_dump_t g_alsa_dump[ALSA_DUMP_POINT_MAX] = {0};

static bool alsa_dump_point_type_avail(alsa_dump_point_type_t type)
{
    if (type >= ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE && type < ALSA_DUMP_POINT_MAX)
        return 1;
    else
        return 0;
}

#endif // ALSA_DUMP_EN

int alsa_dump_point(alsa_dump_point_type_t type, uint8_t *data, uint32_t length)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (!alsa_dump_point_type_avail(type))
    {
        TRACE(0, "%s not avail type error", __func__);
        return -1;
    }

    alsa_dump_t *alsa_dump = &g_alsa_dump[type];
    if (alsa_dump->enable && alsa_dump->ready && alsa_dump->cb.write)
    {
        uint8_t *data_buf = (uint8_t *)calloc(length, sizeof(uint8_t));
        if (!data_buf)
        {
            TRACE(0, "%s data_buf alloc error. length = %d", __func__, length);
            return -1;
        }
        memcpy(data_buf, data, length);
        alsa_dump->cb.write(alsa_dump->user_arg, data_buf, length);
        free(data_buf);
    }
    return 0;
#endif
}

int alsa_dump_enable_point(alsa_dump_point_type_t type, alsa_dump_callback_t *cb, void *user_arg)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (!alsa_dump_point_type_avail(type))
    {
        TRACE(0, "%s not avail type error", __func__);
        return -1;
    }

    alsa_dump_t *alsa_dump = &g_alsa_dump[type];

    alsa_dump->cb.open = cb->open;
    alsa_dump->cb.write = cb->write;
    alsa_dump->cb.close = cb->close;
    alsa_dump->enable = 1;
    alsa_dump->user_arg = user_arg;

    if (alsa_dump->cb.open)
    {
        if (0 == alsa_dump->cb.open(alsa_dump->user_arg))
        {
            alsa_dump->ready = 1;
        }
    }
    return 0;
#endif
}

int alsa_dump_disable_point(alsa_dump_point_type_t type)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (!alsa_dump_point_type_avail(type))
    {
        TRACE(0, "%s not avail type error", __func__);
        return -1;
    }

    alsa_dump_t *alsa_dump = &g_alsa_dump[type];

    alsa_dump->enable = 0;

    if (alsa_dump->cb.close)
    {
        alsa_dump->cb.close(alsa_dump->user_arg);
    }

    memset(alsa_dump, 0, sizeof(alsa_dump_t));
    return 0;
#endif
}