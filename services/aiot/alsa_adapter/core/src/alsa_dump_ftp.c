#include "alsa_config.h"
#ifdef ALSA_DUMP_EN
#include "alsa_dump_ftp.h"
#include "alsa_os.h"
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include "net_dump.h"
#include "hal_trace.h"

// #define ALSA_DUMP_FTP_ALLOC_STATISTIC

#define ALSA_DUMP_FTP_MQ_COUNT_MAX (10 * 10 * 4)
#define ALSA_DUMP_FTP_MQ_CONTENT_SIZE_MAX (1024)

struct alsa_dump_ftp_handle
{
    alsa_dump_ftp_config_t *cfg;
    bool is_connect;
    bool enable;
    alsa_os_mq_t mq;
    alsa_os_thread_t thread;
    net_dump_handle_t ndh;
#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
    alsa_os_mutex_t alloc_mtx;
    uint32_t total_alloc_count;
#endif
};

typedef struct
{
    uint8_t *data;
    uint32_t length;
} alsa_dump_ftp_msg_t;

static alsa_dump_ftp_config_t alsa_dump_ftp_global_config = {0};
static bool alsa_dump_ftp_global_is_config = 0;

#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
void alsa_dump_ftp_alloc_statistic_open(alsa_dump_ftp_t *alsa_dump_ftp);
void alsa_dump_ftp_alloc_statistic_close(alsa_dump_ftp_t *alsa_dump_ftp);
void alsa_dump_ftp_alloc_statistic_on_alloc(alsa_dump_ftp_t *alsa_dump_ftp);
void alsa_dump_ftp_alloc_statistic_on_free(alsa_dump_ftp_t *alsa_dump_ftp);
#endif

static net_dump_handle_t alsa_dump_ftp_if_open(alsa_dump_ftp_config_t *cfg)
{
    if (!cfg)
    {
        TRACE(0, "%s cfg NULL error", __func__);
        return NULL;
    }

    net_dump_handle_t ndh = NULL;
    uint8_t connected = 0;

    ndh = net_dump_init();
    if (!ndh)
    {
        TRACE(0, "%s ndh init error", __func__);
        return NULL;
    }

    if (0 != net_dump_connect(ndh, cfg->server_ip_str, cfg->server_port))
    {
        TRACE(0, "%s ndh conn error", __func__);
        goto error_exit;
    }
    connected = 1;

    if (0 != net_dump_login(ndh, cfg->server_user_name, cfg->server_pwd))
    {
        TRACE(0, "%s ndh login error", __func__);
        goto error_exit;
    }

    if (0 != net_dump_notice_server(ndh, cfg->file_name))
    {
        TRACE(0, "%s ndh notice error", __func__);
        goto error_exit;
    }

    return ndh;

error_exit:

    if (ndh)
    {
        if (connected)
        {
            net_dump_disconnect(ndh);
        }
        net_dump_free(ndh);
    }
    return NULL;
}

static int alsa_dump_ftp_if_write(net_dump_handle_t *ndh, uint8_t *data, uint32_t length)
{
    if (ndh)
    {
        net_dump_data(ndh, (char *)data, length);
    }

    return 0;
}

static int alsa_dump_ftp_if_close(net_dump_handle_t *ndh)
{
    if (ndh)
    {
        net_dump_disconnect(ndh);
        net_dump_free(ndh);
    }

    return 0;
}

static int alsa_dump_ftp_cfg_pad_zero(alsa_dump_ftp_config_t *cfg)
{
    if (cfg)
    {
        cfg->server_ip_str[ALSA_DUMP_FTP_SERVER_IP_SIZE_MAX] = 0;
        cfg->server_user_name[ALSA_DUMP_FTP_SERVER_USER_NAME_SIZE_MAX] = 0;
        cfg->server_pwd[ALSA_DUMP_FTP_SERVER_PWD_SIZE_MAX] = 0;
        cfg->file_name[ALSA_DUMP_FTP_FILE_NAME_SIZE_MAX] = 0;
    }
    return 0;
}

static int alsa_dump_ftp_cfg_printf(alsa_dump_ftp_config_t *cfg)
{
    if (cfg)
    {
        TRACE(0, "server_ip_str:    %s", cfg->server_ip_str);
        TRACE(0, "server_port:      %d", cfg->server_port);
        TRACE(0, "server_user_name: %s", cfg->server_user_name);
        TRACE(0, "server_pwd:       %s", cfg->server_pwd);
        TRACE(0, "file_name:        %s", cfg->file_name);
    }
    return 0;
}

static void alsa_dump_ftp_thread(void *arg)
{
    alsa_dump_ftp_t *alsa_dump_ftp = (alsa_dump_ftp_t *)arg;
    alsa_dump_ftp_msg_t *ftp_msg = NULL;

    while (1)
    {
        if (0 == alsa_os_mq_get(alsa_dump_ftp->mq, &ftp_msg, osWaitForever))
        {
            if (ftp_msg)
            {
                if (ftp_msg->data)
                {
                    alsa_dump_ftp_if_write(alsa_dump_ftp->ndh, ftp_msg->data, ftp_msg->length);
                    free(ftp_msg->data);
#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
                    alsa_dump_ftp_alloc_statistic_on_free(alsa_dump_ftp);
#endif
                }
                free(ftp_msg);
                ftp_msg = NULL;
            }
        }
    }
}

alsa_dump_ftp_t *alsa_dump_ftp_open(alsa_dump_ftp_config_t *user_cfg)
{
    alsa_dump_ftp_t *alsa_dump_ftp = NULL;
    alsa_dump_ftp_config_t *cfg = NULL;
    alsa_os_mq_t mq = NULL;
    alsa_os_thread_t thread = NULL;
    net_dump_handle_t ndh = NULL;

    alsa_dump_ftp = (alsa_dump_ftp_t *)calloc(1, sizeof(alsa_dump_ftp_t));
    if (!alsa_dump_ftp)
    {
        TRACE(0, "%s alsa_dump_ftp alloc error", __func__);
        goto error_exit;
    }
    alsa_dump_ftp->is_connect = 0;
    alsa_dump_ftp->enable = 0;

    if (user_cfg)
    {
        cfg = (alsa_dump_ftp_config_t *)calloc(1, sizeof(alsa_dump_ftp_config_t));
        if (!cfg)
        {
            TRACE(0, "%s cfg alloc error", __func__);
            goto error_exit;
        }
        memcpy(cfg, user_cfg, sizeof(alsa_dump_ftp_config_t));
        alsa_dump_ftp_cfg_pad_zero(cfg);
        alsa_dump_ftp_cfg_printf(cfg);
        alsa_dump_ftp->cfg = cfg;
    }
    else
    {
        if (alsa_dump_ftp_global_is_config)
        {
            alsa_dump_ftp->cfg = &alsa_dump_ftp_global_config;
        }

        else
        {
            TRACE(0, "%s cfg NULL error", __func__);
            goto error_exit;
        }
    }

    ndh = alsa_dump_ftp_if_open(alsa_dump_ftp->cfg);
    if (!ndh)
    {
        TRACE(0, "%s ndh open error", __func__);
        goto error_exit;
    }
    alsa_dump_ftp->ndh = ndh;

    mq = alsa_os_mq_create(ALSA_DUMP_FTP_MQ_COUNT_MAX, sizeof(alsa_dump_ftp_msg_t *));
    if (!mq)
    {
        TRACE(0, "%s mq create error", __func__);
        goto error_exit;
    }
    alsa_dump_ftp->mq = mq;

#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
    alsa_dump_ftp_alloc_statistic_open(alsa_dump_ftp);
#endif

    thread = alsa_os_thread_create(alsa_dump_ftp_thread, "alsa_dump", 16 * 1024, osPriorityNormal, alsa_dump_ftp);
    if (!thread)
    {
        TRACE(0, "%s thread create error", __func__);
        goto error_exit;
    }
    alsa_dump_ftp->thread = thread;

    return alsa_dump_ftp;

error_exit:

    if (alsa_dump_ftp)
    {
        free(alsa_dump_ftp);
    }
    if (cfg)
    {
        if (cfg != &alsa_dump_ftp_global_config)
        {
            free(cfg);
        }
    }
    if (ndh)
    {
        alsa_dump_ftp_if_close(ndh);
    }
    if (mq)
    {
        alsa_os_mq_delete(mq);
    }
    if (thread)
    {
        alsa_os_thread_delete(thread);
    }
    return NULL;
}

int alsa_dump_ftp_write(alsa_dump_ftp_t *alsa_dump_ftp, uint8_t *data, uint32_t length)
{
    if (!alsa_dump_ftp)
    {
        TRACE(0, "%s alsa_dump_ftp NULL error", __func__);
        return -1;
    }

    uint8_t *ftp_data = (uint8_t *)calloc(length, sizeof(uint8_t));
    if (!ftp_data)
    {
        TRACE(0, "%s alloc ftp_data error", __func__);
        return -1;
    }
#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
    alsa_dump_ftp_alloc_statistic_on_alloc(alsa_dump_ftp);
#endif
    memcpy(ftp_data, data, length);

    alsa_dump_ftp_msg_t *ftp_msg = (alsa_dump_ftp_msg_t *)calloc(1, sizeof(alsa_dump_ftp_msg_t));
    if (!ftp_msg)
    {
        TRACE(0, "%s alloc ftp_msg error", __func__);
        if (ftp_data)
        {
            free(ftp_data);
#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
            alsa_dump_ftp_alloc_statistic_on_free(alsa_dump_ftp);
#endif
        }
        return -1;
    }
    ftp_msg->data = ftp_data;
    ftp_msg->length = length;

    if (0 != alsa_os_mq_put(alsa_dump_ftp->mq, &ftp_msg))
    {
        TRACE(0, "%s ftp_msg send error", __func__);
        if (ftp_data)
        {
            free(ftp_data);
#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
            alsa_dump_ftp_alloc_statistic_on_free(alsa_dump_ftp);
#endif
        }
        if (ftp_msg)
        {
            free(ftp_msg);
        }
        return -1;
    }

    return 0;
}

int alsa_dump_ftp_close(alsa_dump_ftp_t *alsa_dump_ftp)
{
    if (alsa_dump_ftp)
    {
        if (alsa_dump_ftp->ndh)
        {
            alsa_dump_ftp_if_close(alsa_dump_ftp->ndh);
        }
        if (alsa_dump_ftp->cfg && alsa_dump_ftp->cfg != &alsa_dump_ftp_global_config)
        {
            free(alsa_dump_ftp->cfg);
        }
        if (alsa_dump_ftp->thread)
        {
            alsa_os_thread_delete(alsa_dump_ftp->thread);
        }
        if (alsa_dump_ftp->mq)
        {
            alsa_os_mq_delete(alsa_dump_ftp->mq);
        }
#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
        alsa_dump_ftp_alloc_statistic_close(alsa_dump_ftp);
#endif
        free(alsa_dump_ftp);
        alsa_dump_ftp = NULL;
    }
    return 0;
}

int alsa_dump_ftp_set_global_cfg(alsa_dump_ftp_config_t *global_cfg)
{
    if (global_cfg)
    {
        if (alsa_dump_ftp_global_is_config)
        {
            TRACE(0, "update global_cfg!");
        }
        memcpy(&alsa_dump_ftp_global_config, global_cfg, sizeof(alsa_dump_ftp_config_t));
        alsa_dump_ftp_cfg_pad_zero(global_cfg);
        alsa_dump_ftp_cfg_printf(global_cfg);
        alsa_dump_ftp_global_is_config = 1;
    }
    return 0;
}

int alsa_dump_ftp_get_global_cfg(alsa_dump_ftp_config_t *global_cfg)
{
    if (global_cfg)
    {
        memcpy(global_cfg, &alsa_dump_ftp_global_config, sizeof(alsa_dump_ftp_config_t));
    }
    return 0;
}

#ifdef ALSA_DUMP_FTP_ALLOC_STATISTIC
void alsa_dump_ftp_alloc_statistic_open(alsa_dump_ftp_t *alsa_dump_ftp)
{
    if (!alsa_dump_ftp)
    {
        TRACE(0, "%s alsa_dump_ftp NULL", __func__);
        return;
    }

    alsa_os_mutex_t alloc_mtx = alsa_os_mutex_create();
    if (!alloc_mtx)
    {
        TRACE(0, "%s alloc_mtx create error", __func__);
        return;
    }
    alsa_dump_ftp->alloc_mtx = alloc_mtx;
    alsa_dump_ftp->total_alloc_count = 0;
}

void alsa_dump_ftp_alloc_statistic_close(alsa_dump_ftp_t *alsa_dump_ftp)
{
    if (!alsa_dump_ftp)
    {
        TRACE(0, "%s alsa_dump_ftp NULL", __func__);
        return;
    }

    if (alsa_dump_ftp->alloc_mtx)
    {
        alsa_os_mutex_delete(alsa_dump_ftp->alloc_mtx);
    }
}

void alsa_dump_ftp_alloc_statistic_on_alloc(alsa_dump_ftp_t *alsa_dump_ftp)
{
    if (!alsa_dump_ftp)
    {
        TRACE(0, "%s alsa_dump_ftp NULL", __func__);
        return;
    }

    if (alsa_dump_ftp->alloc_mtx)
        alsa_os_mutex_wait(alsa_dump_ftp->alloc_mtx, osWaitForever);
    else
        TRACE(0, "alloc_mtx null %d", __LINE__);

    alsa_dump_ftp->total_alloc_count++;
    TRACE(0, "FTP_CALLOC. total_alloc_count %d", alsa_dump_ftp->total_alloc_count);

    if (alsa_dump_ftp->alloc_mtx)
        alsa_os_mutex_release(alsa_dump_ftp->alloc_mtx);
    else
        TRACE(0, "alloc_mtx null %d", __LINE__);
}

void alsa_dump_ftp_alloc_statistic_on_free(alsa_dump_ftp_t *alsa_dump_ftp)
{
    if (!alsa_dump_ftp)
    {
        TRACE(0, "%s alsa_dump_ftp NULL", __func__);
        return;
    }

    if (alsa_dump_ftp->alloc_mtx)
        alsa_os_mutex_wait(alsa_dump_ftp->alloc_mtx, osWaitForever);
    else
        TRACE(0, "alloc_mtx null %d", __LINE__);

    alsa_dump_ftp->total_alloc_count--;
    TRACE(0, "FTP_FREE. total_alloc_count %d", alsa_dump_ftp->total_alloc_count);

    if (alsa_dump_ftp->alloc_mtx)
        alsa_os_mutex_release(alsa_dump_ftp->alloc_mtx);
    else
        TRACE(0, "alloc_mtx null %d", __LINE__);
}
#endif
#endif // ALSA_DUMP_EN