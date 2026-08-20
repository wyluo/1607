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

/** @file tile_gap_driver.h
 ** @brief Tile GAP Driver interface. Provides TileLib Control over GAP functions, like connection,
 **        disconnection and connection parameters.
 */

#ifndef TILE_GAP_DRIVER_H_
#define TILE_GAP_DRIVER_H_

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

#define TILE_SERVICE_DATA_VERSION_0 0
#define TILE_SERVICE_DATA_VERSION_2 2



/**
 * Connection parameters.
 */
struct tile_conn_params
{
  uint16_t conn_interval;
  uint16_t slave_latency;
  uint16_t conn_sup_timeout;
};


struct tile_gap_driver
{
  /**
   * Time in 10ms increments before Tile disconnects if no client has
   * authenticated. A value of 0 indicates that this feature is disabled.
   * The value may be updated at any time, but will not clear a timer which
   * is already running. The value is used after a connection is established.
   */
  uint16_t authentication_timer_delay;

  /**
   * Memory space for current connection parameters.
   */
  struct tile_conn_params conn_params;

  /**
  * Diagnostic info: counts the number of disconnections triggered by Auth Timer.
   */
  uint16_t* auth_disconnect_count;

  /**
   * Disconnect from the currently connected device.
   *
   * @return See @ref TILE_ERROR_CODES.
   */
  int (*gap_disconnect)(void);
};


/***************************************************************************************
 * @brief Register GAP Driver.
 *
 * @param[in]  driver GAP driver struct.
 *
 * @return See @ref TILE_ERROR_CODES.
 *
 ****************************************************************************************
 */
int tile_gap_register(struct tile_gap_driver *driver);


/***************************************************************************************
 * @brief Notify TileLib of a connection.
 *
 * @param[in]  conn_params Connection Parameters struct.
 *
 * @return See @ref TILE_ERROR_CODES.
 *
 ****************************************************************************************
 */
int tile_gap_connected(struct tile_conn_params *conn_params);

/***************************************************************************************
 * @brief Notify TileLib of a disconnection.
 *
 * @return See @ref TILE_ERROR_CODES.
 *
 ****************************************************************************************
 */
int tile_gap_disconnected(void);

/***************************************************************************************
 * @brief Notify TileLib of updated connection params.
 *
 * @param[in]  conn_params Connection Parameters struct.
 *
 * @return See @ref TILE_ERROR_CODES.
 *
 ****************************************************************************************
 */
int tile_gap_params_updated(struct tile_conn_params *conn_params);

/***************************************************************************************
 * @brief Get the advertising parameters to use from TileLib.
 *
 * @param[out] adv_interval             pointer to write the Advertising Interval.
 * @param[out] tile_service_uuid        pointer to write the Service UUID to put in the list of 16-bit UUIDs and Service Data.
 * @param[out] tile_service_data_length pointer to write the Service Data length.
 * @param[out] tile_service_data        pointer to write the Service Data. The required minimum available buffer size is TILE_SERVICE_DATA_MAX_LENGTH.
 * @param[out] manuf                    pointer to indicate whether munufacturing data is available.
 *
 * @return See @ref TILE_ERROR_CODES.
 *
 ****************************************************************************************
 */
int tile_gap_get_adv_params(uint16_t* adv_interval, uint16_t* tile_service_uuid, uint8_t* tile_service_data_length, uint8_t* tile_service_data, uint8_t* manuf);

/***************************************************************************************
 * @brief Get the advertising parameters to use from TileLib when manufacturing data is available.
 *        The function shall only be called when a prior call to tile_gap_get_adv_params indicated manufacturing data is available.
 *
 * @param[out] adv_interval           pointer to write the Advertising Interval.
 * @param[out] company_id             pointer to write the company ID associated with the manufacturing data.
 * @param[out] tile_manuf_data_length pointer to write the Manufacturing Data length.
 * @param[out] tile_manuf_data        pointer to write the Manufacturing Data. The required minimum available size is TILE_MANUF_MAX_LENGTH.
 * @param[in]  tx_power               provides the transmit power associated with the manufacturing data.
 *
 * @return See @ref TILE_ERROR_CODES.
 *
 ****************************************************************************************
 */
int tile_gap_get_manuf_adv_params(uint16_t* adv_interval, uint16_t* company_id, uint8_t* tile_manuf_data_length, uint8_t* tile_manuf_data, uint8_t tx_power);

#ifdef __cplusplus
}
#endif

#endif // TILE_GAP_DRIVER_H_
