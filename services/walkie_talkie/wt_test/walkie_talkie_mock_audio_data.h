/**
 * @copyright Copyright (c) 2015-2022 BES Technic.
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
 */

#ifndef __WALKIE_TALKIE_MOCK_AUDIO_DATA_H__
#define __WALKIE_TALKIE_MOCK_AUDIO_DATA_H__

typedef struct
{
    const uint8_t *audio_buf;
    uint32_t data_len;
} WT_AUD_MOCK_SRC_T;

const WT_AUD_MOCK_SRC_T* wt_mock_audio_get_audio_src(uint8_t* addr);


#endif /* __WALKIE_TALKIE_MOCK_AUDIO_DATA_H__ */
