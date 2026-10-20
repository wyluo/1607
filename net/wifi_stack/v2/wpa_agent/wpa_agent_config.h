/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _WPA_AGENT_CONFIG_H_
#define _WPA_AGENT_CONFIG_H_

#include "stdint.h"
#include "stdbool.h"

#define WPA_SHARED_CONFIG                        "wpa_shared_config"

/**
 ****************************************************************************************
 * @brief Send string commond to WPA agent shared config.
 *
 * @param[in] cmd  Config write string cmd
 ****************************************************************************************
 */
int wpa_agent_config_write(char *cmd);

/**
 ****************************************************************************************
 * @brief Get WPA agent shared config.
 *
 * @return Pointer to the shared memory.
 ****************************************************************************************
 */
char *wpa_agent_config_get(void);
#endif /* _WPA_AGENT_CFG_H_ */
