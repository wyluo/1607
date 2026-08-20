/*
 * Copyright (c) 2016, Xilinx Inc. and Contributors. All rights reserved.
 *
 * SPDX-License-Identifier: BSD-3-Clause
 */

#include <metal/compiler.h>
#include "metal-test.h"
#include "FreeRTOS.h"
#include "task.h"
#include "cmsis_os.h"

/* #define MAIN_THREAD_STACK_SZ 512 */
#define MAIN_THREAD_STACK_SZ 2048

static void run_tests(void const *param)
{
	(void)param;

	TRACE(METAL_LOG_ERROR, "%s", __func__);

	(void)metal_tests_run(NULL);
	 vTaskDelete(NULL);
}

int libmetal_test_main(void)
{
	BaseType_t stat;

	TRACE(METAL_LOG_ERROR, "%s", __func__);
	stat = xTaskCreate(run_tests, "run_tests", MAIN_THREAD_STACK_SZ,
			   NULL, osPriorityNormal, NULL);
			   /* NULL, 2, NULL); */

	if (stat != pdPASS) {
		metal_log(METAL_LOG_ERROR, "failed to create run_tests thread\n");
	} else {
		/* Start running FreeRTOS tasks */
		/* vTaskStartScheduler(); */
		TRACE(METAL_LOG_ERROR, "runing the test task");
	}

	/* Will not get here, unless a call is made to vTaskEndScheduler() */
	while (1) {
		metal_asm("wfi\n\t");
	}

	/* suppress compilation warnings*/
	return 0;
}
