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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"
#include "eshell.h"
#include "kfifo.h"
#include "curl/curl.h"
#include "cmsis_os.h"
#include "hal_cmu.h"
#include "flash.h"
#include "bes_ota_api.h"
#include "ota_control.h"
#include "app_flash_api.h"
#include "ota_basic.h"
#include "ota_upgmode_test.h"
#include "ana/pmu.h"
#include "cmsis.h"
#include "bwifi_interface.h"

#ifdef OTA_WIFI_SUBSYSTEM

#if (OTA_SUBSYSTEM_USER == 1)
#define USER BES_OTA_USER_MINI_FIRMWARE
#else
#define USER BES_OTA_USER_FIRMWARE
#endif

static struct kfifo ota_fifo;
static unsigned char ota_fifo_buffer[OTA_FIFO_SIZE];
static size_t ota_bin_len = 0;
static size_t total_size = 0;

static volatile bool is_libcurl_thread_exit = false;

static char *bes_trim(char *str)
{
    if (str == NULL) return NULL;

    char *p = str;
    char *p1 = p + strlen(str) - 1;

    while (*p && isspace((int)*p)) {
        p++;
    }
    while (p1 > p && isspace((int)*p1)) {
        *p1-- = 0;
    }
    return p;
}

static size_t write_data_to_ota_thread(void *ptr, size_t size)
{
    unsigned int sendlen = 0;
    while (1)
    {
        if (size > (int)kfifo_get_free_space(&ota_fifo))
        {
            osDelay(10);
            continue;
        }
        sendlen = kfifo_put(&ota_fifo, (unsigned char*)ptr, size);
        break;
    }

    total_size += sendlen;
    TRACE(0, "%s total_size = %d ", __func__, total_size);
    osDelay(1);
    return sendlen;
}

static size_t rcv_ota_hdata(void *buffer, size_t size, size_t nitems, void *outstream)
{
    if (!buffer) { return 0; }
    size_t data_len = size * nitems;
    TRACE(0, "%s", (char *)buffer);
    char *key = strtok((char *)buffer, ":");
    if (!strncmp(key,"Content-Length",strlen("Content-Length")))
    {
        ota_bin_len = atoi(bes_trim(strtok(NULL,":")));
    }
    return data_len;
}

static size_t rcv_ota_bdata(void *buffer, size_t size, size_t nitems, void *outstream)
{
    if (!buffer) { return 0; }
    size_t data_len = size * nitems;
    write_data_to_ota_thread(buffer, nitems);
    return data_len;
}

static int libcurl_ota_request(char* http_ota_url)
{
    TRACE(0, "%s begin",__func__);
    CURLcode return_code;
    return_code = curl_global_init(CURL_GLOBAL_ALL);
    if (CURLE_OK != return_code)
    {
        TRACE(0, "curl_global_init() failed: %s ",curl_easy_strerror(return_code));
        return -1;
    }

    CURL *easy_handle = curl_easy_init();
    if (NULL == easy_handle)
    {
        curl_global_cleanup();
        return -1;
    }

    char *stream = NULL;
    curl_easy_setopt(easy_handle, CURLOPT_URL, http_ota_url);
    curl_easy_setopt(easy_handle, CURLOPT_HTTPGET, 1L);
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Connection: close");
    curl_easy_setopt(easy_handle, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(easy_handle, CURLOPT_FORBID_REUSE, 1L);
    curl_easy_setopt(easy_handle, CURLOPT_HEADERFUNCTION, rcv_ota_hdata);
    curl_easy_setopt(easy_handle, CURLOPT_WRITEFUNCTION, rcv_ota_bdata);
    curl_easy_setopt(easy_handle, CURLOPT_WRITEDATA, stream);
    return_code = curl_easy_perform(easy_handle);
    if (NULL != headers)
    {
        curl_slist_free_all(headers);
    }

    if (CURLE_OK != return_code)
    {
        TRACE(0, "curl_easy_perform() failed: %s ",curl_easy_strerror(return_code));
        curl_easy_cleanup(easy_handle);
        curl_global_cleanup();
        return -1;
    }
    curl_easy_cleanup(easy_handle);
    curl_global_cleanup();
    TRACE(0, "%s done",__func__);
    return 0;
}

int ota_flash_write(const uint32_t addr, const uint8_t *src, const uint32_t size)
{
    int ret = 0;
    uint32_t num;
    uint32_t left_len = 0;
    uint32_t align_len = 0;
    uint32_t fill_len = 0;
    uint32_t flash_offset = 0;
    uint32_t lengthToBurn = size;
    uint8_t *ptrSource = (uint8_t *)src;
    uint8_t *buf = NULL;

    if (NULL == ptrSource) {
        ret = -1;
        goto RETURN;
    }

    if ((addr + size) > PARTITION_LENGTH) {
        TRACE(0, "error addr:0x%x size:0x%x", addr, size);
        return -1;
    }
    flash_offset = addr;

    if (addr % OTA_MALLOC_BUF_SIZE != 0) {
        buf = (uint8_t *)malloc(OTA_MALLOC_BUF_SIZE);
        if (!buf) {
            ret = -1;
            goto end;
        }
    } else {
        if (size % OTA_MALLOC_BUF_SIZE != 0) {
            buf = (uint8_t *)malloc(OTA_MALLOC_BUF_SIZE);
            if (!buf) {
                ret = -1;
                goto end;
            }
        }
    }

    if (flash_offset % OTA_MALLOC_BUF_SIZE != 0) {
        left_len = OTA_MALLOC_BUF_SIZE - flash_offset % OTA_MALLOC_BUF_SIZE;
        fill_len = (left_len >= lengthToBurn) ? lengthToBurn : left_len;
        align_len = flash_offset;
        align_len -= align_len % OTA_MALLOC_BUF_SIZE;
        memset(buf, 0, OTA_MALLOC_BUF_SIZE);

        bes_ota_nv_read(USER, align_len, buf, OTA_MALLOC_BUF_SIZE);
        memcpy((buf + flash_offset % OTA_MALLOC_BUF_SIZE), ptrSource, fill_len);
        bes_ota_nv_write(USER, align_len, buf, OTA_MALLOC_BUF_SIZE, true);

        lengthToBurn -= fill_len;
        flash_offset += fill_len;
        ptrSource += fill_len;
    }

    if (lengthToBurn > 0) {
        for (num = 0; num < lengthToBurn / OTA_MALLOC_BUF_SIZE; num++) {
            bes_ota_nv_write(USER, flash_offset, ptrSource, OTA_MALLOC_BUF_SIZE, true);
            flash_offset += OTA_MALLOC_BUF_SIZE;
            ptrSource += OTA_MALLOC_BUF_SIZE;
        }

        left_len = lengthToBurn % OTA_MALLOC_BUF_SIZE;
        if (left_len) {
            memset(buf, 0, OTA_MALLOC_BUF_SIZE);
            bes_ota_nv_write(USER, flash_offset, ptrSource, left_len, true);
        }
    }

end:
    if (addr % OTA_MALLOC_BUF_SIZE != 0) {
        free(buf);
        buf = NULL;
    } else {
        if (size % OTA_MALLOC_BUF_SIZE != 0) {
            free(buf);
            buf = NULL;
        }
    }

RETURN:
    app_flash_flush_pending_op(ota_get_user_flash_module(USER),NORFLASH_API_ALL);
    return ret;
}

void ota_flash_sector_write(void)
{
    uint8_t read_buf[FLASH_SECTOR_SIZE_IN_BYTES] = {0};
    bes_ota_nv_read(USER, 0, read_buf, sizeof(read_buf));

    read_buf[0] = MAGIC_CHECK_ADDRESS0;
    read_buf[1] = MAGIC_CHECK_ADDRESS1;
    read_buf[2] = MAGIC_CHECK_ADDRESS2;
    read_buf[3] = MAGIC_CHECK_ADDRESS3;

    bes_ota_nv_write(USER, 0, read_buf, sizeof(read_buf), true);
    app_flash_flush_pending_op(ota_get_user_flash_module(USER),NORFLASH_API_ALL);
}

void ota_seconds_to_reboot_system(void)
{
    int n = 5;
    do {
        osDelay(1000);
        TRACE(0, " rest %d seconds", n);
    }while(n--);

    hal_cmu_sys_reboot();
}

static void ota_upgrade_set_to_zone(void)
{
    bool ret = false;

    FLASH_OTA_BOOT_INFO_T otaBootInfo = {0};

    if (USER == BES_OTA_USER_MINI_FIRMWARE) {
        otaBootInfo.magicNumber = NORMAL_BOOT;
        otaBootInfo.newImageFlashOffset = 0x10000;
    } else {
        otaBootInfo.magicNumber = COPY_NEW_IMAGE;
        otaBootInfo.boot_word = BOOT_WORD_C;
        otaBootInfo.newImageFlashOffset = NEW_IMAGE_FLASH_OFFSET;
    }

    ret = ota_update_ota_boot_info(&otaBootInfo);
    if (ret) {
        TRACE(0, "ota_upgrade_finish!!!");
    } else {
        TRACE(0, "ota_update_ota_boot_info error %s %d ret:%d", __func__, __LINE__, ret);
    }
}

static void jump_mini_thread(const void *param)
{
    bool ret = false;

    FLASH_OTA_BOOT_INFO_T otaBootInfo = {0};

    otaBootInfo.magicNumber = COPY_NEW_IMAGE;
    otaBootInfo.boot_word = BOOT_WORD_C;
    otaBootInfo.newImageFlashOffset = NEW_IMAGE_FLASH_OFFSET;

    ret = ota_update_ota_boot_info(&otaBootInfo);
    if (ret) {
        TRACE(0, "ota_upgrade_mini_finish!");
    } else {
        TRACE(0, "ota_update_ota_mini_boot_info error %s %d ret:%d", __func__, __LINE__, ret);
    }

    if (ret)
    {
        ota_flash_sector_write();
        TRACE(0, "The device will restart after 5 seconds");
        ota_seconds_to_reboot_system();
        while (1) {}
    }
}

static void ota_thread(const void *param)
{
    TRACE(0, "enter %s %d", __func__, __LINE__);
    uint32_t offset = 0;
    int ret = 0;

    while (1)
    {
        uint8_t ota_buf[FLASH_BLOCK_SIZE] = {0};
        size_t read_len = kfifo_get(&ota_fifo, ota_buf, sizeof(ota_buf));
        if (read_len == 0)
        {
            osDelay(10);
            continue;
        }
        ret = ota_flash_write(offset, ota_buf, read_len);
        if (ret)
        {
            TRACE(0, "error %s %d, ota_read_flash ret:%d", __func__, __LINE__, ret);
            goto _exit;
        }
        offset += read_len;
        if (offset == ota_bin_len && ota_bin_len != 0)
        {
            ota_flash_sector_write();
            TRACE(0, "%s %d, flash write bin finish!", __func__, __LINE__);
            ota_upgrade_set_to_zone();
            break;
        }
        if (is_libcurl_thread_exit) {
            if (kfifo_get_free_space(&ota_fifo) == OTA_FIFO_SIZE) {
                TRACE(0, "%s %d, kfifo is empty and libcurl thread is exit! ", __func__, __LINE__);
                goto _exit;
            }
        }
        osDelay(1);
    }

    if (!ret)
    {
        TRACE(0, "The device will restart after 5 seconds");
        ota_seconds_to_reboot_system();
        while (1) {}
    }

_exit:
    TRACE(0, "%s %d, ota thread goto exit!", __func__, __LINE__);
    osThreadExit();

}

static void libcurl_thread(const void *ota_url)
{
    TRACE(0, "enter %s %d", __func__, __LINE__);
    char *url = (char *)ota_url;
    libcurl_ota_request(url);
    // libcurl_ota_request return, lib curl thread exit
    is_libcurl_thread_exit = true;
    osThreadExit();
}

osThreadDef(ota_thread, osPriorityAboveNormal, 1, PTHREAD_STACK_SIZE, "ota_thread");
osThreadDef(jump_mini_thread, osPriorityAboveNormal, 1, PTHREAD_STACK_SIZE, "jump_mini_thread");
osThreadDef(libcurl_thread, osPriorityAboveNormal, 1, PTHREAD_STACK_SIZE*2, "libcurl_thread");

static void ota_upgmode_subsys(int argc, char *argv[])
{
    TRACE(0, "enter %s %d\r\n", __func__, __LINE__);
    BWIFI_STATUS_T status;

    if (argc < 2) {
        TRACE(0, "param err");
        return;
    }

    if ((strcmp(argv[1], "NOUPDATE") == 0)) {
        if (osThreadCreate(osThread(jump_mini_thread), NULL) == NULL)
        {
            TRACE(0, "Failed to Create jump_mini_thread");
            return;
        }
    }

    status = bwifi_get_current_status();
    if (status < BWIFI_STATUS_GOT_IP) {
        TRACE(0, "Wifi is not connected, please connect wifi first! Wifi status:%d", status);
        return;
    }

    is_libcurl_thread_exit = false;
    kfifo_init(&ota_fifo, ota_fifo_buffer, OTA_FIFO_SIZE);

    if (osThreadCreate(osThread(ota_thread), NULL) == NULL)
    {
        TRACE(0, "Failed to Create ota_thread");
        return;
    }
    if (osThreadCreate(osThread(libcurl_thread), (void *)argv[1]) == NULL)
    {
        TRACE(0, "Failed to Create libcurl_thread");
        return;
    }
    osDelay(100);
    return;
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_OTA, "ota_upgmode_url_subsys", "ota upgmode wifi subsystem test", ota_upgmode_subsys);

#endif