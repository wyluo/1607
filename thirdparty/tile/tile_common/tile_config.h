/*
 * NOTICE
 *
 * © 2017 Tile Inc.  All Rights Reserved.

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

/** @file tile_config.h
 ** @brief Configuration for Tile functionality
 */

#ifndef TILE_CONFIG_H_
#define TILE_CONFIG_H_

//#define INTERIM_TILE_ID {0x91, 0x19, 0xaa, 0xd0, 0x6f, 0xe8, 0x33, 0xd6}
//#define INTERIM_AUTH_KEY {0xd7, 0x6d, 0x07, 0x0f, 0x61, 0x28, 0x22, 0x9b, 0x5b, 0x20, 0x8c, 0xd8, 0xe5, 0x9e, 0x45, 0x98}

//For Best2500p EVB Board
#define INTERIM_TILE_ID   {0xED, 0xF3, 0x07, 0x21, 0x13, 0xA2, 0x03, 0x97}
#define INTERIM_AUTH_KEY  {0x3B, 0xEC, 0x5B, 0x27, 0x37, 0xD1, 0xA2, 0x89, 0xCC, 0x35, 0x4E, 0xE2, 0x3B, 0x92, 0x1C, 0x16}	
#define INTERIM_TILE_ID_R   {0xA6, 0x40, 0x9F, 0x89, 0x1B, 0x9E, 0x72, 0x1F}
#define INTERIM_AUTH_KEY_R  {0x45, 0x3E, 0x3C, 0x88, 0x83, 0x64, 0xA4, 0x1D, 0xAD, 0x41, 0xBC, 0x35, 0x0A, 0x2B, 0xE7, 0xF6}
#define TILE_MODEL_NUMBER "TEST 02.00"
#define TILE_HARDWARE_VERSION "00.01"

#define TILE_DEFAULT_MODE TILE_MODE_SHIPPING

#define TILE_ENABLE_PLAYER 1

#endif
