/*
 * NOTICE
 *
 * � 2016 Tile Inc.  All Rights Reserved.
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
 * @file tile_features.h
 * @brief Support for features in Tile Lib
 */
#include <string.h>
#include "stdlib.h"

#include "hal_trace.h"

// TileLib includes
#include "tile_config.h"
#include "tile_features.h"
#include "tile_gap_driver.h"
#include "tile_timer_driver.h"
#include "tile_random_driver.h"
#include "tile_tdi_module.h"
#include "tile_toa_module.h"
#include "tile_tmd_module.h"
#include "tile_tdg_module.h"
#include "tile_storage.h"
#include "tile_song_module.h"
#include "tile_assert.h"
#include "bluetooth_ble_api.h"
#include "tile_version.h"
#include "tile_target_ble.h"
#include "tgt_hardware.h"
#include "nvrecord_extension.h"
#include "tile_service.h"
#include "hal_timer.h"
#include "cmsis_os.h"
#include "app_key.h"
#include "tile_button_driver.h"
#include "tile_tdt_module.h"

#include "tile_timer.h"
#include "tile_target_ble.h"
#include "tile_trm_module.h"
#include "tile_tpi_module.h"
#include "apps.h"
#include "app_bt_audio.h"


extern struct tile_checked_tag * const tile_checked;
/*******************************************************************************
 * Global variables
 ******************************************************************************/
bool trm_start = false;
uint8_t tile_app_timer_queue_id = 0;

const uint8_t interim_tile_id[TILE_HASHED_TILEID_LEN]    = INTERIM_TILE_ID;
const uint8_t interim_tile_key[TILE_AUTH_KEY_LEN]  = INTERIM_AUTH_KEY;

const char tile_model_number[]      = TILE_MODEL_NUMBER;
const char tile_hw_version[]        = TILE_HARDWARE_VERSION;

static uint8_t hashed_tileID[TILE_HASHED_TILEID_LEN];
/*******************************************************************************
 * Local variables
 ******************************************************************************/
static toa_channel_t tile_toa_channels[NUM_TOA_CHANNELS];
static uint8_t toa_queue_buffer[TOA_QUEUE_BUFFER_SIZE];

/*******************************************************************************
 * Forward declarations
 ******************************************************************************/
/* gap module*/
static int tile_disconnect(void);

/* timer module*/
//Retrieve from tile_timer.c

/* random module*/
static int tile_random_bytes(uint8_t *dst, uint8_t len);

/* toa module*/
static int tile_send_toa_response(uint8_t *data, uint16_t len);
static int tile_associate(uint8_t* tile_id, uint8_t* tile_auth_key, uint8_t* authorization_type);

/* tmd module*/
static int tile_mode_set(uint8_t mode);
static int tile_mode_get(uint8_t *mode);

/* tdg module*/
static int tile_get_diagnostics_cb(void);

/* song module*/
int PlaySong(uint8_t number, uint8_t strength, uint8_t duration);
int StopSong(void);

/* TRM module*/
int stop_trm_rssi_meas(void);
int start_trm_rssi_meas(void);

/* TPI module*/
int tile_tpi_shim_tileID_counter_updated(void);

/* test module*/
static void test_process_reboot(uint8_t reboot_type);
static void test_process_storage(uint8_t test_type, uint8_t *payload, uint8_t payload_length);
static int test_process(uint8_t code, uint8_t *data, uint8_t datalen);

/*button driver module */
static int tile_button_read_state(uint8_t *button_state);


extern int app_reset(void);

static void tile_authorizing_enabled_timer_cb(void const *n);

#define TILE_AUTHORIZING_ENABLE_LASTING_TIME_SECOND 20
static osTimerId  tile_authorizing_enabled_timer_id;
osTimerDef (TILE_AUTHORIZING_ENABLED_TIMER, tile_authorizing_enabled_timer_cb);

struct tile_env_tag tile_feature_env;

/*******************************************************************************
 * Defines & types
 ******************************************************************************/

/*******************************************************************************
 * Tile configuration structures
 ******************************************************************************/

/* gap register struct */
static struct tile_gap_driver gap_driver =
{
  .gap_disconnect         = tile_disconnect,
  .auth_disconnect_count  = &tile_persist.unchecked.s.auth_disconnect_count,
};

/* timer driver struct */
struct tile_timer_driver timer_driver =
{
  .start  = tile_timer_start,
  .cancel = tile_timer_cancel,
};

/* random driver struct  */
static struct tile_random_driver random_driver =
{
  .random_bytes  = tile_random_bytes,
};

/* device information struct */
struct tile_tdi_module tdi_module =
{
  .tile_id                  = tile_persist.checked.s.tile_id,
  .model_number             = tile_persist.checked.s.model_number,
  .hardware_version         = tile_persist.checked.s.hardware_version,
  .bdaddr                   = ble_global_addr,
  .firmware_version         = TILE_FIRMWARE_VERSION,
};

/* tile over the air struct  */
struct tile_toa_module toa_module =
{
  .tile_id                  = tile_persist.checked.s.tile_id,
  .auth_key                 = tile_persist.checked.s.tile_auth_key,
  .channels                 = tile_toa_channels,
  .queue                    = toa_queue_buffer,
  .queue_size               = TOA_QUEUE_BUFFER_SIZE,
  .num_channels             = NUM_TOA_CHANNELS,
  .mic_failure_count        = &tile_persist.unchecked.s.micFailures,
  .auth_failure_count       = &tile_persist.unchecked.s.auth_fail_count,
  .channel_open_count       = &tile_persist.unchecked.s.toa_channel_open_count,
  .authenticate_count       = &tile_persist.unchecked.s.toa_authenticate_count,
  .tka_closed_channel_count = &tile_persist.unchecked.s.tka_closed_channel_count,
  .send_response            = tile_send_toa_response,
  .associate                = tile_associate
};

/* tile mode struct */
struct tile_tmd_module tmd_module =
{
  .get  = tile_mode_get,
  .set  = tile_mode_set,
};

static struct tile_tdg_module tdg_module = {
  .get_diagnostics = tile_get_diagnostics_cb,
};

/* tile song module struct */
static struct tile_song_module song_module =
{
  .play = PlaySong,
  .stop = StopSong
};

/* tile test module struct */
static struct tile_test_module test_module = {
  .process = test_process,
};

/*tile button driver module*/
static struct tile_button_driver button_module = {
  .read_state = tile_button_read_state,
};

/*tile tdt moudle srtuct*/
static struct tile_tdt_module tdt_module;
static int  tile_tdt_config_written(tdt_config_t *config)
{
    memcpy(&tile_persist.tdt_data.tdt_config, config, sizeof(tdt_config_t));

    // Store the TDT configuration.
    tile_store_app_data();

    return TILE_ERROR_SUCCESS;
}
/*tile trm module struct*/
struct tile_trm_module trm_module =
{
  .start = start_trm_rssi_meas,
  .stop = stop_trm_rssi_meas,
};

struct tile_tpi_module tpi_module =
{
    //.tileID_counter   = &(tile_checked->tileID_counter),
   // .tileID_key       = tile_checked->tileID_key,  //interim_tile_id,     //AuthKey
    .hashed_tileID    = hashed_tileID,
    .tileID_counter_updated = tile_tpi_shim_tileID_counter_updated,
    .tileID_counter_persist = NULL
};

static void tile_tdt_hdc_cb(void)
{
    // Do nothing, feature not implemented.
}

void tile_tdt_init(void)                 //use when init
{
    // Clear all TDT values.
    memset(&tile_persist.tdt_data.tdt_config, 0, sizeof(tdt_config_t));
    tile_persist.tdt_data.tdt_config.SE_LTF      = 0;
    tile_persist.tdt_data.tdt_config.SE_LTS      = 0;
    tile_persist.tdt_data.tdt_config.SE_DTF      = 0;
    tile_persist.tdt_data.tdt_config.SE_DTS      = 0;
    tile_persist.tdt_data.tdt_config.SE_STIF     = 0;

    tile_persist.tdt_data.tdt_config.SE_STIS     = 0;
    tile_persist.tdt_data.tdt_config.SE_STDF     = 0;
    tile_persist.tdt_data.tdt_config.SE_STDS     = 0;

    // Set the default configuration.
    tile_persist.tdt_data.tdt_config.EN_DT  = 1;
    tile_persist.tdt_data.tdt_config.EN_LT  = 0;
    tile_persist.tdt_data.tdt_config.EN_STI = 1;
    tile_persist.tdt_data.tdt_config.EN_STD = 0;

    tile_persist.tdt_data.tdt_config.SS_Strength = 2;
    tile_persist.tdt_data.tdt_config.FS_Strength  = 2;

    tile_persist.tdt_data.tdt_config.Delay  = 45;

    tdt_module.config_written = tile_tdt_config_written;
    tdt_module.hdc_cb         = tile_tdt_hdc_cb;

}



/*******************************************************************************
 * Functions
 ******************************************************************************/
void tile_features_init(void)
{
  /****************************************************************/
  /**** Minimum Features required for TileLib Interoperability ****/
  /****************************************************************/
  /* Initialize GAP driver */
  TRACE(2,"%s, line %d", __func__,__LINE__);
  tile_gap_register(&gap_driver);

  /* Initialize timer driver */
  tile_timer_register(&timer_driver);

  /* Initialize random driver */
  tile_random_register(&random_driver);

  /* Initialize device information module */
  tile_tdi_register(&tdi_module);

  /* Initialize tile over the air module */
  tile_toa_register(&toa_module);

  /* Initialize tile mode module */
  tile_tmd_register(&tmd_module);

  //TRM
  tile_trm_register(&trm_module);

  /****************************************************************/
  /**** Additional Features ****/
  /****************************************************************/
  /* Initialize tile diagnbostics module */
  tile_tdg_register(&tdg_module);

  /* Initialize song module */
  tile_song_register(&song_module);// add later


  /* Initialize test module */
  tile_test_register(&test_module);

  tile_authorizing_enabled_timer_id =
    osTimerCreate(osTimer(TILE_AUTHORIZING_ENABLED_TIMER), osTimerOnce, NULL);

  tile_feature_env.authorized = false;

  /*Initialize button module*/
  tile_button_register(&button_module);

  /* Initialize tdt module */
  tile_tdt_init();
  memcpy(&tdt_module.config,&tile_persist.tdt_data.tdt_config, sizeof(tdt_config_t));
  tile_tdt_register(&tdt_module);

  /* Initialize tpi module*/
  tpi_module.tileID_counter   = &(tile_checked->tileID_counter),
  tpi_module.tileID_key       = tile_checked->tileID_key,  //interim_tile_id,     //AuthKey
  tile_tpi_register(&tpi_module);
}



/*******************************************************************************
 * Callback functions for Tile Lib
 ******************************************************************************/

/***************************** gap module *******************************/
/**
 * @brief Disconnect current connection
 */
static int tile_disconnect(void)
{
    TRACE(1,"%s",__func__);
    bool isSuccessful = app_tile_disconnect();
    if (isSuccessful)
    {
        return TILE_ERROR_SUCCESS;
    }
    else
    {
        return TILE_ERROR_ILLEGAL_OPERATION;
    }
}
/************************************************************************/

/****************************random module *******************************/
/**
 * @brief Generate some random bytes
 *
 * @param[out] dst    Destination address for the random bytes
 * @param[in]  len    Number of bytes requested
 */
static int tile_random_bytes(uint8_t *dst, uint8_t len)
{
    for (uint8_t index = 0;index < len;index++)
    {
        dst[index] = (uint8_t)rand();
    }

    return TILE_ERROR_SUCCESS;
}
/************************************************************************/

/***************************** toa module *******************************/

/**
 * @brief Send notification on a characteristic in TOA_RSP
 *
 * @param[in] data       Data to set attribute to.
 * @param[in] len        Length of data.
 */
static int tile_send_toa_response(uint8_t *data, uint16_t len)
{
    bes_ble_tile_send_via_notification(0, data, len);
    return TILE_ERROR_SUCCESS;
};

static int tile_associate(uint8_t* tile_id, uint8_t* tile_auth_key, uint8_t* authorization_type)
{
  int retcode = TOA_ERROR_OK;
  TRACE(1,"TILE CHECKED MODE = %d", tile_checked->mode);
  if(TILE_MODE_ACTIVATED != tile_checked->mode)
  {
      if(true == tile_feature_env.authorized)
      {
       TRACE(1,"%s",__func__);
        memcpy(tile_checked->tile_id, tile_id, sizeof(tile_checked->tile_id));
        memcpy(tile_checked->tile_auth_key, tile_auth_key, sizeof(tile_checked->tile_auth_key));
      }
      else
      {
        retcode = TOA_RSP_ERROR_AUTHORIZATION;
        *authorization_type = 1; // Button Press
      }
  }
  else
  {
    retcode = TOA_RSP_SERVICE_UNAVAILABLE;
  }
  TRACE(0,"Tile_checked->tile_auth_key:");
  DUMP8("%02x ", tile_checked->tile_auth_key, 16);
  return retcode;
}
/************************************************************************/

/***************************** mode module *******************************/
/**
 * @brief Set the mode of the device.
 *
 * @param[in] mode  Mode, as specified by the TMD module.
 */
static int tile_mode_set(uint8_t mode)
{
    if(TILE_MODE_ACTIVATED != mode)
    {
        /* Disregard any mode besides Shipping and Activated
        * If mode being set is not Activated, Make it Shipping
        */
#if CUSTOM_INFORMATION_TILE
        //mode = TILE_MODE_SHIPPING;
        tile_get_interim_key(tile_checked->tile_auth_key);
        tile_get_interim_id(tile_checked->tile_id);
#else
        //mode = TILE_MODE_SHIPPING;
    /* When the Tile is not activated, the Interim TileID, Key is used. */
        memcpy(tile_checked->tile_id, interim_tile_id, 8);
        memcpy(tile_checked->tile_auth_key, interim_tile_key, 16);
#endif
  }
    TRACE(1,"TILE MODE SET MODE = %d", mode);
    tile_checked->mode = mode;
    tile_store_app_data();

    return TILE_ERROR_SUCCESS;
}

void app_tile_get_device_id(uint8_t* pDevId)
{
    if (tile_checked)
    {
        memcpy(pDevId, tile_checked->tile_id, 8);
    }
}

/**
 * @brief Get the current mode of the device.
 *
 * @param[out] mode  Mode, as specified by the TMD module.
 */
static int tile_mode_get(uint8_t *mode)
{
  *mode = tile_checked->mode;
  TRACE(1,"tile_mode_get mode = %d", *mode);

  return TILE_ERROR_SUCCESS;
}
/************************************************************************/

/***************************** tdg module *******************************/
static int tile_get_diagnostics_cb(void)
{
  uint8_t version = DIAGNOSTIC_VERSION;

  tdg_add_data(&version, 1);
  tdg_add_data(&tile_checked->mode, 1);
  tdg_add_data(&tile_unchecked->reset_count, 1);
  tdg_add_data(&tile_unchecked->piezoMs, 4);
  tdg_add_data(&tile_unchecked->connection_count, 3);
  tdg_add_data(&tile_unchecked->auth_fail_count, 1);
  tdg_add_data(&tile_unchecked->micFailures, 1);
  tdg_add_data(&tile_unchecked->disconnect_count, 3);
  tdg_add_data(&tile_unchecked->toa_channel_open_count, 3);
  tdg_add_data(&tile_unchecked->toa_authenticate_count, 3);
  tdg_add_data(&tile_unchecked->tka_closed_channel_count, 2);
  tdg_add_data(&tile_unchecked->auth_disconnect_count, 2);

  tdg_finish();

  return TILE_ERROR_SUCCESS;
}
/************************************************************************/

/***************************** song module ******************************/
int PlaySong(uint8_t number, uint8_t strength, uint8_t duration)
{
    TRACE(2,"Play song number %d strength %d", number, strength);
    media_PlayAudio(AUDIO_ID_FIND_TILE, 0);
    return TILE_ERROR_SUCCESS;
}

int StopSong(void)
{

    //Setup Function for Stop the Song Play
    TRACE(0,"Stop song.");
    return TILE_ERROR_SUCCESS;
}
/************************************************************************/

/***************************** TRM start/stop functions *****************/
int start_trm_rssi_meas(void)
{
    if(!trm_start)
    {

         //Start RSSI Reading for existing Connection
         //Also start a timer or a confirm handler for continue the RSSI reading
         //put the Read RSSI to function
        TRACE(1,"%s",__func__);
        app_tile_get_rssi_timer_init();

        trm_start = TRUE;
    }

    return TILE_ERROR_SUCCESS;
}

/**
 * @brief stop TRM rssi measurements
 */
int stop_trm_rssi_meas(void)
{
    trm_start = false;

    /*
    stop the RSSI reading timer or terminate the RSSI reading handler
    */
    app_tile_get_rssi_timer_cancel();

    return TILE_ERROR_SUCCESS;
}

/************************************************************************/

/***************************** TPI advert Service Data update ***********/
int tile_tpi_shim_tileID_counter_updated(void)
{
    //Update Advert Service data
    bes_ble_gap_register_data_fill_handle(USER_TILE, ( BLE_DATA_FILL_FUNC_T )tile_ble_data_fill_handler, true);

    return TILE_ERROR_SUCCESS;
}
/************************************************************************/


/***************************** test module ******************************/

static int test_process(uint8_t code, uint8_t *data, uint8_t datalen)
{
  switch(code) {
    case TEST_CMD_REBOOT:
      test_process_reboot(data[0]);
      break;
    case TEST_CMD_STORAGE:
      test_process_storage(data[0], data+1, datalen-1);
      break;
    default:
      break;
  }

  return TILE_ERROR_SUCCESS;
}

static void test_process_reboot(uint8_t reboot_type)
{
  switch(reboot_type) {
    case TEST_CMD_REBOOT_RESET:
      app_reset();
      break;
    case TEST_CMD_REBOOT_WATCHDOG:
      while(1);
      //break;
    case TEST_CMD_REBOOT_MEMORY_FAULT:
      *((uint8_t*)0xFFFFFFFF) = 0;
      break;
    case TEST_CMD_REBOOT_OTHER:
      /* ? */
      break;
    case TEST_CMD_REBOOT_ASSERT:
      TILE_ASSERT(0);
      /* TODO */
      break;
    case TEST_CMD_REBOOT_DURING_FLASH:
      /* TODO */
      break;
  }
}

static void test_process_storage(uint8_t test_type, uint8_t *payload, uint8_t payload_length)
{
  /* TODO */
}

static void tile_authorizing_enabled_timer_cb(void const *n)
{
    tile_feature_env.authorized = false;
}

static void app_tile_allow_authorizing(void)
{
    uint8_t currentMode;
    tile_mode_get(&currentMode);
    if(TILE_MODE_SHIPPING == currentMode)
    {
        // Authorize for 20 seconds
        tile_feature_env.authorized = true;

        // start 20s timer that keeps authorized flag as true
        osTimerStart(tile_authorizing_enabled_timer_id, TILE_AUTHORIZING_ENABLE_LASTING_TIME_SECOND*1000);

        // Notify Apps we are authorized (if TOA is open)
        tile_toa_authorized(1, TILE_AUTHORIZING_ENABLE_LASTING_TIME_SECOND);
    }
}
static void app_tile_button_handle(void)
{
    uint8_t currentMode;
    tile_mode_get(&currentMode);
    if(TILE_MODE_ACTIVATED == currentMode)
        tile_button_pressed();
}

static uint8_t button_status = 0;
void app_tile_key_handler(APP_KEY_STATUS *status, void *param)
{
    if (APP_KEY_CODE_PWR == status->code)
    {
        switch (status->event)
        {
            case APP_KEY_EVENT_TRIPLECLICK:
                if(app_tile_disconnect())
                {
                    app_tile_allow_authorizing();
                }
                break;
            default:
                break;
        }
    }

    if(APP_KEY_CODE_TILE == status->code)
    {
        TRACE(2,"key code is %d,key event is %d", status->code,status->event);
        switch(status->event)
        {
             case APP_KEY_EVENT_DOWN:
                  button_status =1;
                  break;
             case APP_KEY_EVENT_UP:
                  button_status =0;
                  app_tile_button_handle();
                 break;
              default:
                  break;
        }
    }
}

/*******tile button ***********/


static int tile_button_read_state(uint8_t *button_state)
{

    if(button_status)  // This is Sys Control on the development board, only button we can see
    {
        *button_state = (uint8_t)TILE_BUTTON_PRESSED;
    }
    else
    {
        *button_state = (uint8_t)TILE_BUTTON_RELEASED;
    }

    return TILE_ERROR_SUCCESS;
}

/************************************************************************/

