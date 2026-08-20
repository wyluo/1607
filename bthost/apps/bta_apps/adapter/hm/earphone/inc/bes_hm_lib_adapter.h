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
#ifndef __BES_HM_LIB_ADAPTER_H__
#define __BES_HM_LIB_ADAPTER_H__

#include <stdint.h>

// ! [Note]: do not include this header file outside

// These header files provided by HM
#ifdef IS_HM_USING
#include "hm_adapt_bluetooth.h"
#include "hm_adapt_thread_send.h"
#include "hm_lib_msg.h"

#else
#include "hm_adapt_bluetooth_export.h"
#include "hm_adapt_thread_send_export.h"
#include "hm_lib_msg_export.h"

#endif // IS_HM_USING


#ifdef __cplusplus
extern "C" {
#endif

int32_t hm_adapt_send_sdk_message_to_lib(uint32_t id,
                                         uint32_t param0,
                                         uint32_t param1,
                                         uint32_t param2,
                                         uint32_t param3);

#define HM_ADAPT_SEND_MESSAGE_0(id) \
    hm_adapt_send_sdk_message_to_lib(id, 0, 0, 0, 0)
#define HM_ADAPT_SEND_MESSAGE_1(id, param0) \
    hm_adapt_send_sdk_message_to_lib(id, param0, 0, 0, 0)
#define HM_ADAPT_SEND_MESSAGE_2(id, param0, param1) \
    hm_adapt_send_sdk_message_to_lib(id, param0, param1, 0, 0)
#define HM_ADAPT_SEND_MESSAGE_3(id, param0, param1, param2) \
    hm_adapt_send_sdk_message_to_lib(id, param0, param1, param2, 0)
#define HM_ADAPT_SEND_MESSAGE_4(id, param0, param1, param2, param3) \
    hm_adapt_send_sdk_message_to_lib(id, param0, param1, param2, param3)

#ifdef __cplusplus
}
#endif

#endif
