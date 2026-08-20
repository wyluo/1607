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
#ifndef __DMA_POLLING_STREAM_H__
#define __DMA_POLLING_STREAM_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdbool.h>

/* @brief    stream Open Interface
 * @details  Open the capture stream to enable dma polling
 */
int dma_polling_capture_stream_on(bool on);

#ifdef __cplusplus
}
#endif

#endif
