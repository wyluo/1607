#ifndef __ALSA_DUMP_FTP_H__
#define __ALSA_DUMP_FTP_H__

#include <stdint.h>

typedef struct alsa_dump_ftp_handle alsa_dump_ftp_t;

#define ALSA_DUMP_FTP_SERVER_IP_SIZE_MAX (16)
#define ALSA_DUMP_FTP_SERVER_USER_NAME_SIZE_MAX (10)
#define ALSA_DUMP_FTP_SERVER_PWD_SIZE_MAX (10)
#define ALSA_DUMP_FTP_FILE_NAME_SIZE_MAX (30)

typedef struct
{
    char server_ip_str[ALSA_DUMP_FTP_SERVER_IP_SIZE_MAX + 1];
    int server_port;
    char server_user_name[ALSA_DUMP_FTP_SERVER_USER_NAME_SIZE_MAX + 1];
    char server_pwd[ALSA_DUMP_FTP_SERVER_PWD_SIZE_MAX + 1];
    char file_name[ALSA_DUMP_FTP_FILE_NAME_SIZE_MAX + 1];
} alsa_dump_ftp_config_t;

#ifdef __cplusplus
extern "C"
{
#endif

    alsa_dump_ftp_t *alsa_dump_ftp_open(alsa_dump_ftp_config_t *user_cfg);
    int alsa_dump_ftp_write(alsa_dump_ftp_t *alsa_dump_ftp, uint8_t *data, uint32_t length);
    int alsa_dump_ftp_close(alsa_dump_ftp_t *alsa_dump_ftp);

    int alsa_dump_ftp_set_global_cfg(alsa_dump_ftp_config_t *global_cfg);
    int alsa_dump_ftp_get_global_cfg(alsa_dump_ftp_config_t *global_cfg);

#ifdef __cplusplus
}
#endif

#endif