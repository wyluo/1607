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
#ifndef __WIFI_NAN_APP_H__
#define __WIFI_NAN_APP_H__

#include "bwifi_event.h"

int wifi_nan_server_start(void);

int wifi_nan_server_stop(void);

int wifi_nan_event_process(BWIFI_NAN_EVENT_ID evt_id, BWIFI_NAN_EVENT_INFO_U *evt_info);

int wifi_nan_tx_test(int time_s, int action);

int wifi_nan_rx_test(int time_s);

void wifi_nan_set_protocol(enum nan_protocol proto);

int wifi_nan_data_terminate(void);

#endif /* __WIFI_NAN_APP_H__ */
