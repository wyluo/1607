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
#ifndef __BOARD_CONFIG_H__
#define __BOARD_CONFIG_H__

#ifdef __cplusplus
extern "C" {
#endif
#include "hal_aud.h"

#ifdef CONFIG_BOARD_SB45

#ifndef I2S_MCLK_IOMUX_INDEX
#error "I2S_MCLK_IOMUX_INDEX must be defined for SB45 board !"
#endif
#if (I2S_MCLK_IOMUX_INDEX != 12)
#error "Invalid I2S_MCLK_IOMUX_INDEX value !"
#else
#define DEV_MCLK_PIN      HAL_GPIO_PIN_P1_2
#endif
#define DEV_PWRON_PIN     HAL_GPIO_PIN_P0_6
#define DEV_RESET_PIN     HAL_GPIO_PIN_P0_5

#define AUD_STREAM_ID_ACC AUD_STREAM_ID_3
#endif /* CONFIG_BARD_SB45 */

#define DEV_SPI_CLK_PIN   HAL_IOMUX_PIN_P1_4
#define DEV_SPI_CS_PIN    HAL_IOMUX_PIN_P1_5
#define DEV_SPI_MISO_PIN  HAL_IOMUX_PIN_P2_6
#define DEV_SPI_MOSI_PIN  HAL_IOMUX_PIN_P2_7

#ifdef __cplusplus
}
#endif

#endif
