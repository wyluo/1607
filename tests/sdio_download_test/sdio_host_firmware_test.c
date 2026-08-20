/***************************************************************************
 *
 * Copyright 2015-2021 BES.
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
#ifdef SDIO_HOST_FIRMWARE_TEST

#include <string.h>
#include <stdlib.h>
#include "hal_sdio_host.h"
#include "sdio_download.h"
#include "hal_bootmode.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "tool_msg.h"
#include "crc_c.h"
#include "pmu.h"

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
#define SDIO_DOWNLOAD_USE_EXT_DRV
#define SDIO_HOST_TX_RX_USE_DMA
//#define SDIO_HOST_POLLING_MODE
//#define SDIO_HOST_OPEN_CLOSE_TEST

//#define ENABLE_PEAK_BW_TX_TEST
//#define ENABLE_PEAK_BW_RX_TEST
//#define PEAK_DATA_SIZE_MIN      1600

//#define ENABLE_FT_TEST
#define FT_TEST_CNT_MAX             5
#define TEST_RES_PASSED             (0x9A55)
#define TEST_RES_FAILED             (0xFA11)
#define TEST_RESULT_ADDR            0x400000F4
#define HW_WRITE_REG(_Reg,_Value)   (*((volatile uint32_t*)(_Reg)) = (uint32_t)(_Value))
#define HW_READ_REG(_Reg)           (*((volatile uint32_t*)(_Reg)))
#define FT_TEST_CLR                 HW_WRITE_REG(TEST_RESULT_ADDR,0)
#define FT_TEST_PASS                HW_WRITE_REG(TEST_RESULT_ADDR,TEST_RES_PASSED)
#define FT_TEST_FAIL                HW_WRITE_REG(TEST_RESULT_ADDR,TEST_RES_FAILED)
#define READ_FT_TEST_RESULT         HW_READ_REG(TEST_RESULT_ADDR)

//#define BOARD_POWER_ON
//#define POWER_DOWN_SLEEP_TEST
//#define SDIO_DEVICE_RE_ENUM_TEST    //SDIO device repeated enumeration test

//#define ENABLE_TX_SELF_INCREASE

#define SDIO_DEVICE_RX_2005_WORKAROUND
#define SDIO_DEVICE_RX_LEN_WORKAROUND   64  //!!! 2002=64; 2005=512

#if defined(ENABLE_PEAK_BW_TX_TEST) && defined(ENABLE_PEAK_BW_RX_TEST)
    #error "tx and rx cannot be performed at the same time during sdio peak rate test"
#endif
//---------------------------------firmware download----------------------------
#define BUF_SIZE                49152
#define RETRY_CNT_MAX           3
#define TIMEOUT_TIME            5

#define FRAME_HEADER_SIZE       0x04
#define CODE_DATA_USELESS_SIZE  0x04
/****frame header code****/
#define FRAME_HEADER_REPLY                  0xB0
#define FRAME_HEADER_DOWNLOAD_INFO          0xB1
#define FRAME_HEADER_DOWNLOAD_DATA          0xB2
#define FRAME_HEADER_DOWNLOAD_END           0xB3
#define FRAME_HEADER_RUN_CODE               0xB4
#define FRAME_HEADER_SYS_REBOOT             0xB5
#define FRAME_HEADER_SYS_SHUTDOWN           0xB6
#define FRAME_HEADER_SYS_FLASH_BOOT         0xB7
#define FRAME_HEADER_SYS_SET_BOOT_MODE      0xB8
#define FRAME_HEADER_SYS_CLR_BOOT_MODE      0xB9
#define FRAME_HEADER_SYS_GET_BOOT_MODE      0xBA

struct FRAME_STRUCTURE_T {
    uint8_t type;
    uint8_t frame_num;
    uint16_t len;
    uint32_t payload;
};

struct sdio_msg_hdr_t {
    uint8_t type;
    uint8_t seq;
    uint16_t len;
};

struct sdio_msg_replay_t {
    uint32_t replay;
};

struct sdio_firmware_info_t {
    uint32_t len;
    uint32_t addr;
};

struct sdio_download_firmware_t {
    uint32_t addr;
    uint8_t data[0];
};

struct sdio_firmware_crc_t {
    uint32_t crc32;
};

struct sdio_run_firmware_t {
    uint32_t addr;
};

struct sdio_boot_mode_t {
    uint32_t boot_mode;
};

#define SDIO_MSG_TOTAL_LEN(msg)  (sizeof(struct sdio_msg_hdr_t) + ((struct sdio_msg_hdr_t )(msg)).len)

extern uint32_t __sdio_data_start[];
extern uint32_t __sdio_data_end[];
static uint8_t  frame_num = 0;
static volatile uint8_t enable_read_device = 0;
static uint16_t real_read_len = 0;
static uint8_t __attribute__((aligned(4))) buf[BUF_SIZE];
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
    static volatile uint8_t dma_txrx_done = 0;
#endif
#ifdef ENABLE_FT_TEST
    static uint8_t ft_test_start = 0;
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

#ifdef ENABLE_FT_TEST
    if (ft_test_start) {
        ft_test_start = 0;
        FT_TEST_FAIL;
    }
#endif
}

static void hal_sdio_host_func_int(enum HAL_SDIO_FUNC_NUM_T func_num)
{
#ifndef ENABLE_PEAK_BW_RX_TEST
    SDIO_HOST_TRACE(1, "------host has received device func%d int", func_num);
#endif
    uint8_t int_data_lsb = 0;
    uint8_t int_data_hsb = 0;
    #define SDIO_FUNC1_INT_VALUE1       0x0
    #define SDIO_FUNC1_INT_VALUE2       0x1

    hal_sdio_io_rw_direct(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, func_num, SDIO_FUNC1_INT_VALUE1, 0, &int_data_lsb);
    hal_sdio_io_rw_direct(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, func_num, SDIO_FUNC1_INT_VALUE2, 0, &int_data_hsb);

    enable_read_device = 1;
    real_read_len = ((uint16_t)(int_data_hsb << 8)) + int_data_lsb;
#ifndef ENABLE_PEAK_BW_RX_TEST
    SDIO_HOST_TRACE(1, "------sdio host read real len:%d", real_read_len);
#endif
}

#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
static void hal_sdio_host_dma_tx_done(uint32_t remain_size, uint32_t error)
{
#ifndef ENABLE_PEAK_BW_TX_TEST
    SDIO_HOST_TRACE(0, "------host dma tx done");
#endif

    dma_txrx_done = 1;
}

static void hal_sdio_host_dma_rx_done(uint32_t remain_size, uint32_t error)
{
#ifndef ENABLE_PEAK_BW_RX_TEST
    SDIO_HOST_TRACE(0, "------host dma rx done");
#endif

    //hal_dma_sync_for_cpu(data_buff, sizeof(data_buff));
    dma_txrx_done = 1;
}
#endif

static struct HAL_SDIO_HOST_CB_T sdio_host_download_test_callback = {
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

POSSIBLY_UNUSED static void sdio_send_reboot_cmd(void)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct sdio_msg_hdr_t header;
    struct FRAME_STRUCTURE_T *pframe;

    do {
        header.type = FRAME_HEADER_SYS_REBOOT;
        header.seq = frame_num;
        header.len = 0;
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx sys reboot command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[sys reboot],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend sys reboot command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx sys reboot reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------sys reboot message was sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
    } while (1);
}

POSSIBLY_UNUSED static void sdio_send_shutdown_cmd(void)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct sdio_msg_hdr_t header;
    struct FRAME_STRUCTURE_T *pframe;

    do {
        header.type = FRAME_HEADER_SYS_SHUTDOWN;
        header.seq = frame_num;
        header.len = 0;
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx sys shutdown command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[sys shutdown],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend sys shutdown command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx sys shutdown reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------sys shutdown message was sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
    } while (1);
}

POSSIBLY_UNUSED static void sdio_send_flashboot_cmd(void)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct sdio_msg_hdr_t header;
    struct FRAME_STRUCTURE_T *pframe;

    do {
        header.type = FRAME_HEADER_SYS_FLASH_BOOT;
        header.seq = frame_num;
        header.len = 0;
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx sys flashboot command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[sys flashboot],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend sys flashboot command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx sys flashboot reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------sys flashboot message was sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
    } while (1);
}

POSSIBLY_UNUSED static void sdio_send_setbootmode_command(uint32_t bootmode)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct sdio_msg_hdr_t header;
    struct FRAME_STRUCTURE_T *pframe;
    struct sdio_boot_mode_t device_boot_mode;

    device_boot_mode.boot_mode = bootmode;
    do {
        header.type = FRAME_HEADER_SYS_SET_BOOT_MODE;
        header.seq = frame_num;
        header.len = sizeof(struct sdio_boot_mode_t);
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        memcpy(buf + sizeof(struct sdio_msg_hdr_t), (uint8_t *)&device_boot_mode, sizeof(struct sdio_boot_mode_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx sys setbootmode command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[sys setbootmode],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend sys setbootmode command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx sys setbootmode reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------sys setbootmode message was sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
    } while (1);
}

POSSIBLY_UNUSED static void sdio_send_clrbootmode_command(uint32_t bootmode)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct sdio_msg_hdr_t header;
    struct FRAME_STRUCTURE_T *pframe;
    struct sdio_boot_mode_t device_boot_mode;

    device_boot_mode.boot_mode = bootmode;
    do {
        header.type = FRAME_HEADER_SYS_CLR_BOOT_MODE;
        header.seq = frame_num;
        header.len = sizeof(struct sdio_boot_mode_t);
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        memcpy(buf + sizeof(struct sdio_msg_hdr_t), (uint8_t *)&device_boot_mode, sizeof(struct sdio_boot_mode_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx sys clrbootmode command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[sys clrbootmode],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend sys clrbootmode command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx sys clrbootmode reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------sys clrbootmode message was sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
    } while (1);
}

POSSIBLY_UNUSED static void sdio_send_getbootmode_command(uint32_t *bootmode)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length;
    uint32_t length_fake;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct sdio_msg_hdr_t header;
    struct FRAME_STRUCTURE_T *pframe;

    do {
        header.type = FRAME_HEADER_SYS_GET_BOOT_MODE;
        header.seq = frame_num;
        header.len = 0;
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx sys getbootmode command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
#ifdef SDIO_DEVICE_RX_2005_WORKAROUND
        length_fake = length > SDIO_DEVICE_RX_LEN_WORKAROUND ? length : SDIO_DEVICE_RX_LEN_WORKAROUND;
#else
        length_fake = length;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length_fake);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[sys getbootmode],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend sys getbootmode command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx sys getbootmode reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx data
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                *bootmode = pframe->payload;
                SDIO_HOST_TRACE(1, "------get boot mode    :0x%X", (uint32_t)*bootmode);
                SDIO_HOST_TRACE(0, "------sys getbootmode successfully");
                break;
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
    } while (1);
}

POSSIBLY_UNUSED static void hal_get_code_info(const uint8_t *data, uint32_t data_len, uint32_t *load_addr, uint32_t *crc32)
{
    uint8_t buffer[16];
    struct exec_struct_t exec_struct;
    uint32_t exec_addr_last4byte;
    uint32_t crc = 0;

    crc = crc32_c(crc, (uint8_t *)data, data_len - CODE_DATA_USELESS_SIZE);

    //read entry,param,sp,exec_addr
    memcpy((uint8_t *)buffer, (uint8_t *)data, sizeof(exec_struct));
    exec_struct.entry       = ((struct exec_struct_t *)buffer)->entry;//PC
    exec_struct.param       = ((struct exec_struct_t *)buffer)->param;
    exec_struct.sp          = ((struct exec_struct_t *)buffer)->sp;
    exec_struct.exec_addr   = ((struct exec_struct_t *)buffer)->exec_addr;//load addr

    SDIO_HOST_TRACE(0, "----------------------------------------");
    SDIO_HOST_TRACE(1, "exec_struct.entry    :0x%08X", exec_struct.entry);
    SDIO_HOST_TRACE(1, "exec_struct.param    :0x%08X", exec_struct.param);
    SDIO_HOST_TRACE(1, "exec_struct.sp       :0x%08X", exec_struct.sp);
    SDIO_HOST_TRACE(1, "exec_struct.exec_addr:0x%08X", exec_struct.exec_addr);

    exec_addr_last4byte = (*((uint32_t *)(data + data_len - 4)));
    SDIO_HOST_TRACE(1, "exec_addr_last4byte  :0x%08X", exec_addr_last4byte);
    if ((!exec_struct.exec_addr) || (exec_struct.exec_addr != exec_addr_last4byte)) {
        exec_struct.exec_addr = exec_addr_last4byte;
        SDIO_HOST_TRACE(0, "exec_addr_last4byte covered exec_struct.exec_addr");
    }
    SDIO_HOST_TRACE(1, "final exec_struct.exec_addr:0x%08X", exec_struct.exec_addr);
    SDIO_HOST_TRACE(0, "----------------------------------------");

    *load_addr = exec_struct.exec_addr;
    *crc32 = crc;
}

POSSIBLY_UNUSED static void sdio_firmware_download(void)
{
    enum HAL_SDIO_ERR ret;
    uint8_t  response_r5;
    uint8_t  last_frame_num = 0;
    uint32_t length = 0;
    uint32_t length_fake = 0;
    uint32_t code_length = 0;
    uint8_t  retry_cnt;
    uint8_t  timeout_cnt = 0;
    uint8_t  buf_cnt = 0;
    uint16_t tx_size = 0;
    uint16_t tx_cnt = 0;
    uint32_t tx_data_cnt = 0;
    uint32_t firmware_size;
    uint8_t *data_p;

    struct FRAME_STRUCTURE_T *pframe;
    struct sdio_msg_hdr_t header;
    struct sdio_firmware_info_t fw_info;
    struct sdio_download_firmware_t download_addr;
    struct sdio_firmware_crc_t crc32_t;
    struct sdio_run_firmware_t run_addr;

    firmware_size = (__sdio_data_end - __sdio_data_start) * sizeof(__sdio_data_start[0]);

    hal_get_code_info((uint8_t *)__sdio_data_start, firmware_size, &fw_info.addr, &crc32_t.crc32);
    SDIO_HOST_TRACE(1, "------load addr  :0x%08X", fw_info.addr);
    SDIO_HOST_TRACE(1, "------data crc   :0x%08X", crc32_t.crc32);
    code_length = firmware_size - CODE_DATA_USELESS_SIZE;
    SDIO_HOST_TRACE(1, "------code size  :%d", code_length);

    fw_info.len = code_length;
    data_p = (uint8_t *)__sdio_data_start;

    //wait device download firmware ready
    do {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        header.type = FRAME_HEADER_DOWNLOAD_INFO;
        header.seq = frame_num;
        header.len = sizeof(struct sdio_firmware_info_t);
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        memcpy(buf + sizeof(struct sdio_msg_hdr_t), (uint8_t *)&fw_info, sizeof(struct sdio_firmware_info_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx download firmware info");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
#ifdef SDIO_DEVICE_RX_2005_WORKAROUND
        length_fake = length > SDIO_DEVICE_RX_LEN_WORKAROUND ? length : SDIO_DEVICE_RX_LEN_WORKAROUND;
#else
        length_fake = length;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length_fake);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[dld firmware],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend firmware info,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx download firmware info reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------sdio device download firmware is ready");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
        SDIO_HOST_DELAY_MS(500);
    } while (1);

    //download firmware
    download_addr.addr = fw_info.addr;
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
            if ((code_length + sizeof(struct sdio_msg_hdr_t) + sizeof(struct sdio_download_firmware_t)) < tx_size) {
                length = code_length + sizeof(struct sdio_download_firmware_t);
            } else {
                length = tx_size - sizeof(struct sdio_msg_hdr_t);
            }

            header.type = FRAME_HEADER_DOWNLOAD_DATA;
            header.seq = frame_num;
            header.len = length;
            last_frame_num = frame_num;
            frame_num++;

            memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
            memcpy(buf + sizeof(struct sdio_msg_hdr_t), &download_addr.addr, sizeof(struct sdio_download_firmware_t));
            length -= sizeof(struct sdio_download_firmware_t);//real data length
            memcpy(buf + sizeof(struct sdio_msg_hdr_t) + sizeof(struct sdio_download_firmware_t), data_p, length);
            length = SDIO_MSG_TOTAL_LEN(header);

            SDIO_HOST_TRACE(0, "------tx download firmware data");
            SDIO_HOST_DUMP8("%02X ", buf, 16);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            //hal_dma_sync_for_device(buf, sizeof(buf));
#ifdef SDIO_DEVICE_RX_2005_WORKAROUND
            length_fake = length > SDIO_DEVICE_RX_LEN_WORKAROUND ? length : SDIO_DEVICE_RX_LEN_WORKAROUND;
#else
            length_fake = length;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length_fake);
            length -= (sizeof(struct sdio_msg_hdr_t) + sizeof(struct sdio_download_firmware_t));//real tx code size=remove frame head and data head
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 write complete---,rsp=0x%X,retry=%d", response_r5, retry_cnt);
            retry_cnt++;

            //wait device
            SDIO_HOST_DELAY_MS(200);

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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(0, "------rx download firmware data reply");
            SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

            //check device rx status
            pframe = (struct FRAME_STRUCTURE_T *)buf;
            if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
                if (pframe->len) {
                    if (pframe->payload == ERR_NONE) {
                        SDIO_HOST_TRACE(1, "------sdio device rx firmware frame ok");
                        break;
                    } else {
                        SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                    }
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
                SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
            }
            SDIO_HOST_DELAY_MS(500);
        } while ((ret != HAL_SDIO_ERR_NONE) && (retry_cnt <= RETRY_CNT_MAX));

        if ((ret != HAL_SDIO_ERR_NONE) || (retry_cnt >= RETRY_CNT_MAX)) {
            ASSERT(0, "******%s:%d,data tx error", __func__, __LINE__);
        } else {
            SDIO_HOST_TRACE(0, "------data tx success");
        }

        code_length -= length;
        data_p += length;
        download_addr.addr += length;
        tx_cnt++;
        tx_data_cnt += length;
        SDIO_HOST_TRACE(2, "------sdio host tx fw size:%d/%d,cnt:%d", tx_data_cnt, fw_info.len, tx_cnt);
    }

    //Notify Device:The firmware download is complete
    do {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        header.type = FRAME_HEADER_DOWNLOAD_END;
        header.seq = frame_num;
        header.len = sizeof(struct sdio_firmware_crc_t);
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        memcpy(buf + sizeof(struct sdio_msg_hdr_t), (uint8_t *)&crc32_t.crc32, sizeof(struct sdio_firmware_crc_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx download firmware complete command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
#ifdef SDIO_DEVICE_RX_2005_WORKAROUND
        length_fake = length > SDIO_DEVICE_RX_LEN_WORKAROUND ? length : SDIO_DEVICE_RX_LEN_WORKAROUND;
#else
        length_fake = length;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length_fake);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[firmware complete],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend firmware complete command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx download firmware complete reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------firmware download complete message was sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
        SDIO_HOST_DELAY_MS(500);
    } while (1);

    //Notify Device:Run firmware
    run_addr.addr = fw_info.addr;
    SDIO_HOST_TRACE(1, "------firmware load addr:0x%X", run_addr.addr);
    do {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &tx_size);
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                SDIO_HOST_DELAY_MS(10);
            }
        } while (!buf_cnt);

        header.type = FRAME_HEADER_RUN_CODE;
        header.seq = frame_num;
        header.len = sizeof(struct sdio_run_firmware_t);
        last_frame_num = frame_num;
        frame_num++;

        memcpy(buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));
        memcpy(buf + sizeof(struct sdio_msg_hdr_t), (uint8_t *)&run_addr.addr, sizeof(struct sdio_run_firmware_t));
        length = SDIO_MSG_TOTAL_LEN(header);

        SDIO_HOST_TRACE(0, "------tx run firmware command");
        SDIO_HOST_DUMP8("%02X ", buf, length);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
#ifdef SDIO_DEVICE_RX_2005_WORKAROUND
        length_fake = length > SDIO_DEVICE_RX_LEN_WORKAROUND ? length : SDIO_DEVICE_RX_LEN_WORKAROUND;
#else
        length_fake = length;
#endif
        //hal_dma_sync_for_device(buf, sizeof(buf));
        ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1, buf, length_fake);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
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
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            ret = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len, &response_r5, 1, buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            SDIO_HOST_TRACE(2, "------sdio cmd53 read complete[run firmware],ret=%d,retry=%d", ret, retry_cnt);
            retry_cnt++;
            SDIO_HOST_DELAY_MS(10);
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt <= RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_HOST_DELAY_MS(5);
            SDIO_HOST_TRACE(1, "******resend run firmware command,max retry=%d", RETRY_CNT_MAX);
            continue;
        }

        SDIO_HOST_TRACE(0, "------rx run firmware command reply");
        SDIO_HOST_DUMP8("%02X ", buf, real_read_len);

        //check device rx status
        pframe = (struct FRAME_STRUCTURE_T *)buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (pframe->payload == ERR_NONE) {
                    SDIO_HOST_TRACE(1, "------run firmware message sent successfully");
                    break;
                } else {
                    SDIO_HOST_TRACE(1, "******pframe->payload  :0x%X", pframe->payload);
                }
            } else {
                SDIO_HOST_TRACE(1, "******pframe->len      :0x%X", pframe->len);
            }
        } else {
            SDIO_HOST_TRACE(1, "******pframe->type     :0x%X", pframe->type);
            SDIO_HOST_TRACE(1, "******pframe->frame_num:0x%X", pframe->frame_num);
        }
        SDIO_HOST_DELAY_MS(500);
    } while (1);

    SDIO_HOST_TRACE(0, "------firmware has been downloaded successfully and is already running");
}

#ifdef ENABLE_FT_TEST
static void ft_test_result_show(uint8_t err, uint8_t test_cnt, uint8_t test_mode,
                                uint32_t init_time, uint32_t dld_time, uint32_t transfer_time)
{
    if (err) {
        FT_TEST_FAIL;
        TRACE_NOTS(0, "  ");
        TRACE_NOTS(1, "        ***hal_sdio_io_rw_extended err:%d", err);
        TRACE_NOTS(0, "        |-----------------------------------|");
        TRACE_NOTS(0, "        |                                   |");
        TRACE_NOTS(0, "        |        FT test FAIL:0x%X        |", READ_FT_TEST_RESULT);
        TRACE_NOTS(0, "        |                                   |");
        TRACE_NOTS(0, "        |-----------------------------------|");
        TRACE_NOTS(0, "  ");
        TRACE_NOTS(0, "        ---test mode             :%s", test_mode ? "host tx" : "host rx");
        TRACE_NOTS(0, "        ---sdio bus speed        :%d", hal_sdio_get_host_speed(SDIO_HOST_ID));
        TRACE_NOTS(0, "        ---transfer count        :%d", FT_TEST_CNT_MAX);
        TRACE_NOTS(0, "        ---test result addr      :0x%X", TEST_RESULT_ADDR);
        TRACE_FLUSH();
        while (1);
    } else {
        if (test_cnt > FT_TEST_CNT_MAX) {
            TRACE_NOTS(0, "  ");
            TRACE_NOTS(0, "        |-----------------------------------|");
            TRACE_NOTS(0, "        |                                   |");
            if (READ_FT_TEST_RESULT != TEST_RES_FAILED) {//Check for errors in interrupts
                FT_TEST_PASS;
                TRACE_NOTS(0, "        |        FT test PASS:0x%X        |", READ_FT_TEST_RESULT);
            } else {
                TRACE_NOTS(0, "        |        FT test FAIL:0x%X        |", READ_FT_TEST_RESULT);
            }
            TRACE_NOTS(0, "        |                                   |");
            TRACE_NOTS(0, "        |-----------------------------------|");
            TRACE_NOTS(0, "  ");
            TRACE_NOTS(0, "        ---CPU freq              :%u", hal_sys_timer_calc_cpu_freq(5, 0));
            TRACE_NOTS(0, "        ---init time cost        :%uus", init_time);
            TRACE_NOTS(0, "        ---download fw time cost :%uus", dld_time);
            TRACE_NOTS(0, "        ---one transfer time cost:%uus", transfer_time);
            TRACE_NOTS(0, "        ---test mode             :%s", test_mode ? "host tx" : "host rx");
            TRACE_NOTS(0, "        ---sdio bus speed        :%d", hal_sdio_get_host_speed(SDIO_HOST_ID));
            TRACE_NOTS(0, "        ---transfer count        :%d", FT_TEST_CNT_MAX);
            TRACE_NOTS(0, "        ---test result addr      :0x%X", TEST_RESULT_ADDR);
            TRACE_FLUSH();
            while (1);
        }
    }
}
#endif

//--------------------------download and application test-----------------------
//#define ENABLE_WIFI_TXRX_TEST
#define MAX_DUMP_LEN    16
void sdio_host_firmware_test(void)
{
    POSSIBLY_UNUSED uint32_t i;
    uint8_t  response_r5;
    POSSIBLY_UNUSED uint8_t  buf_cnt = 0;
    uint8_t  capability;
    uint8_t  bus_speed_mode;
    POSSIBLY_UNUSED uint16_t device_rx_buf_len_max;
    POSSIBLY_UNUSED uint16_t real_write_len = 0;
    POSSIBLY_UNUSED uint16_t aligned_write_len = 0;
    uint16_t blocksize;
    POSSIBLY_UNUSED uint16_t *write_p = (uint16_t *)buf;
    POSSIBLY_UNUSED uint32_t device_boot_mode;
    struct HAL_SDIO_HOST_CONFIG_T sdio_cfg;
    POSSIBLY_UNUSED enum HAL_SDIO_ERR err;
    POSSIBLY_UNUSED uint8_t ft_test_cnt = 0;
    POSSIBLY_UNUSED uint32_t time_start, time[5];

#ifdef ENABLE_FT_TEST
    FT_TEST_CLR;
#endif

#ifdef BOARD_POWER_ON
#define BOARD_PWR_EN        HAL_GPIO_PIN_P8_4
#define BOARD_PWR_ON        HAL_GPIO_PIN_P8_5
#define BOARD_PWR_RESET     HAL_GPIO_PIN_P9_3
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_gpio[] = {
        {BOARD_PWR_EN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {BOARD_PWR_ON, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {BOARD_PWR_RESET, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux_gpio, ARRAY_SIZE(pinmux_gpio));
    hal_gpio_pin_set_dir(BOARD_PWR_EN, HAL_GPIO_DIR_OUT, 1);//output high
    hal_gpio_pin_set_dir(BOARD_PWR_ON, HAL_GPIO_DIR_OUT, 1);//output high
    SDIO_HOST_DELAY_MS(500);
    hal_gpio_pin_set_dir(BOARD_PWR_RESET, HAL_GPIO_DIR_OUT, 1);//output high
    SDIO_HOST_DELAY_MS(200);
    hal_gpio_pin_clr(BOARD_PWR_RESET);  //reset complete
    SDIO_HOST_DELAY_MS(1000);           //wait device init done
    SDIO_HOST_TRACE(0, "------sdio device has been turned on------");
#endif

    SDIO_HOST_TRACE(0, "  ");
    SDIO_HOST_TRACE(0, "------sdio host download firmware test started------");
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
    SDIO_HOST_TRACE(0, "------sdio host runs in dma transceiver non-blocking/callback mode");
#elif defined(SDIO_HOST_TX_RX_USE_DMA) && defined(SDIO_HOST_POLLING_MODE)
    SDIO_HOST_TRACE(0, "------sdio host runs in dma transceiver blocking mode");
#else
    SDIO_HOST_TRACE(0, "------sdio host runs in non-dma transceiver blocking mode");
#endif

#if defined(CHIP_BEST2005)
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_390M);//Otherwise, SDIO speed rate will be reduced
#else
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_208M);
#endif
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
    sdio_cfg.callback = &sdio_host_download_test_callback;

#ifdef SDIO_HOST_OPEN_CLOSE_TEST
    int8_t run_cnt = 5;
    do {
        err = hal_sdio_host_open(SDIO_HOST_ID, &sdio_cfg);
        if (err) {
            SDIO_HOST_TRACE(0, "******hal_sdio_host_open error:%d", err);
            return;
        }
        SDIO_HOST_TRACE(1, " ");
        SDIO_HOST_TRACE(1, " ");
        SDIO_HOST_TRACE(1, " ");
        hal_sdio_host_close(SDIO_HOST_ID);
        SDIO_HOST_TRACE(1, "------sdio host closed");
        SDIO_HOST_TRACE(1, "------Please restart the device within 1 seconds, remain: %d / 5", run_cnt);
        SDIO_HOST_TRACE(1, " ");
        SDIO_HOST_TRACE(1, " ");
        SDIO_HOST_TRACE(1, " ");
        SDIO_HOST_DELAY_MS(1000);
        run_cnt--;
    } while (run_cnt);
#endif
    time_start = hal_fast_sys_timer_get();
    err = hal_sdio_host_open(SDIO_HOST_ID, &sdio_cfg);
    if (err) {
        SDIO_HOST_TRACE(0, "******hal_sdio_host_open error:%d", err);
        return;
    }
    time[0] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);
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

#ifdef POWER_DOWN_SLEEP_TEST
    TRACE_FLUSH();
    return;
#endif

#ifdef SDIO_DOWNLOAD_USE_EXT_DRV
    uint32_t code_size;
    uint32_t load_addr;
    struct SDIO_DOWNLOAD_CONFIG_T download_cfg;

    memset(&download_cfg, 0, sizeof(download_cfg));
    download_cfg.aligned_buf = buf;
    download_cfg.buf_size = BUF_SIZE;
    download_cfg.device_ver = 2;//default c version
    download_cfg.device_id = SDIO_DOWNLOAD_DEVICE_ID_2002;

    sdio_download_init(SDIO_HOST_ID, &download_cfg);

    //This function is not supported on the real chip
    /*
    sdio_send_reboot_command();
    SDIO_HOST_DELAY_MS(100);

    SDIO_HOST_TRACE(0, "------sdio device will shutdown");
    sdio_send_shutdown_command();

    SDIO_HOST_TRACE(0, "------sdio device will boot from flash");
    sdio_send_flashboot_command();

    sdio_set_bootmode(device_boot_mode | HAL_SW_BOOTMODE_TEST_MODE);
    sdio_clr_bootmode(HAL_SW_BOOTMODE_TEST_MODE);
    */

    sdio_get_bootmode(&device_boot_mode);
    SDIO_HOST_TRACE(1, "---sdio device boot mode:0x%X", device_boot_mode);

    time_start = hal_fast_sys_timer_get();
    //download firmware
    code_size = (__sdio_data_end - __sdio_data_start) * sizeof(__sdio_data_start[0]);
    err = sdio_download_firmware((uint8_t *)__sdio_data_start, code_size);
    if (err) {
        SDIO_HOST_TRACE(1, "***sdio_download_firmware err:%d", err);
        TRACE_FLUSH();
        return;
    }

    //get code run addr
    err = sdio_get_download_info((uint8_t *)__sdio_data_start, code_size, &load_addr, NULL);
    if (err) {
        SDIO_HOST_TRACE(1, "***sdio_get_download_info err:%d", err);
        TRACE_FLUSH();
        return;
    }

    //run code
    err = sdio_run_firmware(load_addr);
    if (err) {
        SDIO_HOST_TRACE(1, "***sdio_run_firmware err:%d", err);
        TRACE_FLUSH();
        return;
    }
    time[1] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);
#else
    //reboot sdio device ,2021-07-28
    //sdio_send_reboot_cmd();
    //SDIO_HOST_DELAY_MS(100);

    //SDIO_HOST_TRACE(0, "------sdio device will shutdown");
    //sdio_send_shutdown_cmd();

    //SDIO_HOST_TRACE(0, "------sdio device will boot from flash");
    //sdio_send_flashboot_cmd();

    SDIO_HOST_DELAY_MS(2);//Wait for the rom program to run for a while,2022-01-19
    sdio_send_getbootmode_command(&device_boot_mode);
    SDIO_HOST_TRACE(1, "------sdio device boot mode:0x%X", device_boot_mode);
    //The following statement is not added when the formal chip is,2021-10-07
    /*
    sdio_send_setbootmode_command(device_boot_mode | HAL_SW_BOOTMODE_TEST_MODE);
    sdio_send_getbootmode_command(&device_boot_mode);
    SDIO_HOST_TRACE(1, "------sdio device boot mode:0x%X", device_boot_mode);
    sdio_send_clrbootmode_command(HAL_SW_BOOTMODE_TEST_MODE);
    sdio_send_getbootmode_command(&device_boot_mode);
    SDIO_HOST_TRACE(1, "------sdio device boot mode:0x%X", device_boot_mode);
    */

    time_start = hal_fast_sys_timer_get();

    //download firmware,Founded 100 years,2021-06-30
    sdio_firmware_download();
    time[1] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);
#endif

    TRACE_NOTS(0, "  ");
    TRACE_NOTS(0, "        *************************************");
    TRACE_NOTS(0, "        *                                   *");
    TRACE_NOTS(0, "        *                                   *");
    TRACE_NOTS(0, "        *  Start application communication  *");
    TRACE_NOTS(0, "        *                                   *");
    TRACE_NOTS(0, "        *                                   *");
    TRACE_NOTS(0, "        *************************************");
    TRACE_NOTS(0, "  ");

#ifdef ENABLE_FT_TEST
    ft_test_start = 1;
#else
    SDIO_HOST_TRACE(0, "------CPU freq              :%u", hal_sys_timer_calc_cpu_freq(5, 0));
    SDIO_HOST_TRACE(0, "------init time cost        :%uus", time[0]);
    SDIO_HOST_TRACE(0, "------download fw time cost :%uus", time[1]);
#endif

#if defined(ENABLE_PEAK_BW_TX_TEST)
    srand(hal_sys_timer_get());
#endif
    //Necessary delay, wait for device initialization to complete
#if defined(CHIP_BEST2005)
    SDIO_HOST_DELAY_MS(10);
#else
    SDIO_HOST_DELAY_MS(500);
#endif
    while (1) {
#ifdef ENABLE_WIFI_TXRX_TEST
        //---------------------------read test----------------------------------
        if (enable_read_device) {
            enable_read_device = 0;
            SDIO_HOST_TRACE(1, "------sdio host read real len:%d", real_read_len);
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
        }
#else
        //---------------------------read test----------------------------------
#ifndef ENABLE_PEAK_BW_TX_TEST
wait_device_int:
#ifndef ENABLE_PEAK_BW_RX_TEST
        SDIO_HOST_TRACE(0, "------The host actively sends an interrupt to the device");
#endif
        hal_sdio_host_gen_int_to_device(SDIO_HOST_ID);
        //There is no need to post this from today onwards, because it is processed in the open function,2021-06-25
        //hal_sdio_set_func_abort(SDIO_HOST_ID, 1); //In order to get the asynchronous interrupt sent by the device
#ifndef ENABLE_PEAK_BW_RX_TEST
        SDIO_HOST_TRACE(0, "------wait device int");
#endif
        i = 0;
        while (!enable_read_device) {
#ifndef ENABLE_PEAK_BW_RX_TEST
            SDIO_HOST_DELAY_MS(1);

            i++;
            if (i >= 1000) {  //1s timeout
                goto wait_device_int;
            }
#else
            goto wait_device_int;
#endif
        }
        enable_read_device = 0;
#ifndef ENABLE_PEAK_BW_RX_TEST
        ASSERT(real_read_len && (real_read_len <= BUF_SIZE), "%s:%d,sdio host get device tx buf len:%d", __func__, __LINE__, real_read_len);
        memset(buf, 0xAA, sizeof(buf));
#endif
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        dma_txrx_done = 0;
#endif
        time_start = hal_fast_sys_timer_get();
        err = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, real_read_len,
                                      &response_r5, 1, (uint8_t *)buf, real_read_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
        while (!dma_txrx_done) {
            //SDIO_HOST_DELAY_US(10);
        }
        dma_txrx_done = 0;
#endif
        time[2] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);

#ifdef ENABLE_FT_TEST
        ft_test_cnt++;
        ft_test_result_show(err, ft_test_cnt, HAL_SDIO_DEVICE_READ, time[0], time[1], time[2]);
#endif

#ifndef ENABLE_PEAK_BW_RX_TEST
        SDIO_HOST_TRACE(0, "------CPU freq     :%u", hal_sys_timer_calc_cpu_freq(5, 0));
        SDIO_HOST_TRACE(0, "------rx time cost :%uus", time[2]);
        SDIO_HOST_TRACE(0, "------real_read_len:%d", real_read_len);
        SDIO_HOST_TRACE(1, "------sdio cmd53 read complete------,rsp=0x%X", response_r5);
        SDIO_HOST_TRACE(0, "------dump data start------");

        write_p = (uint16_t *)buf;
#ifdef ENABLE_TX_SELF_INCREASE
        if (real_read_len <= blocksize) {
            if (real_read_len && (real_read_len % 4)) {
                write_p[real_read_len / 2] = 0xAAAA;
            }
        } else {
            memset(buf + real_read_len, 0xAA, 32);
        }
#endif
        for (; write_p < (uint16_t *)(buf + real_read_len); write_p += MAX_DUMP_LEN) {
            SDIO_HOST_DUMP16("%04X ", write_p, MAX_DUMP_LEN);
        }
        SDIO_HOST_TRACE(0, "------dump data complete------");
#endif
#endif
#endif

        //----------------------------write test--------------------------------
#ifndef ENABLE_PEAK_BW_RX_TEST
#ifndef ENABLE_PEAK_BW_TX_TEST
        //write
        write_p = (uint16_t *)buf;
        for (i = 0; i < BUF_SIZE / 2; i++) {
            write_p[i] = i;
        }
#endif

#ifndef ENABLE_WIFI_TXRX_TEST
wait_buf_cnt:
#endif
        if (!buf_cnt) {
            hal_sdio_host_get_func1_rx_buf_cfg(SDIO_HOST_ID, &buf_cnt, &device_rx_buf_len_max);
#ifndef ENABLE_PEAK_BW_TX_TEST
            SDIO_HOST_TRACE(2, "------sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, device_rx_buf_len_max);
#endif
        }
        if (BUF_SIZE < device_rx_buf_len_max) {
            SDIO_HOST_TRACE(2, "%s:%d", __func__, __LINE__);
            ASSERT(0, "******sdio host buf is too short %d ,len at least %d", BUF_SIZE, device_rx_buf_len_max);
        }

        if (buf_cnt) {
#ifdef ENABLE_PEAK_BW_TX_TEST
            real_write_len = PEAK_DATA_SIZE_MIN + rand() % 101; //generate random numbers between 1600 and 1700
            real_write_len = (real_write_len + 3) & (~3);       //Round up to a multiple of 4 bytes
#else
            real_write_len += 2;
            SDIO_HOST_TRACE(1, "------sdio host tx data size:%d", real_write_len);
#endif
            aligned_write_len = (real_write_len + 3) & (~3);    //Round up to a multiple of 4 bytes

#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            dma_txrx_done = 0;
#endif
            time_start = hal_fast_sys_timer_get();
            //hal_dma_sync_for_device(buf, sizeof(buf));
            err = hal_sdio_io_rw_extended(SDIO_HOST_ID, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, real_write_len,
                                          &response_r5, 1, (uint8_t *)buf, aligned_write_len);
#if defined(SDIO_HOST_TX_RX_USE_DMA) && !defined(SDIO_HOST_POLLING_MODE)
            while (!dma_txrx_done) {
                //SDIO_HOST_DELAY_US(10);
            }
            dma_txrx_done = 0;
#endif
            time[3] = FAST_TICKS_TO_US(hal_fast_sys_timer_get() - time_start);

#ifdef ENABLE_FT_TEST
            ft_test_cnt++;
            ft_test_result_show(err, ft_test_cnt, HAL_SDIO_DEVICE_WRITE, time[0], time[1], time[3]);
#endif

#ifndef ENABLE_PEAK_BW_TX_TEST
            SDIO_HOST_TRACE(0, "------CPU freq     :%u", hal_sys_timer_calc_cpu_freq(5, 0));
            SDIO_HOST_TRACE(0, "------tx time cost :%uus", time[3]);
            SDIO_HOST_TRACE(2, "------sdio cmd53 write complete---,rsp=0x%X,buf_cnt=%d", response_r5, buf_cnt);
#endif
            buf_cnt--;
        } else {
#ifndef ENABLE_PEAK_BW_TX_TEST
            SDIO_HOST_TRACE(1, "******sdio device rx buf cnt:%d", buf_cnt);
#endif
#ifndef ENABLE_WIFI_TXRX_TEST
#ifndef ENABLE_PEAK_BW_TX_TEST
            SDIO_HOST_DELAY_MS(100);
#endif
            goto wait_buf_cnt;
#endif
        }
#ifndef ENABLE_PEAK_BW_TX_TEST
        if (real_write_len >= device_rx_buf_len_max) {
            real_write_len = 0;
        }
#endif

#ifndef ENABLE_WIFI_TXRX_TEST
#ifndef ENABLE_PEAK_BW_TX_TEST
        SDIO_HOST_DELAY_MS(100);//wait for write complete
#endif
#endif
#endif

#ifdef SDIO_DEVICE_RE_ENUM_TEST
        TRACE_FLUSH();
        SDIO_HOST_TRACE(0, "  ");
        SDIO_HOST_TRACE(0, "------reset sdio device");
        hal_sdio_reset(SDIO_HOST_ID);
        SDIO_HOST_TRACE(0, "------wait device re-init done");
        SDIO_HOST_DELAY_MS(500);
        pmu_reboot();
#endif
    }
}

#endif

