/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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
#include <stdarg.h>

#include "cmsis.h"
#include "plat_types.h"
#include "cmsis_os.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "usb_descriptor.h"
#include "usb_dev_desc.h"
#include "bthci_io.h"
#include "bthci_usb_win_io.h"
#include "bthci_debug.h"
#include "errno.h"
#include "pmu.h"
#include "usb_bt_win.h"
#include "cqueue.h"
#include "bthci_state_record.h"

#define UBT_MSG_MAX_CNT 50

enum UBT_PROC_MSG_T {
    UBT_DATA_MSG = 0,
    UBT_RESET_MSG = 1,
};

enum SCO_CACHE_T {
    SCO_CACHE_CACHEING= 0,
    SCO_CACHE_OK,
    SCO_CACHE_DEINIT,
};

osSemaphoreDef(usb_win_tx_wait_sema);
osSemaphoreId usb_win_tx_wait_sema_id;

osMessageQId ubt_msg_id;
static const osMessageQueueAttr_t ubt_msg_attr = {
    .name = "ubt_msg",
    .attr_bits = 0,
    .cb_mem = NULL,
    .cb_size = 0,
    .mq_mem = NULL,
    .mq_size = 0,
};

osThreadId usbbt_trans_thread_id;
static void usbbt_trans_thread(void const *argument);
osThreadDef(usbbt_trans_thread, osPriorityHigh, 1, (2048), "usbbt_trans_thread");

static osMutexId_t usb_mutex;
static const osMutexAttr_t usb_mutex_attr = {
    "usb_mutex",
    osMutexRecursive | osMutexPrioInherit,
    NULL,
    0U
};

static uint8_t hci_c2h_buf[1024];
static uint8_t hci_h2c_buf[1024+256];
static uint8_t usbbt_bulk_recv_buf[1024*2];
static uint8_t usbbt_iso_recv_buf[1024];

#define USBBT_ACL_TX_QUEUE_SIZE (2048)
#define USBBT_SCO_RX_QUEUE_SIZE (4096+1024)
#define USBBT_SCO_TX_QUEUE_SIZE (2048)
static uint8_t usbbt_acl_tx_trans_buf[USBBT_ACL_TX_QUEUE_SIZE];
static uint8_t usbbt_sco_rx_trans_buf[USBBT_SCO_RX_QUEUE_SIZE];
static uint8_t usbbt_sco_tx_trans_buf[USBBT_SCO_TX_QUEUE_SIZE];

static CQueue usbbt_acl_tx_trans_queue;
static CQueue usbbt_sco_rx_trans_queue;
static CQueue usbbt_sco_tx_trans_queue;

static bool iso_send_runnig = 0;
static uint8_t iso_send_buf[64];
static uint8_t iso_send_remain_len = 0;
static uint8_t iso_recv_frame_offset = 0;
static uint16_t iso_sco_handle = 0xFFFF;
static uint8_t iso_recv_frame_len = 0;
static uint8_t iso_current_mps = 9;
enum SCO_CACHE_T iso_recv_cache_status;
static bool usbbt_cancel_transfer = false;

void usbbt_set_remote_wakeup(int enable)
{
    TRACE(0, "%s enable:%d", __func__, enable);
}

void usbbt_state_change(enum HAL_USB_STATE_EVENT event, uint32_t param)
{
    TRACE(0, "%s event:%d param:%02x", __func__, event, param);
    if (event == HAL_USB_EVENT_RESET) {
        usbbt_cancel_transfer = true;
    } else if (event == HAL_USB_EVENT_SUSPEND) {
        usbbt_cancel_transfer = true;
    } else if (event == HAL_USB_EVENT_RESUME) {
        usbbt_cancel_transfer = false;
    }
}

bool usbbt_setcfg_handle(enum HAL_USB_STATE_EVENT event, uint32_t param)
{
    uint8_t ubt_msg = UBT_RESET_MSG;
    osMessageQueuePut(ubt_msg_id, &ubt_msg, 0U, 0);
    return true;
}

bool usbbt_datarecv_handler(struct EP0_TRANSFER *transfer)
{
    POSSIBLY_UNUSED uint8_t hci_cmd_rx_buf[256];
    if (transfer->length > 255) {
        TRACE(0, "cmd len too large:%d", transfer->length);
        return true;
    }

    memset(hci_cmd_rx_buf, 0, sizeof(hci_cmd_rx_buf));
    hci_cmd_rx_buf[0] = 0x01; // add hci cmd header
    memcpy((uint8_t*)hci_cmd_rx_buf + 1, transfer->data, transfer->length);
    bthci_save_data_to_btc_queue((uint8_t *)hci_cmd_rx_buf, transfer->length + 1);

    return true;
}

bool usbbt_epint_send_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    if (usb_win_tx_wait_sema_id) {
        osSemaphoreRelease(usb_win_tx_wait_sema_id);
    }
    return true;
}

bool usbbt_iso_send_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    int ret = 0;
    uint32_t lock = 0;

    lock = int_lock();
    if (LengthOfCQueue(&usbbt_sco_rx_trans_queue) >= iso_current_mps) {
        DeCQueue(&usbbt_sco_rx_trans_queue, iso_send_buf, iso_current_mps);
    } else {
        TRACE(0, "sco data underflow");
        memset(iso_send_buf, 0 , sizeof(iso_send_buf));
    }
    int_unlock(lock);

    if (iso_send_runnig) {
        if (!usbbt_cancel_transfer) {
            ret = hal_usb_send_epn(EP3ISO_IN, iso_send_buf, iso_current_mps, ZLP_DISABLED);
            if (ret) {
                TRACE(0, "isotxfail:%d", ret);
            }
        }
    }
    return true;
}

bool usbbt_iso_recv_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    int ret;
    uint8_t *data_ptr = NULL;
    uint8_t data_len = 0;
    POSSIBLY_UNUSED uint8_t ubt_msg = 0;

    if (state == XFER_COMPL_SUCCESS) {
        if (iso_recv_frame_offset == 0) {
            uint16_t sco_handle = bthci_get_active_sco_handle();

            memcpy(&iso_sco_handle, data, sizeof(uint16_t));
            //only 12 bit invalid.
            if ((sco_handle == 0xFFFF) || ((iso_sco_handle & 0xFFF) != (sco_handle & 0xFFF))) {
                TRACE(0, "iso recv 1st pkt unknow drop it");
                DUMP8("%02x ", data, length > 16 ? 16 : length);
                goto exit;
            }
            iso_recv_frame_len = data[2];
            data_ptr = (uint8_t*)data + 3;
            data_len = length - 3;
        } else {
            data_ptr = (uint8_t*)data;
            data_len = length;
        }

        uint32_t lock = 0;
        lock = int_lock();
        ret = EnCQueue(&usbbt_sco_tx_trans_queue, (CQItemType *)data_ptr, data_len);
        int_unlock(lock);
        if (ret) {
            TRACE(0, "save_data_to_sco_tx_trans_queue fail ret %d", ret);
        }

        iso_recv_frame_offset += data_len;
        if (iso_recv_frame_offset == iso_recv_frame_len) {
            iso_recv_frame_offset = 0;
            ubt_msg = UBT_DATA_MSG;
            osMessageQueuePut(ubt_msg_id, &ubt_msg, 0U, 0);
        } else if (iso_recv_frame_offset > iso_recv_frame_len) {
            TRACE(0, "iso_recv_frame_offset overflow %d", iso_recv_frame_offset);
            ResetCQueue(&usbbt_sco_tx_trans_queue);
            iso_recv_frame_offset = 0;
        }
    } else {
        TRACE(0, "iso recv error %d", state);
    }

exit:
    ret = hal_usb_recv_epn(EP3ISO_OUT, usbbt_iso_recv_buf, USBBT_MAX_PACKET_SIZE_ISO);
    if (ret) {
        TRACE(0, "usbbt iso_recv fail:%d", ret);
    }
    return true;
}

bool usbbt_bulk_send_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    if (usb_win_tx_wait_sema_id) {
        osSemaphoreRelease(usb_win_tx_wait_sema_id);
    }

    return true;
}

bool usbbt_bulk_recv_compl_handler(const uint8_t *data, uint32_t length, enum XFER_COMPL_STATE state)
{
    POSSIBLY_UNUSED uint8_t ubt_msg = 0;

    if (state == XFER_COMPL_SUCCESS) {
        uint32_t lock = 0;
        lock = int_lock();

        int ret = EnCQueue(&usbbt_acl_tx_trans_queue, (CQItemType *)data, length);
        if (!ret) {
            ubt_msg = UBT_DATA_MSG;
            osMessageQueuePut(ubt_msg_id, &ubt_msg, 0U, 0);
        } else {
            TRACE(0, "save_data_to_acl_trans_queue fail ret %d", ret);
        }
        int_unlock(lock);
    } else {
        TRACE(0, "usb recv error %d", state);
    }

    hal_usb_recv_epn(EP2BULK_OUT, usbbt_bulk_recv_buf, sizeof(usbbt_bulk_recv_buf));
    return true;
}

bool usbbt_setitf_handler(uint16_t interface, uint16_t alternate)
{
    TRACE(0, "%s: itf=%d alt=%d", __func__, interface, alternate);

    if (interface == 1) {
        if (alternate == 0) {
            iso_current_mps = 0;
        } else if (alternate == 1) {
            iso_current_mps = 9;
        } else if (alternate == 2) {
            iso_current_mps = 17;
        } else if (alternate == 3) {
            iso_current_mps = 25;
        } else if (alternate == 4) {
            iso_current_mps = 33;
        } else if (alternate == 5) {
            iso_current_mps = 49;
        }
    }

    return true;
}

int bthci_win_usb_sco_start(void)
{
    uint32_t lock = 0;
    int ret;

    lock = int_lock();
    iso_send_remain_len = 0;
    iso_recv_frame_offset = 0;
    iso_sco_handle = 0xFFFF;
    iso_recv_cache_status = SCO_CACHE_CACHEING;

    uint16_t length;
    length = LengthOfCQueue(&usbbt_sco_rx_trans_queue);
    TRACE(0, "sco rx queue %d", length);

    length = LengthOfCQueue(&usbbt_sco_tx_trans_queue);
    TRACE(0, "sco tx queue %d", length);

    ResetCQueue(&usbbt_sco_rx_trans_queue);
    ResetCQueue(&usbbt_sco_tx_trans_queue);
    int_unlock(lock);

    hal_usb_stop_ep(EP_OUT, EP3ISO_OUT);
    ret = hal_usb_recv_epn(EP3ISO_OUT, usbbt_iso_recv_buf, USBBT_MAX_PACKET_SIZE_ISO);
    if (ret) {
        TRACE(0, "usbbt rx iso fail:%d", ret);
    }

    return ret;
}

void bthci_win_usb_req_sco_stop(void)
{
    iso_send_runnig = false;
}

void bthci_win_usb_sco_stop(void)
{
    uint32_t lock = 0;

    lock = int_lock();
    ResetCQueue(&usbbt_sco_rx_trans_queue);
    ResetCQueue(&usbbt_sco_tx_trans_queue);
    int_unlock(lock);
    iso_send_runnig = false;
    iso_recv_cache_status = SCO_CACHE_DEINIT;

    hal_usb_stop_ep(EP_IN, EP3ISO_IN);
    hal_usb_stop_ep(EP_OUT, EP3ISO_OUT);
}

void hci_usb_sco_pkt_send_to_host(const unsigned char *buf, uint16_t len)
{
    int ret;
    uint16_t frameLen;

    if (buf[0] == 0x03) {
        uint16_t offset = 0;
        uint8_t sco_hdr[3];
        uint8_t block_len, tail_len;
        uint32_t lock;

        frameLen = buf[3];
        block_len = (iso_current_mps * 3) -3;
        if (iso_send_remain_len) {
            lock = int_lock();
            EnCQueue(&usbbt_sco_rx_trans_queue, (uint8_t*)(&buf[4]) + offset, iso_send_remain_len);
            int_unlock(lock);
            offset += iso_send_remain_len;
            iso_send_remain_len = 0;
        }

        while (offset < frameLen) {
            sco_hdr[0] = buf[1];
            sco_hdr[1] = buf[2] & 0x0F;
            sco_hdr[2] = block_len;
            lock = int_lock();
            ret = EnCQueue(&usbbt_sco_rx_trans_queue, (CQItemType *)sco_hdr, sizeof(sco_hdr));
            if (ret) {
                TRACE(0, "save sco_hdr fail ret %d", ret);
                ResetCQueue(&usbbt_sco_rx_trans_queue);
            }
            if (offset + block_len > frameLen) {
                tail_len = frameLen - offset;
            } else {
                tail_len = block_len;
            }
            ret = EnCQueue(&usbbt_sco_rx_trans_queue, (uint8_t*)(&buf[4]) + offset, tail_len);
            if (ret) {
                TRACE(0, "save_data_to_sco_rx_trans_queue fail ret %d", ret);
            }
            iso_send_remain_len = block_len - tail_len;
            offset += tail_len;
            int_unlock(lock);
        }

        if (!iso_send_runnig) {
            if (LengthOfCQueue(&usbbt_sco_rx_trans_queue) > (frameLen*2)) {
                TRACE(0, "st iso send");
                iso_send_runnig = true;
                lock = int_lock();
                DeCQueue(&usbbt_sco_rx_trans_queue, iso_send_buf, iso_current_mps);
                int_unlock(lock);
                if (usbbt_cancel_transfer) {
                    TRACE(0, "usbbt_cancel_xfer sco");
                    return;
                }
                ret = hal_usb_send_epn(EP3ISO_IN, iso_send_buf, iso_current_mps, ZLP_DISABLED);
                if (ret) {
                    TRACE(0, "usb iso send fail %d", ret);
                }
            }
        }
    }
}

int bthci_win_usb_send_to_host(unsigned char *buf, uint16_t len)
{
    int ret = -1;
    uint8_t ep;
    osStatus_t status;
    uint16_t frameLen = len - 1;

    if (usbbt_cancel_transfer) {
        return -1;
    }
    if (usb_mutex) {
        status = osMutexAcquire(usb_mutex, osWaitForever);
        ASSERT(status == osOK, "%s,%d os err=%d", __func__, __LINE__, status);
    }

    if (buf[0] == 0x03) {
        hci_usb_sco_pkt_send_to_host(buf, len);
    } else {
        if (buf[0] == 0x04) {
            ep = EPINT_IN;
        } else if (buf[0] == 0x02) {
            ep = EP2BULK_IN;
        } else {
            TRACE(0, "unknown type %p %p %d %d", buf, hci_c2h_buf, hci_c2h_buf[0], len);
            ret = -1;
            goto exit;
        }

        memcpy(&hci_c2h_buf, buf + 1, frameLen);
        if (usbbt_cancel_transfer) {
            ret = -2;
            goto exit;
        }
        ret = hal_usb_send_epn(ep, hci_c2h_buf, frameLen, ZLP_DISABLED);
        if (!ret) {
            ret = osSemaphoreWait(usb_win_tx_wait_sema_id, 3000);
            if(ret == 0) {
                TRACE(0, "usb tx timeout");
                hal_usb_stop_ep(EP_IN, ep);
                goto exit;
            }
        }
    }

exit:
    if (usb_mutex) {
        status = osMutexRelease(usb_mutex);
        ASSERT(status == osOK, "hci_uart_send_to_host release failed,%d", status);
    }
    return ret;
}

static void usbbt_data_pkt_proc_handle(void)
{
    uint32_t lock;
    uint8_t hci_header[4] = {0};
    uint8_t head_length;
    uint16_t frame_len = 0;
    POSSIBLY_UNUSED enum SCO_CODEC_T sco_codec;

    while (1) {
        lock = int_lock();
        sco_codec = bthci_get_sco_codec_type();

        if (LengthOfCQueue(&usbbt_sco_tx_trans_queue) >= 60) {
            if (sco_codec == SCO_CODEC_MSBC) {
                frame_len = 60;
            } else if (sco_codec == SCO_CODEC_CVSD) {
                frame_len = 120;
            } else {
                TRACE(0, "invalid sco codec");
                ResetCQueue(&usbbt_sco_tx_trans_queue);
                int_unlock(lock);
                break;
            }
            if (iso_recv_cache_status == SCO_CACHE_CACHEING) {
                if (LengthOfCQueue(&usbbt_sco_tx_trans_queue) >= (frame_len*2)) {
                    TRACE(0, "sco tx cache ok");
                    iso_recv_cache_status = SCO_CACHE_OK;
                }
                int_unlock(lock);
                break;
            } else if (iso_recv_cache_status == SCO_CACHE_OK) {
                if (LengthOfCQueue(&usbbt_sco_tx_trans_queue) >= frame_len) {
                    hci_h2c_buf[0] = 0x03;
                    memcpy(&hci_h2c_buf[1], &iso_sco_handle, sizeof(uint16_t)); //sco handle
                    hci_h2c_buf[3] = frame_len;
                    DeCQueue(&usbbt_sco_tx_trans_queue, (CQItemType *)(&hci_h2c_buf[4]), frame_len);
                    int_unlock(lock);
                    bthci_save_data_to_btc_queue((uint8_t *)hci_h2c_buf, frame_len + 4);
                } else {
                    int_unlock(lock);
                    break;
                }
            }
        } else if (LengthOfCQueue(&usbbt_acl_tx_trans_queue) >= 4) {
            head_length = 4;
            PeekCQueueToBuf(&usbbt_acl_tx_trans_queue, (CQItemType *)(hci_header), head_length);
            frame_len = (hci_header[2] | (hci_header[3] << 8)) + head_length;

            if (LengthOfCQueue(&usbbt_acl_tx_trans_queue) >= frame_len) {
                hci_h2c_buf[0] = 0x02;
                DeCQueue(&usbbt_acl_tx_trans_queue, (CQItemType *)(&hci_h2c_buf[1]), frame_len);
                int_unlock(lock);

                bthci_save_data_to_btc_queue((uint8_t *)hci_h2c_buf, frame_len + 1);
            } else {
                int_unlock(lock);
                break;
            }
        } else {
            int_unlock(lock);
            break;
        }
    }

    return;
}

static void usbbt_trans_thread(void const *argument)
{
    uint8_t msg_type;
    osStatus_t status;

    while (1) {
        status = osMessageQueueGet(ubt_msg_id, &msg_type, NULL, osWaitForever);
        if (status == osOK) {
            switch (msg_type)
            {
            case UBT_DATA_MSG:
                usbbt_data_pkt_proc_handle();
                break;
            case UBT_RESET_MSG:
                TRACE(0, "reset transfer");
                hal_usb_stop_ep(EP_IN, EP3ISO_IN);
                hal_usb_stop_ep(EP_OUT, EP3ISO_OUT);
                hal_usb_stop_ep(EP_IN, EP2BULK_IN);
                hal_usb_stop_ep(EP_OUT, EP2BULK_OUT);
                bthci_win_usb_rx_start();
                break;
            default:
                TRACE(0, "unkonw ubt_msg:type:%d", msg_type);
                break;
            }
        }
    }
}

int bthci_win_usb_io_close(void)
{
    usbbt_cancel_transfer = true;
    /* force release sema to avoid hci_usb_tx block the bthci_usb_io_close()*/
    osSemaphoreRelease(usb_win_tx_wait_sema_id);
    TRACE(1, "release hci_usb_tx_sema");
    usb_bt_win_close();

    return 0;
}

int bthci_win_usb_rx_start(void)
{
    int ret;
    ret = hal_usb_recv_epn(EP2BULK_OUT, usbbt_bulk_recv_buf, sizeof(usbbt_bulk_recv_buf));
    if (ret) {
        TRACE(0, "usbbt rx bulk fail:%d", ret);
        usbbt_cancel_transfer = true;
    } else {
        usbbt_cancel_transfer = false;
    }

    return ret;
}

int bthci_win_usb_io_open(void)
{
    TRACE(0, "%s", __func__);
    usb_bt_win_open();
    return 0;
}

int bthci_win_usb_io_init(void)
{
    if (usb_mutex == NULL) {
        usb_mutex = osMutexNew(&usb_mutex_attr);
        ASSERT(usb_mutex != NULL, "%s,%d", __func__, __LINE__);
    }

    InitCQueue(&usbbt_acl_tx_trans_queue, sizeof(usbbt_acl_tx_trans_buf), (uint8_t *)&usbbt_acl_tx_trans_buf);
    InitCQueue(&usbbt_sco_rx_trans_queue, sizeof(usbbt_sco_rx_trans_buf), (uint8_t *)&usbbt_sco_rx_trans_buf);
    InitCQueue(&usbbt_sco_tx_trans_queue, sizeof(usbbt_sco_tx_trans_buf), (uint8_t *)&usbbt_sco_tx_trans_buf);

    if (!ubt_msg_id) {
        ubt_msg_id =  osMessageQueueNew(UBT_MSG_MAX_CNT, sizeof(uint8_t), &ubt_msg_attr);
    }
    if (usbbt_trans_thread_id == NULL) {
        usbbt_trans_thread_id = osThreadCreate(osThread(usbbt_trans_thread), NULL);
        ASSERT(usbbt_trans_thread_id != NULL, "create usbbt_trans_thread fail");
    }

    if (!usb_win_tx_wait_sema_id) {
        usb_win_tx_wait_sema_id = osSemaphoreCreate(osSemaphore(usb_win_tx_wait_sema), 0);
        if (usb_win_tx_wait_sema_id == NULL) {
            TRACE(0, "create usb_win_tx_wait_sema_id fail\n");
            return -1;
        }
    }

    while (osSemaphoreGetCount(usb_win_tx_wait_sema_id)) {
        osStatus_t status = osSemaphoreAcquire(usb_win_tx_wait_sema_id, 100);
        if (status != osOK) {
            TRACE(0, "reset hci_usb_tx_sema fail,%d", status);
            break;
        }
    }

    return 0;
}

void bthci_win_usb_register_io(void)
{
    bthci_io_t t_io = {0};

    t_io.io_init = bthci_win_usb_io_init;
    t_io.io_open = bthci_win_usb_io_open;
    t_io.io_close = bthci_win_usb_io_close;
    t_io.rx_from_host = NULL;
    t_io.send_to_host = bthci_win_usb_send_to_host;
    hci_register_io(&t_io);
}