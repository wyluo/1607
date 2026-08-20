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
#ifndef __HAL_WIFITSF_H__
#define __HAL_WIFITSF_H__

#ifdef __cplusplus
extern "C" {
#endif

#if (CHIP_WIFITSF_VER >= 3)
typedef enum {
    HAL_WIFITSF_PGPIO_MODE_PULSE,
    HAL_WIFITSF_PGPIO_MODE_SQUARE,
#if (CHIP_WIFITSF_VER >= 4)
    HAL_WIFITSF_PGPIO_MODE_ONESHOT,
#endif
} HAL_WIFITSF_PGPIO_MODE_T;

typedef enum {
    HAL_WIFITSF_PGPIO_0,
#if (CHIP_WIFITSF_VER >= 4)
    HAL_WIFITSF_PGPIO_1,
#endif
} HAL_WIFITSF_PGPIO_T;
#endif

typedef enum {
    HAL_WIFITSF_EVENT_0 = 0,
    HAL_WIFITSF_EVENT_1 = 1,
    HAL_WIFITSF_EVENT_2 = 2,
    HAL_WIFITSF_EVENT_3 = 3,

    HAL_WIFITSF_DMA_TRIG_0 = 4,
    HAL_WIFITSF_DMA_TRIG_1 = 5,
    HAL_WIFITSF_DMA_TRIG_2 = 6,
    HAL_WIFITSF_DMA_TRIG_3 = 7,

#if (CHIP_WIFITSF_VER >= 4)
    HAL_WIFITSF_EVENT_4 = 8,
    HAL_WIFITSF_EVENT_5 = 9,
    HAL_WIFITSF_EVENT_6 = 10,
    HAL_WIFITSF_EVENT_7 = 11,
#endif

#if (CHIP_WIFITSF_VER >= 5)
    HAL_WIFITSF_TOF_TRIG_0 = 20,
    HAL_WIFITSF_TOF_TRIG_1 = 21,
    HAL_WIFITSF_TOF_TRIG_2 = 22,

    HAL_WIFITSF_ISP_TRIG_0 = 24,
    HAL_WIFITSF_ISP_TRIG_1 = 25,
    HAL_WIFITSF_ISP_TRIG_2 = 26,
    HAL_WIFITSF_PICO_ISP_TRIG_0 = 27,
    HAL_WIFITSF_PICO_ISP_TRIG_1 = 28,
    HAL_WIFITSF_PICO_ISP_TRIG_2 = 29,

    HAL_WIFITSF_GPIO_GYRO_INT = 30,
#endif

    HAL_WIFITSF_EVENT_QTY,
} HAL_WIFITSF_EVENT_T;

#if (CHIP_WIFITSF_VER >= 4)
typedef enum {
    HAL_WIFITSF_CAPTURE_0  = 4,
    HAL_WIFITSF_CAPTURE_1  = 5,
    HAL_WIFITSF_CAPTURE_2  = 6,
    HAL_WIFITSF_CAPTURE_3  = 7,
} HAL_WIFITSF_CAPTURE_T;

typedef enum {
    HAL_WIFITSF_STREAM_0 = 0,
    HAL_WIFITSF_STREAM_1,
    HAL_WIFITSF_STREAM_QTY,
} HAL_WIFITSF_STREAM_T;
#endif

#if (CHIP_WIFITSF_VER >= 5)
typedef enum {
    HAL_WIFITSF_ISP_TRIG0_REQ = 0,
    HAL_WIFITSF_ISP_TRIG1_REQ = 1,
    HAL_WIFITSF_ISP_TRIG2_REQ = 2,
    HAL_WIFITSF_PICO_ISP_TRIG0_REQ = 3,
    HAL_WIFITSF_PICO_ISP_TRIG1_REQ = 4,
    HAL_WIFITSF_PICO_ISP_TRIG2_REQ = 5,
} HAL_WIFITSF_ISP_TRIG_REQ_T;

typedef enum {
    HAL_WIFITSF_DMA_INT_TRIG0 = 0,
    HAL_WIFITSF_DMA_INT_TRIG1 = 1,
    HAL_WIFITSF_DMA_INT_TRIG2 = 2,
    HAL_WIFITSF_DMA_INT_TRIG3 = 3,
} HAL_WIFITSF_DMA_INT_TRIG_REQ_T;

typedef enum {
    HAL_WIFITSF_DMA_INT_TRIG_SRC_DMA = 0,
    HAL_WIFITSF_DMA_INT_TRIG_SRC_GPIO = 1,
    HAL_WIFITSF_DMA_INT_TRIG_SRC_USB = 2,
    HAL_WIFITSF_DMA_INT_TRIG_SRC_DSI = 3,
} HAL_WIFITSF_DMA_INT_TRIG_SRC_T;

typedef enum {
    HAL_WIFITSF_TOF_TRIG0_REQ = 0,
    HAL_WIFITSF_TOF_TRIG1_REQ = 1,
    HAL_WIFITSF_TOF_TRIG2_REQ = 2,
} HAL_WIFITSF_TOF_TRIG_REQ_T;

typedef enum {
    HAL_WIFITSF_GPIO_GYRO_TIME_0 = 0,
    HAL_WIFITSF_GPIO_GYRO_TIME_1 = 1,
} HAL_WIFITSF_GPIO_GYRO_TIME_T;

typedef enum {
    HAL_WIFITSF_GPIO_GYRO_RISING_EDGE = 0,
    HAL_WIFITSF_GPIO_GYRO_FALLING_EDGE = 1,
    HAL_WIFITSF_GPIO_GYRO_DUAL_EDGE = 2,
} HAL_WIFITSF_GPIO_GYRO_TRIG_SEL_T;

#define HAL_WIFITSF_ISP_TRIG_REQ_TO_EVENT(req) ((req) + HAL_WIFITSF_ISP_TRIG_0)
#define HAL_WIFITSF_DMA_INT_TRIG_REQ_TO_EVENT(req) ((req) + HAL_WIFITSF_DMA_TRIG_0)
#define HAL_WIFITSF_TOF_TRIG_REQ_TO_EVENT(req) ((req) + HAL_WIFITSF_TOF_TRIG_0)
#endif

typedef void (*HAL_WIFITSF_EVENT_CB)(void);

/**
 * @brief  Enable WiFi timestamp filter
 * @return   None
 */
void hal_wifitsf_enable(void);

/**
 * @brief  Disable WiFi timestamp filter
 * @return   None
 */
void hal_wifitsf_disable(void);

/**
 * @brief  Get timer value
 * @details  Retrieve the current timer value.
 * @return   Current timer value
 */
uint64_t hal_wifitsf_timer_get(void);

/**
 * @brief  Set timer value
 * @details  Set the timer to specified value.
 * @param    time    Timer value to set
 * @return   None
 */
void hal_wifitsf_timer_set(uint64_t time);

/**
 * @brief  Get DMA timestamp
 * @details  Retrieve the timestamp from DMA.
 * @return   DMA timestamp value
 */
uint64_t hal_wifitsf_dma_time_get(void);

/**
 * @brief  Get USB timestamp
 * @details  Retrieve the timestamp from USB.
 * @return   USB timestamp value
 */
uint32_t hal_wifitsf_usb_time_get(void);

/**
 * @brief  Set trigger time
 * @details  Configure the trigger time for hardware processing.
 * @param    time    Trigger time value
 * @return   None
 */
void hal_wifitsf_set_trigger_time(uint64_t time);

/**
 * @brief  Set USB trigger threshold
 * @details  Configure the threshold for USB trigger.
 * @param    val     USB threshold value
 * @return   None
 */
void hal_wifitsf_set_usb_trig_threshold(uint32_t val);

/**
 * @brief  Get DMA timestamp high value
 * @details  Retrieve the high 32-bit part of DMA timestamp.
 * @return   DMA timestamp high value
 */
uint32_t hal_wifitsf_dma_time_get_high(void);

/**
 * @brief  Set TSF initialization value
 * @details  Configure the TSF initialization value with low and high parts.
 * @param    low     Low 32-bit TSF value
 * @param    high    High 32-bit TSF value
 * @return   Previous TSF low value
 */
uint32_t hal_wifitsf_set_tsf_init_value(uint32_t low, uint32_t high);

#if (CHIP_WIFITSF_VER >= 2)
/**
 * @brief  Enable event
 * @details  Configure event with callback and trigger timing.
 *           Sets up the event callback and trigger time for event processing.
 * @param    event   Event identifier
 * @param    cb      Event callback function
 * @param    time    Trigger time
 * @return   0 on success, non-zero on failure
 */
int hal_wifitsf_enable_event(HAL_WIFITSF_EVENT_T event, HAL_WIFITSF_EVENT_CB cb, uint64_t time);

/**
 * @brief  Disable event
 * @details  Disable the specified event.
 * @param    event   Event identifier
 * @return   None
 */
void hal_wifitsf_disable_event(HAL_WIFITSF_EVENT_T event);

/**
 * @brief  Select DMA channel
 * @details  Configure DMA channel selection.
 * @param    idx     DMA channel index
 * @param    sel     DMA channel selection
 * @return   None
 */
void hal_wifitsf_dma_sel_cfg(uint8_t idx, uint8_t sel);
#endif

#if (CHIP_WIFITSF_VER >= 3)
/**
 * @brief  Trigger GPIO periodic output
 * @details  Configure GPIO to output periodic pulse/square or oneshot signal.
 *           For pulse/square mode, uses stream with corresponding GPIO (GPIO0 -> stream0, GPIO1 -> stream1).
 *           For oneshot mode, uses event with corresponding GPIO (GPIO0 -> event1, GPIO1 -> event2).
 *           Sets the GPIO mode, period, pulse width and trigger timing,
 *           then pushes the entry to trigger hardware processing.
 * @param    gpio        GPIO identifier (0 or 1)
 * @param    mode        GPIO output mode (PULSE/SQUARE/ONESHOT)
 * @param    period      Trigger period, unit 1 us
 * @param    pulse_width Pulse width for pulse mode, unit 1/24 us
 * @param    time        Trigger time
 * @param    start_imm   Start immediately flag
 * @return   None
 */
void hal_wifitsf_trigger_gpio(HAL_WIFITSF_PGPIO_T gpio, HAL_WIFITSF_PGPIO_MODE_T mode, uint32_t period, uint16_t pulse_width,
        uint64_t time, bool start_imm);
#endif

#if (CHIP_WIFITSF_VER >= 4)
/**
 * @brief  Push stream trigger to hardware
 * @details  Enable periodic GPIO output for specified stream with trigger timing.
 *           Configures the stream event, period and trigger time,
 *           then pushes the entry to trigger hardware processing.
 * @param    event   Event type for stream trigger
 * @param    stream  Stream identifier to be triggered
 * @param    period  Trigger period, unit 1 us
 * @param    time    Trigger time
 * @param    start_imm  Start immediately flag
 * @return   None
 */
void hal_wifitsf_trigger_stream(HAL_WIFITSF_EVENT_T event, HAL_WIFITSF_STREAM_T stream, uint32_t period, uint64_t time, bool start_imm);
#endif

#if (CHIP_WIFITSF_VER >= 5)
/**
 * @brief  Select WiFi interface for TSF timestamp update
 * @details  Configure which WiFi interface timestamp should be updated to TSF module.
 * @param    vif_index   WiFi interface index
 * @return   None
 */
void hal_wifitsf_select_wifi_update(int vif_index);

/**
 * @brief  Enable DMA interrupt trigger
 * @details  Configure DMA interrupt trigger with source and edge detection.
 *           Sets up the interrupt trigger with specified source, edge type,
 *           and configuration parameters.
 * @param    req           DMA interrupt trigger request configuration
 * @param    src           DMA interrupt trigger source (DMA/GPIO/USB/DSI)
 * @param    rising_edge   True for rising edge, false for falling edge
 * @param    cfg           Configuration corresponding to trigger source:
 *                         - channel for DMA
 *                         - unused for GPIO
 *                         - threshold for USB
 *                         - unused for DSI
 * @param    cb            Event callback function in interrupt context
 * @return   None
 */
void hal_wifitsf_enable_dma_int(HAL_WIFITSF_DMA_INT_TRIG_REQ_T req, HAL_WIFITSF_DMA_INT_TRIG_SRC_T src, bool rising_edge, uint32_t cfg, HAL_WIFITSF_EVENT_CB cb);

/**
 * @brief  Enable ISP trigger
 * @details  Configure ISP trigger request with callback and trigger timing.
 *           Sets up the event callback for ISP trigger processing.
 * @param    req   ISP trigger request configuration
 * @param    cb    Event callback function
 * @return   None
 */
void hal_wifitsf_enable_isp_trigger(HAL_WIFITSF_ISP_TRIG_REQ_T req, HAL_WIFITSF_EVENT_CB cb);

/**
 * @brief  Disable ISP trigger
 * @details  Disable the specified ISP trigger request.
 * @param    req   ISP trigger request configuration
 * @return   None
 */
void hal_wifitsf_disable_isp_trigger(HAL_WIFITSF_ISP_TRIG_REQ_T req);

/**
 * @brief  Get ISP trigger time
 * @details  Retrieve the trigger time for the specified ISP trigger request.
 * @param    req   ISP trigger request configuration
 * @return   Trigger time value
 */
uint64_t hal_wifitsf_get_isp_trigger_time(HAL_WIFITSF_ISP_TRIG_REQ_T req);

/**
 * @brief  Get ISP trigger fractional time
 * @details  Retrieve the fractional part of trigger time for the specified ISP trigger request.
 * @param    req   ISP trigger request configuration
 * @return   Fractional time value
 */
uint32_t hal_wifitsf_get_isp_trigger_frac_time(HAL_WIFITSF_ISP_TRIG_REQ_T req);

/**
 * @brief  Get ISP trigger frame count
 * @details  Retrieve the frame count for the specified ISP trigger request.
 * @param    req   ISP trigger request configuration
 * @return   Frame count value
 */
uint16_t hal_wifitsf_get_isp_trigger_frame_cnt(HAL_WIFITSF_ISP_TRIG_REQ_T req);

/**
 * @brief  Enable TOF trigger
 * @details  Configure TOF trigger request with callback and trigger timing.
 *           Sets up the event callback for TOF trigger processing.
 * @param    req   TOF trigger request configuration
 * @param    cb    Event callback function
 * @return   None
 */
void hal_wifitsf_enable_tof_trigger(HAL_WIFITSF_TOF_TRIG_REQ_T req, HAL_WIFITSF_EVENT_CB cb);

/**
 * @brief  Disable TOF trigger
 * @details  Disable the specified TOF trigger request.
 * @param    req   TOF trigger request configuration
 * @return   None
 */
void hal_wifitsf_disable_tof_trigger(HAL_WIFITSF_TOF_TRIG_REQ_T req);

/**
 * @brief  Get TOF trigger time
 * @details  Retrieve the trigger time for the specified TOF trigger request.
 * @param    req   TOF trigger request configuration
 * @return   Trigger time value
 */
uint64_t hal_wifitsf_get_tof_trigger_time(HAL_WIFITSF_TOF_TRIG_REQ_T req);

/**
 * @brief  Get TOF trigger fractional time
 * @details  Retrieve the fractional part of trigger time for the specified TOF trigger request.
 * @param    req   TOF trigger request configuration
 * @return   Fractional time value
 */
uint32_t hal_wifitsf_get_tof_trigger_frac_time(HAL_WIFITSF_TOF_TRIG_REQ_T req);

/**
 * @brief  Get TOF trigger frame count
 * @details  Retrieve the frame count for the specified TOF trigger request.
 * @param    req   TOF trigger request configuration
 * @return   Frame count value
 */
uint16_t hal_wifitsf_get_tof_trigger_frame_cnt(HAL_WIFITSF_TOF_TRIG_REQ_T req);

/**
 * @brief  Enable GPIO gyro trigger
 * @details  Configure GPIO gyro trigger selection with callback function.
 *           Sets up the event callback for gyro trigger processing.
 * @param    sel   GPIO gyro trigger selection
 * @param    cb    Event callback function
 * @return   None
 */
void hal_wifitsf_enable_gpio_gyro_trigger(HAL_WIFITSF_GPIO_GYRO_TRIG_SEL_T sel, HAL_WIFITSF_EVENT_CB cb);

/**
 * @brief  Disable GPIO gyro trigger
 * @details  Disable all GPIO gyro trigger configurations.
 * @return   None
 */
void hal_wifitsf_disable_gpio_gyro_trigger(void);

/**
 * @brief  Get GPIO gyro tag
 * @details  Retrieve the tag information from GPIO gyro trigger.
 * @return   GPIO gyro time structure containing tag data
 */
HAL_WIFITSF_GPIO_GYRO_TIME_T hal_wifitsf_get_gpio_gyro_tag(void);

/**
 * @brief  Get GPIO gyro trigger time
 * @details  Retrieve the trigger time for the specified GPIO gyro trigger request.
 * @param    req   GPIO gyro trigger time configuration
 * @return   Trigger time value
 */
uint64_t hal_wifitsf_get_gpio_gyro_trigger_time(HAL_WIFITSF_GPIO_GYRO_TIME_T req);

/**
 * @brief  Get GPIO gyro trigger fractional time
 * @details  Retrieve the fractional part of trigger time for the specified GPIO gyro trigger request.
 * @param    req   GPIO gyro trigger time configuration
 * @return   Fractional time value
 */
uint32_t hal_wifitsf_get_gpio_gyro_trigger_frac_time(HAL_WIFITSF_GPIO_GYRO_TIME_T req);

/**
 * @brief  Get GPIO gyro trigger frame count
 * @details  Retrieve the frame count for GPIO gyro trigger.
 * @return   Frame count value
 */
uint16_t hal_wifitsf_get_gpio_gyro_trigger_frame_cnt(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
