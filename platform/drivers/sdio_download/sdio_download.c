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
#include "sdio_download.h"
#include "hal_bootmode.h"
#include "hal_sysfreq.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "tool_msg.h"
#include "crc_c.h"
#include <string.h>
#include <stdlib.h>
#ifdef RTOS
    #include "cmsis_os.h"
#endif

#ifdef SDIO_DOWNLOAD_DEBUG
    #define SDIO_DOWNLOAD_TRACE(n, s, ...)      TRACE(n, s, ##__VA_ARGS__)
    #define SDIO_DOWNLOAD_DUMP8(n, s, ...)      DUMP8(n, s, ##__VA_ARGS__)
    #define SDIO_DOWNLOAD_DUMP16(n, s, ...)     DUMP16(n, s, ##__VA_ARGS__)
    #define SDIO_DOWNLOAD_ASSERT(n, s, ...)     ASSERT(n, s , ##__VA_ARGS__)
#else
    #define SDIO_DOWNLOAD_TRACE(n, s, ...)      TRACE_DUMMY(n, s, ##__VA_ARGS__)
    #define SDIO_DOWNLOAD_DUMP8(n, s, ...)
    #define SDIO_DOWNLOAD_DUMP16(n, s, ...)
    #define SDIO_DOWNLOAD_ASSERT(n, s, ...)     ASSERT(n, s , ##__VA_ARGS__)
#endif

#if 1
    #define SDIO_DOWNLOAD_ERROR(n, s, ...)      TRACE(n, s , ##__VA_ARGS__)
#else
    #define SDIO_DOWNLOAD_ERROR(n, s, ...)      TRACE_DUMMY(n, s , ##__VA_ARGS__)
#endif

//---------------------------common function area: 1/3--------------------------
#define RETRY_CNT_MAX       3
#define TIMEOUT_MS_MAX      500

static uint16_t device_2002_rx_workaround[] = {
    0,  //a version chip
    0,  //b version chip
    256,//c version chip
    0,  //d version chip
    0,  //e version chip
    0,  //f version chip
};

static uint16_t device_2005_rx_workaround[] = {
    512,//a version chip
    0,  //b version chip
    0,  //c version chip
    0,  //d version chip
    0,  //e version chip
    0,  //f version chip
};

struct sdio_status_t {
    uint8_t host_id;
    uint8_t dma_en;
    volatile uint8_t dma_txrx_done;
    uint16_t real_read_len;
    volatile uint8_t enable_read_device;

    uint8_t device_ver;
    enum SDIO_DOWNLOAD_DEVICE_ID_T device_id;

    uint8_t frame_num;
    uint8_t *data_buf;
    struct HAL_SDIO_HOST_CB_T *ori_callback_addr;
    struct HAL_SDIO_HOST_CB_T *new_callback_addr;
};
static struct sdio_status_t sdio_status;

static void sdio_download_host_error(enum HAL_SDIO_HOST_ERR error)
{
    SDIO_DOWNLOAD_ERROR(1, "***sdio host error:%d", error);
}

static void sdio_download_func_int(enum HAL_SDIO_FUNC_NUM_T func_num)
{
    uint8_t int_data_lsb = 0;
    uint8_t int_data_hsb = 0;

    SDIO_DOWNLOAD_TRACE(1, "---host has received device func%d int", func_num);
    hal_sdio_io_rw_direct(sdio_status.host_id, HAL_SDIO_DEVICE_READ, func_num, 0, 0, &int_data_lsb);
    hal_sdio_io_rw_direct(sdio_status.host_id, HAL_SDIO_DEVICE_READ, func_num, 1, 0, &int_data_hsb);

    sdio_status.real_read_len = ((uint16_t)(int_data_hsb << 8)) + int_data_lsb;
    sdio_status.enable_read_device = 1;
    SDIO_DOWNLOAD_TRACE(1, "---sdio host read real len:%d", sdio_status.real_read_len);
}

static void sdio_download_dma_tx_done(uint32_t remain_size, uint32_t error)
{
    SDIO_DOWNLOAD_TRACE(0, "---host dma tx done");
    sdio_status.dma_txrx_done = 1;
}

static void sdio_download_dma_rx_done(uint32_t remain_size, uint32_t error)
{
    SDIO_DOWNLOAD_TRACE(0, "---host dma rx done");

    sdio_status.dma_txrx_done = 1;
}

static struct HAL_SDIO_HOST_CB_T sdio_download_callback = {
    NULL,
    NULL,
    sdio_download_host_error,
    sdio_download_func_int,
    NULL,
    NULL,
};

static enum HAL_SDIO_ERR sdio_download_before(enum HAL_SDIO_HOST_ID_T id)
{
    return hal_sdio_host_reopen(id, sdio_status.new_callback_addr);
}

static enum HAL_SDIO_ERR sdio_download_after(enum HAL_SDIO_HOST_ID_T id)
{
    return hal_sdio_host_reopen(id, sdio_status.ori_callback_addr);
}

enum HAL_SDIO_ERR sdio_download_init(enum HAL_SDIO_HOST_ID_T id, struct SDIO_DOWNLOAD_CONFIG_T *cfg)
{
    SDIO_DOWNLOAD_ASSERT(cfg || cfg->aligned_buf, "sdio download cfg and cfg->aligned_buf can not be NULL");
    SDIO_DOWNLOAD_ASSERT(cfg->buf_size >= 33 * 1024, "sdio download aligned buf_size cannot be less than 33Kbytes");
    SDIO_DOWNLOAD_ASSERT(!((uint32_t)cfg->aligned_buf & 0x3), "sdio download aligned buf address is not 4-byte aligned");

    memset(&sdio_status, 0, sizeof(struct sdio_status_t));
    sdio_status.host_id = id;
    sdio_status.dma_en = hal_sdio_host_get_dma_cfg(id);
    if (sdio_status.dma_en) {
        sdio_download_callback.hal_sdio_host_dma_tx_done = sdio_download_dma_tx_done;
        sdio_download_callback.hal_sdio_host_dma_rx_done = sdio_download_dma_rx_done;
    }
    sdio_status.ori_callback_addr = hal_sdio_host_get_callback_addr(id);
    sdio_status.new_callback_addr = &sdio_download_callback;

    sdio_status.data_buf = cfg->aligned_buf;
    sdio_status.device_ver = cfg->device_ver;
    sdio_status.device_id = cfg->device_id;

    return HAL_SDIO_ERR_NONE;
}

//--------------------------firmware download area: 2/3-------------------------
#define CODE_DATA_USELESS_SIZE  0x04
#define BES_CODE_START_MARK     0xBE57EC1C
#define LEN_PER_DATA_PACKGE_MAX (65535-4-3)

enum frame_header_data_type {
    FRAME_HEADER_REPLY             = 0xB0,
    FRAME_HEADER_DOWNLOAD_INFO     = 0xB1,
    FRAME_HEADER_DOWNLOAD_DATA     = 0xB2,
    FRAME_HEADER_DOWNLOAD_END      = 0xB3,
    FRAME_HEADER_RUN_CODE          = 0xB4,
    FRAME_HEADER_SYS_REBOOT        = 0xB5,
    FRAME_HEADER_SYS_SHUTDOWN      = 0xB6,
    FRAME_HEADER_SYS_FLASH_BOOT    = 0xB7,
    FRAME_HEADER_SYS_SET_BOOT_MODE = 0xB8,
    FRAME_HEADER_SYS_CLR_BOOT_MODE = 0xB9,
    FRAME_HEADER_SYS_GET_BOOT_MODE = 0xBA,
};

struct frame_t {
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

static enum HAL_SDIO_ERR sdio_send_packge(enum frame_header_data_type data_type, uint16_t tx_data1_len, const uint8_t *tx_data1,
        uint16_t tx_data2_len, const uint8_t *tx_data2, uint32_t *rx_data, bool wait_dev_ready, const char *disp_str)
{
    uint32_t length;
    uint32_t length_fake;
    uint8_t  buf_cnt = 0;
    uint16_t tx_size = 0;
    uint8_t  retry_cnt = 0;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    uint8_t  last_frame_num;
    struct frame_t *pframe;
    struct sdio_msg_hdr_t header;
    enum HAL_SDIO_ERR ret = HAL_SDIO_ERR_NONE;

    sdio_download_before(sdio_status.host_id);
    while (1) {
        //wait device download firmware ready
        if (wait_dev_ready) {
            do {
                hal_sdio_host_get_func1_rx_buf_cfg(sdio_status.host_id, &buf_cnt, &tx_size);
                SDIO_DOWNLOAD_TRACE(2, "---sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
                if (!buf_cnt) {
                    osDelay(10);
                }
            } while (!buf_cnt);
            SDIO_DOWNLOAD_ASSERT(tx_size < LEN_PER_DATA_PACKGE_MAX, "***sdio device buf size %d > %d", tx_size, LEN_PER_DATA_PACKGE_MAX);

            if ((tx_size < 4) || (tx_size % 4)) {
                SDIO_DOWNLOAD_TRACE(2, "%s:%d", __func__, __LINE__);
                SDIO_DOWNLOAD_ASSERT((tx_size >= 4), "***sdio device buf size cannot be less than 4,size:%d", tx_size);
                SDIO_DOWNLOAD_ASSERT(!(tx_size % 4), "***sdio device buf size must be a multiple of 4,size:%d", tx_size);
            }
        }

        //fill header
        header.type = data_type;
        header.seq = sdio_status.frame_num;
        header.len = tx_data1_len + tx_data2_len;
        last_frame_num = sdio_status.frame_num;
        sdio_status.frame_num++;

        //copy header and data to buf
        memcpy(sdio_status.data_buf, (uint8_t *)&header, sizeof(struct sdio_msg_hdr_t));                    //copy header
        if (tx_data1_len) {
            memcpy(sdio_status.data_buf + sizeof(struct sdio_msg_hdr_t), tx_data1, tx_data1_len);           //copy data1
        }
        if (tx_data2_len) {
            memcpy(sdio_status.data_buf + sizeof(struct sdio_msg_hdr_t) + tx_data1_len, tx_data2, tx_data2_len); //copy data2
        }
        SDIO_DOWNLOAD_TRACE(0, "---tx data len1:%d,len2:%d", tx_data1_len, tx_data2_len);

        //calc buff len
        length = SDIO_MSG_TOTAL_LEN(header);
        SDIO_DOWNLOAD_TRACE(0, "---tx %s", disp_str);
        if (tx_data2_len) {
            SDIO_DOWNLOAD_DUMP8("%02X ", sdio_status.data_buf, 16);
        } else {
            SDIO_DOWNLOAD_DUMP8("%02X ", sdio_status.data_buf, length);
        }

        //The data length is too short, which will cause Device to receive an error
        switch (sdio_status.device_id) {
            case SDIO_DOWNLOAD_DEVICE_ID_2002: {
                length_fake = length > device_2002_rx_workaround[sdio_status.device_ver] ? length : device_2002_rx_workaround[sdio_status.device_ver];
                break;
            }
            case SDIO_DOWNLOAD_DEVICE_ID_2005: {
                length_fake = length > device_2005_rx_workaround[sdio_status.device_ver] ? length : device_2005_rx_workaround[sdio_status.device_ver];
                break;
            }
            default: {
                SDIO_DOWNLOAD_ERROR(0, "***device id error:%d", sdio_status.device_id);
                length_fake = length;
                break;
            }
        }
        SDIO_DOWNLOAD_TRACE(0, "---fake length:%d", length_fake);

        //host send data
        if (sdio_status.dma_en) {
            sdio_status.dma_txrx_done = 0;
        }
        sdio_status.enable_read_device = 0;
        ret = hal_sdio_io_rw_extended(sdio_status.host_id, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length,
                                      &response_r5, 1, sdio_status.data_buf, length_fake);
        if (sdio_status.dma_en) {
            while (!sdio_status.dma_txrx_done) {
                osDelay(1);
                SDIO_DOWNLOAD_TRACE(0, "---wait host tx done,ret:%d", ret);
            }
        }

        //wait device ack
        timeout_cnt = 0;
        while ((HAL_SDIO_ERR_NONE == ret) && (!sdio_status.enable_read_device) && (timeout_cnt <= TIMEOUT_MS_MAX)) {
            timeout_cnt++;
            SDIO_DOWNLOAD_TRACE(0, "---wait device ack(int),ret:%d,en_read:%d,wait %dms", ret, sdio_status.enable_read_device, timeout_cnt);
            osDelay(1);
        }
        if (timeout_cnt > TIMEOUT_MS_MAX) {
            osDelay(100);

            retry_cnt++;
            if (retry_cnt >= RETRY_CNT_MAX) {
                SDIO_DOWNLOAD_ERROR(0, "***wait device ack timeout,retry:%d", retry_cnt);
                ret = HAL_SDIO_DEVICE_NO_RESPONSE;
                goto fw_out;
            } else {
                continue;
            }
        }

        //read device ack
        retry_cnt = 0;
        do {
            if (sdio_status.dma_en) {
                sdio_status.dma_txrx_done = 0;
            }
            ret = hal_sdio_io_rw_extended(sdio_status.host_id, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, sdio_status.real_read_len, &response_r5, 1, sdio_status.data_buf, sdio_status.real_read_len);
            if (sdio_status.dma_en) {
                while (!sdio_status.dma_txrx_done) {
                    osDelay(1);
                    SDIO_DOWNLOAD_TRACE(0, "---wait host rx done,ret:%d", ret);
                }
            }
            SDIO_DOWNLOAD_TRACE(2, "---sdio cmd53 read complete[%s],ret=%d,retry=%d", disp_str, ret, retry_cnt);

            retry_cnt++;
        } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt < RETRY_CNT_MAX));

        if (retry_cnt >= RETRY_CNT_MAX) {
            SDIO_DOWNLOAD_ERROR(1, "***read data error:%d,retry=%d", ret, retry_cnt);
            ret = HAL_SDIO_READ_DEVICE_ERR;
            goto fw_out;
        }

        SDIO_DOWNLOAD_TRACE(0, "---rx %s reply", disp_str);
        SDIO_DOWNLOAD_DUMP8("%02X ", sdio_status.data_buf, sdio_status.real_read_len);

        //check device rx status
        pframe = (struct frame_t *)sdio_status.data_buf;
        if ((pframe->type == FRAME_HEADER_REPLY) && (pframe->frame_num == last_frame_num)) {
            if (pframe->len) {
                if (rx_data) {
                    *rx_data = pframe->payload;
                    SDIO_DOWNLOAD_TRACE(1, "---get data:0x%X", (uint32_t)*rx_data);
                    SDIO_DOWNLOAD_TRACE(1, "---%s successfully", disp_str);
                    break;
                } else {
                    if (pframe->payload == ERR_NONE) {
                        SDIO_DOWNLOAD_TRACE(1, "---%s successfully", disp_str);
                        ret = HAL_SDIO_ERR_NONE;
                        goto fw_out;
                    } else {
                        SDIO_DOWNLOAD_ERROR(1, "***pframe->payload  :0x%X", pframe->payload);
                        ret = HAL_SDIO_FRAME_PAYLOAD_ERR;
                        goto fw_out;
                    }
                }
            } else {
                SDIO_DOWNLOAD_ERROR(1, "***pframe->len      :0x%X", pframe->len);
                ret = HAL_SDIO_FRAME_LENGTH_ERR;
                goto fw_out;
            }
        } else {
            SDIO_DOWNLOAD_ERROR(1, "***pframe->type     :0x%X, desired:0x%X", pframe->type, FRAME_HEADER_REPLY);
            SDIO_DOWNLOAD_ERROR(1, "***pframe->frame_num:0x%X, desired:0x%X", pframe->frame_num, last_frame_num);
            ret = HAL_SDIO_FRAME_HEADER_ERR;
            goto fw_out;
        }
    }

fw_out:
    sdio_download_after(sdio_status.host_id);
    return ret;
}

enum HAL_SDIO_ERR sdio_send_reboot_command(void)
{
    return sdio_send_packge(FRAME_HEADER_SYS_REBOOT, 0, NULL, 0, NULL, NULL, 1, "reboot command");
}

enum HAL_SDIO_ERR sdio_send_shutdown_command(void)
{
    return sdio_send_packge(FRAME_HEADER_SYS_SHUTDOWN, 0, NULL, 0, NULL, NULL, 1, "shutdown command");
}

enum HAL_SDIO_ERR sdio_send_flashboot_command(void)
{
    return sdio_send_packge(FRAME_HEADER_SYS_FLASH_BOOT, 0, NULL, 0, NULL, NULL, 1, "flashboot command");
}

enum HAL_SDIO_ERR sdio_set_bootmode(uint32_t bootmode)
{
    struct sdio_boot_mode_t device_boot_mode;

    device_boot_mode.boot_mode = bootmode;
    return sdio_send_packge(FRAME_HEADER_SYS_SET_BOOT_MODE, sizeof(struct sdio_boot_mode_t), (uint8_t *)&device_boot_mode, 0, NULL, NULL, 1, "set bootmode");
}

enum HAL_SDIO_ERR sdio_clr_bootmode(uint32_t bootmode)
{
    struct sdio_boot_mode_t device_boot_mode;

    device_boot_mode.boot_mode = bootmode;
    return sdio_send_packge(FRAME_HEADER_SYS_CLR_BOOT_MODE, sizeof(struct sdio_boot_mode_t), (uint8_t *)&device_boot_mode, 0, NULL, NULL, 1, "clr bootmode");
}

enum HAL_SDIO_ERR sdio_get_bootmode(uint32_t *bootmode)
{
    return sdio_send_packge(FRAME_HEADER_SYS_GET_BOOT_MODE, 0, NULL, 0, NULL, bootmode, 1, "get bootmode");
}

enum HAL_SDIO_ERR sdio_get_download_info(const uint8_t *code, uint32_t code_len, uint32_t *load_addr, uint32_t *crc32)
{
    uint8_t buffer[16];
    struct exec_struct_t exec_struct;
    uint32_t exec_addr_last4byte;
    uint32_t crc = 0;
    enum HAL_SDIO_ERR ret = HAL_SDIO_ERR_NONE;

    if (BES_CODE_START_MARK == (*((uint32_t *)code))) {
        SDIO_DOWNLOAD_ERROR(1, "***The firmware does not remove the head data:0x%X", (*((uint32_t *)code)));
        return HAL_SDIO_FIRMWARE_HEAD_ERR;
    }

    crc = crc32_c(crc, (uint8_t *)code, code_len - CODE_DATA_USELESS_SIZE);

    //read entry,param,sp,exec_addr
    memcpy((uint8_t *)buffer, (uint8_t *)code, sizeof(exec_struct));
    exec_struct.entry       = ((struct exec_struct_t *)buffer)->entry;//PC
    exec_struct.param       = ((struct exec_struct_t *)buffer)->param;
    exec_struct.sp          = ((struct exec_struct_t *)buffer)->sp;
    exec_struct.exec_addr   = ((struct exec_struct_t *)buffer)->exec_addr;//load addr

    SDIO_DOWNLOAD_TRACE(0, "----------------------------------------");
    SDIO_DOWNLOAD_TRACE(1, "exec_struct.entry    :0x%08X", exec_struct.entry);
    SDIO_DOWNLOAD_TRACE(1, "exec_struct.param    :0x%08X", exec_struct.param);
    SDIO_DOWNLOAD_TRACE(1, "exec_struct.sp       :0x%08X", exec_struct.sp);
    SDIO_DOWNLOAD_TRACE(1, "exec_struct.exec_addr:0x%08X", exec_struct.exec_addr);

    exec_addr_last4byte = *((uint32_t *)(code + code_len - 4));
    SDIO_DOWNLOAD_TRACE(1, "exec_addr_last4byte  :0x%08X", exec_addr_last4byte);
    if ((!exec_struct.exec_addr) || (exec_struct.exec_addr != exec_addr_last4byte)) {
        exec_struct.exec_addr = exec_addr_last4byte;
        SDIO_DOWNLOAD_TRACE(0, "exec_addr_last4byte covered exec_struct.exec_addr");
    }
    SDIO_DOWNLOAD_TRACE(1, "final exec_struct.exec_addr:0x%08X", exec_struct.exec_addr);
    SDIO_DOWNLOAD_TRACE(0, "----------------------------------------");

    if (load_addr) {
        *load_addr = exec_struct.exec_addr;
    }
    if (crc32) {
        *crc32 = crc;
    }

    return ret;
}

enum HAL_SDIO_ERR sdio_download_firmware(const uint8_t *code, uint32_t code_len)
{
    uint32_t length = 0;
    uint32_t real_code_length = 0;
    uint8_t  buf_cnt = 0;
    uint16_t tx_size = 0;
    uint16_t tx_cnt = 0;
    uint32_t tx_data_cnt = 0;
    uint8_t *data_p;
    enum HAL_SDIO_ERR ret;

    struct sdio_firmware_info_t fw_info;
    struct sdio_download_firmware_t download_addr;
    struct sdio_firmware_crc_t crc32_t;

    //get load addr and crc
    ret = sdio_get_download_info(code, code_len, &fw_info.addr, &crc32_t.crc32);
    if (ret) {
        return ret;
    }
    SDIO_DOWNLOAD_TRACE(1, "---load addr  :0x%08X", fw_info.addr);
    SDIO_DOWNLOAD_TRACE(1, "---data crc   :0x%08X", crc32_t.crc32);
    real_code_length = code_len - CODE_DATA_USELESS_SIZE;
    SDIO_DOWNLOAD_TRACE(1, "---code size  :%d", real_code_length);

    fw_info.len = real_code_length;
    data_p = (uint8_t *)code;

    //download firmware info
    ret = sdio_send_packge(FRAME_HEADER_DOWNLOAD_INFO, sizeof(struct sdio_firmware_info_t), (uint8_t *)&fw_info, 0, NULL, NULL, 1, "download firmware info");
    if (ret) {
        return ret;
    }

    //download firmware
    download_addr.addr = fw_info.addr;
    while (real_code_length) {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(sdio_status.host_id, &buf_cnt, &tx_size);
            SDIO_DOWNLOAD_TRACE(2, "---sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                osDelay(10);
            }
        } while (!buf_cnt);
        SDIO_DOWNLOAD_ASSERT(tx_size < LEN_PER_DATA_PACKGE_MAX, "***sdio device buf size %d > %d", tx_size, LEN_PER_DATA_PACKGE_MAX);

        if ((tx_size < 4) || (tx_size % 4)) {
            SDIO_DOWNLOAD_TRACE(2, "%s:%d", __func__, __LINE__);
            SDIO_DOWNLOAD_ASSERT((tx_size >= 4), "***sdio device buf size cannot be less than 4,size:%d", tx_size);
            SDIO_DOWNLOAD_ASSERT(!(tx_size % 4), "***sdio device buf size must be a multiple of 4,size:%d", tx_size);
        }

        //The previous packet of data is sent correctly, and the next packet of data is sent
        if ((real_code_length + sizeof(struct sdio_msg_hdr_t) + sizeof(struct sdio_download_firmware_t)) < tx_size) {
            length = real_code_length + sizeof(struct sdio_download_firmware_t);
        } else {
            length = tx_size - sizeof(struct sdio_msg_hdr_t);
        }

        ret = sdio_send_packge(FRAME_HEADER_DOWNLOAD_DATA, sizeof(struct sdio_download_firmware_t), (uint8_t *)&download_addr.addr,
                               length - sizeof(struct sdio_download_firmware_t), data_p, NULL, 0, "download firmware data");
        if (ret) {
            return ret;
        }
        length -= sizeof(struct sdio_download_firmware_t);

        real_code_length -= length;
        data_p += length;
        download_addr.addr += length;
        tx_cnt++;
        tx_data_cnt += length;
        SDIO_DOWNLOAD_TRACE(2, "---sdio host tx fw size:%d/%d,cnt:%d", tx_data_cnt, fw_info.len, tx_cnt);
    }

    //Notify Device:The firmware download is complete
    ret = sdio_send_packge(FRAME_HEADER_DOWNLOAD_END, sizeof(struct sdio_firmware_crc_t), (uint8_t *)&crc32_t.crc32, 0, NULL, NULL, 1, "download firmware complete");
    if (ret) {
        return ret;
    }
    SDIO_DOWNLOAD_TRACE(0, "---firmware has been downloaded successfully,load addr:0x%X", fw_info.addr);

    return HAL_SDIO_ERR_NONE;
}

enum HAL_SDIO_ERR sdio_run_firmware(uint32_t load_addr)
{
    enum HAL_SDIO_ERR ret;
    struct sdio_run_firmware_t run_addr;

    //Notify Device:Run firmware
    run_addr.addr = load_addr;
    SDIO_DOWNLOAD_TRACE(1, "---firmware load addr:0x%X", run_addr.addr);
    ret = sdio_send_packge(FRAME_HEADER_RUN_CODE, sizeof(struct sdio_run_firmware_t), (uint8_t *)&run_addr.addr, 0, NULL, NULL, 1, "run firmware");
    if (ret) {
        return ret;
    }
    SDIO_DOWNLOAD_TRACE(0, "---firmware is already running, addr:0x%X", run_addr.addr);

    return HAL_SDIO_ERR_NONE;
}

//-------------------------programmer download area: 3/3------------------------
static const uint8_t sdio_programmer_prehead[] = {
    0xbe, 0x50, 0x00, 0x01, 0x01, 0xef,
};
static const uint8_t sdio_programmer_head[] = {
    0xbe, 0x53, 0x00, 0x0c, 0xc4, 0x07, 0x00, 0x20, 0x20, 0x4c, 0x00, 0x00, 0xfa, 0xcf, 0x7a, 0x36, 0x12,
};

static const uint8_t sdoi_programmer_tail[] = {
    0xbe, 0x55, 0x01, 0x00, 0xeb,
};

static enum HAL_SDIO_ERR sdio_send_data(bool read_only, bool wait_dev_ready, uint16_t tx_data_len, const uint8_t *tx_data, bool read_ack, const char *disp_str)
{
    uint32_t length;
    uint32_t length_fake;
    uint8_t  buf_cnt = 0;
    uint16_t tx_size = 0;
    uint8_t  retry_cnt = 0;
    uint8_t  timeout_cnt;
    uint8_t  response_r5;
    enum HAL_SDIO_ERR ret = HAL_SDIO_ERR_NONE;

    sdio_download_before(sdio_status.host_id);
    while (1) {
        if (!read_only) {
            //wait device download programmer ready
            if (wait_dev_ready) {
                do {
                    hal_sdio_host_get_func1_rx_buf_cfg(sdio_status.host_id, &buf_cnt, &tx_size);
                    SDIO_DOWNLOAD_TRACE(2, "---sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
                    if (!buf_cnt) {
                        osDelay(10);
                    }
                } while (!buf_cnt);
                SDIO_DOWNLOAD_ASSERT(tx_size < LEN_PER_DATA_PACKGE_MAX, "***sdio device buf size %d > %d", tx_size, LEN_PER_DATA_PACKGE_MAX);

                if ((tx_size < 4) || (tx_size % 4)) {
                    SDIO_DOWNLOAD_TRACE(2, "%s:%d", __func__, __LINE__);
                    SDIO_DOWNLOAD_ASSERT((tx_size >= 4), "***sdio device buf size cannot be less than 4,size:%d", tx_size);
                    SDIO_DOWNLOAD_ASSERT(!(tx_size % 4), "***sdio device buf size must be a multiple of 4,size:%d", tx_size);
                }
            }

            //copy data to buf
            length = tx_data_len;
            memcpy(sdio_status.data_buf, tx_data, length);
            SDIO_DOWNLOAD_TRACE(0, "---tx %s", disp_str);
            SDIO_DOWNLOAD_DUMP8("%02X ", sdio_status.data_buf, length);

            //The data length is too short, which will cause Device to receive an error
            switch (sdio_status.device_id) {
                case SDIO_DOWNLOAD_DEVICE_ID_2002: {
                    length_fake = length > device_2002_rx_workaround[sdio_status.device_ver] ? length : device_2002_rx_workaround[sdio_status.device_ver];
                    break;
                }
                case SDIO_DOWNLOAD_DEVICE_ID_2005: {
                    length_fake = length > device_2005_rx_workaround[sdio_status.device_ver] ? length : device_2005_rx_workaround[sdio_status.device_ver];
                    break;
                }
                default: {
                    SDIO_DOWNLOAD_ERROR(0, "***device id error:%d", sdio_status.device_id);
                    length_fake = length;
                    break;
                }
            }
            SDIO_DOWNLOAD_TRACE(0, "---fake length:%d", length_fake);

            //host send data
            if (sdio_status.dma_en) {
                sdio_status.dma_txrx_done = 0;
            }
            sdio_status.enable_read_device = 0;
            ret = hal_sdio_io_rw_extended(sdio_status.host_id, HAL_SDIO_DEVICE_WRITE, HAL_SDIO_FUNC_1, length, &response_r5, 1,
                                          sdio_status.data_buf, length_fake);
            if (sdio_status.dma_en) {
                while (!sdio_status.dma_txrx_done) {
                    osDelay(1);
                    SDIO_DOWNLOAD_TRACE(0, "---wait host tx done,ret:%d", ret);
                }
            }
        } else {
            ret = HAL_SDIO_ERR_NONE;
        }

        //wait device ack
        timeout_cnt = 0;
        while ((HAL_SDIO_ERR_NONE == ret) && (!sdio_status.enable_read_device) && (timeout_cnt <= TIMEOUT_MS_MAX)) {
            timeout_cnt++;
            SDIO_DOWNLOAD_TRACE(0, "---wait device ack(int),ret:%d,en_read:%d,wait %dms", ret, sdio_status.enable_read_device, timeout_cnt);
            osDelay(1);
        }
        if (timeout_cnt > TIMEOUT_MS_MAX) {
            osDelay(100);

            retry_cnt++;
            if (retry_cnt >= RETRY_CNT_MAX) {
                SDIO_DOWNLOAD_ERROR(0, "***wait device ack timeout,retry:%d", retry_cnt);
                ret = HAL_SDIO_DEVICE_NO_RESPONSE;
                goto pg_out;
            } else {
                continue;
            }
        }
        sdio_status.enable_read_device = 0;

        //read device ack
        if (read_ack) {
            retry_cnt = 0;
            do {
                if (sdio_status.dma_en) {
                    sdio_status.dma_txrx_done = 0;
                }
                ret = hal_sdio_io_rw_extended(sdio_status.host_id, HAL_SDIO_DEVICE_READ, HAL_SDIO_FUNC_1, sdio_status.real_read_len, &response_r5, 1, sdio_status.data_buf, sdio_status.real_read_len);
                if (sdio_status.dma_en) {
                    while (!sdio_status.dma_txrx_done) {
                        osDelay(1);
                        SDIO_DOWNLOAD_TRACE(0, "---wait host rx done,ret:%d", ret);
                    }
                }
                SDIO_DOWNLOAD_TRACE(2, "---sdio cmd53 read complete[%s],ret=%d,retry=%d", disp_str, ret, retry_cnt);

                retry_cnt++;
            } while ((HAL_SDIO_ERR_NONE != ret) && (retry_cnt < RETRY_CNT_MAX));

            if (retry_cnt >= RETRY_CNT_MAX) {
                SDIO_DOWNLOAD_ERROR(1, "***read data error:%d,retry=%d", ret, retry_cnt);
                ret = HAL_SDIO_READ_DEVICE_ERR;
                goto pg_out;
            }

            SDIO_DOWNLOAD_TRACE(0, "---rx %s reply", disp_str);
            SDIO_DOWNLOAD_DUMP8("%02X ", sdio_status.data_buf, sdio_status.real_read_len);
        }

        ret = HAL_SDIO_ERR_NONE;
        break;
    }

pg_out:
    sdio_download_after(sdio_status.host_id);
    return ret;
}

enum HAL_SDIO_ERR sdio_download_programmer(const uint8_t *code, uint32_t code_len)
{
    enum HAL_SDIO_ERR ret;
    uint32_t length = 0;
    uint32_t code_length = 0;
    uint8_t  buf_cnt = 0;
    uint16_t tx_size = 0;
    uint16_t tx_cnt = 0;
    uint32_t tx_data_cnt = 0;
    uint8_t *data_p;
    POSSIBLY_UNUSED uint32_t code_length_backup = 0;

    code_length = code_len;
    code_length_backup = code_length;
    data_p = (uint8_t *)code;

    //download programmer: read preread
    ret = sdio_send_data(1, 0, 0, NULL, 1, "dld programmer:read prehead");
    if (ret) {
        return ret;
    }

    //download programmer: write prehead
    ret = sdio_send_data(0, 1, sizeof(sdio_programmer_prehead), sdio_programmer_prehead, 1, "dld programmer:write prehead");
    if (ret) {
        return ret;
    }

    //download programmer: write head
    ret = sdio_send_data(0, 1, sizeof(sdio_programmer_head), sdio_programmer_head, 1, "dld programmer:write head");
    if (ret) {
        return ret;
    }

    //download programmer: write body
    while (code_length) {
        do {
            hal_sdio_host_get_func1_rx_buf_cfg(sdio_status.host_id, &buf_cnt, &tx_size);
            SDIO_DOWNLOAD_TRACE(2, "---sdio device rx buf cnt:%d,buf len max:%d", buf_cnt, tx_size);
            if (!buf_cnt) {
                osDelay(10);
            }
        } while (!buf_cnt);
        SDIO_DOWNLOAD_ASSERT(tx_size < LEN_PER_DATA_PACKGE_MAX, "***sdio device buf size %d > %d", tx_size, LEN_PER_DATA_PACKGE_MAX);

        if ((tx_size < 4) || (tx_size % 4)) {
            SDIO_DOWNLOAD_TRACE(2, "%s:%d", __func__, __LINE__);
            SDIO_DOWNLOAD_ASSERT((tx_size >= 4), "***sdio device buf size cannot be less than 4,size:%d", tx_size);
            SDIO_DOWNLOAD_ASSERT(!(tx_size % 4), "***sdio device buf size must be a multiple of 4,size:%d", tx_size);
        }

        if (code_length < tx_size) {
            length = code_length;
        } else {
            length = tx_size;
        }

        if (!(code_length - length)) {
            ret = sdio_send_data(0, 0, length, data_p, 1, "dld programmer:write body"); //You need to read it once when the last package of data
        } else {
            ret = sdio_send_data(0, 0, length, data_p, 0, "dld programmer:write body");
        }
        if (ret) {
            return ret;
        }

        code_length -= length;
        data_p += length;
        tx_cnt++;
        tx_data_cnt += length;
        SDIO_DOWNLOAD_TRACE(3, "---sdio host tx programmer size:%d/%d,cnt:%d", tx_data_cnt, code_length_backup, tx_cnt);
    }

    //download programmer: write tail
    ret = sdio_send_data(0, 1, sizeof(sdoi_programmer_tail), sdoi_programmer_tail, 0, "dld programmer:write tail");
    if (ret) {
        return ret;
    }

    SDIO_DOWNLOAD_TRACE(0, "---programmer has been downloaded successfully");
    SDIO_DOWNLOAD_TRACE(0, "  ");

    return HAL_SDIO_ERR_NONE;
}

