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
#ifdef SDIO_HOST_PROGRAMMER_TEST

#include "hal_sdio_host.h"
#include "sdio_download.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include <string.h>

#if 1
    #define SDIO_HOST_TRACE(n, s, ...)      TRACE(n, s, ##__VA_ARGS__)
    #define SDIO_HOST_DUMP8(n, s, ...)      DUMP8(n, s, ##__VA_ARGS__)
    #define SDIO_HOST_DUMP16(n, s, ...)     DUMP16(n, s, ##__VA_ARGS__)
#else
    #define SDIO_HOST_TRACE(n, s, ...)      TRACE_DUMMY(n, s, ##__VA_ARGS__)
    #define SDIO_HOST_DUMP8(n, s, ...)
    #define SDIO_HOST_DUMP16(n, s, ...)
#endif

#if 1
    #define SDIO_HOST_DELAY_MS(ms)          hal_sys_timer_delay(MS_TO_TICKS(ms))
    #define SDIO_HOST_DELAY_US(us)          hal_sys_timer_delay_us(us)
#else
    #define SDIO_HOST_DELAY_MS(ms)
    #define SDIO_HOST_DELAY_US(us)
#endif

#define SDIO_HOST_ID    HAL_SDIO_HOST_ID_0

//Macros that may need to be turned on or off
//#define SDIO_DOWNLOAD_USE_EXT_DRV
#define SDIO_HOST_TX_RX_USE_DMA
//#define SDIO_HOST_POLLING_MODE

//programmer for the 2005 chip,2022-01-22
static const uint8_t programmer_device_prehead[] = {
    0xbe, 0x50, 0x00, 0x01, 0x01, 0xef,
};
static const uint8_t programmer_device_head[] = {
    0xbe, 0x53, 0x00, 0x0c, 0xc4, 0x07, 0x00, 0x20, 0x20, 0x4c, 0x00, 0x00, 0xfa, 0xcf, 0x7a, 0x36, 0x12,
};

static const uint8_t programmer_device_tail[] = {
    0xbe, 0x55, 0x01, 0x00, 0xeb,
};

#define BUF_SIZE                49152
#define RETRY_CNT_MAX           3
#define TIMEOUT_TIME            5

extern uint32_t __sdio_data_start[];
extern uint32_t __sdio_data_end[];
static volatile uint8_t enable_read_device = 0;
static uint16_t real_read_len = 0;
static uint8_t __attribute__((aligned(4))) buf[BUF_SIZE];
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
    static volatile uint8_t dma_txrx_done = 0;
#endif

static void hal_sdio_host_card_detect(void)
{
    SDIO_HOST_TRACE(0, "------sdio host detected a card");
}

static void hal_sdio_host_signal_voltage_switch(void)
{
#if defined(CHIP_BEST2002) || defined(CHIP_BEST2005)
    hal_iomux_set_sdio_voltage(HAL_IOMUX_PIN_VOLTAGE_MEM);
#endif

    //Complete signal voltage switching within 5ms,2021-07-04
    SDIO_HOST_TRACE(0, "------sdio host signal voltage switching completed");
}

static void hal_sdio_host_error(enum HAL_SDIO_HOST_ERR error)
{
    SDIO_HOST_TRACE(1, "******sdio host error:%d", error);
}

static void hal_sdio_host_func_int(enum HAL_SDIO_FUNC_NUM_T func_num)
{
    SDIO_HOST_TRACE(1, "------host has received device func%d int", func_num);
    uint8_t int_data_lsb = 0;
    uint8_t int_data_hsb = 0;
    #define SDIO_FUNC1_INT_VALUE1       0x0
    #define SDIO_FUNC1_INT_VALUE2       0x1

    hal_sdio_io_rw_direct(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, func_num, SDIO_FUNC1_INT_VALUE1, 0, &int_data_lsb);
    hal_sdio_io_rw_direct(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, func_num, SDIO_FUNC1_INT_VALUE2, 0, &int_data_hsb);

    enable_read_device = 1;
    real_read_len = ((uint16_t)(int_data_hsb << 8)) + int_data_lsb;
    SDIO_HOST_TRACE(1, "------sdio host read real len:%d", real_read_len);
}

#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
static void hal_sdio_host_dma_tx_done(uint32_t remain_size, uint32_t error)
{
    SDIO_HOST_TRACE(0, "------host dma tx done");
    dma_txrx_done = 1;
}

static void hal_sdio_host_dma_rx_done(uint32_t remain_size, uint32_t error)
{
    SDIO_HOST_TRACE(0, "------host dma rx done");
    dma_txrx_done = 1;
}
#endif

static struct HAL_SDIO_HOST_CB_T sdio_host_programmer_test_callback = {
    hal_sdio_host_card_detect,
    hal_sdio_host_signal_voltage_switch,
    hal_sdio_host_error,
    hal_sdio_host_func_int,
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
    hal_sdio_host_dma_tx_done,
    hal_sdio_host_dma_rx_done,
#else
    NULL,
    NULL,
#endif
};

POSSIBLY_UNUSED static void sdio_send_programmer(void)
{
    enum HAL_SDIO_ERR ret;
    uint8_t  response_r5;
    uint32_t length = 0;
    uint32_t code_length = 0;
    uint32_t code_length_backup = 0;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt = 0;
    uint8_t  buf_cnt = 0;
    uint16_t tx_size = 0;
    uint16_t tx_cnt = 0;
    uint32_t tx_data_cnt = 0;
    uint8_t *data_p;

    code_length = (__sdio_data_end - __sdio_data_start) * sizeof(__sdio_data_start[0]);
    code_length_backup = code_length;
    data_p = (uint8_t *)__sdio_data_start;

    //download programmer: preread
    do {
        timeout_cnt = 0;
        while ((!enable_read_device) && (timeout_cnt <= TIMEOUT_TIME)) {
            timeout_cnt++;
            SDIO_HOST_TRACE(0, "------wait device int");
            SDIO_HOST_DELAY_MS(10);
        }
        if (timeout_cnt >= TIMEOUT_TIME) {
            SDIO_HOST_DELAY_MS(500);
            continue;
        }
        enable_read_device = 0;

        retry_cnt = 0;
        do {
#ifdef SDIO_HOST_TX_RX_USE_DMA
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#ifdef SDIO_HOST_TX_RX_USE_DMA
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[dld programmer],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******reread programmer preread,max retry=%d", RETRY_CNT_MAX);
            continue;
        }
        SDIO_HOST_TRACE(0, "------rx download programmer preread");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);
        break;
    } while (1);

    //download programmer: prehead
    do {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        length = sizeof(programmer_device_prehead);
        memcpy(buf, programmer_device_prehead, length);

        SDIO_HOST_TRACE(0, "------tx download programmer prehead");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
        dma_txrx_done = 0;
#endif
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
        while (!dma_txrx_done) {
            SDIO_HOST_DELAY_US(10);
        }
        dma_txrx_done = 0;
#endif
        timeout_cnt = 0;
        while ((HAL_SDIO_ERR_NONE == ret) && (!enable_read_device) && (timeout_cnt <= TIMEOUT_TIME)) {
            timeout_cnt++;
            SDIO_HOST_TRACE(0, "------wait device int");
            SDIO_HOST_DELAY_MS(50);
        }
        if (timeout_cnt >= TIMEOUT_TIME) {
            SDIO_HOST_DELAY_MS(5);
            continue;
        }
        enable_read_device = 0;

        retry_cnt = 0;
        do {
#ifdef SDIO_HOST_TX_RX_USE_DMA
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#ifdef SDIO_HOST_TX_RX_USE_DMA
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[dld programmer],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend programmer prehead,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx download programmer prehead reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);
        break;
    } while (1);

    //download programmer: head
    do {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        length = sizeof(programmer_device_head);
        memcpy(buf, programmer_device_head, length);

        SDIO_HOST_TRACE(0, "------tx download programmer head");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
        dma_txrx_done = 0;
#endif
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
        while (!dma_txrx_done) {
            SDIO_HOST_DELAY_US(10);
        }
        dma_txrx_done = 0;
#endif
        timeout_cnt = 0;
        while ((HAL_SDIO_ERR_NONE == ret) && (!enable_read_device) && (timeout_cnt <= TIMEOUT_TIME)) {
            timeout_cnt++;
            SDIO_HOST_TRACE(0, "------wait device int");
            SDIO_HOST_DELAY_MS(50);
        }
        if (timeout_cnt >= TIMEOUT_TIME) {
            SDIO_HOST_DELAY_MS(5);
            continue;
        }
        enable_read_device = 0;

        retry_cnt = 0;
        do {
#ifdef SDIO_HOST_TX_RX_USE_DMA
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#ifdef SDIO_HOST_TX_RX_USE_DMA
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[dld programmer],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend programmer head,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx download programmer head reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);
        break;
    } while (1);

    //download programmer:body
    while (code_length) {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        if ((tx_size < 4) || (tx_size % 4)) {
            SDIO_HOST_TRACE(2, "%s:%d", __func__, __LINE__);
            ASSERT((tx_size >= 4), "******sdio device buf size cannot be less than 4,size:%d", tx_size);
            ASSERT(!(tx_size % 4), "******sdio device buf size must be a multiple of 4,size:%d", tx_size);
        }

        retry_cnt = 0;
        do {
            //The previous packet of data is sent correctly, and the next packet of data is sent
            if (code_length < tx_size) {
                length = code_length;
            } else {
                length = tx_size;
            }

            memcpy(buf, data_p, length);

            SDIO_HOST_TRACE(0, "------tx download programmer data");
            SDIO_HOST_DUMP8("%02X ", buf, 16);
#ifdef SDIO_HOST_TX_RX_USE_DMA
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            retry_cnt++;
            SDIO_HOST_TRACE(2, "------sdio cmd53 write complete---,rsp=0x%X,retry=%d", response_r5, retry_cnt);

            //The last packet needs to read the data once
            if (!(code_length - length)) {
                timeout_cnt = 0;
                while ((HAL_SDIO_ERR_NONE == ret) && (!enable_read_device) && (timeout_cnt <= TIMEOUT_TIME)) {
                    timeout_cnt++;
                    SDIO_HOST_TRACE(0, "------wait device int");
                    SDIO_HOST_DELAY_MS(50);
                }
                if (timeout_cnt >= TIMEOUT_TIME) {
                    SDIO_HOST_DELAY_MS(5);
                    continue;
                }
                enable_read_device = 0;
#ifdef SDIO_HOST_TX_RX_USE_DMA
                dma_txrx_done = 0;
#endif
                ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#ifdef SDIO_HOST_TX_RX_USE_DMA
                while (!dma_txrx_done) {
                    SDIO_HOST_DELAY_US(10);
                }
                dma_txrx_done = 0;
#endif
                SDIO_HOST_TRACE(0, "------rx download programmer data reply");
                SDIO_HOST_DUMP8("%02X ", buf, real_read_len);
            }
            break;
        } while ((ret != HAL_SDIO_ERR_NONE) && (retry_cnt <= RETRY_CNT_MAX));

        if ((ret != HAL_SDIO_ERR_NONE) || (retry_cnt >= RETRY_CNT_MAX)) {
            ASSERT(0, "******%s:%d,data tx error", __func__, __LINE__);
        } else {
            SDIO_HOST_TRACE(0, "------data tx success");
        }

        code_length -= length;
        data_p += length;
        tx_cnt++;
        tx_data_cnt += length;
        SDIO_HOST_TRACE(3, "------sdio host tx programmer size:%d/%d,cnt:%d", tx_data_cnt, code_length_backup, tx_cnt);
    }

    //download programmer: tail
    do {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        length = sizeof(programmer_device_tail);
        memcpy(buf, programmer_device_tail, length);

        SDIO_HOST_TRACE(0, "------tx download programmer tail");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
        dma_txrx_done = 0;
#endif
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#ifdef SDIO_HOST_TX_RX_USE_DMA
        while (!dma_txrx_done) {
            SDIO_HOST_DELAY_US(10);
        }
        dma_txrx_done = 0;
#endif
        SDIO_HOST_TRACE(0, "------tx download programmer tail ok(No need to read the response)");

        /*
        timeout_cnt = 0;
        while ((HAL_SDIO_ERR_NONE == ret) && (!enable_read_device) && (timeout_cnt <= TIMEOUT_TIME)) {
            timeout_cnt++;
            SDIO_HOST_TRACE(0, "------wait device int");
            SDIO_HOST_DELAY_MS(50);
        }
        if (timeout_cnt >= TIMEOUT_TIME) {
            SDIO_HOST_DELAY_MS(5);
            continue;
        }
        enable_read_device = 0;

        retry_cnt = 0;
        do {
#ifdef SDIO_HOST_TX_RX_USE_DMA
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#ifdef SDIO_HOST_TX_RX_USE_DMA
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[dld programmer],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend programmer tail,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx download programmer tail reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);*/
        break;
    } while (1);

    SDIO_HOST_TRACE(0, "------programmer has been downloaded successfully");
    SDIO_HOST_TRACE(0, "  ");
}

#define MAX_DUMP_LEN    16
void sdio_host_programmer_test(void)
{
    uint32_t i;
    uint8_t  response_r5;
    uint8_t  buf_cnt = 0;
    uint8_t  capability;
    uint8_t  bus_speed_mode;
    uint16_t device_rx_buf_len_max;
    uint16_t real_write_len = 0;
    uint16_t blocksize;
    uint16_t *write_p = (uint16_t *)buf;
    struct HAL_SDIO_HOST_CONFIG_T sdio_cfg;
    enum HAL_SDIO_ERR err;

    SDIO_HOST_TRACE(0, "  ");
    SDIO_HOST_TRACE(0, "------sdio host download programmer test started------");
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
    SDIO_HOST_TRACE(0, "------sdio host runs in dma transceiver non-blocking/callback mode");
#elif defined(SDIO_HOST_TX_RX_USE_DMA) && defined(SDIO_HOST_POLLING_MODE)
    SDIO_HOST_TRACE(0, "------sdio host runs in dma transceiver blocking mode");
#else
    SDIO_HOST_TRACE(0, "------sdio host runs in non-dma transceiver blocking mode");
#endif
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
    SDIO_HOST_TRACE(0, "   ");
    SDIO_HOST_TRACE(1, "CPU frequency changed to: %uM", hal_sys_timer_calc_cpu_freq(5, 0) / 1000000);
    SDIO_HOST_DELAY_MS(5);//For palladium and chip simulation:wait device run first,2021-05-15

    memset(&sdio_cfg, 0, sizeof(sdio_cfg));
    sdio_cfg.yield = 0;
#ifdef SDIO_HOST_TX_RX_USE_DMA
    sdio_cfg.dma_en = 1;
#else
    sdio_cfg.dma_en = 0;
#endif
    sdio_cfg.ddr_mode = 0;//ip does not support
    sdio_cfg.func_en = 1;
    sdio_cfg.send_abort = 1;
    sdio_cfg.func1_only = 1;
    sdio_cfg.async_int_en = 1;
    sdio_cfg.set_func_blks = 1;
    sdio_cfg.volt_switch = 1;
    sdio_cfg.blocking_init_en = 1;
    sdio_cfg.block_size = 256;
    sdio_cfg.bus_speed = 48 * 1000 * 1000;
    sdio_cfg.bus_width = 4;
    sdio_cfg.callback = &sdio_host_programmer_test_callback;

    err = hal_sdio_host_open(SDIO_HOST_ID, &sdio_cfg);
    if (err) {
        SDIO_HOST_TRACE(0, "******hal_sdio_host_open error:%d", err);
        return;
    }
    hal_sdio_get_block_size(SDIO_HOST_ID, HAL_SDIO_FUNC_1, &blocksize);
    SDIO_HOST_TRACE(1, "------sdio block size:%d", blocksize);
    hal_sdio_get_capability(SDIO_HOST_ID, &capability);
    SDIO_HOST_TRACE(1, "------sdio device capability:0x%X", capability);
    hal_sdio_get_bus_speed(SDIO_HOST_ID, &bus_speed_mode);
    SDIO_HOST_TRACE(1, "------sdio speed mode:%d", bus_speed_mode);
    SDIO_HOST_TRACE(1, "------sdio bus speed:%d", hal_sdio_get_host_speed(SDIO_HOST_ID));
    SDIO_HOST_TRACE(TR_ATTR_NO_TS | TR_ATTR_NO_ID, " ");
    SDIO_HOST_TRACE(TR_ATTR_NO_TS | TR_ATTR_NO_ID, " ");
    SDIO_HOST_TRACE(TR_ATTR_NO_TS | TR_ATTR_NO_ID, " ");

#ifdef SDIO_DOWNLOAD_USE_EXT_DRV
    uint32_t code_size;
    struct SDIO_DOWNLOAD_CONFIG_T download_cfg;

    memset(&download_cfg, 0, sizeof(download_cfg));
    download_cfg.aligned_buf = buf;
    download_cfg.buf_size = BUF_SIZE;
    download_cfg.device_ver = 0;
    download_cfg.device_id = SDIO_DOWNLOAD_DEVICE_ID_2005;

    sdio_download_init(SDIO_HOST_ID, &download_cfg);

    code_size = (__sdio_data_end - __sdio_data_start) * sizeof(__sdio_data_start[0]);
    sdio_download_programmer((uint8_t *)__sdio_data_start, code_size);
#else
    sdio_send_programmer();
#endif

    SDIO_HOST_DELAY_MS(200);//Wait for the device to run for a while
    while (1) {
        //---------------------------read test----------------------------------
wait_device_int:
        SDIO_HOST_TRACE(0, "------The host actively sends an interrupt to the device");
        hal_sdio_host_gen_int_to_device(SDIO_HOST_ID);
        //There is no need to post this from today onwards, because it is processed in the open function,2021-06-25
        //hal_sdio_set_func_abort(SDIO_HOST_ID, 1); //In order to get the asynchronous interrupt sent by the device
        SDIO_HOST_TRACE(0, "------wait device int");
        i = 0;
        while (!enable_read_device) {
            SDIO_HOST_DELAY_MS(1);

            i++;
            if (i >= 1000) {  //1s timeout
                goto wait_device_int;
            }
        }
        enable_read_device = 0;
        ASSERT(real_read_len && (real_read_len <= BUF_SIZE), "%s:%d,sdio host get device tx buf len:%d", __func__, __LINE__, real_read_len);
        memset(buf, 0xAA, sizeof(buf));
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, 0,
                                &response_r5, 1, (uint8_t *)buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        while (!dma_txrx_done) {
            SDIO_HOST_DELAY_US(10);
        }
        dma_txrx_done = 0;
#endif
        SDIO_HOST_TRACE(1, "------sdio cmd53 read complete------,rsp=0x%X", response_r5);

        SDIO_HOST_TRACE(0, "------dump data start------");
        write_p = (uint16_t *)buf;
        for (; write_p < (uint16_t *)(buf + real_read_len); write_p += MAX_DUMP_LEN) {
            SDIO_HOST_DUMP16("%04X ", write_p, MAX_DUMP_LEN);
        }
        SDIO_HOST_TRACE(0, "------dump data complete------");

        //----------------------------write test--------------------------------
        //write
        write_p = (uint16_t *)buf;
        for (i = 0; i < BUF_SIZE / 2; i++) {
            write_p[i] = i;
        }

wait_buf_cnt:
        if (!buf_cnt) {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &device_rx_buf_len_max);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, device_rx_buf_len_max);
        }
        if (BUF_SIZE < device_rx_buf_len_max) {
            SDIO_HOST_TRACE(2, "%s:%d", __func__, __LINE__);
            ASSERT(0, "******sdio host buf is too short %d ,len at least %d", BUF_SIZE, device_rx_buf_len_max);
        }

        if (buf_cnt) {
            real_write_len += 2;
            SDIO_HOST_TRACE(1, "------sdio host tx data size:%d", real_write_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            //hal_dma_sync_for_device(buf, sizeof(buf));
            hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, real_write_len,
                                    &response_r5, 1, (uint8_t *)buf, real_write_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 write complete---,rsp=0x%X,buf_cnt=%d", response_r5, buf_cnt);
            buf_cnt--;
        } else {
            SDIO_HOST_TRACE(1, "******sdio device rx buf cnt:%d", buf_cnt);
            SDIO_HOST_DELAY_MS(100);
            goto wait_buf_cnt;
        }

        if (real_write_len >= device_rx_buf_len_max) {
            real_write_len = 0;
        }
        SDIO_HOST_DELAY_MS(200);//wait for write complete
    }
}

#endif

