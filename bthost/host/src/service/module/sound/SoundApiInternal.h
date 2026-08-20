/***************************************************************************
 *
 * @copyright 2015-2023 BES.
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
 * @author wangzhuli
 * @date 2023.03.16         v1.0
 *
 ****************************************************************************/
#ifndef __SOUND_API_INTERNAL_H__
#define __SOUND_API_INTERNAL_H__

#include "SoundDef.h"

#ifdef __cplusplus
extern "C" {
#endif

bool soundEventEntry(SoundEvt evt);

bool soundSubComplete(SoundEvt extEvt);

bool soundComplete(SoundEvt extEvt);

bool soundTwsLeftRightSideConfirm();

void soundTwsConnectingFailedHandle(uint8_t reason);

bool soundIsBisMode();

#ifdef __cplusplus
}
#endif

#endif /*__SOUND_API_INTERNAL_H__ */
