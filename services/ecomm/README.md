/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
# Directory

api/ - api
demo/ - demo how to use api
component/ - components used by demo
ecomm/ - communication stack

# Features

** zero copy
** internal flow Control
** io independent with protocol
** portable
** CRC check

# Notice

** stm32
   1. one hardware timer is needed to do transport timeout timer
      ** before calling HAL_TIM_Base_Start, call HAL_TIM_Base_Init first, or timer will fire imm!
      ** base timer is ok
   2. gpio signal, timer, spi rx dma, use same IRQ priority, it is very important, spi tx use high priority than others
      ** because using HAL_SPI_TransmitReceive_DMA to receive, if spi tx IRQ lower or equal with spi rx IRQ, spi rx IRQ
      ** may come first, in this IRQ spi tx dma is busy!
   3. spi use soft CS