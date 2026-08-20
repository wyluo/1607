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
#include "arm_2d_scenes.h"

#include "arm_2d_scene_meter.h"
#include "arm_2d_scene_watch.h"

#define LCD_TARGET_FPS       30
#define APP_STACK_SIZE       (3 * 1024ul)

static void scene_meter_loader(void) 
{
    arm_2d_scene_meter_init(&DISP0_ADAPTER);
}

static void scene_watch_loader(void) 
{
    arm_2d_scene_watch_init(&DISP0_ADAPTER);
}


static void scene0_loader(void) 
{
    arm_2d_scene0_init(&DISP0_ADAPTER);
}

static void scene1_loader(void) 
{
    arm_2d_scene1_init(&DISP0_ADAPTER);
}

static void scene2_loader(void) 
{
    arm_2d_scene2_init(&DISP0_ADAPTER);
}

static void scene3_loader(void) 
{
    arm_2d_scene3_init(&DISP0_ADAPTER);
}

static void scene4_loader(void) 
{
    arm_2d_scene4_init(&DISP0_ADAPTER);
}

typedef void scene_loader_t(void);

static scene_loader_t * const c_SceneLoaders[] = {
    scene0_loader,
    scene1_loader,
    scene_meter_loader,
    scene3_loader,
    scene4_loader,
    scene2_loader,
    scene_watch_loader,
};

/* load scene one by one */
static void before_scene_switching_handler(void *pTarget,
                                    arm_2d_scene_player_t *ptPlayer,
                                    arm_2d_scene_t *ptScene)
{
    ARM_2D_UNUSED(pTarget);
    ARM_2D_UNUSED(ptPlayer);
    ARM_2D_UNUSED(ptScene);

    static uint_fast8_t s_chIndex = 0;

    if (s_chIndex >= dimof(c_SceneLoaders)) {
        s_chIndex = 0;
    }
    
    /* call loader */
    c_SceneLoaders[s_chIndex]();
    s_chIndex++;
}

 __NO_RETURN
static void demo_main_thread (void *argument) 
{
    ARM_2D_UNUSED(argument);
    
    while(1) {
        uint32_t wTick = osKernelGetTickCount();        
        while(arm_fsm_rt_cpl != disp_adapter0_task());
        
        /* lock frame rate */
        osDelayUntil(wTick + (1000 / LCD_TARGET_FPS));
    }

    osThreadExit();
}

extern void Disp0_Init(void);

void arm2d_demo_scene(void) 
{
    osThreadAttr_t attr;

    Disp0_Init();

    arm_irq_safe {
        arm_2d_init();
    }

    disp_adapter0_init();

    arm_2d_scene_player_register_before_switching_event_handler(
            &DISP0_ADAPTER,
            before_scene_switching_handler);
    
    arm_2d_scene_player_set_switching_mode( &DISP0_ADAPTER,
                                            ARM_2D_SCENE_SWITCH_MODE_FADE_WHITE);
    arm_2d_scene_player_set_switching_period(&DISP0_ADAPTER, 3000);
    
    arm_2d_scene_player_switch_to_next_scene(&DISP0_ADAPTER);

    memset(&attr, 0, sizeof(attr));
    attr.stack_size = APP_STACK_SIZE;

    osThreadNew(demo_main_thread, NULL, &attr);

    while (1) {
        osDelay(1000);
    }
}

