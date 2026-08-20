/*
 * Copyright (c) 2014, Mentor Graphics Corporation
 * All rights reserved.
 *
 * Copyright (c) 2015 Xilinx, Inc. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <metal/sys.h>
#include <metal/irq.h>
#include "platform_info.h"

/* Main hw machinery initialization entry point, called from main()*/
/* return 0 on success */
int init_system(void)
{
	int ret;

	struct metal_init_params metal_params = METAL_INIT_DEFAULTS;

	metal_params.log_level = METAL_LOG_DEBUG;
	/* Low level abstraction layer for openamp initialization */
	ret = metal_init(&metal_params);

	return ret;
}

void cleanup_system()
{
	metal_finish();
}
