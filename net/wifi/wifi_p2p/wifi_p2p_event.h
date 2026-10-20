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

#ifndef WIFI_P2P_EVENT_H
#define WIFI_P2P_EVENT_H

#include "bwifi_event.h"

bool wifi_p2p_event_process(BWIFI_P2P_EVENT_ID evt_id, BWIFI_P2P_EVENT_INFO_U *evt_info);

#endif /* WIFI_P2P_EVENT_H */
