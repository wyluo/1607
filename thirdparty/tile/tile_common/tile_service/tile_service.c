/*
 * NOTICE
 *
 * © 2017 Tile Inc.  All Rights Reserved.
 *
 * All code or other information included in the accompanying files (“Tile Source Material”)
 * is CONFIDENTIAL and PROPRIETARY information of Tile Inc. and your access and use is subject
 * to the terms of Tile’s non-disclosure agreement as well as any other applicable agreement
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
 * @file tile_service.c
 * @brief Core functionality for Tile Lib
 */

#include "tile_config.h"
#include "tile_features/tile_features.h"
#include "tile_service/tile_service.h"
#include "tile_storage.h"
#include "tile_assert/tile_assert.h"

// TileLib includes
#include "tile_lib.h"
#include "tile_gap_driver.h"
#include "tile_timer_driver.h"
#include "tile_tmd_module.h"

#include <stdbool.h>
#include <string.h> 

#include <stdint.h>
#include "stdio.h"

#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_timer.h"

#include "customparam_section.h"
#include "tile_service.h"
/*******************************************************************************
 * Forward declarations
 ******************************************************************************/

//static void tile_timer_timeout_handler(void *p_context);

/*******************************************************************************
 * Defines & types
 ******************************************************************************/
 
#define APP_BLE_TILE_OBSERVER_PRIO      3

/**@brief Tx State */
typedef enum
{
  TX_QUEUE_EMPTY,  
  TX_QUEUE_FULL 
} tx_queue_state;

/**@brief Tx Data */
typedef enum
{
  TX_DATA_INVALID,
  TX_DATA_VALID  
} tx_data_validity;

/*******************************************************************************
 * Global variables
 ******************************************************************************/
//app_timer_t    tile_timer_data[TILE_MAX_TIMERS] = { 0 };

/*******************************************************************************
 * Local variables
 ******************************************************************************/
/* Indicates if there is data pending to be Transmitted 
 */
// static bool tx_data  = TX_DATA_INVALID; 

/* Indicates if Transmission is on-going or not
 * By default TX queue size is 1: Refer BLE_GATTS_HVN_TX_QUEUE_SIZE_DEFAULT  
 */
//static bool tx_state = TX_QUEUE_EMPTY;

/*******************************************************************************
 * Functions
 ******************************************************************************/

/**
 * @brief Initialize Tile BLE service
 */
void tile_service_init(void)
{ 
  //tile_storage_init(); // Initialize storage before initializing features
	
  tile_features_init();
	
  /* Initialize Tile timers */
  for(int i=0; i < TILE_MAX_TIMERS; i++)
  {
    //tile_timer_id[i] = &tile_timer_data[i];
    /* We use one universal timeout handler with p_context containing the timer ID for dispatch to the shim */
    //app_timer_create(&tile_timer_id[i], APP_TIMER_MODE_SINGLE_SHOT, tile_timer_timeout_handler);
  }

  
  /* Play Tile Wakeup Song when Tile Service Inits and the Tile Node is not activated.
     This may be disabled depending on the application requirements */
  if(TILE_MODE_ACTIVATED != tile_checked->mode)
  {
    //PlaySong(TILE_SONG_WAKEUP, 3);
  }
}


/*******************************************************************************
 * Local functions
 ******************************************************************************/
#if 0
/**
 * @brief Timer handler for Tile timers
 */
static void tile_timer_timeout_handler(void *p_context)
{
  tile_timer_expired((uint32_t)p_context & 0xFF);
}
#endif

/**
 * @brief Retrieve correct 16-bit UUID to advertise, depending on the Tile mode
 */
uint16_t tile_get_adv_uuid(void)
{
  if(TILE_MODE_ACTIVATED == tile_checked->mode)
  {
    return TILE_ACTIVATED_UUID;
  }
  else
  {
    return TILE_SHIPPING_UUID;
  }
}

/**
 * @brief Get inerim_tile_id and interim_tile_key if the user has customized it
 * otherwise the default is used.
 */

void tile_get_interim_key(uint8_t* tile_key)
{
    uint8_t key[TILE_AUTH_KEY_LEN];
    uint32_t key_len = 0;
    bool isSuccessfullyLoaded = nv_custom_parameter_section_get_entry(CUSTOM_PARAM_SERIAL_NUM_INDEX, key,
        &key_len);
    if (isSuccessfullyLoaded)
    {
        memset(tile_key, 0, TILE_AUTH_KEY_LEN);
        memcpy(tile_key, key, TILE_AUTH_KEY_LEN);
    }
}

 
void tile_get_interim_id(uint8_t* tile_id)
{
    uint8_t id[TILE_ID_LEN];
    uint32_t id_len = 0;
    bool isSuccessfullyLoaded = nv_custom_parameter_section_get_entry(CUSTOM_PARAM_SERIAL_NUM_INDEX + 1, id,
        &id_len);
    if (isSuccessfullyLoaded)
    {
        memset(tile_id, 0, TILE_ID_LEN);
        memcpy(tile_id, id, TILE_ID_LEN);
    }
}
