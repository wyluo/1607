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
#ifndef __LOCAL_MUSIC_H__
#define __LOCAL_MUSIC_H__
#ifdef LOCAL_AUDIO_EARBUDS_SUPPORT
enum{
    USB_MSD_ENABLE_NONE,
    USB_MSD_ENABLE_ONLY_USB,
    USB_MSD_ENABLE_USB_MSD,
};

void local_music_init(void);
#endif
#endif//__APP_KEY_H__
