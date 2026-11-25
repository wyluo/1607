/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#include "app_trace_rx.h"
#if defined(IOS_IAP2_BLUETOOTH) && defined(BT_SVC_MODULE_TWS_ENABLED)
#include "custom_proto.h"
#include "bta_iap2_api.h"
#endif
#include "bta_tws_ux_api.h"
#include "app_bt_sync.h"
#include "bt_drv_interface.h"

#define UVC_DEBUG
#ifdef UVC_DEBUG
#define UVC_TRACE(n, s, ...)        TRACE(n, s, ##__VA_ARGS__)
#else
#define UVC_TRACE(n, s, ...)
#endif

#define UVC_IMAGE_WIDTH             640     // 3840 1920 640 352
#define UVC_IMAGE_HEIGHT            480     // 2880 1080 480 280
#define UVC_IMAGE_FPS               30
#if defined(DIRECT_STREAM_MODE)
#define FRAME_BUFFER_SIZE           0x0   // direct mode never use frame buffer
#else
#define FRAME_BUFFER_SIZE           ALIGN((300 * 1024), 4)
#endif
#define USB_CORE_BUFFER_SIZE        ALIGN((1024 * 64 * 6), 4)
#define APP_UVC_TASK_STACK_SZ       ROUND_UP(8192, 8)
#define UVC_OK                      0
#define UVC_ERROR                   -1
typedef void (*func_handler_t)(const char *cmd);

typedef struct {
    const char *name;
    func_handler_t handler;
} uvc_cmd_t;

typedef enum {
    UVC_CAPTURE_IDLE = 0,       // Ready to accept photo request
    UVC_CAPTURE_IN_PROGRESS,    // Capture in progress, frame_cb can signal completion
    UVC_CAPTURE_DONE,           // frame_cb signaled completion, waiting for main loop cleanup
} uvc_capture_state_t;
static SRAM_BSS_LOC uint8_t uvc_fb[FRAME_BUFFER_SIZE] ALIGNED(32);
static SRAM_BSS_LOC uint8_t usb_core_buffer[USB_CORE_BUFFER_SIZE];
static struct UVC_CONFIG_T uvc_config = {0};
static bool app_uvc_running = false;
static volatile uvc_capture_state_t uvc_capture_state = UVC_CAPTURE_IDLE;
static volatile bool slave_transfer_pending = false;  // true: data transfer available

static struct UVC_FRAME_CONFIG_T frame_config = {0};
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

/* Semaphore overview:
 *   uvc_cmd_sem       - UVC device connect event, released by app_uvc_state_callback
 *   uvc_capture_sem   - Photo request event, released by app_uvc_take_photo/uvc_capture_photo
 *   uvc_capture_done_sem - Capture completion event, released by frame_cb
 */
osSemaphoreDef(uvc_cmd_sem);
static osSemaphoreId uvc_cmd_sem_id = NULL;
osSemaphoreDef(uvc_capture_sem);
static osSemaphoreId uvc_capture_sem_id = NULL;
osSemaphoreDef(uvc_capture_done_sem);
static osSemaphoreId uvc_capture_done_sem_id = NULL;

/* UVC frame callback, invoked by UVC driver when a complete frame is received.
 * Key responsibilities: save image file, notify main loop of capture completion.
 * Note: done_sem is released only in IN_PROGRESS state to prevent semaphore accumulation
 *       from multiple frame_cb invocations.
 */
static void frame_cb(struct UVC_FRAME_T *frame)
{
    if (frame->error != UVC_FRAME_ERROR_NONE) {
        UVC_TRACE(1, "[%s] frame->error = %d", __func__, frame->error);
    }

    switch (frame->config.format) {
    case UVC_FMT_MJPEG: {
        UVC_TRACE(1, "[%s] get MJPG frames, size=%d,timestamps = %u, time = %u - %u",
                  __func__, frame->size, frame->timestamps, frame->capture_time, frame->capture_time_finished);
#if defined(IOS_IAP2_BLUETOOTH) && defined(BT_SVC_MODULE_TWS_ENABLED)
        char imagename[MAX_FILE_NAME_LENGTH];
        char side = (bta_tws_get_nv_role() == BT_IBRT_MASTER) ? 'R' : 'L';
        snprintf(imagename, sizeof(imagename), "%c-size:%d-ts:%u.jpg", side, frame->size, frame->timestamps);
        iap2_proto_save_file_info(imagename, strlen(imagename), frame->size, frame->data);
        if (bta_tws_get_nv_role() == BT_IBRT_MASTER) {
            iap2_master_send2app(imagename, frame->size);
            UVC_TRACE(1, "[%s] master send image to app", __func__);
        } else {
            slave_transfer_pending = true;
        }
#endif
        // Signal completion only in IN_PROGRESS state to prevent semaphore accumulation
        if (uvc_capture_state == UVC_CAPTURE_IN_PROGRESS) {
            uvc_capture_state = UVC_CAPTURE_DONE;
            if (uvc_capture_done_sem_id) {
                osSemaphoreRelease(uvc_capture_done_sem_id);
            }
        }
        break;
    }
    case UVC_FMT_UNCOMPRESSED:
        UVC_TRACE(1, "[%s] get YUV frames, size=%d,timestamps = %u, time = %u - %u",
                  __func__, frame->size, frame->timestamps, frame->capture_time, frame->capture_time_finished);
        break;
    case UVC_FMT_FRAME_BASED:
        UVC_TRACE(1, "[%s] get H264 frames, size=%d,timestamps = %u, time = %u - %u",
                  __func__, frame->size, frame->timestamps, frame->capture_time, frame->capture_time_finished);
        break;
    default:
        break;
    }

}

/* UVC device state callback, invoked by UVC driver.
 * CONNECTED: release cmd_sem to wake up main task for capture loop
 * DISCONNECTED: set running=false to exit inner capture loop
 */
static void app_uvc_state_callback(enum UVC_STATE_T status)
{
    switch (status) {
    case UVC_STATE_CONNECTED:
        if (uvc_cmd_sem_id) {
            UVC_TRACE(1, "connect time = %d", GET_CURRENT_MS());
            osSemaphoreRelease(uvc_cmd_sem_id);
        }
        break;
    case UVC_STATE_DISCONNECTED:
        app_uvc_running = false;
        if (uvc_capture_done_sem_id) {
            osSemaphoreRelease(uvc_capture_done_sem_id);  // accelerate exit wait
        }
        break;
    case UVC_STATE_CONNECT_ABORT:
        UVC_TRACE(1, "USB HOST CONNECTED ABORT!");
        break;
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
    config->frame_buffer = (uint8_t *)uvc_fb;

    config->frame_buffer_size = FRAME_BUFFER_SIZE;
    config->core_buffer = usb_core_buffer;
    config->core_buffer_size = USB_CORE_BUFFER_SIZE;

    config->stream_handler = frame_cb; // never enter frame_cb in TAKE_PHOTO_MODE
    config->status_handler = app_uvc_state_callback;

    return UVC_OK;
}

static void app_uvc_config_deinit(struct UVC_CONFIG_T *config)
{
    memset(config, 0, sizeof(*config));
}

/* Create three semaphores with rollback on failure */
static int app_uvc_sem_create(void)
{
    uvc_cmd_sem_id = osSemaphoreCreate(osSemaphore(uvc_cmd_sem), 0);
    if (uvc_cmd_sem_id == NULL) {
        UVC_TRACE(0, "create uvc_cmd_sem_id failed");
        return UVC_ERROR;
    }
    uvc_capture_sem_id = osSemaphoreCreate(osSemaphore(uvc_capture_sem), 0);
    if (uvc_capture_sem_id == NULL) {
        UVC_TRACE(0, "create uvc_capture_sem_id failed");
        osSemaphoreDelete(uvc_cmd_sem_id);
        uvc_cmd_sem_id = NULL;
        return UVC_ERROR;
    }
    uvc_capture_done_sem_id = osSemaphoreCreate(osSemaphore(uvc_capture_done_sem), 0);
    if (uvc_capture_done_sem_id == NULL) {
        UVC_TRACE(0, "create uvc_capture_done_sem_id failed");
        osSemaphoreDelete(uvc_capture_sem_id);
        uvc_capture_sem_id = NULL;
        osSemaphoreDelete(uvc_cmd_sem_id);
        uvc_cmd_sem_id = NULL;
        return UVC_ERROR;
    }
    return UVC_OK;
}

/* Delete semaphores in reverse creation order */
static void app_uvc_sem_delete(void)
{
    osSemaphoreDelete(uvc_capture_done_sem_id);
    uvc_capture_done_sem_id = NULL;
    osSemaphoreDelete(uvc_capture_sem_id);
    uvc_capture_sem_id = NULL;
    osSemaphoreDelete(uvc_cmd_sem_id);
    uvc_cmd_sem_id = NULL;
}

/* UVC photo capture main task
 *
 * Overall flow:
 *   1. Initialize semaphores, UVC config, open UVC device
 *   2. Outer while(1): wait for UVC device connection (cmd_sem)
 *   3. Inner while(running): wait for photo request (capture_sem, 200ms timeout)
 *      - On request: STREAM_ON -> CAPTURE -> wait for frame_cb completion (done_sem) -> STREAM_OFF
 *      - On timeout: check slave earbud image transfer
 *   4. On disconnect, return to step 2 and wait for reconnect
 *
 * State machine: IDLE ->(request)-> IN_PROGRESS ->(frame_cb)-> DONE ->(cleanup)-> IDLE
 */
static void app_uvc_task(void const *argument)
{
    int ret = 0;
    ret = app_uvc_sem_create();
    if (ret) {
        UVC_TRACE(0, "app_uvc_sem_create failed!");
        return;
    }

    ret = app_uvc_config_init(&uvc_config);
    if (ret) {
        UVC_TRACE(0, "app_uvc_config_init failed!");
        app_uvc_sem_delete();
        return;
    }
    ret = usb_host_uvc_open(&uvc_config);
    if (ret) {
        UVC_TRACE(0, "usb_host_uvc_open failed!");
        app_uvc_config_deinit(&uvc_config);
        app_uvc_sem_delete();
        return;
    }

    // Outer loop: wait for UVC device connection, re-wait after disconnect
    while (1) {
        osSemaphoreAcquire(uvc_cmd_sem_id, osWaitForever);
        uvc_get_format();
        app_uvc_running = true;
#ifdef TAKE_PHOTO_MODE
        struct UVC_FRAME_T frame;
        memset(&frame, 0, sizeof(frame));
        while (app_uvc_running) {
            // 200ms timeout: balances slave transfer check with responsiveness
            // Returns osOK on success, osErrorTimeout=2 on timeout
            int32_t req_status = osSemaphoreAcquire(uvc_capture_sem_id, 200);
            // Both conditions required: real signal (req_status = 0) AND idle state (prevent re-entry)
            if ((req_status == osOK) && (uvc_capture_state == UVC_CAPTURE_IDLE)) {
                uvc_capture_state = UVC_CAPTURE_IN_PROGRESS;
                ret = usb_host_uvc_take_photos(&frame, frame_config, 5, 3000);
                if ((frame.error != UVC_FRAME_ERROR_NONE) || (ret != USB_HOST_UVC_OK)) {
                    UVC_TRACE(1, "[%s] frame->error = %d, ret = %d", __func__, frame.error, ret);
                } else {
                    UVC_TRACE(1, "[%s] get frames, size=%d,timestamps = %u, time = %u - %u",
                            __func__, frame.size, frame.timestamps, frame.capture_time, frame.capture_time_finished);
                }
                uvc_capture_state = UVC_CAPTURE_IDLE;
            }
#if defined(IOS_IAP2_BLUETOOTH) && defined(BT_SVC_MODULE_TWS_ENABLED)
            // Slave earbud image transfer: when nv_role is slave but ui_role is master,
            // a role switch occurred and the former master (now slave) still needs to send image
            if ((!bta_tws_is_ui_role_switching()) && (bta_tws_get_nv_role() == BT_IBRT_SLAVE) && (bta_tws_get_ui_role() == BT_IBRT_MASTER)) {
                if (slave_transfer_pending) {
                    slave_transfer_pending = false;
                    iap2_slave_send2app();
                    UVC_TRACE(1, "[%s] slave send image to app", __func__);
                }
            }
#endif
        }
#elif defined(DIRECT_STREAM_MODE)
        // Inner loop: handle photo requests, exit on disconnect
        while (app_uvc_running) {
            // 200ms timeout: balances slave transfer check with responsiveness
            // Returns osOK on success, osErrorTimeout=2 on timeout
            int32_t req_status = osSemaphoreAcquire(uvc_capture_sem_id, 200);
            // Both conditions required: real signal (req_status = 0) AND idle state (prevent re-entry)
            if ((req_status == osOK) && (uvc_capture_state == UVC_CAPTURE_IDLE)) {
                uvc_capture_state = UVC_CAPTURE_IN_PROGRESS;
                usb_host_uvc_ctrl(UVC_CTRL_DIRECT_STREAM_ON);
                usb_host_uvc_ctrl(UVC_CTRL_DIRECT_STREAM_CAPTURE);
                // Wait for frame_cb completion signal, 3s timeout as safety guard
                int32_t capture_status = osSemaphoreAcquire(uvc_capture_done_sem_id, 3000);
                if (!app_uvc_running) {
                    uvc_capture_state = UVC_CAPTURE_IDLE;
                    continue;
                }
                if (capture_status != osOK) {
                    UVC_TRACE(1, "[%s] capture failed, status=%d", __func__, capture_status);
                }

                usb_host_uvc_ctrl(UVC_CTRL_STREAM_OFF);
                uvc_capture_state = UVC_CAPTURE_IDLE;
            }
#if defined(IOS_IAP2_BLUETOOTH) && defined(BT_SVC_MODULE_TWS_ENABLED)
            // Slave earbud image transfer: when nv_role is slave but ui_role is master,
            // a role switch occurred and the former master (now slave) still needs to send image
            if ((!bta_tws_is_ui_role_switching()) && (bta_tws_get_nv_role() == BT_IBRT_SLAVE) && (bta_tws_get_ui_role() == BT_IBRT_MASTER)) {
                if (slave_transfer_pending) {
                    slave_transfer_pending = false;
                    iap2_slave_send2app();
                    UVC_TRACE(1, "[%s] slave send image to app", __func__);
                }
            }
#endif
        }
#else
        while (app_uvc_running) {
            uint8_t cur_loop_time = 0;
            UVC_TRACE(0, "uvc open ...");
            usb_host_uvc_ctrl(UVC_CTRL_STREAM_ON);

            // Wait for frame_cb completion signal, 3s timeout as safety guard
            int32_t capture_status = osSemaphoreAcquire(uvc_capture_done_sem_id, 3000);
            if (!app_uvc_running) {
                continue;
            }
            if (capture_status != osOK) {
                UVC_TRACE(1, "[%s] capture failed, status=%d", __func__, capture_status);
            }
            UVC_TRACE(0, "uvc close ...");
            usb_host_uvc_ctrl(UVC_CTRL_STREAM_OFF);
            usb_host_uvc_ctrl(UVC_CTRL_SLEEP);
            while (cur_loop_time < 10) {
                UVC_TRACE(0, "uvc is running ...");
                osDelay(5000);
                cur_loop_time++;
            }
        }
#endif

    }
}

static void uvc_format_cfg(const char *cmd)
{
    uint32_t index = 0, i;
    struct UVC_FORMAT_SIZE_T uvc_format;
    struct UVC_FORMAT_SIZE_FRAME_T *frame;
    uint32_t cmd_len = strlen(cmd);
    for (i = 0; i < cmd_len; i++) {
        if (cmd[i] < '0' || cmd[i] > '9') {
            break;
        }
        index = index * 10 + (cmd[i]-'0');
    }

    int ret = usb_host_uvc_get_format_size(&uvc_format);
    if (ret != 0) {
        UVC_TRACE(1, "[%s]: usb_host_uvc_get_format_size error:%d", __func__, ret);
    }

    for (i = 0; i < uvc_format.format_num; i++) {
        if (uvc_format.formats[i].format_type == UVC_FMT_MJPEG) {
            if ((index > 0) && (index <= uvc_format.formats[i].frame_num)) {
                index--;
                frame = &uvc_format.formats[i].frames[index];
                frame_config.format = UVC_FMT_MJPEG;
                frame_config.guid_type = FMT_GUID_ANY;
                frame_config.height = frame->height;
                frame_config.width = frame->width;
                frame_config.fps = UVC_CVT_INR2FPS(frame->interval_val[0]);
                UVC_TRACE(1, "[%s]: usb_host_uvc_set_format %d x %d", __func__, frame_config.width, frame_config.height);
                usb_host_uvc_set_format(frame_config);
                return;
            }
        }
    }
    UVC_TRACE(1, "[%s]: invalid format index", __func__);
    return;
}

/* TWS synchronized photo callback, triggered by APP_BT_SYNC_OP_UVC_TAKE_PHOTO.
 * Releases capture_sem only in IDLE state to prevent duplicate triggers during capture.
 */
static void app_uvc_take_photo(void)
{
    char side = (bta_tws_get_nv_role() == BT_IBRT_MASTER) ? 'R' : 'L';
    UVC_TRACE(1, "[%s]: %c earbud bt trigger", __func__, side);
    if (uvc_capture_sem_id && (uvc_capture_state == UVC_CAPTURE_IDLE)) {
        osSemaphoreRelease(uvc_capture_sem_id);
    }
}

APP_BT_SYNC_COMMAND_TO_ADD(APP_BT_SYNC_OP_UVC_TAKE_PHOTO, app_uvc_take_photo, NULL);

/* Serial command triggered photo entry point.
 * When TWS is synced, master side triggers both earbuds via bt_sync.
 * Non-TWS or slave side directly releases capture_sem for local capture.
 */
static void uvc_capture_photo(const char *cmd)
{
    if (bta_tws_get_sync_state() == BTA_TWS_SYNCED) {
        if (bta_tws_get_ui_role() == BT_IBRT_MASTER) {
            if (app_bt_sync_enable(APP_BT_SYNC_OP_UVC_TAKE_PHOTO, 0, NULL, APP_BT_SYNC_POLICY_UPDATE)) {
                return;
            }
        }
    }
    if (uvc_capture_state == UVC_CAPTURE_IDLE && uvc_capture_sem_id) {
        UVC_TRACE(1, "[%s]: take photo start", __func__);
        osSemaphoreRelease(uvc_capture_sem_id);
    }
    return;
}

const uvc_cmd_t uvc_cmd_func[]= {
    {"format_cfg", uvc_format_cfg},
    {"take_photo", uvc_capture_photo},
};

static unsigned int uvc_cmd_callback(unsigned char *buf, uint32_t len)
{
    UVC_TRACE(2,"[%s] %s", __func__, buf);
    uint32_t index = 0, i;
    char *cmd = (char *)buf;
    func_handler_t func_handler = NULL;
    uint32_t cmd_len = strlen(cmd);
    // filter ' ' before function
    for (i = 0; i < cmd_len; i++) {
        if (cmd[i] != ' ') {
            cmd += i;
            cmd_len -= i;
            break;
        }
    }
    // UVC_TRACE(1, "cmd=%s, cmd_len=%d", cmd, cmd_len);

    // Separate function and value with ' '
    for (index = 0; index < cmd_len; index++) {
        if (cmd[index] == ' ' || cmd[index] == '\r' || cmd[index] == '\n') {
            break;
        }
    }

    for (i = 0; i < ARRAY_SIZE(uvc_cmd_func); i++) {
        if (strncmp((char *)cmd, uvc_cmd_func[i].name, index) == 0) {
            func_handler = uvc_cmd_func[i].handler;
            break;
        }
    }
    // filter ' ' before value
    for (; index < cmd_len; index++) {
        if (cmd[index] != ' ') {
            break;
        }
    }
    if (func_handler) {
        func_handler(cmd + index);
        // UVC_TRACE(0, "[uvc_cmd] cmd: OK!");
    } else {
        UVC_TRACE(0, "[uvc_cmd] cmd: Can not found cmd: %s", cmd);
    }
    return UVC_OK;
}

/* Module entry point: register serial command callback and create UVC capture task */
void app_uvc_cmd_test(void)
{
    app_trace_rx_register("uvc", uvc_cmd_callback);

    app_uvc_tid = osThreadNew((osThreadFunc_t)app_uvc_task, NULL, &ThreadAttr_App_Uvc);
    if (NULL == app_uvc_tid) {
        UVC_TRACE(1, "[%s]: create app_uvc_task failed.", __func__);
        return;
    }
    return;
}