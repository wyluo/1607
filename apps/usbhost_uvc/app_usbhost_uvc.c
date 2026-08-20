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
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include <string.h>
#include "stdlib.h"
#include "hal_location.h"
#include "hal_trace.h"
#include "hal_timer.h"
#include "usb_host_uvc.h"

// #define TEST_PHOTO_MODEL
// #define TEST_DIRECT_MODEL

#define UVC_DEBUG
#ifdef UVC_DEBUG
#define UVC_TRACE(n, s, ...)        TRACE(n, s, ##__VA_ARGS__)
#else
#define UVC_TRACE(n, s, ...)
#endif

#define UVC_IMAGE_WIDTH             352     // 3840 1920 640 352
#define UVC_IMAGE_HEIGHT            280     // 2880 1080 480 280
#define UVC_IMAGE_FPS               15
#define FRAME_BUFFER_SIZE           ALIGN((240 * 1024), 4)
#define USB_CORE_BUFFER_SIZE        ALIGN((1024 * 64 * 2), 4)
#define OS_TIMER_PERIOD_MS          2000
#define APP_UVC_TASK_STACK_SZ       ROUND_UP(8192, 8)

static SRAM_BSS_LOC uint8_t usb_core_buffer[USB_CORE_BUFFER_SIZE];

static struct UVC_CONFIG_T uvc_config = {0};

static uint32_t total_frame_num = 0;
static uint32_t total_bytes = 0;
static bool app_uvc_running = false;

static void app_uvc_timer_handler(void const *param);
osTimerDef(app_uvc_timer, app_uvc_timer_handler);
osTimerId app_uvc_timer_id = NULL;

static void app_uvc_task(void const *argument);
static osThreadId app_uvc_tid = NULL;
SRAM_BSS_LOC static uint64_t os_thread_def_stack_app_uvc [APP_UVC_TASK_STACK_SZ / sizeof(uint64_t)];

static const osThreadAttr_t ThreadAttr_App_Uvc = {
    .name = "app_uvc_task",
    .attr_bits = osThreadDetached,
    .cb_mem = NULL,
    .cb_size = 0U,
    .stack_mem = os_thread_def_stack_app_uvc,
    .stack_size = APP_UVC_TASK_STACK_SZ,
    .priority = osPriorityNormal,
    .tz_module = 1U,                  // indicate calls to secure mode
    .reserved = 0U,
};

osSemaphoreDef(app_uvc_sem);
static osSemaphoreId app_uvc_sem_id = NULL;

static void app_uvc_timer_handler(void const *param)
{
    static uint32_t _frame_num = 0;
    static uint32_t _recv_bytes = 0;
    uint32_t lock;

    lock = int_lock();
    uint32_t fps = (total_frame_num - _frame_num) * 1000 / OS_TIMER_PERIOD_MS;
    uint32_t bps = (total_bytes - _recv_bytes) * 8 / 1000 / OS_TIMER_PERIOD_MS;
    _frame_num = total_frame_num;
    _recv_bytes = total_bytes;
    int_unlock(lock);

    TRACE(1, "fps = %d, speed = %dMbit/s", fps, bps);

    osTimerStart(app_uvc_timer_id, OS_TIMER_PERIOD_MS);
}

static void app_uvc_timer_start(void)
{
    if (NULL == app_uvc_timer_id) {
        app_uvc_timer_id =
            osTimerCreate(osTimer(app_uvc_timer), osTimerOnce, NULL);
        ASSERT(app_uvc_timer_id != NULL,  "%s:%d osTimerCreate failed.", __func__, __LINE__);
    }
    osTimerStart(app_uvc_timer_id, OS_TIMER_PERIOD_MS);
}

static void app_uvc_timer_stop(void)
{
    if (app_uvc_timer_id != NULL) {
        osTimerStop(app_uvc_timer_id);
        osTimerDelete(app_uvc_timer_id);
        app_uvc_timer_id = NULL;
    }
}

static void frame_cb(struct UVC_FRAME_T *frame)
{
    total_frame_num++;
    total_bytes += frame->size;

    if (frame->error != UVC_FRAME_ERROR_NONE) {
        UVC_TRACE(1, "[%s] frame->error = %d", __func__, frame->error);
    }

    switch (frame->config.format) {
    case UVC_FMT_UNCOMPRESSED:
        // process image
        UVC_TRACE(1, "[%s] get YUV frames, size=%d,timestamps = %u, time = %u - %u",
                  __func__, frame->size, frame->timestamps, frame->capture_time, frame->capture_time_finished);
        break;
    case UVC_FMT_MJPEG:
        // process image
        UVC_TRACE(1, "[%s] get MJPG frames, size=%d,timestamps = %u, time = %u - %u",
                  __func__, frame->size, frame->timestamps, frame->capture_time, frame->capture_time_finished);
        break;
    case UVC_FMT_FRAME_BASED:
        // process image
        UVC_TRACE(1, "[%s] get H264 frames, size=%d,timestamps = %u, time = %u - %u",
                  __func__, frame->size, frame->timestamps, frame->capture_time, frame->capture_time_finished);
        break;
    default:
        break;
    }

}

static void app_uvc_state_callback(enum UVC_STATE_T status)
{
    switch (status) {
    case UVC_STATE_CONNECTED:
        if (app_uvc_sem_id) {
            TRACE(1, "connect timet = %d", GET_CURRENT_MS());
            osSemaphoreRelease(app_uvc_sem_id);
        }
        break;
    case UVC_STATE_DISCONNECTED:
        app_uvc_running = false;
        break;
    case UVC_STATE_CONNECT_ABORT:
        UVC_TRACE(1, "USB HOST CONNECTED ABORT!");
    default:
        break;
    }
}

static void uvc_get_format(void)
{
    struct UVC_FORMAT_SIZE_T uvc_format;
    int ret = usb_host_uvc_get_format_size(&uvc_format);
    struct UVC_FORMAT_SIZE_FRAME_T *frame;
    if (ret != 0) {
        UVC_TRACE(1, "[%s]: usb_host_uvc_get_format_size error:%d", __func__, ret);
    }
    UVC_TRACE(1, "fmt_size:%d", uvc_format.format_num);

    for (int i = 0; i < uvc_format.format_num; i++) {
        UVC_TRACE(1, "fmt index:%d, frame num:%d, fmt type:%d,guid type:%d",
                  i + 1, uvc_format.formats[i].frame_num, uvc_format.formats[i].format_type, uvc_format.formats[i].guid_type);
        osDelay(2);
        for (int j = 0; j < uvc_format.formats[i].frame_num; j++) {
            frame = &uvc_format.formats[i].frames[j];
            UVC_TRACE(1, "  frames[%d] w:%d, h:%d", j + 1, frame->width, frame->height);
            osDelay(2);
            if (frame->interval_type == CONTINUOUS_FRAME_INTERVAL) {
                UVC_TRACE(1, "      fps is Continuous ,FPS MAX= %d,MIN = %d,step = %d", frame->interval_max, frame->interval_min, frame->interval_step);
            } else {
                for (int k = 0; k < frame->interval_type; k++) {
                    UVC_TRACE(1, "      fps:%d", UVC_CVT_INR2FPS(frame->interval_val[k]));
                    osDelay(2);
                }
            }
        }
    }

    struct UVC_EXTENSION_UNIT_NODE_T *extension_unit_node = uvc_format.extension_unit_list;
    while (extension_unit_node) {
        UVC_TRACE(1, "bUnitID = %d , GUI = %s", extension_unit_node->bUnitID, extension_unit_node->guidExtensionCode);
        osDelay(2);
        extension_unit_node = extension_unit_node->next;
    }
}


static int app_uvc_config_init(struct UVC_CONFIG_T *config)
{
    memset(config, 0, sizeof(*config));

    config->frame_config.format = UVC_FMT_MJPEG; // UVC_FMT_UNCOMPRESSED;
    config->frame_config.guid_type = FMT_GUID_ANY;
    config->frame_config.fps = UVC_IMAGE_FPS;
    config->frame_config.height = UVC_IMAGE_HEIGHT;
    config->frame_config.width  = UVC_IMAGE_WIDTH;

    config->frame_buffer = (uint8_t *)malloc(FRAME_BUFFER_SIZE * sizeof(uint8_t));
    if (config->frame_buffer == NULL) {
        UVC_TRACE(0, "%s:%d malloc failed.", __func__, __LINE__);
        return -1;
    }
    config->frame_buffer_size = FRAME_BUFFER_SIZE;
    config->core_buffer = usb_core_buffer;
    config->core_buffer_size = USB_CORE_BUFFER_SIZE;

    config->stream_handler = frame_cb;
    config->status_handler = app_uvc_state_callback;

    return 0;
}

static void app_uvc_config_deinit(struct UVC_CONFIG_T *config)
{
    if (config->frame_buffer != NULL) {
        free(config->frame_buffer);
        config->frame_buffer = NULL;
    }
    memset(config, 0, sizeof(*config));
}

void app_usb_host_uvc_test(void)
{
    TRACE(1, "[%s]: enter", __func__);

    app_uvc_tid = osThreadNew((osThreadFunc_t)app_uvc_task, NULL, &ThreadAttr_App_Uvc);
    if (NULL == app_uvc_tid) {
        TRACE(1, "[%s]: create app_uvc_task failed.", __func__);
    }
}

static void app_uvc_task(void const *argument)
{
    int res = 0;

    app_uvc_sem_id = osSemaphoreCreate(osSemaphore(app_uvc_sem), 0);
    if (app_uvc_sem_id == NULL) {
        TRACE(0, "create app_uvc_sem_id failed");
        return;
    }
    res = app_uvc_config_init(&uvc_config);
    if (res) {
        TRACE(0, "app_uvc_config_init failed!");
        osSemaphoreDelete(app_uvc_sem_id);
        app_uvc_sem_id = NULL;
        return;
    }
    res = usb_host_uvc_open(&uvc_config);
    if (res) {
        TRACE(0, "usb_host_uvc_open failed!");
        app_uvc_config_deinit(&uvc_config);
        osSemaphoreDelete(app_uvc_sem_id);
        app_uvc_sem_id = NULL;
        return;
    }
    while (1) {
        osSemaphoreWait(app_uvc_sem_id, osWaitForever);
        uvc_get_format();
        app_uvc_timer_start();
#ifdef TEST_PHOTO_MODEL
        struct UVC_FRAME_T frame;
        struct UVC_FRAME_CONFIG_T frame_config;
        frame_config.format = UVC_FMT_MJPEG;
        frame_config.guid_type = FMT_GUID_ANY;
        frame_config.height = 4160;
        frame_config.width = 3120;
        frame_config.fps = 30;
        app_uvc_running = true;
        while (app_uvc_running) {
            usb_host_uvc_take_photos(&frame, frame_config, 10, osWaitForever);
            if (frame.error != UVC_FRAME_ERROR_NONE) {
                UVC_TRACE(1, "[%s] frame->error = %d", __func__, frame->error);
            }

            UVC_TRACE(1, "[%s] get frames, size=%d,timestamps = %u, time = %u - %u",
                      __func__, frame.size, frame.timestamps, frame.capture_time, frame.capture_time_finished);
            osDelay(1000);
        }
#elif defined(TEST_DIRECT_MODEL)
        uvc_running = true;

        usb_host_uvc_set_format(uvc_config.frame_config);

        while (uvc_running) {
            usb_host_uvc_ctrl(UVC_CTRL_DIRECT_STREAM_ON);

            while (TRUE) {
                usb_host_uvc_ctrl(UVC_CTRL_DIRECT_STREAM_CAPTURE);
                osDelay(1000);
            }

        }
#else
        usb_host_uvc_ctrl(UVC_CTRL_STREAM_ON);

        app_uvc_running = true;
        // osDelay(5000);
        // usb_host_uvc_ctrl(UVC_CTRL_STREAM_OFF);

        // usb_host_uvc_set_format(UVC_FMT_MJPEG,FMT_GUID_ANY, 640, 480, 30);
        while (app_uvc_running) {
            UVC_TRACE(0, "uvc is running ...");
            osDelay(5000);
        }
#endif
    }

    app_uvc_timer_stop();
    usb_host_uvc_ctrl(UVC_CTRL_STREAM_OFF);
    usb_host_uvc_close();
    osSemaphoreDelete(app_uvc_sem_id);
    app_uvc_sem_id = NULL;
    app_uvc_config_deinit(&uvc_config);
    osThreadTerminate(NULL);
}
