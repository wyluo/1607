/*
 * Copyright (c) 2009-2020 Arm Limited. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/*============================ INCLUDES ======================================*/
#include <stdio.h>
#include "platform.h"
#include "arm_2d_helper.h"
#include "arm_2d_disp_adapters.h"

//#include "arm_2d_scene_meter.h"
//#include "arm_2d_scene_watch.h"

#include "arm_2d_benchmark.h"

#define LCD_TARGET_FPS       30
#define APP_STACK_SIZE       (3 * 1024ul)

 __NO_RETURN
static void demo_main_thread (void *argument) 
{
    ARM_2D_UNUSED(argument);
    
    arm_2d_run_benchmark();

    while(1) {
        uint32_t wTick = osKernelGetTickCount();        
        while(arm_fsm_rt_cpl != disp_adapter0_task());
        
        /* lock frame rate */
        osDelayUntil(wTick + (1000 / LCD_TARGET_FPS));
    }

    osThreadExit();
}

extern void Disp0_Init(void);

void arm2d_demo_benchmark(void) 
{
    osThreadAttr_t attr;

    Disp0_Init();

    arm_irq_safe {
        arm_2d_init();
    }

    disp_adapter0_init();

    memset(&attr, 0, sizeof(attr));
    attr.stack_size = APP_STACK_SIZE;

    osThreadNew(demo_main_thread, NULL, &attr);

    while (1) {
        osDelay(1000);
    }
}


