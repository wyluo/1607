/*
 * NOTICE
 *
 * © 2016 Tile Inc.  All Rights Reserved.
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
 * @file tile_storage.c
 * @brief Tile storage system
 */


#include "tile_storage.h"

#include "tile_lib.h"
#include "tile_tmd_module.h"

//#include "crc16_c.h"


#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include "nvrecord_extension.h"
#include "hal_trace.h"
/*******************************************************************************
 * Global variables
 ******************************************************************************/

struct tile_persist_tag tile_persist;

struct tile_checked_tag   * const tile_checked   = &tile_persist.checked.s;
struct tile_unchecked_tag * const tile_unchecked = &tile_persist.unchecked.s;


/*******************************************************************************
 * Local variables
 ******************************************************************************/

static volatile bool write_in_progress   = false;
static volatile bool write_one_more_time = false;

/*******************************************************************************
 * Forward declarations
 ******************************************************************************/

/*******************************************************************************
 * Global functions
 ******************************************************************************/



/**@brief   This function initializes two banks to be used in ping-pong manner in the Flash memory for usage by Tile Service.
 *          Purpose of two banks is to provide a back-up in case memory storage fails at some point in time
 *          This function checks for RAM and flash memory validity.
 *          a) If RAM data is valid, it stores the data in the newer bank in flash.
 *          b) If neither RAM nor flash is valid, it initializes the data to default values and stores in flash.
 *             This should happen only at very first boot
 *          c) If RAM data is not valid, but flash is, it gets latest data from flash, copies it to RAM, and updates newer flash bank
 */
void tile_storage_init(void)
{
#ifdef TILE_DATAPATH
    NV_EXTENSION_RECORD_T *pNvExtRec = nv_record_get_extension_entry_ptr();

    TRACE(0,"TILE CONFIG");
    TRACE(4,"%s, tile_persist %p, pNvExtRec->tileConfig %p,size %d", __func__, &tile_persist, &pNvExtRec->tileConfig,sizeof(struct tile_persist_tag));
    memcpy(&tile_persist, &pNvExtRec->tileConfig, sizeof(struct tile_persist_tag));

    // Initialize to sane values
    if(tile_checked->mode != TILE_MODE_ACTIVATED)
    {
      memset(&tile_persist, 0, sizeof(struct tile_persist_tag));
      tile_checked->mode              = TILE_MODE_SHIPPING;
      memcpy(tile_checked->model_number, tile_model_number, TILE_MODEL_NUMBER_LEN);
      memcpy(tile_checked->hardware_version, tile_hw_version, TILE_HARDWARE_VERSION_LEN);
    }
    tile_unchecked->reset_count++;
    tile_store_app_data();
#endif
}

/**
 * @brief Save tile_persist to flash
 */
void tile_store_app_data(void)
{
    TRACE(0,"%s",__func__);
#ifdef TILE_DATAPATH
    NV_EXTENSION_RECORD_T *pNvExtRec = nv_record_get_extension_entry_ptr();
    if(pNvExtRec == NULL)
    {
        TRACE(0,"it is null");
    }

    /* Update ID */
    tile_checked->id++;
    tile_checked->version = CHECKED_STRUCTURE_VERSION;
    tile_persist.signature = PERSIST_SIGNATURE;
    /* Recompute CRC, to account for bank switch */
    uint32_t lock = nv_record_pre_write_operation();
    memcpy(&pNvExtRec->tileConfig.tileInfo, &tile_persist, sizeof(struct tile_persist_tag));
    nv_record_post_write_operation(lock);
    nv_record_update_runtime_userdata();
    nv_record_flash_flush();
#endif
}

