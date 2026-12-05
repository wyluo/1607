/***************************************************************************
 *
 * Copyright 2020-2025 BES.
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
#ifdef BLE_WIFI

/*
 * INCLUDE FILES
 ****************************************************************************************
 */
#include <stdio.h>
#include <string.h>
#include "stdlib.h"
#include "hal_trace.h"
#include "ble_wifi.h"

#ifdef BLE_WATCH_ADAPTER
#include "ble_wifi_svr.h"
#else
#include "ble_dp_common.h"
#include "bluetooth_ble_api.h"
#endif

#ifdef WIFI_ENABLE
#include "bwifi_interface.h"
#endif
#ifdef AOS_FS_ENABLE
#include "fs/fs.h"
#endif

#ifdef WATCH_OTA
#include "crc_c.h"
#include "pmu.h"
#include "bes_ota_api.h"
#include "ota_config.h"
#endif

/***************************** external declaration *****************************/

/***************************** macro defination *******************************/
#ifndef BOOT_MAGIC_NUMBER
#define BOOT_MAGIC_NUMBER 0xBE57EC1C
#endif
#define BLE_WIFI_MSG_MAX 240
#define BIE_WIFI_FILENAME_MAX 100

/*****************************  type defination ********************************/
typedef struct
{
    uint16_t             event;
    uint32_t             addr;
    uint16_t             len;
} __attribute__((packed)) ble_wifi_mailbox_event_t;

typedef struct {
    uint8_t is_busy;
    uint16_t pake_total_num;
    uint16_t first_packet_max_len;
    uint16_t other_packet_max_len;
    uint16_t last_packet_max_len;
    uint16_t c_condix;
    uint16_t fileoffset;
    uint32_t file_size;
    uint8_t* buf;
    char filename[BIE_WIFI_FILENAME_MAX];
}ThumbnailInfo_T;

/*****************************  variable defination *****************************/
static uint8_t ble_wifi_evn_conidx = 0x30;
#ifdef WATCH_OTA
static uint8_t wifi_ota_copy_buf[OTA_BURN_PER_SIZE] = {0};
#endif
#ifdef AOS_FS_ENABLE
#if defined(FLASH_BASE) && defined(NORFLASH_FS_SIZE) && (NORFLASH_FS_SIZE > 0)
static const char* ble_wifi_name = "/data/nor0/ble_wifi_config.xml";
#else
static const char* ble_wifi_name = "/emmc1/ble_wifi_config.xml";
#endif
#endif
static char* filepath = "http://192.168.0.1/test/media/";
static char* ssid0 = "ble_wifi_test";
static char* chl00 = "11";
static char* bandw = "0";
static char* IsHid = "0";
static char* SecTp = "5";
static char* psw00 = "bes123456";
static char* bssid = "0";
static uint8_t rx_buf[1024];
static uint8_t tx_buf[1024];
bool send_is_pend = false;
ThumbnailInfo_T ThumbnailInfo;

/*******************************************************************
* ble_wifi thread
*********************************************************************/
ble_wifi_transf_handle ble_wifi_transf_cb = NULL;
#define BLE_WIFI_MAILBOX_COUNT 10
static osThreadId ble_wifi_thread_id = NULL;
static void ble_wifi_thread(const void *arg);
osThreadDef(ble_wifi_thread, osPriorityAboveNormal, 1, 8*1024, "ble_wifi_thread");
osMailQDef (ble_wifi_mailbox, BLE_WIFI_MAILBOX_COUNT, ble_wifi_mailbox_event_t);
static osMailQId ble_wifi_mailbox_id = NULL;

/*******************************************************************
* ble_wifi timer
*********************************************************************/
#define BLE_WIFI_MSG_TIMEROUT_MS    (3000)
#define BLE_WIFI_SEND_INTERVAL_TIMEROUT_MS    (10000)
static void ble_wifi_msg_timeout_cb(void const *n);
osTimerDef(BLE_WIFI_MSG_TIMEOUT, ble_wifi_msg_timeout_cb);
osTimerId ble_wifi_msg_timeout_id = NULL;

/*****************************  function declaration ****************************/
static ThumbnailInfo_T* GetThumbnailInfo(void)
{
    return &ThumbnailInfo;
}

static int32_t ble_wifi_mailbox_get(ble_wifi_mailbox_event_t **event)
{
    osEvent evt;
    evt = osMailGet(ble_wifi_mailbox_id, osWaitForever);
    if (evt.status == osEventMail) {
        *event = (ble_wifi_mailbox_event_t *)evt.value.p;
        return 0;
    }
    return -1;
}

static void ble_wifi_mailbox_free(ble_wifi_mailbox_event_t *event)
{
    osStatus status;
    status = osMailFree(ble_wifi_mailbox_id, event);
    ASSERT(osOK == status, "Free ble_wifi rx event mailbox failed!");
}

void ble_wifi_mailbox_put(uint16_t event, uint32_t addr, uint16_t len)
{
    ble_wifi_mailbox_event_t* rxEvent = (ble_wifi_mailbox_event_t*)osMailAlloc(ble_wifi_mailbox_id, 0);
    ASSERT(rxEvent, "ble_wifi event is null");
    rxEvent->event = event;
    rxEvent->addr = addr;
    rxEvent->len = len;
    osMailPut(ble_wifi_mailbox_id, rxEvent);
}

static int ble_wifi_send_interval_timeout_start(void)
{
    if (ble_wifi_msg_timeout_id == NULL){
        ble_wifi_msg_timeout_id = osTimerCreate(osTimer(BLE_WIFI_MSG_TIMEOUT), osTimerOnce, NULL);
    }
    osTimerStop(ble_wifi_msg_timeout_id);
    osTimerStart(ble_wifi_msg_timeout_id, BLE_WIFI_SEND_INTERVAL_TIMEROUT_MS);
    return 0;
}

static int ble_wifi_msg_timeout_stop(void)
{
    if (ble_wifi_msg_timeout_id == NULL)
    {
        return 0;
    }
    osTimerStop(ble_wifi_msg_timeout_id);
    return 0;
}

void ble_wifi_msg_timeout_cb(void const *arg)
{
    ble_wifi_msg_timeout_stop();
    ThumbnailInfo_T* Info  = GetThumbnailInfo();
    if(Info->is_busy)
    {
        free(Info->buf);
        Info->is_busy = 0;
        TRACE(0," send Thumbnail timeout");
    }
}

void ble_wifi_send(uint8_t* data, uint16_t len)
{
    TRACE(0," %s %d ", __func__ , len);
    bes_ble_wifi_srv_send_data_via_notification(ble_wifi_evn_conidx, data,  len);
}

static void ble_wifi_wificonfigntf(void)
{
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "wificonfig";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(tx_buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;

    static const char c_http[] = "http0";
    memcpy(tx_buf + offset, c_http, sizeof(c_http) - 1);
    offset += sizeof(c_http) - 1;
    uint16_t filepathlen = strlen(filepath);
    tx_buf[offset++] = (uint8_t)filepathlen;
    tx_buf[offset++] = (uint8_t)filepathlen>>8;
    memcpy(tx_buf + offset, filepath, filepathlen);
    offset += filepathlen;

    static const char c_ssid[] = "ssid0";
    memcpy(tx_buf + offset, c_ssid, sizeof(c_ssid) - 1);
    offset += sizeof(c_ssid) - 1;
    uint16_t ssid0len = strlen(ssid0);
    tx_buf[offset++] = (uint8_t)ssid0len;
    tx_buf[offset++] = (uint8_t)ssid0len>>8;
    memcpy(tx_buf + offset, ssid0, ssid0len);
    offset += ssid0len;

    static const char c_psw[] = "psw00";
    memcpy(tx_buf + offset, c_psw, sizeof(c_psw) - 1);
    offset += sizeof(c_psw) - 1;
    uint16_t psw00len = strlen(psw00);
    tx_buf[offset++] = (uint8_t)psw00len;
    tx_buf[offset++] = (uint8_t)psw00len>>8;
    memcpy(tx_buf + offset, psw00, psw00len);
    offset += psw00len;

    static const char c_bssid[] = "bssid";
    memcpy(tx_buf + offset, c_bssid, sizeof(c_bssid) - 1);
    offset += sizeof(c_bssid) - 1;
    uint16_t bssidlen = strlen(bssid);
    tx_buf[offset++] = (uint8_t)bssidlen;
    tx_buf[offset++] = (uint8_t)bssidlen>>8;
    memcpy(tx_buf + offset, bssid, bssidlen);
    offset += bssidlen;

    static const char c_chl[] = "chl00";
    memcpy(tx_buf + offset, c_chl, sizeof(c_chl) - 1);
    offset += sizeof(c_chl) - 1;
    uint16_t chl00len = strlen(chl00);
    tx_buf[offset++] = (uint8_t)chl00len;
    tx_buf[offset++] = (uint8_t)chl00len>>8;
    memcpy(tx_buf + offset, chl00, chl00len);
    offset += chl00len;

    static const char c_SecTp[] = "SecTp";
    memcpy(tx_buf + offset, c_SecTp, sizeof(c_SecTp) - 1);
    offset += sizeof(c_SecTp) - 1;
    uint16_t SecTplen = strlen(SecTp);
    tx_buf[offset++] = (uint8_t)SecTplen;
    tx_buf[offset++] = (uint8_t)SecTplen>>8;
    memcpy(tx_buf + offset, SecTp, SecTplen);
    offset += SecTplen;

    static const char c_IsHid[] = "IsHid";
    memcpy(tx_buf + offset, c_IsHid, sizeof(c_IsHid) - 1);
    offset += sizeof(c_IsHid) - 1;
    uint16_t IsHidlen = strlen(IsHid);
    tx_buf[offset++] = (uint8_t)IsHidlen;
    tx_buf[offset++] = (uint8_t)IsHidlen>>8;
    memcpy(tx_buf + offset, IsHid, IsHidlen);
    offset += IsHidlen;

    len = offset - headlen - 2 ;
    tx_buf[headlen] = (uint8_t)len;
    tx_buf[headlen + 1] = (uint8_t)len>>8;

    ble_wifi_send(tx_buf,offset);
}

/*******************************************************************
* wificonfig
Header (wificonfig): 10 bytes.
Length (length): 2 bytes, indicating the length of the following data.
HTTP Address (http0, http_addr_len, http_address):

    http0: 5 bytes string.
    http_addr_len: 2 bytes, indicating the length of the HTTP address.
    http_address: Variable-length string.

SSID (ssid0, ssid_length, ssid_data):

    ssid0: 5 bytes string.
    ssid_length: 2 bytes, indicating the length of the SSID.
    ssid_data: Variable-length string.

Password (psw00, password_length, password_data):

    psw00: 5 bytes string.
    password_length: 2 bytes, indicating the length of the password.
    password_data: Variable-length string.

BSSID (bssid): 5 bytes string.
Channel (chl00): 5 bytes string.
Security Type (SecTp): 5 bytes string.
IsHidden (IsHid): 1 byte.
*********************************************************************/
static void ble_wifi_wificonfig(const char *data, uint32_t str_len)
{
    TRACE(0," %s", __func__);
    uint8_t stringlen = 5;
    static char* http0 = "http0";
    uint16_t ssid0len = 0;
    uint16_t pswlen = 0;
    if(strncmp((char*)(data),"ssid0", stringlen) == 0)
    {
        ssid0len = (uint16_t)(*(data + stringlen));
        pswlen = (uint16_t)(*(data + stringlen + 2 + ssid0len + stringlen));
    }
    else if(strncmp((char*)(data),http0, stringlen) == 0)
    {
        uint16_t httplen = (uint16_t)(*(data + stringlen));
        memcpy((char*)data, (char*)data + stringlen + 2 + httplen, str_len - stringlen - 2 - httplen);
        ssid0len = (uint16_t)(*(data + stringlen));
        pswlen = (uint16_t)(*(data + stringlen + 2 + ssid0len + stringlen));
    }

    char ble_wifi_ssid[BIE_WIFI_FILENAME_MAX] = {0};
    char ble_wifi_psw[BIE_WIFI_FILENAME_MAX] = {0};
    if(ssid0len > 0 && pswlen > 0)
    {
        if(ssid0len < BIE_WIFI_FILENAME_MAX && pswlen < BIE_WIFI_FILENAME_MAX)
        {
            memcpy(ble_wifi_ssid, data + stringlen + 2, ssid0len);
            memcpy(ble_wifi_psw, data + stringlen + 2 + ssid0len + stringlen + 2, pswlen);
            int ret = bwifi_connect_to_ssid(ble_wifi_ssid, ble_wifi_psw, 0, 0, NULL, NULL);
            if (ret) {
                TRACE(0, "connect to %s failed, ret:%d", ble_wifi_ssid, ret);
            } else {
                TRACE(0,"connect to %s success", ble_wifi_ssid);
            }
        }
        else
        {
            TRACE(0, "wificonfig failed");
        }
    }
    else
    {
        TRACE(0, "wificonfig failed");
    }
}

void ble_wifi_hasnewfilentf(const char *hasnewfile, uint32_t str_len)
{
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 1;
    static const char hdr[] = "hasnewfile";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    buf[offset++] = 0;
    ble_wifi_send(buf,offset);
}

static void ble_wifi_hasnewfilersp(const char *data, uint32_t str_len)
{
    return;
}

static int read_thumbnail_file(uint32_t offset, char* buf, uint32_t len)
{
    ThumbnailInfo_T* Info  = GetThumbnailInfo();
    if(Info->buf)
    {
        memcpy(buf, Info->buf + offset, len);
    }
    return 0 ;
}

void ble_wifi_thumbnail_send_handle(uint16_t condix )
{
    TRACE(0," %s %d",__func__, __LINE__);
    ble_wifi_mailbox_put(0x02, (uint32_t)condix, 1);
}

static void ble_wifi_hasthumbnailrsp(const char *data, uint32_t str_len)
{
    uint16_t c_condix = data[0];
    ThumbnailInfo_T* Info  = GetThumbnailInfo();
    if(Info->pake_total_num == c_condix)
    {
        if(Info->is_busy == 1)
        {
            free(Info->buf);
            Info->is_busy = 0;
        }
        return;
    }
    Info->c_condix = data[0] + 1;
    ble_wifi_thumbnail_send_handle(Info->c_condix);
}

static int thumbnail_send_config(const char *filename, uint32_t len)
{
    TRACE(0," %s %d",__func__, __LINE__);
    ThumbnailInfo_T* Info  = GetThumbnailInfo();
    uint16_t filenamelen = strlen(filename);
    Info->file_size = len;
    memset(Info->filename,0,BIE_WIFI_FILENAME_MAX);
    memcpy(Info->filename, filename, filenamelen);
    static const char hdr[] = "thumbnail0";
    uint16_t headlen = sizeof(hdr) - 1;
    uint16_t file_struck_size = 7;
    uint16_t data_struck_size = 4;
    uint16_t end_size = 3;

    Info->first_packet_max_len = BLE_WIFI_MSG_MAX - headlen - file_struck_size - filenamelen - data_struck_size;
    Info->other_packet_max_len = BLE_WIFI_MSG_MAX - headlen - data_struck_size;
    Info->last_packet_max_len = BLE_WIFI_MSG_MAX - headlen - data_struck_size - end_size;

    if(Info->first_packet_max_len - end_size > Info->file_size)
    {
        Info->pake_total_num = 1;
    }
    else if(Info->first_packet_max_len  > Info->file_size)
    {
        Info->pake_total_num = 2;
    }
    else if((Info->file_size + end_size - Info->first_packet_max_len)%Info->other_packet_max_len == 0)
    {
        Info->pake_total_num = (Info->file_size + end_size - Info->first_packet_max_len)/Info->other_packet_max_len + 1;
    }
    else
    {
        Info->pake_total_num = (Info->file_size + end_size - Info->first_packet_max_len)/Info->other_packet_max_len + 2;
    }
    Info->is_busy = 1;
    TRACE(0,"####send thumbnail %s ", Info->filename);
    TRACE(0,"####send file_size %d ", Info->file_size);
    TRACE(0,"####send pake_total_num %d ", Info->pake_total_num);
    TRACE(0,"####send first_packet_max_len %d ", Info->first_packet_max_len);
    TRACE(0,"####send other_packet_max_len %d ", Info->other_packet_max_len);
    return 0 ;
}

int ble_wifi_thumbnailtest(const char *filename, uint8_t* buf, uint32_t len)
{
    ThumbnailInfo_T* Info  = GetThumbnailInfo();
    if(Info->is_busy)
    {
        TRACE(0," thumbnailntf is busy");
        return -1;
    }
    if(strlen(filename) > BIE_WIFI_FILENAME_MAX - 1)
    {
        TRACE(0," thumbnailfilename is too loog");
        return -1;
    }
    if(len > 8*1024)
    {
        TRACE(0," thumbnailfile is too big");
        return -1;
    }
    Info->buf = malloc(len);
    if (!Info->buf) {
        TRACE(0,"memory malloc fail");
        return -1;
    }
    memcpy(Info->buf, buf, len);
    thumbnail_send_config(filename, len);
    Info->c_condix = 1;
    ble_wifi_thumbnail_send_handle(Info->c_condix);
    ble_wifi_send_interval_timeout_start();
    return 0;
}

static void ble_wifi_send_thumbnail_event_handle(uint16_t condix)
{
    ThumbnailInfo_T* Info  = GetThumbnailInfo();
    if(condix > Info->pake_total_num)
    {
        TRACE(0," Info->pake_total_num %d condix %d",Info->pake_total_num, condix);
        TRACE(0," send_thumbnail done");
        return ;
    }
    if(condix == 0)
    {
        condix = 1;
    }
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "thumbnail0";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    if(condix == 1)
    {
        static const char c_name[] = "name0";
        memcpy(buf + offset, c_name, sizeof(c_name) - 1);
        offset += sizeof(c_name) - 1;
        uint16_t filefilenamelen = strlen(Info->filename);
        buf[offset++] = (uint8_t)filefilenamelen;
        buf[offset++] = (uint8_t)filefilenamelen>>8;
        memcpy(buf + offset, Info->filename, filefilenamelen);
        offset += filefilenamelen;

        buf[offset++] = (uint8_t)condix;
        buf[offset++] = (uint8_t)condix>>8;
        if(Info->first_packet_max_len  > Info->file_size)
        {
            buf[offset++] = (uint8_t)Info->file_size;
            buf[offset++] = (uint8_t)Info->file_size>>8;
            read_thumbnail_file(0, (char*)buf + offset, Info->file_size);
            offset += Info->file_size;
            Info->fileoffset = Info->file_size;
        }
        else
        {
            buf[offset++] = (uint8_t)Info->first_packet_max_len;
            buf[offset++] = (uint8_t)Info->first_packet_max_len>>8;
            read_thumbnail_file(0, (char*)buf + offset, Info->first_packet_max_len);
            offset += Info->first_packet_max_len;
            Info->fileoffset = Info->first_packet_max_len;
        }
    }
    else
    {
        if(condix != Info->pake_total_num && Info->fileoffset < Info->file_size)
        {
            buf[offset++] = (uint8_t)condix;
            buf[offset++] = (uint8_t)condix>>8;
            Info->fileoffset = (condix - 2) * Info->other_packet_max_len + Info->first_packet_max_len;
            if(Info->fileoffset + Info->other_packet_max_len > Info->file_size)
            {
                buf[offset++] = (uint8_t)(Info->file_size -Info-> fileoffset);
                buf[offset++] = (uint8_t)(Info->file_size - Info->fileoffset)>>8;
                read_thumbnail_file(Info->fileoffset, (char* )buf + offset, (Info->file_size - Info->fileoffset));
                offset += Info->file_size - Info->fileoffset;
                Info->fileoffset = Info->file_size;
            }
            else
            {
                buf[offset++] = (uint8_t)Info->other_packet_max_len;
                buf[offset++] = (uint8_t)Info->other_packet_max_len>>8;
                read_thumbnail_file(Info->fileoffset, (char*)buf + offset, Info->other_packet_max_len);
                offset += Info->other_packet_max_len;
                Info->fileoffset += Info->other_packet_max_len;
            }
        }
        else if(condix == Info->pake_total_num)
        {
            Info->fileoffset = (condix - 2) * Info->other_packet_max_len + Info->first_packet_max_len;
            if(Info->file_size > Info->fileoffset)
            {
                buf[offset++] = (uint8_t)condix;
                buf[offset++] = (uint8_t)condix>>8;
                buf[offset++] = (uint8_t)(Info->file_size - Info->fileoffset);
                buf[offset++] = (uint8_t)(Info->file_size - Info->fileoffset)>>8;
                read_thumbnail_file(Info->fileoffset, (char*)buf + offset, (Info->file_size - Info->fileoffset));
                offset += Info->file_size - Info->fileoffset;
                Info->fileoffset = Info->file_size;
            }
            else
            {
                buf[offset++] = (uint8_t)condix;
                buf[offset++] = (uint8_t)condix>>8;
                buf[offset++] = 0;
                buf[offset++] = 0;
            }
        }
    }
    if(condix == Info->pake_total_num)
    {
        static const char c_end[] = "END";
        memcpy(buf + offset, c_end, sizeof(c_end) - 1);
        offset += sizeof(c_end) - 1;
    }
    len = offset - headlen - 2;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);
    send_is_pend = true;
}

static void ble_wifi_toopenwifirsp(bool open)
{
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "toopenwifi";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    buf[offset] = open;
    offset += 1;
    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);
}

static void ble_wifi_toopenwifi(const char *data, uint32_t str_len)
{
    uint8_t channel = atoi(chl00);
    uint8_t bandwidth = atoi(bandw);
    uint8_t hidden = atoi(IsHid);
    uint8_t sec = atoi(SecTp);
    TRACE(0,"ssid0  %s", ssid0);
    TRACE(0,"psw00  %s", psw00);
    TRACE(0,"channel  %d bandwidth %d  hidden %d sec %d",  channel, bandwidth, hidden, sec);
#ifdef WIFI_ENABLE
    bwifi_softap_set_config(ssid0, channel, bandwidth, hidden, sec, psw00, NULL);
    bwifi_softap_start();
#endif
    osDelay(100);
    ble_wifi_toopenwifirsp(true);
    osDelay(100);
    ble_wifi_wificonfigntf();
}

void ble_wifi_transferokrsp(const char *data, uint32_t str_len)
{
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "transferok";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    buf[offset] = data[0];
    offset += 1;
    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);
}

static void ble_wifi_transferok(const char *data, uint32_t str_len)
{
    TRACE(0,"%s %s file status",__func__, data);
}

static void ble_wifi_deletefilersp(const char *data, uint32_t str_len)
{
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "deletefile";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    buf[offset] = data[0];
    offset += 1;
    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);
}

static void ble_wifi_deletefile(const char *data, uint32_t str_len)
{
    char filename[BIE_WIFI_FILENAME_MAX] = {0};
    uint16_t filelen = 0;
    uint16_t offset = 0;
    static const char path[] ="/emmc1/test/media/";
    uint16_t path_len = sizeof(path) - 1 ;
    while(offset + 3 < str_len)
    {
        memset(filename,0,sizeof(filename));
        memcpy(filename, path, path_len);
        offset += 1; //has a id type
        filelen = (uint16_t)(data[offset]| data[offset+1] << 8 ) ;
        offset += 2;
        if(offset + filelen > str_len || filelen + path_len + 1 > BIE_WIFI_FILENAME_MAX)
        {
            TRACE(0,"#### offset %d filelen %d str_len %d", offset, filelen, str_len);
            break;
        };
        memcpy(filename + path_len , data + offset , filelen);
        filename[path_len + filelen] = '\0';
        TRACE(0," ####### filename %s",filename);
        offset += filelen;
        // unlink(filename);
        //need to dele file
    }
    static const char END[] ="END";
    if(strncmp(END,(char*)(data + str_len - 3 ),3)==0)
    {
        //need to rsp evenr done
    }
    uint8_t rsp = 1;
    ble_wifi_deletefilersp((char *)&rsp,1);
}

static void ble_wifi_getworkpath(const char *data, uint32_t str_len)
{
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "getworkpat";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    buf[offset] = data[0];
    offset += 1;
    if(data[0] == 1)
    {
        static const char path[] ="http://192.168.0.1/test/media/";
        uint16_t pathlen = sizeof(path) - 1;
        memcpy(buf + offset, path, pathlen);
        offset += pathlen;
    }
    else
    {
        static const char path[]  ="http://192.168.0.1/test/ota/";
        uint16_t pathlen = sizeof(path) - 1;
        memcpy(buf + offset, path, pathlen);
        offset += pathlen;
    }
    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);
}
#ifdef WATCH_OTA
static uint32_t copy_ota_file(char* filename, uint32_t file_size)
{
    char path[] ="/data/nor0/test/ota/";
    uint16_t path_len = sizeof(path) - 1;
    char filenamebuf[BIE_WIFI_FILENAME_MAX] = {0};
    uint16_t name_len = strlen(filename);
    uint32_t crc32_l = 0;
    uint32_t read_len = 0;
    int ret = 0;
    uint32_t offset = 0;

    memcpy( filenamebuf, path , path_len);
    memcpy(filenamebuf + path_len, filename, name_len);
    filenamebuf[path_len + name_len] = '\0';
    FILE* fp = fopen(filenamebuf, "r");
    if (fp == NULL) {
        TRACE(0,"%s fopen err",ble_wifi_name);
        return ;
    }

    while(offset < file_size)
    {
        if(file_size - offset < OTA_BURN_PER_SIZE)
        {
            read_len = file_size - offset;
        }
        else
        {
            read_len = OTA_BURN_PER_SIZE;
        }

        ret = fseek(fp, offset, SEEK_SET);
        if (ret != 0) {
            fclose(fp);
            TRACE(0,"%s fseek err",filename);
            return ;
        }

        ret = fread(wifi_ota_copy_buf, 1, read_len, fp);
        if (ret < 0) {
            fclose(fp);
            TRACE(0,"%s fclose err",filename);
            return ;
        }
        crc32_l = crc32_c(crc32_l, wifi_ota_copy_buf, read_len);
        bes_ota_nv_write(BES_OTA_USER_FIRMWARE, offset, wifi_ota_copy_buf, read_len, true);
        offset += read_len;
    }
    fclose(fp);
    return crc32_l;
}
#endif
static void ble_wifi_updateota(const char *data, uint32_t str_len)
{
#ifdef WATCH_OTA
    char filename[BIE_WIFI_FILENAME_MAX] = {0};
    uint16_t name_len = 0;
    uint32_t crc32 = 0;
    uint32_t crc32_l = 0xffffffff;
    uint32_t file_size = 0;

    int ret = 0;
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    uint16_t headlen = 10;

    if(strncmp((char*)(data),"name0", 5) == 0)
    {
        offset +=5;
        name_len = (uint16_t)(data[offset] | data[offset +1]<<8);
        offset +=2;
        if(name_len < str_len && name_len < BIE_WIFI_FILENAME_MAX)
        {
            memcpy(filename, data + 2, name_len);
            offset += name_len;
            filename[BIE_WIFI_FILENAME_MAX - 1] = '\0';
        }
    }
    if(strncmp((char*)(data),"crc32", 5) == 0)
    {
        offset +=5;
        offset +=2;
        crc32 = (uint32_t)(data[offset] | data[offset +1]<<8 | data[offset +2]<<16 | data[offset +3]<<24);
        offset +=4;
    }
    if(strncmp((char*)(data),"len00", 5) == 0)
    {
        offset +=5;
        offset +=2;
        file_size = (uint32_t)(data[offset] | data[offset +1]<<8 | data[offset +2]<<16 | data[offset +3]<<24);
        offset +=4;
    }
    crc32_l = copy_ota_file(filename, file_size);
    offset = 0;
    memcpy(buf,"updateota0", headlen);
    offset += headlen;
    offset += 2;
    if(crc32_l == crc32)
    {
        buf[offset] = 1;
    }
    else
    {
        buf[offset] = 0;
    }
    offset += 1;
    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);

    if(crc32_l == crc32 || crc32_l == 0xffffffff)
    {
        bes_ota_update_magic_number(BES_OTA_USER_FIRMWARE, BOOT_MAGIC_NUMBER); // 0 BES_OTA_USER_FIRMWARE

        FLASH_OTA_BOOT_INFO_T otaBootInfo = {0};

        otaBootInfo.magicNumber = 0x5a5a5a5a;
        otaBootInfo.imageCrc = crc32;
        otaBootInfo.imageSize = file_size;
        otaBootInfo.newImageFlashOffset = NEW_IMAGE_FLASH_OFFSET;
        bes_ota_update_boot_info(&otaBootInfo);
        TRACE(0," ####### magicNumber 0x%x", 0x5a5a5a5a);
        TRACE(0," ####### imageCrc 0x%x", crc32);
        TRACE(0," ####### imageSize 0x%x", file_size);
        TRACE(0," ####### newImageFlashOffset 0x%x", NEW_IMAGE_FLASH_OFFSET);
        pmu_reboot();
    }
#endif
}

void ble_wifi_thumbexist(char* filename)
{
    uint16_t filenamelen = strlen(filename);
    if(filenamelen > BIE_WIFI_FILENAME_MAX)
    {
        TRACE(0,"filenamelen err ");
        return;
    }
    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "thumbexist";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    static const char c_name[] = "name0";
    memcpy(buf + offset, c_name, sizeof(c_name) - 1);
    offset += sizeof(c_name) - 1;
    buf[offset++] = (uint8_t)filenamelen;
    buf[offset++] = (uint8_t)filenamelen>>8;
    memcpy(buf + offset, filename, filenamelen);
    offset += filenamelen;

    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);
}

static void ble_wifi_thumbexistrsp(const char *data, uint32_t str_len)
{
    if(data == NULL)
    {
        return;
    }
    uint8_t istrs = (data[0] == 1?1:0);
    if(ble_wifi_transf_cb)
    {
        ble_wifi_transf_cb(istrs_event, &istrs, 1);
    }
}

static void ble_wifi_delthumbnail(const char *data, uint32_t str_len)
{
    char filename[BIE_WIFI_FILENAME_MAX] = {0};
    if(data == NULL)
    {
        return;
    }
    uint16_t filenamelen = data[1]|data[2]<<8;
    if(filenamelen > BIE_WIFI_FILENAME_MAX || filenamelen > str_len - 3)
    {
        TRACE(0,"filenamelen err %d", filenamelen);
        return;
    }
    memcpy(filename, data + 3, filenamelen);
    if(ble_wifi_transf_cb)
    {
        ble_wifi_transf_cb(delthumbnail_event,(uint8_t *)filename, filenamelen);
    }

    uint8_t buf[BLE_WIFI_MSG_MAX] = {0};
    uint16_t offset = 0;
    uint16_t len = 0;
    static const char hdr[] = "delthumbna";
    uint16_t headlen = sizeof(hdr) - 1;
    memcpy(buf + offset, hdr, headlen);
    offset += headlen;
    offset += 2;
    buf[offset++] = 1;
    len = offset - headlen - 2 ;
    buf[headlen] = (uint8_t)len;
    buf[headlen + 1] = (uint8_t)len>>8;
    ble_wifi_send(buf,offset);

}

static const ble_wifi_cmd_handler_t g_ble_wifi_cmd_table[] =
{
    {"hasnewfile",        ble_wifi_hasnewfilersp},
    {"wificonfig",        ble_wifi_wificonfig},
    {"toopenwifi",        ble_wifi_toopenwifi},
    {"transferok",        ble_wifi_transferok},
    {"deletefile",        ble_wifi_deletefile},
    {"getworkpat",        ble_wifi_getworkpath},
    {"updateota0",        ble_wifi_updateota},
    {"thumbnail0",        ble_wifi_hasthumbnailrsp},
    {"thumbexist",        ble_wifi_thumbexistrsp},
    {"delthumbna",        ble_wifi_delthumbnail},
};

void ble_wifi_event_handle(uint8_t* data, uint16_t len)
{
    TRACE(0,"%s len %d",__func__, len);
    uint16_t cmd_len = 10;
    uint16_t data_len = 0;
    char * data_buf = NULL;
    for(uint32_t i = 0; i < ARRAY_SIZE(g_ble_wifi_cmd_table); i++)
    {
        if(strncmp(g_ble_wifi_cmd_table[i].string,(char*)data, cmd_len) == 0)
        {
            TRACE(0,"%s #######",g_ble_wifi_cmd_table[i].string);
            data_len = (uint16_t)(*(data+cmd_len));
            data_buf = (char *)data + cmd_len + 2;
            g_ble_wifi_cmd_table[i].function(data_buf, data_len);
            break;
        }
    }
}

void ble_wifi_rx_msg_handle(uint8_t* data, uint16_t len)
{
    memcpy(rx_buf, data , len);
    ble_wifi_mailbox_put(0x01, (uint32_t)rx_buf, len);
}

void ble_wifi_transf_register_global_handler(ble_wifi_transf_handle cb)
{
    ble_wifi_transf_cb = cb;
}

/************************** Test Cases ****************************************/
static void btif_gatt_ble_wifi_event_cb(ble_wifi_param_u *para_p)
{
    uint8_t event_type = para_p->event;
    TRACE(2, "%s recv event %d", __func__, event_type);
    switch(event_type)
    {
        case BLE_WIFI_SRV_CONN:
        {
            ble_wifi_evn_conidx = para_p->conidx;
            if(ble_wifi_transf_cb)
            {
                ble_wifi_transf_cb(conn_event, NULL, 0);
            }
        }
        break;
        case BLE_WIFI_SRV_DISCONN:
        {
            if(ble_wifi_transf_cb)
            {
                ble_wifi_transf_cb(disconn_event, NULL, 0);
            }
        }
        break;
        case BLE_WIFI_SRV_RX:
        {
            ble_wifi_rx_msg_handle(para_p->data, para_p->len);
        }
        break;
        case BLE_WIFI_SRV_SENDDONE:
        {
            if(send_is_pend)
            {
                send_is_pend = false;
                ThumbnailInfo_T* Info  = GetThumbnailInfo();
                Info->c_condix+=1;
                ble_wifi_thumbnail_send_handle(Info->c_condix);
            }
        }
        break;
        default:
            break;
    }
}

static void ble_wifi_thread(const void *arg)
{
    ble_wifi_mailbox_event_t *msg_p = NULL;
    int ret = 0;
    while(1)
    {
        ble_wifi_mailbox_get(&msg_p);
        TRACE(0,"%s event %d", __func__, msg_p->event);
        switch (msg_p->event)
        {
            case 0x01:
                ble_wifi_event_handle((uint8_t*)msg_p->addr, msg_p->len);
            break;
            case 0x02:
                if(!send_is_pend)
                {
                    ble_wifi_send_thumbnail_event_handle(msg_p->addr);
                }
            break;
            default:
            break;
        }
        TRACE(0," %s %d", __func__, ret);
        ble_wifi_mailbox_free(msg_p);
    }
}

void ble_wifi_init(void)
{
    TRACE(0," %s",__func__);
    bes_ble_wifi_srv_register_event_cb(btif_gatt_ble_wifi_event_cb);
    ble_wifi_mailbox_id = osMailCreate(osMailQ(ble_wifi_mailbox), NULL);
    if (ble_wifi_mailbox_id == NULL) {
        TRACE(0, "Failed to Create ble_wifi_mailbox_id");
        return ;
    }
    ble_wifi_thread_id = osThreadCreate(osThread(ble_wifi_thread), NULL);
}

uint32_t cmdstr_handle(char* cmd)
{
    uint32_t value = 0;
    uint16_t cmd_len = strlen(cmd);
    memcpy(cmd, cmd + 2, cmd_len - 2);
    cmd[cmd_len - 2]= '\0';
    if (sscanf(cmd, "%x", &value) == 1) {

        TRACE(0,"The integer value is: 0x%08X\n", value);

    } else {

        TRACE(0,"Failed to parse the hexadecimal string.\n");

    }
    return value;
}

void ble_wifi_ota_update(int argc, char *argv[])
{
#ifdef WATCH_OTA
    char filename[BIE_WIFI_FILENAME_MAX] = {0};
    uint16_t name_len = 0;
    uint32_t crc32 = 0;
    uint32_t crc32_l = 0xffffffff;
    uint32_t file_size = 0;
    uint32_t read_len = 0;
    int ret = 0;
    uint32_t offset = 0;
    uint32_t magicNumber = 0;
    uint8_t is_copy = 0;
    TRACE(0,"eshell_ble_wifi_ota_update...");
    if (argc < 4) {
        TRACE(0,"Input parameter invalid!!!");
        return;
    }

    magicNumber = cmdstr_handle(argv[1]);
    crc32 = cmdstr_handle(argv[2]);
    file_size = cmdstr_handle(argv[3]);
    if(argc > 5)
    {
        is_copy = cmdstr_handle(argv[4]);
        memcpy(filename, argv[5], strlen(argv[5]));
    }
    if(is_copy > 0 )
    {
        crc32_l = copy_ota_file(filename, file_size);
    }

    if(crc32_l == crc32 || crc32_l == 0xffffffff)
    {
        bes_ota_update_magic_number(BES_OTA_USER_FIRMWARE, BOOT_MAGIC_NUMBER); // 0 BES_OTA_USER_FIRMWARE

        FLASH_OTA_BOOT_INFO_T otaBootInfo = {0};

        otaBootInfo.magicNumber = magicNumber;
        otaBootInfo.imageCrc = crc32;
        otaBootInfo.imageSize = file_size;
        otaBootInfo.newImageFlashOffset = NEW_IMAGE_FLASH_OFFSET;
        bes_ota_update_boot_info(&otaBootInfo);
        TRACE(0," ####### magicNumber 0x%x", magicNumber);
        TRACE(0," ####### imageCrc 0x%x", crc32);
        TRACE(0," ####### imageSize 0x%x", file_size);
        TRACE(0," ####### newImageFlashOffset 0x%x", NEW_IMAGE_FLASH_OFFSET);
        pmu_reboot();
    }
#endif
}

#ifdef UTILS_ESHELL_EN
#include "eshell.h"

void ble_wifi_fs_test(int argc, char *argv[])
{
    TRACE(0," %s",__func__);
#ifdef AOS_FS_ENABLE
    uint8_t buff[16] = {0};
    int ret = 0;
    FILE *fp = NULL;
    fp = fopen(ble_wifi_name, "r");
    if (fp == NULL) {
        fp = fopen(ble_wifi_name,"w+");
        if (fp == NULL)
        {
            TRACE(0,"%s fopen err",ble_wifi_name);
             return ;
        }
    }
    else
    {
        ret = fseek(fp, 0, SEEK_SET);
        if (ret != 0) {
            fclose(fp);
            TRACE(0,"%s fseek err",ble_wifi_name);
            return ;
        }

        ret = fread(buff, 1, 4, fp);
        if (ret < 0) {
            fclose(fp);
            TRACE(0,"%s fclose err",ble_wifi_name);
            return ;
        }
        TRACE(0,"%s ",ble_wifi_name);
        DUMP8("%02x", buff, 8);
        fclose(fp);
    }
#endif
}

void eshell_ble_wifi_hasnewfilentf(int argc, char *argv[])
{
    ble_wifi_hasnewfilentf(NULL, 0);
}

void eshell_ble_wifi_toopenwifi(int argc, char *argv[])
{
    uint8_t channel = atoi(chl00);
    uint8_t bandwidth = atoi(bandw);
    uint8_t hidden = atoi(IsHid);
    uint8_t sec = atoi(SecTp);
    TRACE(0,"ssid0  %s", ssid0);
    TRACE(0,"psw00  %s", psw00);
    TRACE(0,"channel  %d bandwidth %d  hidden %d sec %d",  channel, bandwidth, hidden, sec);
    bwifi_softap_set_config(ssid0, channel, bandwidth, hidden, sec, psw00, NULL);
    bwifi_softap_start();
}

// #define THUMBNAIL_SENDTEST
#ifdef THUMBNAIL_SENDTEST
#ifdef AOS_FS_ENABLE
uint8_t thumbnail_test_buf[8*1024];
void eshell_ble_wifi_thumbnail_test(int argc, char *argv[])
{
    if (argc < 3) {
        TRACE(0,"Input parameter invalid!!!");
        return;
    }
    char* filename = argv[1];
    char* thumbnailfilename = argv[2];
    FILE *fp = fopen(thumbnailfilename, "r");
    if(fp == NULL)
    {
        TRACE(0,"thumbnailfilename err!!!");
        return 0;
    }
    fseek(fp, 0, SEEK_END);
    uint32_t file_size = (uint32_t)ftell(fp);
    if(file_size > 8*1024)
    {
        TRACE(0," thumbnailfilename too big");
        return 0;
    }
    fseek(fp, 0, SEEK_SET);
    fread(thumbnail_test_buf, 1, file_size, fp);
    DUMP8("%d ", thumbnail_test_buf,8);
    ble_wifi_thumbexist(filename);
    osDelay(5);
    ble_wifi_thumbnailtest(filename, thumbnail_test_buf, file_size);
    fclose(fp);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_wifi_thumbnail_test", "ble_wifi_thumbnail_test xxxfile", eshell_ble_wifi_thumbnail_test);
#endif
#endif
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_wifi_toopenwifi", "bli_wifi toopenwifi", eshell_ble_wifi_toopenwifi);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_wifi_ota_update", "bli_wifi ota_update", ble_wifi_ota_update);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_wifi_config", "bli_wifi info", ble_wifi_fs_test);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_BT_COMMON, "ble_wifi_hasnewfile", "bli_wifi hasnewfile", eshell_ble_wifi_hasnewfilentf);
#endif
#endif
