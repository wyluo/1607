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

#ifndef __EAUDIO_POLICY_H__
#define __EAUDIO_POLICY_H__

#include "eaudio_defines.h"

#if defined(__cplusplus)
extern "C" {
#endif

eaudio_device_type_t eaudio_policy_select_primary_output(eaudio_device_type_t devices);
int eaudio_policy_auto_start_after_change_primary(eaudio_device_type_t from, eaudio_device_type_t to);

#if defined(__cplusplus)
}
#endif

#endif /* __EAUDIO_POLICY_H__ */