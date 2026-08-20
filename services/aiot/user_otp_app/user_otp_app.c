/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
#include <string.h>
#include "cmsis_os.h"
#include "eshell.h"
#include "norflash_api.h"
#include "hal_sec_eng.h"
#include "hal_trace.h"

#ifndef USER_OTP_BUF_SIZE
#define USER_OTP_BUF_SIZE           (512)
#endif

#ifndef USER_OTP_START_ADDR
#define USER_OTP_START_ADDR         (2048) // 0x800, 1k *3 sections, use the last one
#endif

#define MD5_DIGEST_SIZE             (16)
#define MD5_CRC_TIMEOUT             (500)
#define USER_OTP_SECTION_SIZE       (1024)
#define USER_OTP_MAGIC              (0xAEAEAEAE)

typedef struct
{
    unsigned int  magic;
    unsigned char crc[MD5_DIGEST_SIZE];
} user_otp_head_t;

typedef struct
{
    user_otp_head_t head;
    unsigned char user_otp_buf[USER_OTP_BUF_SIZE];
} user_otp_ctx_t;

static user_otp_ctx_t otp_ctx;
static int user_otp_inited = 0;

static int otp_md5_crc(struct HAL_SE_HASH_CFG_T *cfg, unsigned char *hash, unsigned int hashlen)
{
    if (!cfg || !hash || !hashlen) {
        TRACE(0, "%s input params NULL", __func__);
        return -1;
    }
    unsigned int verify_datalen = USER_OTP_BUF_SIZE;
    char *otp_check_start = (char *)(otp_ctx.user_otp_buf);
    int delay_cnt = 0;
    hal_se_open();
    memset(cfg, 0, sizeof(struct HAL_SE_HASH_CFG_T));
    cfg->in = (void *)otp_check_start;
    cfg->in_len = verify_datalen;
    hal_se_hash(HAL_SE_HASH_MD5, cfg);
    while (hal_se_hash_busy() && delay_cnt < MD5_CRC_TIMEOUT) {
        osDelay(1);
        delay_cnt++;
    }

    if (delay_cnt >= MD5_CRC_TIMEOUT) {
        hal_se_close();
        TRACE(0, "%s get hash crc failed", __func__);
        return -1;
    }
    enum HAL_SE_RET_T ret = HAL_SE_OK;
    unsigned int hash_length = 0;
    ret = hal_se_hash_get_digest(&hash[0], hashlen, &hash_length);
    TRACE(0, "%s: hal_se_hash_get_digest: ret=%d", __func__, ret);
    hal_se_close();

    if (ret == HAL_SE_OK) {
        return 0;
    }

    return -1;
}

static int otp_verify_otpdata(unsigned char *hash, unsigned int hash_len)
{
    if (!hash || !hash_len) {
        TRACE(0, "%s input params NULL", __func__);
        return -1;
    }
    for (int i = 0; i < hash_len; i++) {
        if (hash[i] != otp_ctx.head.crc[i]) {
            TRACE(0, "%s failed", __func__);
            return -1;
        }
    }

    return 0;
}

static int user_otp_init(void)
{
    if (user_otp_inited) {
        TRACE(0, "%s inited", __func__);
        return 0;
    }
    if (sizeof(user_otp_ctx_t) > USER_OTP_SECTION_SIZE) {
        TRACE(0, "%s user otp size %d larger than total %d", __func__, sizeof(user_otp_ctx_t), USER_OTP_SECTION_SIZE);
        return -1;
    }
    memset(&otp_ctx, 0x0, sizeof(user_otp_ctx_t));
    user_otp_inited = 1;

    return 0;
}

int user_otp_read(unsigned char *buf, unsigned int len)
{
    int ret = -1;

    if (!user_otp_inited) {
        ret = user_otp_init();
        if (ret) {
            return -1;
        }
    }
    if (!buf) {
        TRACE(0, "%s input buf NULL", __func__);
        return -1;
    }

    if (len > USER_OTP_BUF_SIZE) {
        TRACE(0, "%s read len %d need less than %d", __func__, len, USER_OTP_BUF_SIZE);
        return -1;
    }

    memset(&otp_ctx, 0, sizeof(user_otp_ctx_t));

    ret = norflash_api_security_register_read(HAL_FLASH_ID_0, USER_OTP_START_ADDR, (unsigned char *)&otp_ctx, sizeof(user_otp_ctx_t));

    if (ret) {
        TRACE(0, "%s read failed ret %d", __func__, ret);
        return -1;
    }
    if (otp_ctx.head.magic != USER_OTP_MAGIC) {
        TRACE(0, "%s otp magic error 0x%x", __func__, otp_ctx.head.magic);
        return -1;
    }

    struct HAL_SE_HASH_CFG_T cfg = {0};
    unsigned char hash[MD5_DIGEST_SIZE] = {0};
    ret = otp_md5_crc(&cfg, hash, sizeof(hash));
    if (ret) {
        TRACE(0, "%s otp_md5_crc failed ret %d", __func__, ret);
        return -1;
    }
    ret = otp_verify_otpdata(hash, sizeof(hash));
    if (ret) {
        TRACE(0, "%s otp_verify_otpdata failed ret %d", __func__, ret);
        return -1;
    }

    memcpy(buf, &otp_ctx.user_otp_buf[0], len);

    TRACE(0, "%s success", __func__);

    return 0;
}

int user_otp_write(unsigned char *buf, unsigned int len)
{
    int ret = -1;
    if (!user_otp_inited) {
        ret = user_otp_init();
        if (ret) {
            return -1;
        }
    }
    if (!buf) {
        TRACE(0, "%s input buf NULL", __func__);
        return -1;
    }
    if (len > USER_OTP_BUF_SIZE) {
        TRACE(0, "%s write in len %d more than %d", __func__, len, USER_OTP_BUF_SIZE);
        return -1;
    }

    memset(&otp_ctx, 0, sizeof(user_otp_ctx_t));
    ret = norflash_api_security_register_erase(HAL_FLASH_ID_0, USER_OTP_START_ADDR, USER_OTP_SECTION_SIZE);
    if (ret) {
        TRACE(0, "%s erase failed ret %d", __func__, ret);
        return -1;
    }

    memcpy(&otp_ctx.user_otp_buf[0], buf, len);
    otp_ctx.head.magic = USER_OTP_MAGIC;
    struct HAL_SE_HASH_CFG_T cfg = {0};
    ret = otp_md5_crc(&cfg, otp_ctx.head.crc, sizeof(otp_ctx.head.crc));
    if (ret) {
        TRACE(0, "%s otp_md5_crc failed ret %d", __func__, ret);
        return -1;
    }

    ret = norflash_api_security_register_write(HAL_FLASH_ID_0, USER_OTP_START_ADDR, (unsigned char *)&otp_ctx, sizeof(user_otp_ctx_t));
    if (ret) {
        TRACE(0, "%s write failed ret %d", __func__, ret);
        return -1;
    }

    user_otp_ctx_t otp_check = {0};
    ret = norflash_api_security_register_read(HAL_FLASH_ID_0, USER_OTP_START_ADDR, (unsigned char *)&otp_check, sizeof(user_otp_ctx_t));
    if (ret) {
        TRACE(0, "%s read failed ret %d", __func__, ret);
        return -1;
    }
    if (otp_check.head.magic != USER_OTP_MAGIC) {
        TRACE(0, "%s magic num write error 0x%x", __func__, otp_check.head.magic);
        return -1;
    }
    ret = otp_verify_otpdata(otp_check.head.crc, sizeof(otp_check.head.crc));
    if (ret) {
        TRACE(0, "%s otp_verify_otpdata failed ret %d", __func__, ret);
        return -1;
    }

    TRACE(0, "%s success", __func__);

    return 0;
}

int user_otp_erase(void)
{
    int ret = -1;
    memset(&otp_ctx, 0, sizeof(user_otp_ctx_t));
    ret = norflash_api_security_register_erase(HAL_FLASH_ID_0, USER_OTP_START_ADDR, USER_OTP_SECTION_SIZE);
    if (ret) {
        TRACE(0, "%s failed ret %d", __func__, ret);
        return -1;
    }

    TRACE(0, "%s success", __func__);

    return 0;
}

static void do_user_otp_read(int argc, char *argv[])
{
    unsigned char in_buf[USER_OTP_BUF_SIZE] = {0};
    int ret = user_otp_read(in_buf, USER_OTP_BUF_SIZE);
    if (ret) {
        TRACE(0, "%s failed ret %d", __func__, ret);
        return;
    }

    TRACE(0, "%s read result %s", __func__, in_buf);

    return;
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BUILT_IN, "otp_read", "read user opt section.", do_user_otp_read);

static void do_user_otp_write(int argc, char *argv[])
{
    if (argc < 2) {
        TRACE(0, "%s please input otp data", __func__);
        return;
    }
    unsigned char in_buf[USER_OTP_BUF_SIZE] = {0};
    memcpy(&in_buf[0], argv[1], strlen(argv[1]));
    int ret = user_otp_write(in_buf, USER_OTP_BUF_SIZE);
    if (ret) {
        TRACE(0, "%s failed ret %d", __func__, ret);
    }
    return;
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BUILT_IN, "otp_write", "write user opt section.", do_user_otp_write);