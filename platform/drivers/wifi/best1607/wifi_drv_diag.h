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
#ifndef __WIFI_DRV_DIAG_H__
#define __WIFI_DRV_DIAG_H__

#define  WIFI_DIAG_TPORT_MODULE             "tport "
#define  WIFI_DIAG_FW_MODULE                "fw "
#define  WIFI_DIAG_FW_BACKTRACE_MODULE      "fw_backtrace "

void wifi_diag_main(char *cmd);
#endif
