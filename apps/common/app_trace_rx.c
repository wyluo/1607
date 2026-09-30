/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include "app_trace_rx.h"
#include "hal_trace.h"
#include "stdio.h"
#include "stdarg.h"
#include "string.h"
#include "cmsis_os.h"
#include "stdlib.h"

// Some target don't support heap_api module
#if defined(AUDIO_DEBUG_CMD)
#define APP_TRACE_RX_HEAP
#define SUBPACKAGE_ENABLE
#endif

#if defined(APP_TRACE_RX_HEAP)
#include "heap_api.h"
#else
#define APP_TRACE_RX_CMD_BUF_SIZE       256
#endif

#define APP_TRACE_RX_HEAD_SIZE   4
#define APP_TRACE_RX_NAME_SIZE   20
#define APP_TRACE_RX_ROLE_NUM    30

#define APP_TRACE_RX_BUF_SIZE    1024

#define APP_TRACE_RX_HEAD               '['
#define APP_TRACE_RX_END                ']'
#define APP_TRACE_RX_SEPARATOR          ','
#define APP_TRACE_RX_COLON_SEPARATOR    ':'
#define APP_TRACE_RX_USR_SEPARATOR      '='

typedef enum {
    RX_SUBPACKAGE_MODE_CACHE = 0,
    RX_SUBPACKAGE_MODE_STREAM,
} rx_subpackage_mode_t;

typedef struct{
    char *name;
    uint32_t len;
    uint8_t  *buf;
}APP_TRACE_RX_CFG_T;

typedef struct{
#if defined(APP_TRACE_RX_HEAP)
    uint8_t *buf;
#else
    uint8_t buf[APP_TRACE_RX_CMD_BUF_SIZE];
#endif
    uint32_t len;
}APP_TRACE_RX_MSG;

typedef struct {
    char name[APP_TRACE_RX_NAME_SIZE];
    APP_TRACE_RX_CALLBACK_T callback;
    APP_TRACE_RX_STREAM_CALLBACK_T stream_callback;
    rx_subpackage_mode_t mode;  // RX_SUBPACKAGE_MODE_CACHE or RX_SUBPACKAGE_MODE_STREAM
} APP_TRACE_RX_LIST_T;

typedef struct{
    uint32_t list_num;
    APP_TRACE_RX_LIST_T list[APP_TRACE_RX_ROLE_NUM];
    uint8_t rx_buf[APP_TRACE_RX_BUF_SIZE + 1];
} APP_TRACE_RX_T;

#if defined(_AUTO_TEST_)
extern unsigned int auto_test_prase(unsigned char *cmd, unsigned int len);
#endif

static APP_TRACE_RX_T app_trace_rx;
#ifdef FS_DEMO
#define APP_TRACE_RX_THREAD_STACK_SIZE (1024 * 4)
#else
#define APP_TRACE_RX_THREAD_STACK_SIZE (1024 * 2)
#endif
static osThreadId app_trace_rx_thread_tid;
static void app_trace_rx_thread(void const *argument);
osThreadDef(app_trace_rx_thread, osPriorityNormal, 1, APP_TRACE_RX_THREAD_STACK_SIZE, "app_trace_rx");

#define MAILBOX_SIZE (10)
osMailQDef(app_trace_rx_mailbox, MAILBOX_SIZE, APP_TRACE_RX_MSG);
static osMailQId app_trace_rx_mailbox = NULL;
static uint8_t app_trace_rx_mailbox_cnt = 0;

extern void app_debug_tool_printf(const char *fmt, ...);

#if defined(APP_TRACE_RX_HEAP)
#if defined(APP_TRACE_RX_HEAP_SIZE)
#define HEAP_BUF_SIZE       (APP_TRACE_RX_HEAP_SIZE)
#elif defined(AUDIO_DEBUG_CMD)
#define HEAP_BUF_SIZE       (1024 * 14)
#else
#define HEAP_BUF_SIZE       (1024)
#endif
static heap_handle_t app_trace_rx_heap;
uint8_t app_trace_rx_heap_buf[HEAP_BUF_SIZE]__attribute__((aligned(4)));

void *app_trace_rx_heap_malloc(uint32_t size)
{
    void *ptr = heap_malloc(app_trace_rx_heap,size);
    if (ptr) {
        memset(ptr, 0, size);
        TRACE(3, "[%s] ok size=%u ptr=%p free=%u",
                     __func__,
                     (unsigned)size,
                     ptr,
                     (unsigned)heap_free_size(app_trace_rx_heap));
    } else {
        size_t total = 0, used = 0, max_used = 0;
        heap_memory_info(app_trace_rx_heap, &total, &used, &max_used);
        TRACE(5, "[%s] FAIL need=%u free=%u total=%u used=%u max_used=%u",
                     __func__,
                     (unsigned)size,
                     (unsigned)heap_free_size(app_trace_rx_heap),
                     (unsigned)total,
                     (unsigned)used,
                     (unsigned)max_used);
    }

    return ptr;
}

void app_trace_rx_heap_free(void *mem)
{
    heap_free(app_trace_rx_heap, mem);
}
#endif

static void app_trace_rx_mailbox_init(void)
{
    app_trace_rx_mailbox = osMailCreate(osMailQ(app_trace_rx_mailbox), NULL);
    ASSERT(app_trace_rx_mailbox, "Failed to create app_trace_rx mailbox");
    app_trace_rx_mailbox_cnt = 0;
}

static void app_trace_rx_mailbox_deinit(void)
{
    app_trace_rx_mailbox = NULL;
    app_trace_rx_mailbox_cnt = 0;
}

static int32_t app_trace_rx_mailbox_put(APP_TRACE_RX_MSG *msg)
{
    osStatus status;
    APP_TRACE_RX_MSG *msg_new = NULL;
    msg_new = (APP_TRACE_RX_MSG *)osMailAlloc(app_trace_rx_mailbox, 0);

    if (msg_new == NULL){
        TRACE(1, "[%s]WARNING:mailbox overflow!", __func__);
        return -1;
    }

    memcpy(msg_new, msg, sizeof(APP_TRACE_RX_MSG));

    status = osMailPut(app_trace_rx_mailbox, msg_new);

    if (osOK == status) {
        app_trace_rx_mailbox_cnt++;
    } else {
        TRACE(0, "app_trace_rx: osMailPut fail, status: 0x%x", status);
    }

    return (int32_t)status;
}

static int32_t app_trace_rx_mailbox_get(APP_TRACE_RX_MSG **msg_p)
{
    osEvent evt;
    evt = osMailGet(app_trace_rx_mailbox, osWaitForever);
    if (evt.status == osEventMail) {
        *msg_p = (APP_TRACE_RX_MSG *)evt.value.p;
        return 0;
    }

    return -1;
}

static int32_t app_trace_rx_mailbox_free(APP_TRACE_RX_MSG *msg_p)
{
    osStatus status;

    status = osMailFree(app_trace_rx_mailbox, msg_p);
    if (osOK == status){
        app_trace_rx_mailbox_cnt--;
    }

    return (int32_t)status;
}

int app_trace_rx_dump_list(void)
{
    for(int i=0;i<APP_TRACE_RX_ROLE_NUM;i++)
    {
        TRACE(2,"%d: %s", i, app_trace_rx.list[i].name);
    }
    return 0;
}

int app_trace_rx_is_in_list(const char *name)
{
    for(int i=0;i<APP_TRACE_RX_ROLE_NUM;i++)
    {
        if(!strcmp(app_trace_rx.list[i].name, name))
        {
            return i;
        }
    }
    app_trace_rx_dump_list();
    // TRACE(1,"%s", app_trace_rx.list[0].name);
    // TRACE(1,"%s", name);
    // TRACE(1,"%d", strlen(app_trace_rx.list[0].name));
    // TRACE(1,"%d", strlen(name));
    // TRACE(1,"%d", strcmp(app_trace_rx.list[0].name, name));
    return -1;
}

int app_trace_rx_add_item_to_list(const char *name, APP_TRACE_RX_CALLBACK_T callback)
{
    for(int i=0;i<APP_TRACE_RX_ROLE_NUM;i++)
    {
        if(app_trace_rx.list[i].name[0] == 0)
        {
            memcpy(app_trace_rx.list[i].name, name, strlen(name));
            app_trace_rx.list[i].callback = callback;
            app_trace_rx.list[i].mode = RX_SUBPACKAGE_MODE_CACHE;
            app_trace_rx.list_num++;
            return 0;
        }
    }

    return 1;
}

int app_trace_rx_register_streaming(const char *name, APP_TRACE_RX_STREAM_CALLBACK_T callback)
{
    TRACE(2,"[%s] Add %s", __func__, name);
    int id = app_trace_rx_is_in_list(name);
    if(id != -1)
    {
        app_trace_rx.list[id].stream_callback = callback;
        app_trace_rx.list[id].mode = RX_SUBPACKAGE_MODE_STREAM;
        return 0;
    }
    else
    {
        if (app_trace_rx_add_item_to_list(name, NULL) == 0) {
            id = app_trace_rx_is_in_list(name);
             if(id != -1) {
                app_trace_rx.list[id].stream_callback = callback;
                app_trace_rx.list[id].mode = RX_SUBPACKAGE_MODE_STREAM;
                return 0;
             }
        }
    }
    return 1;
}

int app_trace_rx_del_item_to_list(int id)
{
    memset(app_trace_rx.list[id].name, 0, sizeof(app_trace_rx.list[id].name));
    app_trace_rx.list[id].callback = NULL;
    app_trace_rx.list[id].mode = RX_SUBPACKAGE_MODE_CACHE;
    app_trace_rx.list_num--;

    return 0;
}

int app_trace_rx_register(const char *name, APP_TRACE_RX_CALLBACK_T callback)
{
    TRACE(2,"[%s] Add %s", __func__, name);
    if(app_trace_rx_is_in_list(name) == -1)
    {
        app_trace_rx_add_item_to_list(name, callback);
        // Set mode to CACHE for normal callback registration
        return 0;
    }
    else
    {
        return 0;
    }
}

int app_trace_rx_deregister(const char *name)
{
    int id = 0;

    id = app_trace_rx_is_in_list(name);

    if(id != -1)
    {
        app_trace_rx_del_item_to_list(id);
        return 0;
    }
    else
    {
        return 1;
    }
}

// [test,12,102.99]
static int app_trace_rx_parse(int8_t *buf, unsigned int buf_len, APP_TRACE_RX_CFG_T *cfg)
{
    // TRACE(1,"[%s] Start...", __func__);
    int pos = 0;
    int len = 0;

    for(; pos<APP_TRACE_RX_HEAD_SIZE; pos++)
    {
        if(buf[pos] == APP_TRACE_RX_HEAD)
        {
            buf[pos] = 0;
            break;
        }
    }

    if(pos == APP_TRACE_RX_HEAD_SIZE)
    {
        return 3;
    }

    pos++;

    cfg->name = (char *)(buf+pos);
    for(; pos<APP_TRACE_RX_NAME_SIZE+APP_TRACE_RX_HEAD_SIZE; pos++)
    {
        if (buf[pos] == APP_TRACE_RX_USR_SEPARATOR)
        {
            buf[pos] = 0;
            break;
        }
        if (buf[pos] == APP_TRACE_RX_SEPARATOR)
        {
            buf[pos] = 0;
            break;
        }
    }

    // TRACE(1,"Step1: %s", cfg->name);
    // TRACE(1,"%d", strlen(cfg->name));

    if(pos == APP_TRACE_RX_NAME_SIZE)
    {
        return 1;
    }

    pos++;

    len = 0;
    cfg->buf = (uint8_t*)(buf+pos);
    for(; pos<buf_len; pos++)
    {
        if(buf[pos] == APP_TRACE_RX_END)
        {
            buf[pos] = 0;
            break;
        }
        len++;
    }
    cfg->len = len;
    if(pos == buf_len)
    {
        return 2;
    }

    return 0;
}

void app_bt_cmd_perform_test(const char* ibrt_cmd, uint32_t cmd_len);

#if defined(CONFIG_BES_AUDIO_DUMP)
#include "hal_uart.h"
typedef struct {
    HAL_UART_IRQ_RXDMA_HANDLER_T rxdma;
    uint8_t *rx_buffer;
    uint32_t buff_len;
}NUTTX_RX_T;

NUTTX_RX_T nuttx_rx_process;
static unsigned int app_nuttx_callback(unsigned char *buf, uint32_t len)
{
    TRACE(2,"[%s] len = %d,buf:%s", __func__, len, buf);
    if (nuttx_rx_process.rxdma && nuttx_rx_process.rx_buffer)
    {
        union HAL_UART_IRQ_T status;
        status.reg = 0;
        if (len > nuttx_rx_process.buff_len-1)
            len = nuttx_rx_process.buff_len-1;
        memcpy(nuttx_rx_process.rx_buffer,buf,len);
        nuttx_rx_process.rx_buffer[len]='\n';
        nuttx_rx_process.rxdma(len+1, 0, status);
    }
    if (strncmp("assert",nuttx_rx_process.rx_buffer,6) ==0)
        ASSERT(0,"TEST");
    return 0;
}
void hal_trace_set_rx_hander(HAL_UART_IRQ_RXDMA_HANDLER_T rxdma,uint8_t *rx_buffer, uint32_t buff_len)
{
    nuttx_rx_process.rx_buffer = rx_buffer;
    nuttx_rx_process.buff_len = buff_len;
    nuttx_rx_process.rxdma = rxdma;
}
#endif

#if defined(SUBPACKAGE_ENABLE)
#include "hal_timer.h"

typedef enum {
    RX_SUBPACKAGE_CACHE_NONE = 0,
    RX_SUBPACKAGE_CACHING,
    RX_SUBPACKAGE_CACHE_OK,
    RX_SUBPACKAGE_CACHE_ERROR,
    RX_SUBPACKAGE_CTRL_HANDLED,
} rx_subpackage_status_t;

typedef struct {
    uint32_t tgt_len;
    uint32_t frame_cnt;
    uint32_t frame_size;
    uint32_t data_crc;
} rx_subpackage_info_t;

// The transfer mode is selected purely by the header string:
//   "Subpackage: "       -> CACHE mode  (whole package cached in RAM)
//   "SubpackageStream: " -> STREAM mode (per-frame streaming to flash)
// so a single header carries both the mode and the subpackage info, and the
// info structure stays unchanged for backward compatibility with old tools.
static const char *g_cache_head  = "Subpackage: ";
static const char *g_stream_head = "SubpackageStream: ";

uint8_t *g_cache_buf = NULL;
uint32_t g_cache_curr_len = 0;
uint32_t g_cache_curr_tick = 0;
static rx_subpackage_info_t g_rx_subpackage_info;
static rx_subpackage_mode_t g_rx_subpackage_mode = RX_SUBPACKAGE_MODE_CACHE;
static int g_streaming_id = -1;


static void _rx_subpackage_reset(void)
{
    g_cache_curr_len = 0;
    g_cache_curr_tick = 0;
    // NOTE: Can not clear g_cache_buf
    // g_cache_buf = NULL;
    memset(&g_rx_subpackage_info, 0, sizeof(rx_subpackage_info_t));
    // Mode is decided by the header of each transfer, so restore it to CACHE
    // after every transfer to keep CACHE consumers (e.g. preview) safe.
    g_rx_subpackage_mode = RX_SUBPACKAGE_MODE_CACHE;
    g_streaming_id = -1;
}

static rx_subpackage_status_t _rx_subpackage_process(const uint8_t *buf, uint32_t len)
{
    rx_subpackage_status_t status = RX_SUBPACKAGE_CACHE_NONE;

    if (g_rx_subpackage_info.tgt_len > g_cache_curr_len) {
        if (g_rx_subpackage_info.tgt_len < g_cache_curr_len + len) {
            TRACE(2, "[%s] Cache error. len: %d + %d", __func__, g_cache_curr_len, len);
            _rx_subpackage_reset();
            return RX_SUBPACKAGE_CACHE_ERROR;
        }

        uint32_t curr_tick = hal_fast_sys_timer_get();
        if (FAST_TICKS_TO_MS(curr_tick - g_cache_curr_tick) >= 500) {
            TRACE(2, "[%s] Cache error. time diff: %dms", __func__, FAST_TICKS_TO_MS(curr_tick - g_cache_curr_tick));
            _rx_subpackage_reset();
            return RX_SUBPACKAGE_CACHE_ERROR;
        }

        g_cache_curr_tick = curr_tick;
        uint32_t write_offset = g_cache_curr_len;
        if (g_rx_subpackage_mode == RX_SUBPACKAGE_MODE_STREAM) {
            write_offset = 0;
        }
        if (g_rx_subpackage_mode == RX_SUBPACKAGE_MODE_STREAM && (len > g_rx_subpackage_info.frame_size)) {
             TRACE(2, "[%s] Streaming overflow", __func__);
             _rx_subpackage_reset();
             return RX_SUBPACKAGE_CACHE_ERROR;
        }

        memcpy(g_cache_buf + write_offset, buf, len);
        g_cache_curr_len += len;

        if (g_rx_subpackage_info.tgt_len == g_cache_curr_len) {
            TRACE(2, "[%s] Cache OK: %d", __func__, len);
            status = RX_SUBPACKAGE_CACHE_OK;
        } else {
            TRACE(2, "[%s] Cache g_cache_curr_len: %d", __func__, g_cache_curr_len);
            status = RX_SUBPACKAGE_CACHING;
        }
    } else if (strncmp((char*)buf, g_cache_head, strlen(g_cache_head)) == 0 ||
               strncmp((char*)buf, g_stream_head, strlen(g_stream_head)) == 0) {
        // Select mode by header string, then parse the (unchanged) info struct.
        bool is_stream = (strncmp((char*)buf, g_stream_head, strlen(g_stream_head)) == 0);
        const char *head = is_stream ? g_stream_head : g_cache_head;
        g_rx_subpackage_mode = is_stream ? RX_SUBPACKAGE_MODE_STREAM : RX_SUBPACKAGE_MODE_CACHE;

        if (len == (strlen(head) + sizeof(rx_subpackage_info_t))) {
            memcpy(&g_rx_subpackage_info, buf + strlen(head), sizeof(rx_subpackage_info_t));
            TRACE(2, "[%s] %s tgt_len: %d, frame_cnt: %d, frame_size: %d, crc: %d", __func__,
                is_stream ? "Stream" : "Cache",
                g_rx_subpackage_info.tgt_len,
                g_rx_subpackage_info.frame_cnt,
                g_rx_subpackage_info.frame_size,
                g_rx_subpackage_info.data_crc);

            if (g_cache_buf != NULL) {
                app_trace_rx_heap_free(g_cache_buf);
                g_cache_buf = NULL;
            }

            if (g_rx_subpackage_mode == RX_SUBPACKAGE_MODE_STREAM) {
                g_streaming_id = -1;
                g_cache_buf = (uint8_t *)app_trace_rx_heap_malloc(g_rx_subpackage_info.frame_size + 1);
            } else {
                g_cache_buf = (uint8_t *)app_trace_rx_heap_malloc(g_rx_subpackage_info.tgt_len + 1);
            }

            if (g_cache_buf != NULL) {
                g_cache_curr_tick = hal_fast_sys_timer_get();
                status = RX_SUBPACKAGE_CACHING;
            } else {
                _rx_subpackage_reset();
                TRACE(2, "[%s] Cache error. tgt_len: %d", __func__, g_rx_subpackage_info.tgt_len);
                status = RX_SUBPACKAGE_CACHE_ERROR;
            }
            return status;
        } else {
            TRACE(2, "[%s] Cache error. len: %d", __func__, len);
            _rx_subpackage_reset();
        }
    }

    if (g_rx_subpackage_mode != RX_SUBPACKAGE_MODE_STREAM) {
        return status;
    }

    // ---- STREAM mode: dispatch each frame to the streaming consumer ----
    if (status == RX_SUBPACKAGE_CACHING || status == RX_SUBPACKAGE_CACHE_OK) {
        // Strip the trailing end marker only on the very last frame.
        uint32_t data_len = len;
        int is_last = (status == RX_SUBPACKAGE_CACHE_OK);

        if (g_streaming_id == -1) {
            // First frame: parse the command name from the payload, locate the
            // streaming handler, then deliver this first chunk as STREAM_START.
            char *name_start = NULL;
            int name_len = 0;
            uint8_t *data_start = NULL;

            if (g_cache_buf[0] == APP_TRACE_RX_HEAD) {
                name_start = (char *)g_cache_buf + 1;
                for (uint32_t i = 1; i < len; i++) {
                    if (g_cache_buf[i] == APP_TRACE_RX_SEPARATOR || g_cache_buf[i] == APP_TRACE_RX_USR_SEPARATOR) {
                        name_len = i - 1;
                        data_start = g_cache_buf + i + 1;
                        break;
                    }
                }
            } else {
                name_start = (char *)g_cache_buf;
                for (uint32_t i = 0; i < len; i++) {
                    if (g_cache_buf[i] == APP_TRACE_RX_COLON_SEPARATOR) {
                        name_len = i;
                        data_start = g_cache_buf + i + 1;
                        break;
                    }
                }
            }

            if (name_len <= 0 || data_start == NULL) {
                TRACE(1, "[%s] Streaming parse name fail", __func__);
                _rx_subpackage_reset();
                return RX_SUBPACKAGE_CACHE_ERROR;
            }

            char name_buf[APP_TRACE_RX_NAME_SIZE];
            if (name_len >= APP_TRACE_RX_NAME_SIZE) name_len = APP_TRACE_RX_NAME_SIZE - 1;
            memcpy(name_buf, name_start, name_len);
            name_buf[name_len] = 0;

            g_streaming_id = app_trace_rx_is_in_list(name_buf);
            if (g_streaming_id == -1 ||
                app_trace_rx.list[g_streaming_id].mode != RX_SUBPACKAGE_MODE_STREAM ||
                app_trace_rx.list[g_streaming_id].stream_callback == NULL) {
                TRACE(2, "[%s] No streaming handler for %s (mode=%d)", __func__, name_buf,
                    (g_streaming_id != -1) ? app_trace_rx.list[g_streaming_id].mode : -1);
                _rx_subpackage_reset();
                return RX_SUBPACKAGE_CACHE_ERROR;
            }

            uint32_t payload_len = len - (data_start - g_cache_buf);
            if (is_last && payload_len > 0 && data_start[payload_len - 1] == APP_TRACE_RX_END) {
                payload_len--;
            }
            app_trace_rx.list[g_streaming_id].stream_callback(
                data_start, payload_len, APP_TRACE_RX_STREAM_START, g_rx_subpackage_info.tgt_len);
        } else {
            // Subsequent frames: deliver the whole frame as STREAM_DATA.
            if (is_last && data_len > 0 && g_cache_buf[data_len - 1] == APP_TRACE_RX_END) {
                data_len--;
            }
            if (app_trace_rx.list[g_streaming_id].stream_callback) {
                app_trace_rx.list[g_streaming_id].stream_callback(
                    g_cache_buf, data_len, APP_TRACE_RX_STREAM_DATA, g_rx_subpackage_info.tgt_len);
            }
        }

        // Last frame: finalize with STREAM_END, then reset. The application layer
        // is responsible for reporting the final [CMD] res, so return
        // CTRL_HANDLED to keep the lower layer silent and avoid forwarding.
        if (is_last) {
            if (g_streaming_id != -1 && app_trace_rx.list[g_streaming_id].stream_callback) {
                app_trace_rx.list[g_streaming_id].stream_callback(
                    NULL, 0, APP_TRACE_RX_STREAM_END, g_rx_subpackage_info.tgt_len);
            }
            _rx_subpackage_reset();
            return RX_SUBPACKAGE_CTRL_HANDLED;
        }
    }

    return status;
}
#endif

uint32_t app_trace_rx_process_impl(uint8_t *buf, uint32_t len);
uint32_t app_trace_rx_process(uint8_t *buf, uint32_t len)
{
    if (buf == NULL) {
        app_debug_tool_printf("[CMD] res: 1; info: rx_buf == NULL");
        return 1;
    }

    // TRACE(2, "[%s] len: %d", __func__, len);
    // DUMP8("%x, ", buf, MIN(len, 20));

#if defined(SUBPACKAGE_ENABLE)
    rx_subpackage_status_t status = _rx_subpackage_process(buf, len);
    TRACE(2, "[%s] status: %d", __func__, status);
    if ((status == RX_SUBPACKAGE_CACHING) || (status == RX_SUBPACKAGE_CACHE_ERROR)) {
        app_debug_tool_printf("[CMD] res: 0; info: cache");
        return 4;
    } else if (status == RX_SUBPACKAGE_CACHE_OK) {
        len = g_rx_subpackage_info.tgt_len;
        buf = g_cache_buf;
        _rx_subpackage_reset();
    } else if (status == RX_SUBPACKAGE_CTRL_HANDLED) {
        return 0;
    } else {
        buf[len] = 0;
    }
#endif

    if (len > 15 && (strncmp((char*)buf, "[Speech Tuning,", 15) == 0)) {
        app_trace_rx_process_impl(buf, len);
        return 0;
    }

    APP_TRACE_RX_MSG msg;
#if defined(APP_TRACE_RX_HEAP)
    // NOTE: +1 is for buf[len] = 0 in app_trace_rx_process_impl
    msg.buf = (uint8_t *)app_trace_rx_heap_malloc(len + 1);
    if (NULL == msg.buf) {
        TRACE(0, "[%s] Alloc memory fail!", __func__);
        app_debug_tool_printf("[CMD] res: 1; info: RX alloc mem fail");
        return 2;
    }
#else
    if (len > APP_TRACE_RX_CMD_BUF_SIZE) {
        app_debug_tool_printf("[CMD] res: 1; info: RX len(%d) > CMD_BUF_SIZE(%d)", len, APP_TRACE_RX_CMD_BUF_SIZE);
        return 3;
    }
#endif
    memcpy(msg.buf, buf, len);
    msg.buf[len] = 0;
    msg.len = len;
    app_trace_rx_mailbox_put(&msg);

    return 0;
}

uint32_t app_trace_rx_process_impl(uint8_t *buf, uint32_t len)
{
    int id = 0;
    int res = 0;
    int separator_pos;
    APP_TRACE_RX_CFG_T cfg;

    if (buf == NULL) {
        return 1;
    }

#if 1
    TRACE(2, "[%s] len: %d", __func__, len);
    DUMP8("%x, ", buf, len);
#endif

    buf[len] = 0;
    if (buf[0] == APP_TRACE_RX_HEAD) {
        // [A,B]
        res = app_trace_rx_parse((int8_t *)buf, len, &cfg);
    } else {
        // A:B
        for (separator_pos = 0; separator_pos < len; separator_pos++) {
            if (buf[separator_pos] == APP_TRACE_RX_COLON_SEPARATOR) {
                buf[separator_pos] = 0; //change to EOF
                break;
            }
        }
        if (separator_pos < len) {
            separator_pos++;
            len -= separator_pos;
            cfg.name = (char *)buf;
            cfg.buf  = (uint8_t *)(buf + separator_pos);
            if ((cfg.buf[len-2] == 0xD) && (cfg.buf[len-1] == 0xA)) {
                cfg.buf[len-2] = 0; //change CR to EOF
                cfg.buf[len-1] = 0; //change LF to EOF
                len -= 2;
            } else if ((cfg.buf[len-2] != 0xD) && (cfg.buf[len-1] == 0x0A)) {
                cfg.buf[len-1] = 0; //change LF to EOF
                len -= 1;
            }
            cfg.len  = len;
            TRACE(1, "name=%s, buf=%s, len=%d", cfg.name, cfg.buf, cfg.len);
        } else {
            res = 4;
        }
    }
    if(res) {
        TRACE(1,"[%s]: ERROR: app_trace_rx_parse %d", __func__, res);
        return 2;
    }
    id = app_trace_rx_is_in_list(cfg.name);
    if(id < 0) {
        TRACE(1,"[%s]: invalid cmd: %s", __func__, cfg.name);
        return 3;
    }
    if(app_trace_rx.list[id].callback) {
        app_trace_rx.list[id].callback(cfg.buf, cfg.len);
    } else {
        TRACE(1,"%s null callback", app_trace_rx.list[id].name);
        return 4;
    }
    return 0;
}

static void app_trace_rx_thread(void const *argument)
{
    while (1) {
        APP_TRACE_RX_MSG *msg = NULL;
        if (!app_trace_rx_mailbox_get(&msg)) {
            app_trace_rx_process_impl(msg->buf, msg->len);
#if defined(APP_TRACE_RX_HEAP)
            app_trace_rx_heap_free(msg->buf);
#endif
            app_trace_rx_mailbox_free(msg);
        }
    }
}

static unsigned int app_test_callback(unsigned char *buf, uint32_t len)
{
    TRACE(2,"[%s] len = %d", __func__, len);

    // Process string
    int num_int = 0;
    int num_float = 0.0;
    TRACE(2,"[%s] %s", __func__, buf);
    sscanf((char*)buf, "%d,%d", &num_int, &num_float);

    TRACE(3,"[%s] %d:%d", __func__, num_int, num_float);

    return 0;
}

void app_trace_rx_open(void)
{
    HAL_TRACE_RX_CALLBACK_T rx_proc;

#if defined(_AUTO_TEST_)
    rx_proc = auto_test_prase;
#else
    rx_proc = app_trace_rx_process;
#endif

#if defined(APP_TRACE_RX_HEAP)
    app_trace_rx_heap = heap_register(app_trace_rx_heap_buf, HEAP_BUF_SIZE);
#endif
    app_trace_rx_mailbox_init();
    app_trace_rx_thread_tid = osThreadCreate(osThread(app_trace_rx_thread), NULL);

    hal_trace_rx_open(app_trace_rx.rx_buf, APP_TRACE_RX_BUF_SIZE, rx_proc);

    app_trace_rx_register("test", app_test_callback);
#if defined(CONFIG_BES_AUDIO_DUMP)
    app_trace_rx_register("nuttx", app_nuttx_callback);
#endif
}

void app_trace_rx_close(void)
{
    hal_trace_rx_close();
    osThreadTerminate(app_trace_rx_thread_tid);
#if defined(APP_TRACE_RX_HEAP)
// todo deregister
//    app_trace_rx_heap = heap_deregister(app_trace_rx_heap_buf, HEAP_BUF_SIZE);
#endif
    app_trace_rx_mailbox_deinit();

    app_trace_rx_deregister("test");
#if defined(CONFIG_BES_AUDIO_DUMP)
    app_trace_rx_deregister("nuttx");
#endif
}

// Just check format with ':'
// e.g. audio_test:stream_switch
int32_t app_trace_rx_check_head(uint8_t *cmd, uint16_t len)
{
    for (uint32_t i=0; i<APP_TRACE_RX_ROLE_NUM; i++) {
        if(strncmp(app_trace_rx.list[i].name, (char *)cmd, strlen(app_trace_rx.list[i].name)) == 0) {
            return true;
        }
    }

    return false;
}
