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

#include "eshell.h"
#include <stdlib.h>
#include <string.h>

extern int bt_rf_cmd_process( int argc, char **argv );

static void do_bt_rf_test(int argc, char *argv[])
{
    bt_rf_cmd_process(argc,argv);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "btrf", "start bt rf test", do_bt_rf_test);
