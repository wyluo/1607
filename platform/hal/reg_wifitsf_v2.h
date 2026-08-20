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
#ifndef __REG_WIFITSF_V2_H__
#define __REG_WIFITSF_V2_H__

#include "plat_types.h"
#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif

struct WIFITSF_T {
    __IO uint32_t CTRL;               // 0x00
    __IO uint32_t TIME_OFFSET;        // 0x04
    __IO uint32_t TIME_LOW;           // 0x08
    __IO uint32_t TIME_HIGH;          // 0x0C
    __IO uint32_t EVENT0;             // 0x10
    __IO uint32_t EVENT1;             // 0x14
    __IO uint32_t EVENT2;             // 0x18
    __IO uint32_t EVENT3;             // 0x1C
    __IO uint32_t INT_STATUS;         // 0x20
    __IO uint32_t INT_MASK;           // 0x24

    __IO uint32_t EVENT0_LOW;         // 0x28
    __IO uint32_t EVENT0_HIGH;        // 0x2C
    __IO uint32_t EVENT1_LOW;         // 0x30
    __IO uint32_t EVENT1_HIGH;        // 0x34
    __IO uint32_t EVENT2_LOW;         // 0x38
    __IO uint32_t EVENT2_HIGH;        // 0x3C
    __IO uint32_t EVENT3_LOW;         // 0x40
    __IO uint32_t EVENT3_HIGH;        // 0x44

    __IO uint32_t TIME_ADJ_LOW;       // 0x48
    __IO uint32_t TIME_ADJ_HIGH;      // 0x4C

    __IO uint32_t XTAL_CYCLE_STEP;    // 0x50
    __IO uint32_t USB_TRIG_THD;       // 0x54
    __IO uint32_t DMA_TRIG_SEL;       // 0x58
    __IO uint32_t STREAM0_INTERVAL;   // 0x5C
    __IO uint32_t PULSE_WIDTH;        // 0x60
    __IO uint32_t TRIG_CTRL;          // 0x64

    __IO uint32_t STREAM0_CTRL;       // 0x68
    __IO uint32_t STREAM1_CTRL;       // 0x6c
    __IO uint32_t STREAM1_INTERVAL;   // 0x70

    __IO uint32_t RESERVED_74[3];     // 0x74

    __IO uint32_t DMA_TIME0_LOW;      // 0x80
    __IO uint32_t DMA_TIME0_HIGH;     // 0x84
    __IO uint32_t DMA_TIME0_FRAC;     // 0x88
    __IO uint32_t DMA_TIME1_LOW;      // 0x8C
    __IO uint32_t DMA_TIME1_HIGH;     // 0x90
    __IO uint32_t DMA_TIME1_FRAC;     // 0x94
    __IO uint32_t DMA_TIME2_LOW;      // 0x98
    __IO uint32_t DMA_TIME2_HIGH;     // 0x9C
    __IO uint32_t DMA_TIME2_FRAC;     // 0xA0
    __IO uint32_t DMA_TIME3_LOW;      // 0xA4
    __IO uint32_t DMA_TIME3_HIGH;     // 0xA8
    __IO uint32_t DMA_TIME3_FRAC;     // 0xAC

    __IO uint32_t STAT_TSF_WF_LOW;    // 0xB0
    __IO uint32_t STAT_TSF_WF_HIGH;   // 0xB4
    __IO uint32_t STAT_TSF_MINE_LOW;  // 0xB8
    __IO uint32_t STAT_TSF_MINE_HIGH; // 0xBC
    __IO uint32_t STAT_TSF_FRAC_MINE; // 0xC0

    __IO uint32_t SW_TRIG_TIME_LOW;   // 0xC4
    __IO uint32_t SW_TRIG_TIME_HIGH;  // 0xC8
    __IO uint32_t EVENT0_OFFSET_LOW;  // 0xCC
    __IO uint32_t EVENT0_OFFSET_HIGH; // 0xD0

#if (CHIP_WIFITSF_VER >= 5)
    __IO uint32_t STREAM0_SYNC_INTERVAL_LOAD;         // 0xD4
    __IO uint32_t WF_TSF_OFFSET_LOW;  // 0xD8
    __IO uint32_t WF_TSF_OFFSET_HIGH; // 0xDC
    __IO uint32_t EVENT1_OFFSET_LOW;  // 0xE0
    __IO uint32_t EVENT1_OFFSET_HIGH; // 0xE4
    __IO uint32_t STREAM1_SYNC_INTERVAL_LOAD;         // 0xE8

    __IO uint32_t RESERVED_EC[5];      // 0xEC
#else
    __IO uint32_t RESERVED_D4[11];    // 0xD4
#endif

    __IO uint32_t EVENT4_LOW;         // 0x100
    __IO uint32_t EVENT4_HIGH;        // 0x104
    __IO uint32_t EVENT5_LOW;         // 0x108
    __IO uint32_t EVENT5_HIGH;        // 0x10C
    __IO uint32_t EVENT6_LOW;         // 0x110
    __IO uint32_t EVENT6_HIGH;        // 0x114
    __IO uint32_t EVENT7_LOW;         // 0x118
    __IO uint32_t EVENT7_HIGH;        // 0x11C
    __IO uint32_t EVENT4;             // 0x120
    __IO uint32_t EVENT5;             // 0x124
    __IO uint32_t EVENT6;             // 0x128
    __IO uint32_t EVENT7;             // 0x12C

#if (CHIP_WIFITSF_VER >= 5)
    __IO uint32_t ISP_VIN0_TRIG_TSF_LOW;              // 0x130
    __IO uint32_t ISP_VIN0_TRIG_TSF_HIGH;             // 0x134
    __IO uint32_t ISP_VIN0_TRIG_TSF_FRAC;             // 0x138
    __IO uint32_t ISP_VIN0_TRIG_FRAME_CNT;            // 0x13C
    __IO uint32_t ISP_VIN1_TRIG_TSF_LOW;              // 0x140
    __IO uint32_t ISP_VIN1_TRIG_TSF_HIGH;             // 0x144
    __IO uint32_t ISP_VIN1_TRIG_TSF_FRAC;             // 0x148
    __IO uint32_t ISP_VIN1_TRIG_FRAME_CNT;            // 0x14C
    __IO uint32_t ISP_VIN2_TRIG_TSF_LOW;              // 0x150
    __IO uint32_t ISP_VIN2_TRIG_TSF_HIGH;             // 0x154
    __IO uint32_t ISP_VIN2_TRIG_TSF_FRAC;             // 0x158
    __IO uint32_t ISP_VIN2_TRIG_FRAME_CNT;            // 0x15C

    __IO uint32_t ISP_PICO_ISP_TRIG_EN;               // 0x160
    __IO uint32_t RESERVED_164[3];                    // 0X164

    __IO uint32_t PICO_ISP_VIN0_TRIG_TSF_LOW;         // 0x170
    __IO uint32_t PICO_ISP_VIN0_TRIG_TSF_HIGH;        // 0x174
    __IO uint32_t PICO_ISP_VIN0_TRIG_TSF_FRAC;        // 0x178
    __IO uint32_t PICO_ISP_VIN0_TRIG_FRAME_CNT;       // 0x17C
    __IO uint32_t PICO_ISP_VIN1_TRIG_TSF_LOW;         // 0x180
    __IO uint32_t PICO_ISP_VIN1_TRIG_TSF_HIGH;        // 0x184
    __IO uint32_t PICO_ISP_VIN1_TRIG_TSF_FRAC;        // 0x188
    __IO uint32_t PICO_ISP_VIN1_TRIG_FRAME_CNT;       // 0x18C
    __IO uint32_t PICO_ISP_VIN2_TRIG_TSF_LOW;         // 0x190
    __IO uint32_t PICO_ISP_VIN2_TRIG_TSF_HIGH;        // 0x194
    __IO uint32_t PICO_ISP_VIN2_TRIG_TSF_FRAC;        // 0x198
    __IO uint32_t PICO_ISP_VIN2_TRIG_FRAME_CNT;       // 0x19C

    __IO uint32_t TOF_VIN0_TRIG_TSF_LOW;              // 0x1A0
    __IO uint32_t TOF_VIN0_TRIG_TSF_HIGH;             // 0x1A4
    __IO uint32_t TOF_VIN0_TRIG_TSF_FRAC;             // 0x1A8
    __IO uint32_t TOF_VIN0_TRIG_FRAME_CNT;            // 0x1AC
    __IO uint32_t TOF_VIN1_TRIG_TSF_LOW;              // 0x1B0
    __IO uint32_t TOF_VIN1_TRIG_TSF_HIGH;             // 0x1B4
    __IO uint32_t TOF_VIN1_TRIG_TSF_FRAC;             // 0x1B8
    __IO uint32_t TOF_VIN1_TRIG_FRAME_CNT;            // 0x1BC
    __IO uint32_t TOF_VIN2_TRIG_TSF_LOW;              // 0x1C0
    __IO uint32_t TOF_VIN2_TRIG_TSF_HIGH;             // 0x1C4
    __IO uint32_t TOF_VIN2_TRIG_TSF_FRAC;             // 0x1C8
    __IO uint32_t TOF_VIN2_TRIG_FRAME_CNT;            // 0x1CC

    __IO uint32_t GPIO_GYRO_TRIG_TSF_LOW_0;           // 0x1D0
    __IO uint32_t GPIO_GYRO_TRIG_TSF_HIGH_0;          // 0x1D4
    __IO uint32_t GPIO_GYRO_TRIG_TSF_FRAC_0;          // 0x1D8
    __IO uint32_t GPIO_GYRO_TRIG_FRAME_CNT;           // 0x1DC
    __IO uint32_t GPIO_GYRO_TRIG_TSF_LOW_1;           // 0x1E0
    __IO uint32_t GPIO_GYRO_TRIG_TSF_HIGH_1;          // 0x1E4
    __IO uint32_t GPIO_GYRO_TRIG_TSF_FRAC_1;          // 0x1E8
#endif
};

// reg_00
#define TSF_TIMER_ENABLE                         (1 << 0)
#define CAPTURE_TRIG0_ENABLE                     (1 << 1)
#define CAPTURE_TRIG1_ENABLE                     (1 << 2)
#define CAPTURE_TRIG2_ENABLE                     (1 << 3)
#define CAPTURE_TRIG3_ENABLE                     (1 << 4)
#define CAPTURE_TRIG0_EDGE_SEL                   (1 << 5)
#define CAPTURE_TRIG1_EDGE_SEL                   (1 << 6)
#define CAPTURE_TRIG2_EDGE_SEL                   (1 << 7)
#define CAPTURE_TRIG3_EDGE_SEL                   (1 << 8)
#define CAPTURE_TRIG0_SRC_SEL(n)                 (((n) & 0x03) << 9)
#define CAPTURE_TRIG0_SRC_SEL_MASK               (0x03 << 9)
#define CAPTURE_TRIG0_SRC_SEL_SHIFT              (9)
#define CAPTURE_TRIG1_SRC_SEL(n)                 (((n) & 0x03) << 11)
#define CAPTURE_TRIG1_SRC_SEL_MASK               (0x03 << 11)
#define CAPTURE_TRIG1_SRC_SEL_SHIFT              (11)
#define CAPTURE_TRIG2_SRC_SEL(n)                 (((n) & 0x03) << 13)
#define CAPTURE_TRIG2_SRC_SEL_MASK               (0x03 << 13)
#define CAPTURE_TRIG2_SRC_SEL_SHIFT              (13)
#define CAPTURE_TRIG3_SRC_SEL(n)                 (((n) & 0x03) << 15)
#define CAPTURE_TRIG3_SRC_SEL_MASK               (0x03 << 15)
#define CAPTURE_TRIG3_SRC_SEL_SHIFT              (15)
#define TSF_SW_STORE_TRIG                        (17)
#define TSF_PRESCALE(n)                          (((n) & 0xFF) << 18)
#define TSF_PRESCALE_MASK                        (0xFF << 18)
#define TSF_PRESCALE_SHIFT                       (18)
#define TSF_WIFI_UPDATE_ENABLE                   (1 << 26)
#define TSF_CYCLE_COMP_ENABLE                    (1 << 27)
#define TSF_WIFI_UPDATE_QUICK                    (1 << 28)

// reg_04 tsf adjust
#define TSF_ADJUST_REQUEST                       (1 << 0)

// reg_10
#define TSF_EVENT0_ENABLE                        (1 << 31)

// reg_14
#define TSF_EVENT1_ENABLE                        (1 << 31)

// reg_18
#define TSF_EVENT2_ENABLE                        (1 << 31)

// reg_1C
#define TSF_EVENT3_ENABLE                        (1 << 31)

// reg_20
#define TSF_EVENT0_INT_STATUS                    (1 << 0)
#define TSF_EVENT1_INT_STATUS                    (1 << 1)
#define TSF_EVENT2_INT_STATUS                    (1 << 2)
#define TSF_EVENT3_INT_STATUS                    (1 << 3)
#define CAPTURE_TRIG0_INT_STATUS                 (1 << 4)
#define CAPTURE_TRIG1_INT_STATUS                 (1 << 5)
#define CAPTURE_TRIG2_INT_STATUS                 (1 << 6)
#define CAPTURE_TRIG3_INT_STATUS                 (1 << 7)
#define TSF_EVENT4_INT_STATUS                    (1 << 8)
#define TSF_EVENT5_INT_STATUS                    (1 << 9)
#define TSF_EVENT6_INT_STATUS                    (1 << 10)
#define TSF_EVENT7_INT_STATUS                    (1 << 11)
#define TSF_UPDATE_WIFI_STATUS                   (1 << 16)
#if (CHIP_WIFITSF_VER >= 5)
#define CAPTURE_TOF_TRIG0_INT_STATUS             (1 << 20)
#define CAPTURE_TOF_TRIG1_INT_STATUS             (1 << 21)
#define CAPTURE_TOF_TRIG2_INT_STATUS             (1 << 22)
#define CAPTURE_ISP_TRIG0_INT_STATUS             (1 << 24)
#define CAPTURE_ISP_TRIG1_INT_STATUS             (1 << 25)
#define CAPTURE_ISP_TRIG2_INT_STATUS             (1 << 26)
#define CAPTURE_PICO_ISP_TRIG0_INT_STATUS        (1 << 27)
#define CAPTURE_PICO_ISP_TRIG1_INT_STATUS        (1 << 28)
#define CAPTURE_PICO_ISP_TRIG2_INT_STATUS        (1 << 29)
#define CAPTURE_GPIO_GYRO_INT_STATUS             (1 << 30)
#endif

// reg_24
#define TSF_EVENT0_INT_MASK                      (1 << 0)
#define TSF_EVENT1_INT_MASK                      (1 << 1)
#define TSF_EVENT2_INT_MASK                      (1 << 2)
#define TSF_EVENT3_INT_MASK                      (1 << 3)
#define CAPTURE_TRIG0_INT_MASK                   (1 << 4)
#define CAPTURE_TRIG1_INT_MASK                   (1 << 5)
#define CAPTURE_TRIG2_INT_MASK                   (1 << 6)
#define CAPTURE_TRIG3_INT_MASK                   (1 << 7)
#define TSF_EVENT4_INT_MASK                      (1 << 8)
#define TSF_EVENT5_INT_MASK                      (1 << 9)
#define TSF_EVENT6_INT_MASK                      (1 << 10)
#define TSF_EVENT7_INT_MASK                      (1 << 11)
#if (CHIP_WIFITSF_VER >= 5)
#define CAPTURE_TOF_TRIG0_INT_MASK               (1 << 20)
#define CAPTURE_TOF_TRIG1_INT_MASK               (1 << 21)
#define CAPTURE_TOF_TRIG2_INT_MASK               (1 << 22)
#define CAPTURE_ISP_TRIG0_INT_MASK               (1 << 24)
#define CAPTURE_ISP_TRIG1_INT_MASK               (1 << 25)
#define CAPTURE_ISP_TRIG2_INT_MASK               (1 << 26)
#define CAPTURE_PICO_ISP_TRIG0_INT_MASK          (1 << 27)
#define CAPTURE_PICO_ISP_TRIG1_INT_MASK          (1 << 28)
#define CAPTURE_PICO_ISP_TRIG2_INT_MASK          (1 << 29)
#define CAPTURE_GPIO_GYRO_INT_MASK               (1 << 30)
#endif

// reg_50
#define CFG_CYCLE_STEP_VALUE(n)                  (((n) & 0xFFFFF) << 0)
#define CFG_CYCLE_STEP_VALUE_MASK                (0xFFFFF << 0)
#define CFG_CYCLE_STEP_VALUE_SHIFT               (0)

// reg_54
#define USB_TRIG_THRESHOLD(n)                    (((n) & 0xFFFF) << 0)
#define USB_TRIG_THRESHOLD_MASK                  (0xFFFF << 0)
#define USB_TRIG_THRESHOLD_SHIFT                 (0)

// reg_58
#define DMA_INT0_TRIG_SEL(n)                     (((n) & 0x3F) << 0)
#define DMA_INT0_TRIG_SEL_MASK                   (0x3F << 0)
#define DMA_INT0_TRIG_SEL_SHIFT                  (0)
#define DMA_INT1_TRIG_SEL(n)                     (((n) & 0x3F) << 8)
#define DMA_INT1_TRIG_SEL_MASK                   (0x3F << 8)
#define DMA_INT1_TRIG_SEL_SHIFT                  (8)
#define DMA_INT2_TRIG_SEL(n)                     (((n) & 0x3F) << 16)
#define DMA_INT2_TRIG_SEL_MASK                   (0x3F << 16)
#define DMA_INT2_TRIG_SEL_SHIFT                  (16)
#define DMA_INT3_TRIG_SEL(n)                     (((n) & 0x3F) << 24)
#define DMA_INT3_TRIG_SEL_MASK                   (0x3F << 24)
#define DMA_INT3_TRIG_SEL_SHIFT                  (24)

// reg_60
#define STREAM_PULSE_WIDTH(n)                    (((n) & 0xFFFF) << 0)
#define STREAM_PULSE_WIDTH_MASK                  (0xFFFF << 0)
#define STREAM_PULSE_WIDTH_SHIFT                 (0)
#define EVENT_PULSE_WIDTH(n)                     (((n) & 0xFFFF) << 16)
#define EVENT_PULSE_WIDTH_MASK                   (0xFFFF << 16)
#define EVENT_PULSE_WIDTH_SHIFT                  (16)

// reg_64
#if CHIP_WIFITSF_VER >= 4
#define TSF_CODEC_TRIG_SEL                       (1 << 1)
#define TSF_PGPIO_TRIG_EN                        (1 << 2)
#define TSF_DSI_TRIG_SEL                         (1 << 3)
#define EVENT_DSI_MODE_SEL(n)                    (((n) & 0x7) << 5)
#define EVENT_DSI_MODE_SEL_MASK                  (0x7 << 5)
#define EVENT_DSI_MODE_SEL_SHIFT                 (5)
#define EVENT_PWM_MODE_SEL(n)                    (((n) & 0x7) << 8)
#define EVENT_PWM_MODE_SEL_MASK                  (0x7 << 8)
#define EVENT_PWM_MODE_SEL_SHIFT                 (8)
#define EVENT_PGPIO_MODE_SEL(n)                  (((n) & 0xF) << 11)
#define EVENT_PGPIO_MODE_SEL_MASK                (0xF << 11)
#define EVENT_PGPIO_MODE_SEL_SHIFT               (11)
#define TSF_PGPIO1_TRIG_EN                       (1 << 15)
#define EVENT_PGPIO1_MODE_SEL(n)                 (((n) & 0xF) << 16)
#define EVENT_PGPIO1_MODE_SEL_MASK               (0xF << 16)
#define EVENT_PGPIO1_MODE_SEL_SHIFT              (16)
#else
#define TSF_PGPIO_TRIG_EN                        (1 << 0)
#define TSF_PGPIO_TRIG_EVENT_EN                  (1 << 2)
#define TSF_CODEC_TRIG_SEL                        (1 << 4)
#define TSF_GPIO_TRIG_EN                         (1 << 5)
#define TSF_DSI_TRIG_EN                          (1 << 6)
#define EVENT_DSI_SEL(n)                         (((n) & 0x03) << 7)
#define EVENT_DSI_SEL_MASK                       (0x03 << 7)
#define EVENT_DSI_SEL_SHIFT                      (7)
#define EVENT_PWM_SEL(n)                         (((n) & 0x03) << 9)
#define EVENT_PWM_SEL_MASK                       (0x03 << 9)
#define EVENT_PWM_SEL_SHIFT                      (9)
#define EVENT_PGPIO_MODE_SEL(n)                  (((n) & 0x07) << 11)
#define EVENT_PGPIO_MODE_SEL_MASK                (0x07 << 11)
#define EVENT_PGPIO_MODE_SEL_SHIFT               (11)
#define EVENT_PGPIO_EVENT_SEL(n)                 (((n) & 0x03) << 14)
#define EVENT_PGPIO_EVENT_SEL_MASK               (0x03 << 14)
#define EVENT_PGPIO_EVENT_SEL_SHIFT              (14)
#define EVENT_PGPIO_START_BYPASS                 (1 << 16)
#endif

// reg_68
#define STREAM0_SYNC_EN                          (1 << 0)
#define STREAM0_START_BYPASS                     (1 << 3)
#define STREAM0_START_EVET_SEL(n)                (((n) & 0x07) << 4)
#define STREAM0_START_EVET_SEL_MASK              (0x07 << 4)
#define STREAM0_START_EVET_SEL_SHIFT             (4)

// reg_6c
#define STREAM1_SYNC_EN                          (1 << 0)
#define STREAM1_START_BYPASS                     (1 << 3)
#define STREAM1_START_EVET_SEL(n)                (((n) & 0x07) << 4)
#define STREAM1_START_EVET_SEL_MASK              (0x07 << 4)
#define STREAM1_START_EVET_SEL_SHIFT             (4)

// reg_120
#define TSF_EVENT4_ENABLE                        (1 << 31)

// reg_124
#define TSF_EVENT5_ENABLE                        (1 << 31)

// reg_128
#define TSF_EVENT6_ENABLE                        (1 << 31)

// reg_12c
#define TSF_EVENT7_ENABLE                        (1 << 31)

#if (CHIP_WIFITSF_VER >= 5)
// reg_160
#define ISP_VIN0_TRIG_TSF_EN                     (1 << 0)
#define ISP_VIN1_TRIG_TSF_EN                     (1 << 1)
#define ISP_VIN2_TRIG_TSF_EN                     (1 << 2)
#define PICO_ISP_VIN0_TRIG_TSF_EN                (1 << 3)
#define PICO_ISP_VIN1_TRIG_TSF_EN                (1 << 4)
#define PICO_ISP_VIN2_TRIG_TSF_EN                (1 << 5)
#define TOF_VIN0_TRIG_TSF_EN                     (1 << 6)
#define TOF_VIN1_TRIG_TSF_EN                     (1 << 7)
#define TOF_VIN2_TRIG_TSF_EN                     (1 << 8)
#define GPIO_GYRO_TRIG_SEL_MASK                  (3 << 9)
#define GPIO_GYRO_TRIG_SEL(n)                    ((n) << 9)
#define GPIO_GYRO_TRIG_TSF_EN                    (1 << 11)
#endif

#ifdef __cplusplus
}
#endif

#endif
