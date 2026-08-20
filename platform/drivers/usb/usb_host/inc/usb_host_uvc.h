/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __USB_HOST_VIDEO_H__
#define __USB_HOST_VIDEO_H__

#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

/********************************************************************
 * For Class-specific VS Frame Descriptor's bFrameIntervalType
 * 0: Continuous frame interval
 * 1~255: The number of discrete frame intervals supported (n)
********************************************************************/
#define CONTINUOUS_FRAME_INTERVAL                       0
#define UVC_CVT_INR2FPS(inr)                            ((uint8_t)(1000000000.0 / (inr * 100)))
#define UVC_CVT_FPS2INR(fps)                            ((uint32_t)(1000000000.0 / fps / 100))

#define USB_HOST_UVC_OK                                 0
#define USB_HOST_UVC_FAIL                               -1
#define USB_HOST_UVC_GUID_LEN                           (36 + 1)

enum UVC_STATE_T {
    UVC_STATE_DISCONNECTED = 0,
    UVC_STATE_CONNECTED,
    UVC_STATE_CONNECT_ABORT,
};

enum UVC_FMT_T {
    UVC_FMT_NULL = 0,
    UVC_FMT_UNCOMPRESSED = 1,
    UVC_FMT_MJPEG = 2,
    UVC_FMT_FRAME_BASED = 3,
    UVC_FMT_H264 = 4,
};

enum UVC_FMT_GUID_T {
    FMT_GUID_ANY = 0,
    FMT_GUID_UNDEFINED = 0,
    FMT_GUID_YUY2 = 1,
    FMT_GUID_NV12 = 2,
    FMT_GUID_M420 = 3,
    FMT_GUID_I420 = 4,
    FMT_GUID_H264 = 5,
    FMT_GUID_H265 = 6,
};

enum UVC_CTRL_T {
    UVC_CTRL_STREAM_ON = 0,
    UVC_CTRL_STREAM_BLOCK_MODE_ON,
    UVC_CTRL_DIRECT_STREAM_ON,
    UVC_CTRL_DIRECT_STREAM_CAPTURE,
    UVC_CTRL_STREAM_OFF,
    UVC_CTRL_STREAM_RESET,
    UVC_CTRL_SLEEP,
};

enum UVC_FRAME_ERROR {
    UVC_FRAME_ERROR_NONE = 0,
    UVC_FRAME_ERROR_BUFFER_FULL,
    UVC_FRAME_ERROR_TRANSATION_ERROR,
    UVC_FRAME_ERROR_ANALYSIS_ERROR,
    UVC_FRAME_ERROR_NOT_GET_START_ERROR,
    UVC_FRAME_ERROR_UNKONW,
};

enum UVC_UNIT_CONTROL_REQ {
    UVC_UNIT_CONTROL_REQ_GET = 0,
    UVC_UNIT_CONTROL_REQ_SET,
    UVC_UNIT_CONTROL_REQ_MAX,
    UVC_UNIT_CONTROL_REQ_MIN,
};

struct UVC_FORMAT_SIZE_FRAME_T {
    uint16_t width;
    uint16_t height;
    uint8_t interval_type;                      /*!< frame interval type,  */
    uint32_t interval_default;                  /*!< frame interval default val,  */
    uint32_t interval_min;                      /*!< if frame interval type is CONTINUOUS, frame min interval */
    uint32_t interval_max;                      /*!< if frame interval type is CONTINUOUS, frame max interval */
    uint32_t interval_step;                     /*!< if frame interval type is CONTINUOUS, frame interval step */
    uint32_t *interval_val;                     /*!< if frame interval type is NOT CONTINUOUS, frame interval val */
};

struct UVC_STILL_IMAGE_FRAME_IMAGE_SIZE_T {
    uint16_t wWidth;
    uint16_t wHeight;
};

struct UVC_STILL_IMAGE_FRAME_DESC_T {
    uint8_t bLength;
    uint8_t bDescriptorType;
    uint8_t bDescriptorSubType;
    uint8_t bEndpointAddress;
    uint8_t bNumImageSizePatterns;
    struct UVC_STILL_IMAGE_FRAME_IMAGE_SIZE_T *image_size;
    uint8_t bNumCompressionPattern;
    uint8_t *bCompression;
};

struct UVC_FORMAT_SIZE_FORMAT_T {
    enum UVC_FMT_T format_type;
    enum UVC_FMT_GUID_T guid_type;
    struct UVC_FORMAT_SIZE_FRAME_T *frames;
    uint8_t frame_num;
    struct UVC_STILL_IMAGE_FRAME_DESC_T still_image;
};

struct UVC_EXTENSION_UNIT_NODE_T {
    uint8_t bUnitID;
    char guidExtensionCode[USB_HOST_UVC_GUID_LEN];
    uint8_t bNumControls;
    uint8_t bNrInPins;
    uint8_t bControlSize;
    uint8_t *baSourceID;
    uint8_t *bmControls;
    struct UVC_EXTENSION_UNIT_NODE_T* next;
};

struct UVC_FORMAT_SIZE_T {
    struct UVC_FORMAT_SIZE_FORMAT_T *formats;
    uint8_t format_num;
    struct UVC_EXTENSION_UNIT_NODE_T *extension_unit_list;
};

struct UVC_FRAME_CONFIG_T {
    enum UVC_FMT_T format;
    enum UVC_FMT_GUID_T guid_type;
    uint16_t width;
    uint16_t height;
    uint8_t fps;
};


struct UVC_FRAME_T {
    /** Image data for this frame */
    uint8_t *data;
    /** Size of image data buffer,if size is 0,is  buffer is idle */
    uint32_t size;
    /** Size of struct data buffer,image buffer can not bigger this */
    uint32_t buffer_size;
    /** config of image*/
    struct UVC_FRAME_CONFIG_T config;

    /** Estimate of system time when the device started capturing the image */
    uint32_t capture_time;
    /** Estimate of system time when the device finished receiving the image */
    uint32_t capture_time_finished;
    /** PIC TIMESTAMPS IN UVC STREAM */
    uint32_t timestamps;
    enum UVC_FRAME_ERROR error;
};

struct UVC_CONFIG_T {
    struct UVC_FRAME_CONFIG_T frame_config;

    uint8_t *frame_buffer;
    uint32_t frame_buffer_size;
    uint8_t *core_buffer;
    uint32_t core_buffer_size;

    void (*stream_handler)(struct UVC_FRAME_T *frame);
    void (*status_handler)(enum UVC_STATE_T status);
};

int usb_host_uvc_open(struct UVC_CONFIG_T *config);

int usb_host_uvc_close(void);

int usb_host_uvc_get_format_size(struct UVC_FORMAT_SIZE_T *uvc_format);

int usb_host_uvc_set_format(struct UVC_FRAME_CONFIG_T config);

int usb_host_uvc_ctrl(enum UVC_CTRL_T ctrl);

int usb_host_uvc_take_photos(struct UVC_FRAME_T *frame, struct UVC_FRAME_CONFIG_T config, uint8_t skip_frame_num, uint32_t timeout_ms);

int usb_host_uvc_extension_unit_set(uint8_t UnitID, uint8_t cs, uint8_t *buffer, uint32_t len);

int usb_host_uvc_extension_unit_get(uint8_t UnitID, uint8_t cs, uint8_t *buffer, uint32_t len);

int usb_host_uvc_unit_control_auto_exposure_mode(enum UVC_UNIT_CONTROL_REQ req, uint8_t *auto_mode);

int usb_host_uvc_unit_control_exposure_time_absolute(enum UVC_UNIT_CONTROL_REQ req, uint32_t *time);

int usb_host_uvc_unit_control_focus_absolute(enum UVC_UNIT_CONTROL_REQ req, uint16_t *focused_distance);

int usb_host_uvc_unit_control_zoom_absolute(enum UVC_UNIT_CONTROL_REQ req, uint16_t *focal_length);

int usb_host_uvc_unit_control_gain(enum UVC_UNIT_CONTROL_REQ req, uint16_t *gain_value);

const char* usb_host_uvc_get_fmt_str(enum UVC_FMT_T format);

const char* usb_host_uvc_get_fmt_guid_str(enum UVC_FMT_GUID_T guid_type);

#ifdef __cplusplus
}
#endif

#endif
