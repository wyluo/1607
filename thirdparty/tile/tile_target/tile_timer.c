/*
 * NOTICE
 *
 * � 2021 Tile Inc.  All Rights Reserved.
 *
 * All code or other information included in the accompanying files (�Tile Source Material�)
 * is CONFIDENTIAL and PROPRIETARY information of Tile Inc. and your access and use is subject
 * to the terms of Tile�s non-disclosure agreement as well as any other applicable agreement
 * with Tile.  The Tile Source Material may not be shared or disclosed outside your company,
 * nor distributed in or with any devices.  You may not use, copy or modify Tile Source
 * Material or any derivatives except for the purposes expressly agreed and approved by Tile.
 * All Tile Source Material is provided AS-IS without warranty of any kind.  Tile does not
 * warrant that the Tile Source Material will be error-free or fit for your purposes.
 * Tile will not be liable for any damages resulting from your use of or inability to use
 * the Tile Source Material.
 * You must include this Notice in any copies you make of the Tile Source Material.
 */

/**
 * @file tile_timer.h
 ** @brief Define a standard Tile Timer Interface
 */
#include "tile_timer.h"
#include "tile_timer_driver.h"
#include "tile_lib.h"


#define tileTimerHandlerDef(name, val) \
static void tile_timer_handler_##name(void const *param) \
{\
    tile_timer_expired( val );\
}\

tileTimerHandlerDef(TILE_CONNECTION_TIMER,			    TILE_CONNECTION_TIMER);
tileTimerHandlerDef(TILE_AUTHENTICATION_TIMER,      TILE_AUTHENTICATION_TIMER);
tileTimerHandlerDef(TILE_TDT_DOUBLETAP_TIMER,       TILE_TDT_DOUBLETAP_TIMER);
tileTimerHandlerDef(TILE_TDT_HDC_TIMER,             TILE_TDT_HDC_TIMER);
tileTimerHandlerDef(TILE_TCU_PARAM_UPDATE_TIMER,    TILE_TCU_PARAM_UPDATE_TIMER);
tileTimerHandlerDef(TILE_TKA_TIMER1,                TILE_TKA_TIMER1);
tileTimerHandlerDef(TILE_TKA_TIMER2,                TILE_TKA_TIMER2);
tileTimerHandlerDef(TILE_TKA_TIMER3,                TILE_TKA_TIMER3);
tileTimerHandlerDef(TILE_TEST_TIMER1,               TILE_TEST_TIMER1);
tileTimerHandlerDef(TILE_TEST_TIMER2,               TILE_TEST_TIMER2);
tileTimerHandlerDef(TILE_TEST_TIMER3,               TILE_TEST_TIMER3);
tileTimerHandlerDef(TILE_TEST_TIMER4,               TILE_TEST_TIMER4);
tileTimerHandlerDef(TILE_TEST_TIMER5,               TILE_TEST_TIMER5);
tileTimerHandlerDef(TILE_TEST_TIMER6,               TILE_TEST_TIMER6);
tileTimerHandlerDef(TILE_TEST_TIMER7,               TILE_TEST_TIMER7);
tileTimerHandlerDef(TILE_TEST_TIMER8,               TILE_TEST_TIMER8);
tileTimerHandlerDef(TILE_6HOUR_FLASH_TIMER,         TILE_6HOUR_FLASH_TIMER);
tileTimerHandlerDef(TILE_TILEID_COUNTER_TIMER,      TILE_TILEID_COUNTER_TIMER);

#define tileTimerHandler(name) tile_timer_handler_##name

void *timer_handle_tile_timeout[TILE_MAX_TIMERS];

osTimerDef(TILE_CONNECTION_TIMER,       tileTimerHandler(TILE_CONNECTION_TIMER));
osTimerDef(TILE_AUTHENTICATION_TIMER,   tileTimerHandler(TILE_AUTHENTICATION_TIMER));
osTimerDef(TILE_TDT_DOUBLETAP_TIMER,    tileTimerHandler(TILE_TDT_DOUBLETAP_TIMER));
osTimerDef(TILE_TDT_HDC_TIMER,          tileTimerHandler(TILE_TDT_HDC_TIMER));
osTimerDef(TILE_TCU_PARAM_UPDATE_TIMER, tileTimerHandler(TILE_TCU_PARAM_UPDATE_TIMER));
osTimerDef(TILE_TKA_TIMER1,             tileTimerHandler(TILE_TKA_TIMER1));
osTimerDef(TILE_TKA_TIMER2,             tileTimerHandler(TILE_TKA_TIMER2));
osTimerDef(TILE_TKA_TIMER3,             tileTimerHandler(TILE_TKA_TIMER3));
osTimerDef(TILE_TEST_TIMER1,            tileTimerHandler(TILE_TEST_TIMER1));
osTimerDef(TILE_TEST_TIMER2,            tileTimerHandler(TILE_TEST_TIMER2));
osTimerDef(TILE_TEST_TIMER3,            tileTimerHandler(TILE_TEST_TIMER3));
osTimerDef(TILE_TEST_TIMER4,            tileTimerHandler(TILE_TEST_TIMER4));
osTimerDef(TILE_TEST_TIMER5,            tileTimerHandler(TILE_TEST_TIMER5));
osTimerDef(TILE_TEST_TIMER6,            tileTimerHandler(TILE_TEST_TIMER6));
osTimerDef(TILE_TEST_TIMER7,            tileTimerHandler(TILE_TEST_TIMER7));
osTimerDef(TILE_TEST_TIMER8,            tileTimerHandler(TILE_TEST_TIMER8));
osTimerDef(TILE_6HOUR_FLASH_TIMER,      tileTimerHandler(TILE_6HOUR_FLASH_TIMER));
osTimerDef(TILE_TILEID_COUNTER_TIMER,   tileTimerHandler(TILE_TILEID_COUNTER_TIMER));
  
const osTimerDef_t *timerDef[TILE_MAX_TIMERS] = {
    osTimer(TILE_CONNECTION_TIMER),
    osTimer(TILE_AUTHENTICATION_TIMER),
    osTimer(TILE_TDT_DOUBLETAP_TIMER),
    osTimer(TILE_TDT_HDC_TIMER),
    osTimer(TILE_TCU_PARAM_UPDATE_TIMER),
    osTimer(TILE_TKA_TIMER1),
    osTimer(TILE_TKA_TIMER2),
    osTimer(TILE_TKA_TIMER3),
    osTimer(TILE_TEST_TIMER1),
    osTimer(TILE_TEST_TIMER2),
    osTimer(TILE_TEST_TIMER3),
    osTimer(TILE_TEST_TIMER4),
    osTimer(TILE_TEST_TIMER5),
    osTimer(TILE_TEST_TIMER6),
    osTimer(TILE_TEST_TIMER7),
    osTimer(TILE_TEST_TIMER8),
    osTimer(TILE_6HOUR_FLASH_TIMER),
    osTimer(TILE_TILEID_COUNTER_TIMER)
};

int tile_timer_start(uint8_t timer_id, uint32_t duration)
{
  //KFY
  if (timer_handle_tile_timeout[timer_id] == NULL)
  {
      timer_handle_tile_timeout[timer_id] = osTimerCreate(timerDef[timer_id], osTimerOnce, NULL);
  }
  //Duration is in mSec
  osTimerStart(timer_handle_tile_timeout[timer_id], duration);

  return TILE_ERROR_SUCCESS;
}

/**
 * @brief Cancel a Tile timer
 *
 * @param[in] timer_id    ID for timer, as specified by Tile Lib
 */
int tile_timer_cancel(uint8_t timer_id)
{    
  if(timer_handle_tile_timeout[timer_id])
    osTimerStop(timer_handle_tile_timeout[timer_id]);
  return TILE_ERROR_SUCCESS;
}


