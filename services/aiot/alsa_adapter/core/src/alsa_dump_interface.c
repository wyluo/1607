#include "alsa_config.h"
#include "alsa_extra.h"
#include "hal_trace.h"

#ifdef ALSA_DUMP_EN
#include "alsa.h"
#include "alsa_dump_ftp.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef struct
{
    alsa_dump_ftp_t *alsa_dump_ftp;
    uint32_t sample_rate;
    uint8_t bits;
    uint8_t channels;
    uint8_t dump_position;
    uint8_t instance_id;
} alsa_dump_interface_t;

static int alsa_dump_callback_open(void *arg)
{
    alsa_dump_interface_t *dump_arg = (alsa_dump_interface_t *)arg;

    char file_name[ALSA_DUMP_FTP_FILE_NAME_SIZE_MAX] = {0};

    snprintf(file_name, ALSA_DUMP_FTP_FILE_NAME_SIZE_MAX,
             "dump-%d-%d-%d-%d-%d",
             dump_arg->dump_position,
             dump_arg->instance_id,
             dump_arg->sample_rate,
             dump_arg->bits == 24 ? 32 : dump_arg->bits,
             dump_arg->channels);

    alsa_dump_ftp_config_t ftp_cfg;

    alsa_dump_ftp_get_global_cfg(&ftp_cfg);

    memcpy(&ftp_cfg.file_name, file_name, ALSA_DUMP_FTP_FILE_NAME_SIZE_MAX);

    dump_arg->alsa_dump_ftp = alsa_dump_ftp_open(&ftp_cfg);

    if (!dump_arg->alsa_dump_ftp)
        return -1;

    return 0;
}

static int alsa_dump_callback_write(void *arg, uint8_t *data, uint32_t length)
{
    alsa_dump_interface_t *dump_arg = (alsa_dump_interface_t *)arg;

    if (dump_arg->alsa_dump_ftp)
    {
        if (dump_arg->bits == 24)
        {
            alsa_convert_24bit_to_32bit(data, length);
        }
        alsa_dump_ftp_write(dump_arg->alsa_dump_ftp, data, length);
    }
    return 0;
}

static int alsa_dump_callback_close(void *arg)
{
    alsa_dump_interface_t *dump_arg = (alsa_dump_interface_t *)arg;

    if (dump_arg->alsa_dump_ftp)
    {
        alsa_dump_ftp_close(dump_arg->alsa_dump_ftp);
    }
    return 0;
}

static alsa_dump_callback_t g_alsa_dump_interface_cb[ALSA_DUMP_POINT_MAX] = {
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].open = alsa_dump_callback_open,
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].write = alsa_dump_callback_write,
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].close = alsa_dump_callback_close,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].open = alsa_dump_callback_open,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].write = alsa_dump_callback_write,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].close = alsa_dump_callback_close,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].open = alsa_dump_callback_open,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].write = alsa_dump_callback_write,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].close = alsa_dump_callback_close,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].open = alsa_dump_callback_open,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].write = alsa_dump_callback_write,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].close = alsa_dump_callback_close,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].open = alsa_dump_callback_open,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].write = alsa_dump_callback_write,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].close = alsa_dump_callback_close,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].open = alsa_dump_callback_open,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].write = alsa_dump_callback_write,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].close = alsa_dump_callback_close,
};

static alsa_dump_interface_t g_alsa_dump_interface_arg[ALSA_DUMP_POINT_MAX] = {
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].sample_rate = 44100,
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].bits = 16,
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].channels = 2,
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].dump_position = ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE,
    [ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].instance_id = 0,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].sample_rate = 48000,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].bits = 24,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].channels = 2,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].dump_position = ALSA_DUMP_POINT_AFTER_SW_GAIN,
    [ALSA_DUMP_POINT_AFTER_SW_GAIN].instance_id = 0,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].sample_rate = 48000,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].bits = 32,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].channels = 2,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].dump_position = ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS,
    [ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].instance_id = 0,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].sample_rate = 48000,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].bits = 32,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].channels = 1,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].dump_position = ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS,
    [ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].instance_id = 0,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].sample_rate = 0,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].bits = 0,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].channels = 0,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].dump_position = ALSA_DUMP_POINT_USER_AFTER_DEMUXER,
    [ALSA_DUMP_POINT_USER_AFTER_DEMUXER].instance_id = 0,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].sample_rate = 44100,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].bits = 16,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].channels = 2,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].dump_position = ALSA_DUMP_POINT_USER_AFTER_DECODER,
    [ALSA_DUMP_POINT_USER_AFTER_DECODER].instance_id = 0,
};
#endif // ALSA_DUMP_EN

int alsa_dump_ftp_server_cofig(char *ip_str, int port, char *user_name, char *pwd)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    alsa_dump_ftp_config_t config;
    memcpy(config.server_ip_str, ip_str, ALSA_DUMP_FTP_SERVER_IP_SIZE_MAX);
    config.server_port = port;
    memcpy(config.server_user_name, user_name, ALSA_DUMP_FTP_SERVER_USER_NAME_SIZE_MAX);
    memcpy(config.server_pwd, pwd, ALSA_DUMP_FTP_SERVER_PWD_SIZE_MAX);
    return alsa_dump_ftp_set_global_cfg(&config);
#endif
}

int alsa_dump_after_demuxer_config(uint32_t sample_rate, uint8_t bits, uint8_t channels)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DEMUXER].sample_rate = sample_rate;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DEMUXER].bits = bits;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DEMUXER].channels = channels;
    return 0;
#endif
}

int alsa_dump_after_decoder_config(uint32_t sample_rate, uint8_t bits, uint8_t channels)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DECODER].sample_rate = sample_rate;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DECODER].bits = bits;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DECODER].channels = channels;
    return 0;
#endif
}

int alsa_dump_after_instance_write_config(uint8_t instance_id, uint32_t sample_rate, uint8_t bits, uint8_t channels)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].sample_rate = sample_rate;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].bits = bits;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].channels = channels;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE].instance_id = instance_id;
    return 0;
#endif
}

int alsa_dump_after_sw_gain_config(uint32_t sample_rate, uint8_t bits, uint8_t channels)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_SW_GAIN].sample_rate = sample_rate;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_SW_GAIN].bits = bits;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_SW_GAIN].channels = channels;
    return 0;
#endif
}

int alsa_dump_before_audio_process_config(uint32_t sample_rate, uint8_t bits, uint8_t channels)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].sample_rate = sample_rate;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].bits = bits;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS].channels = channels;
    return 0;
#endif
}

int alsa_dump_after_audio_process_config(uint32_t sample_rate, uint8_t bits, uint8_t channels)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].sample_rate = sample_rate;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].bits = bits;
    g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS].channels = channels;
    return 0;
#endif
}

int alsa_dump_after_demuxer(bool enable)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (enable)
    {
        return alsa_dump_enable_point(ALSA_DUMP_POINT_USER_AFTER_DEMUXER,
                                      &g_alsa_dump_interface_cb[ALSA_DUMP_POINT_USER_AFTER_DEMUXER],
                                      &g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DEMUXER]);
    }
    else
    {
        return alsa_dump_disable_point(ALSA_DUMP_POINT_USER_AFTER_DEMUXER);
    }
#endif
}

int alsa_dump_after_decoder(bool enable)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (enable)
    {
        return alsa_dump_enable_point(ALSA_DUMP_POINT_USER_AFTER_DECODER,
                                      &g_alsa_dump_interface_cb[ALSA_DUMP_POINT_USER_AFTER_DECODER],
                                      &g_alsa_dump_interface_arg[ALSA_DUMP_POINT_USER_AFTER_DECODER]);
    }
    else
    {
        return alsa_dump_disable_point(ALSA_DUMP_POINT_USER_AFTER_DECODER);
    }
#endif
}

int alsa_dump_after_instance_write(bool enable)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (enable)
    {
        return alsa_dump_enable_point(ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE,
                                      &g_alsa_dump_interface_cb[ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE],
                                      &g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE]);
    }
    else
    {
        return alsa_dump_disable_point(ALSA_DUMP_POINT_AFTER_INSTANCE_WRITE);
    }
#endif
}

int alsa_dump_after_sw_gain(bool enable)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (enable)
    {
        return alsa_dump_enable_point(ALSA_DUMP_POINT_AFTER_SW_GAIN,
                                      &g_alsa_dump_interface_cb[ALSA_DUMP_POINT_AFTER_SW_GAIN],
                                      &g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_SW_GAIN]);
    }
    else
    {
        return alsa_dump_disable_point(ALSA_DUMP_POINT_AFTER_SW_GAIN);
    }
#endif
}

int alsa_dump_before_audio_process(bool enable)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (enable)
    {
        return alsa_dump_enable_point(ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS,
                                      &g_alsa_dump_interface_cb[ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS],
                                      &g_alsa_dump_interface_arg[ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS]);
    }
    else
    {
        return alsa_dump_disable_point(ALSA_DUMP_POINT_BEFORE_AUDIO_PROCESS);
    }
#endif
}

int alsa_dump_after_audio_process(bool enable)
{
#ifndef ALSA_DUMP_EN
    TRACE(0, "%s need define ALSA_DUMP_EN, current not support", __func__);
    return -1;
#else
    if (enable)
    {
        return alsa_dump_enable_point(ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS,
                                      &g_alsa_dump_interface_cb[ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS],
                                      &g_alsa_dump_interface_arg[ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS]);
    }
    else
    {
        return alsa_dump_disable_point(ALSA_DUMP_POINT_AFTER_AUDIO_PROCESS);
    }
#endif
}