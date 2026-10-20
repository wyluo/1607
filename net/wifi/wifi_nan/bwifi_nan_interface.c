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
#include "bwifi_event.h"
#include "wifi_nan_app.h"

int bwifi_nan_event_handler(BWIFI_NAN_EVENT_ID evt_id, BWIFI_NAN_EVENT_INFO_U *evt_info)
{
    return wifi_nan_event_process(evt_id, evt_info);
}
