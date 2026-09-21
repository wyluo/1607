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
#ifndef __SPICAM_CFG_H__
#define __SPICAM_CFG_H__

#include "plat_types.h"

#ifdef __cplusplus
extern "C"
{
#endif

/***************************************
 * camera sesnor I2C CFG.
 * *************************************/
#ifndef CAMERA_SENSOR_I2C_FREQ
#define CAMERA_SENSOR_I2C_FREQ      (1 * 100 * 1000)
#endif //CAMERA_SENSOR_I2C_FREQ

#ifndef CAMERA_SENSOR_I2C_ID
#if defined(CHIP_BEST3601)
#define CAMERA_SENSOR_I2C_ID        HAL_I2C_ID_2
#elif defined(CHIP_BEST1605)
#define CAMERA_SENSOR_I2C_ID        HAL_I2C_ID_0
#elif defined(CHIP_BEST1702)
#define CAMERA_SENSOR_I2C_ID        HAL_I2C_ID_2
#else
#define CAMERA_SENSOR_I2C_ID        HAL_I2C_ID_0
#endif
#endif //CAMERA_SENSOR_I2C_ID

// #define CAMERA_SENSOR_I2C_TASK_MODE

#if defined(CAMERA_I2C_DEV_GC6133)
#define CAMERA_SENSOR_I2C_ADDR      0x40
#define CAMERA_SENSOR_NAME          "gc6133"
#define CAMERA_SENSOR_CFG(s)        GC6133_RG##s
#elif defined(CAMERA_I2C_DEV_GC032A)
#define CAMERA_SENSOR_I2C_ADDR      0x21
#define CAMERA_SENSOR_NAME          "gc032a"
#define CAMERA_SENSOR_CFG(s)        GC032A_RG##s
#elif defined(CAMERA_I2C_DEV_GC0310)
#define CAMERA_SENSOR_I2C_ADDR      0x21
#define CAMERA_SENSOR_NAME          "gc0310"
#define CAMERA_SENSOR_CFG(s)        GC0310_RG##s
#elif defined(CAMERA_I2C_DEV_OC0TB1B)
#define CAMERA_SENSOR_I2C_ADDR      0x36
#define CAMERA_SENSOR_NAME          "oc0tb1b"
#define CAMERA_SENSOR_CFG(s)        OC0TB1B_RG##s
#elif defined(CAMERA_I2C_DEV_OS04E10)
#define CAMERA_AO_MODE              0x3E
#define CAMERA_NORMAL_MODE          0x36
#define CAMERA_SENSOR_I2C_ADDR      CAMERA_AO_MODE
#define CAMERA_SENSOR_NAME          "os04e10"
#define CAMERA_SENSOR_CFG(s)        OS04E10_RG##s
#define CAMERA_INTER_CLK_CALI_TIMEOUT_MS    3
#elif defined(CAMERA_I2C_DEV_SIM)
#endif

/***************************************
 * camera sesnor controls the IO definition.
 * *************************************/
#if defined(CAMERA_I2C_DEV_GC6133) || defined(CAMERA_I2C_DEV_GC032A) || defined(CAMERA_I2C_DEV_GC0310)
#if defined(CHIP_BEST3601)
#define SPICAM_1V8_PIN          HAL_GPIO_PIN_P9_2
#define SPICAM_2V8_PIN          HAL_GPIO_PIN_P9_3
#define SPICAM_PWDN_PIN         HAL_GPIO_PIN_P10_0
#elif defined(CHIP_BEST1502p)
#define SPICAM_PWDN_PIN         HAL_GPIO_PIN_P6_3
#elif defined(CHIP_BEST1605)
#define SPICAM_PWDN_PIN         HAL_GPIO_PIN_P8_0
#elif defined(CHIP_BEST1702)
#define SPICAM_PWDN_PIN         HAL_GPIO_PIN_P6_0
#endif
#elif defined(CAMERA_I2C_DEV_OC0TB1B) || defined(CAMERA_I2C_DEV_OS04E10)
#if defined(CHIP_BEST3601)
#define SPICAM_1V8_PIN          HAL_GPIO_PIN_P9_6
// #define SPICAM_2V8_PIN          HAL_GPIO_PIN_P9_6
#define SPICAM_FSIN_PIN         HAL_GPIO_PIN_P9_7
#define SPICAM_XSHUTDOWN_PIN    HAL_GPIO_PIN_P10_4
#define SPICAM_STROBE_SID_PIN   HAL_GPIO_PIN_P10_5
#endif
#endif

/***************************************
 * camera sesnor test code cfg:
 *      It is used to distinguish the configuration differences of different sensors
 * *************************************/
// #define CAMERA_SENSOR_TEST_DIFF_CFG_GC6133
#define CAMERA_SENSOR_TEST_DIFF_CFG_GC032A
// #define CAMERA_SENSOR_TEST_DIFF_CFG_GC0310
// #define CAMERA_SENSOR_TEST_DIFF_CFG_OC0TB1B
// #define CAMERA_SENSOR_TEST_DIFF_CFG_OS04E10

/***************************************
 * camera sesnor bit order cfg.
 * *************************************/
#define CAMERA_SENSOR_MSB_MODE
// #define CAMERA_SENSOR_LSB_MODE

/***************************************
 * camera sesnor crc cfg:
 *      only GC032A support.
 * *************************************/
// #define CAMERA_SENSOR_CRC_ENABLE
#define CAMERA_SENSOR_CRC_DISABLE

/***************************************
 * camera sesnor output_wirenum cfg:
 *      GC6133 only support 1W_SDR.
 *      GCO32A support 1W/2W/4W SDR/DDR mode.
 *      OC0TB1B only support 2W_SDR.
 *      OS04E10 only support 2W_SDR.
 * *************************************/
// #define CAMERA_SENSOR_DVP_MODE
// #define CAMERA_SENSOR_1W_SDR_MODE
// #define CAMERA_SENSOR_1W_DDR_MODE
#define CAMERA_SENSOR_2W_SDR_MODE
// #define CAMERA_SENSOR_2W_DDR_MODE
// #define CAMERA_SENSOR_4W_SDR_MODE
// #define CAMERA_SENSOR_4W_DDR_MODE

/***************************************
 * camera sesnor output_image cfg.
 * *************************************/
// #define CAMERA_SENSOR_TEST_IMAGE_MODE
#define CAMERA_SENSOR_REAL_IMAGE_MODE

/***************************************
 * camera sesnor image_WH cfg:
 *      GC6133 only support 240x320.
 *      GCO32A support 640x480 320x240 240x320.
 *      OC0TB1B only support 200x200 400x400.
 *      OS04E10 only support 512x512.
 * *************************************/
// #define CAMERA_SENSOR_IMAGE_WH_CFG_240x320
#define CAMERA_SENSOR_IMAGE_WH_CFG_320x240
// #define CAMERA_SENSOR_IMAGE_WH_CFG_480x640
// #define CAMERA_SENSOR_IMAGE_WH_CFG_640x480
// #define CAMERA_SENSOR_IMAGE_WH_CFG_200x200
// #define CAMERA_SENSOR_IMAGE_WH_CFG_400x400
// #define CAMERA_SENSOR_IMAGE_WH_CFG_512x512

/***************************************
 * camera sesnor output_format cfg:
 *      GC6133 only support YUV422.
 *      GCO32A support YUV422 RGB565 RAW.
 *      OC0TB1B only support RAW.
 *      OS04E10 only support RAW.
 * *************************************/
#define CAMERA_SENSOR_OUTPUT_FORMAT_YUV422
// #define CAMERA_SENSOR_OUTPUT_FORMAT_RGB565
// #define CAMERA_SENSOR_OUTPUT_FORMAT_RAW8
// #define CAMERA_SENSOR_OUTPUT_FORMAT_RAW10
// #define CAMERA_SENSOR_OUTPUT_FORMAT_RAW12

/***************************************
 * camera sesnor output_pack cfg:
 *      GC6133 GCO32A support MTK BT656.
 *      OC0TB1B only support MTK.
 *      OS04E10 only support MTK.
 * *************************************/
#define CAMERA_SENSOR_PACK_MODE_MTK
// #define CAMERA_SENSOR_PACK_MODE_BT656

/***************************************
 * camera sesnor work mode:
 *      Only OC0TB1B is supported,
 *      GC6133 GCO32A OS04E10 no support.
 * *************************************/
// #define FSIN_FRAME_SYNC_MODE
// #define FSIN_EXTERNAL_TRIGGER_SNAPSHOT_MODE

/***************************************
 * camera sesnor image_WH cfg parameters.
 * *************************************/
#if defined(CAMERA_SENSOR_IMAGE_WH_CFG_320x240)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0x40
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x01
#define CAMERA_SENSOR_IMAGE_HIGH_L 0xF0
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x00
#elif defined(CAMERA_SENSOR_IMAGE_WH_CFG_240x320)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0xF0
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x00
#define CAMERA_SENSOR_IMAGE_HIGH_L 0x40
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x01
#elif defined(CAMERA_SENSOR_IMAGE_WH_CFG_640x480)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0x80
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x02
#define CAMERA_SENSOR_IMAGE_HIGH_L 0xe0
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x01
#elif defined(CAMERA_SENSOR_IMAGE_WH_CFG_480x640)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0xe0
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x01
#define CAMERA_SENSOR_IMAGE_HIGH_L 0x80
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x02
#elif defined(CAMERA_SENSOR_IMAGE_WH_CFG_200x200)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0xc8
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x00
#define CAMERA_SENSOR_IMAGE_HIGH_L 0xc8
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x00
#elif defined(CAMERA_SENSOR_IMAGE_WH_CFG_400x400)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0x90
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x01
#define CAMERA_SENSOR_IMAGE_HIGH_L 0x90
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x01
#elif defined(CAMERA_SENSOR_IMAGE_WH_CFG_512x512)
#define CAMERA_SENSOR_IMAGE_WIDTH_L 0x00
#define CAMERA_SENSOR_IMAGE_WIDTH_H 0x02
#define CAMERA_SENSOR_IMAGE_HIGH_L 0x00
#define CAMERA_SENSOR_IMAGE_HIGH_H 0x02
#endif //CAMERA_SENSOR_IMAGE_WH_CFG

#if defined(CAMERA_I2C_DEV_GC6133)
/***************************************
 * GC6133 camera sesnor cfg parameters.
 * *************************************/
#if defined(CAMERA_SENSOR_OUTPUT_FORMAT_RGB565)
#define CAMERA_SENSOR_OUTPUT_FORMAT 0x55
#elif defined(CAMERA_SENSOR_OUTPUT_FORMAT_YUV422)
#define CAMERA_SENSOR_OUTPUT_FORMAT 0x54
#endif

#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x00
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x01
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x80
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x00
#endif

#elif defined(CAMERA_I2C_DEV_GC032A)
/***************************************
 * GC032A camera sesnor cfg parameters.
 * *************************************/
#if defined(CAMERA_SENSOR_TEST_IMAGE_MODE)
#define CAMERA_SENSOR_IMAGE_MODE 0x08
#elif defined(CAMERA_SENSOR_REAL_IMAGE_MODE)
#define CAMERA_SENSOR_IMAGE_MODE 0x00
#endif

#if defined(CAMERA_SENSOR_1W_SDR_MODE)
#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x04
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x05
#else
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x88
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x08
#else
#endif

#if defined(CAMERA_SENSOR_CRC_ENABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0xA0
#elif defined(CAMERA_SENSOR_CRC_DISABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0x20
#endif

#elif defined(CAMERA_SENSOR_1W_DDR_MODE)

#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x06
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x07
#else
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0xA8
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x28
#else
#endif

#if defined(CAMERA_SENSOR_CRC_ENABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0xA4
#elif defined(CAMERA_SENSOR_CRC_DISABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0x24
#endif

#elif defined(CAMERA_SENSOR_2W_SDR_MODE)

#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x04
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x05
#else
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0xD8
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x58
#else
#endif

#if defined(CAMERA_SENSOR_CRC_ENABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0xA4
#elif defined(CAMERA_SENSOR_CRC_DISABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0x24
#endif
#elif defined(CAMERA_SENSOR_2W_DDR_MODE)

#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x06
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x07
#else
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0xF8
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x78
#endif

#if defined(CAMERA_SENSOR_CRC_ENABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0xA4
#elif defined(CAMERA_SENSOR_CRC_DISABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0x24
#endif

#elif defined(CAMERA_SENSOR_4W_SDR_MODE)

#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x04
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x05
#else
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0xD8
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x58
#else
#endif

#if defined(CAMERA_SENSOR_CRC_ENABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0xA8
#elif defined(CAMERA_SENSOR_CRC_DISABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0x28
#endif

#elif defined(CAMERA_SENSOR_4W_DDR_MODE)

#if defined(CAMERA_SENSOR_PACK_MODE_MTK)
#define CAMERA_SENSOR_PACK_MODE 0x06
#elif defined(CAMERA_SENSOR_PACK_MODE_BT656)
#define CAMERA_SENSOR_PACK_MODE 0x07
#else
#endif

#if defined(CAMERA_SENSOR_MSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0xF8
#elif defined(CAMERA_SENSOR_LSB_MODE)
#define CAMERA_SENSOR_SB_MODE 0x78
#else
#endif

#if defined(CAMERA_SENSOR_CRC_ENABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0xA8
#elif defined(CAMERA_SENSOR_CRC_DISABLE)
#define CAMERA_SENSOR_CRC_MODE_CFG 0x28
#endif
#endif //CAMERA_SENSOR_1W_SDR_MODE

#elif defined(CAMERA_I2C_DEV_GC0310)
/***************************************
 * GC0310 camera sesnor cfg parameters.
 * *************************************/

#elif defined(CAMERA_I2C_DEV_OC0TB1B)
/***************************************
 * OC0TB1B camera sesnor cfg parameters.
 * *************************************/
#define FSIN_TIMER_IRQ_PERIOD_MS_HIGH             5
#define FSIN_TIMER_IRQ_PERIOD_MS_LOW              64

#elif defined(CAMERA_I2C_DEV_OS04E10)
/***************************************
 * OS04E10 camera sesnor cfg parameters.
 * *************************************/

#endif //CAMERA_I2C_DEV

#define IMAGE_WIDTH ((CAMERA_SENSOR_IMAGE_WIDTH_H << 8) | (CAMERA_SENSOR_IMAGE_WIDTH_L))
#define IMAGE_HIGH ((CAMERA_SENSOR_IMAGE_HIGH_H << 8) | (CAMERA_SENSOR_IMAGE_HIGH_L))

#ifdef __cplusplus
}
#endif

#endif //__SPICAM_CFG_H__
