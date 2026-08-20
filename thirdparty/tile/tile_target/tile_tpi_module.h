/*
 * NOTICE
 *
 * © 2019 Tile Inc.  All Rights Reserved.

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

/** @file tile_tpi_module.h
 ** @brief Tile Private Identification API module
 */

#ifndef TILE_TPI_MODULE_H_
#define TILE_TPI_MODULE_H_

#include <stdint.h>
#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * Tile TPI API module.
 *
 * This module is used by Tile Lib in order to implement PrivateID
 */
struct tile_tpi_module
{
  /**
   * tileID_counter, Maintained by TileLib and persistently stored by the Application at each update.
   */
  uint16_t* tileID_counter;
  /**
   * Tile Identity Key. Saved by the Application in persistent memory when the key is refreshed.
   * 16 bytes.
   */
  uint8_t*  tileID_key;

  /**
   * Hashed TileID, Created by TileLib and to be accessed and used by the Application to advertise.
   * 8 bytes.
   */
  uint8_t*  hashed_tileID;

  /**
   * The tileID_counter was incremented and its new value shall be saved into flash by the application.
   * Also, Advertising Data need to be updated with the new hashed_tileID.
   */
  int (*tileID_counter_updated)(void);
  
  /**
   * The tileID_counter should be persisted to flash by the application so as to not be more than 24
   * values behind the current tileID_counter value.
   */
  int (*tileID_counter_persist)(void);
};


/**
 ****************************************************************************************
 * @brief Register TPI Module.
 *
 * @param[in] module    Pointer to the TPI Module struct.
 *
 ****************************************************************************************
 */
int tile_tpi_register(struct tile_tpi_module *module);

#ifdef __cplusplus
}
#endif

#endif  // TILE_TPI_MODULE_H_
