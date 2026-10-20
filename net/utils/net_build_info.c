/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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

/***************************************************************************
 * Header Files
 ****************************************************************************/
#include "plat_types.h"

/***************************************************************************
 * Pre-process Definations
 ****************************************************************************/
#ifndef NET_COMMIT_ID
#  error "NET_COMMIT_ID"
#endif

#ifndef NET_BUILD_DATE
#  error "NET_BUILD_DATE is necessary"
#endif

/***************************************************************************
 * Public Functions
 ****************************************************************************/
const char *net_build_commit(void)
{
    return TO_STRING(NET_COMMIT_ID);
}

const char *net_build_time(void)
{
    return TO_STRING(NET_BUILD_DATE);
}
