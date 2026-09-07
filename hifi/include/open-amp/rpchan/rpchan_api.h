/***************************************************************************
 *
 * Copyright 2015-2024 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

/**
 * @file rpchan_api.h
 * @brief RPchan API decleration
 */

#ifndef __RPCHAN_API_H__
#define __RPCHAN_API_H__

#include <stdint.h>

#include "open-amp/rptun.h"
#include "open-amp/rpchan/rpchan_types.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @defgroup RPchan_API API
 * @details All kinds of these interfaces are basically three variations: \n
 * 'basic', 'by name' and 'for all channel'. \n
 * e.g.: \n
 * \ref bes_rpchan_start \n
 * \ref bes_rpchan_start_by_name \n
 * \ref bes_rpchan_start_all
 *
 * @{
 */

/**
 * @brief Init specific rpchan channel
 *
 * @details This function should guarantee that the registered channel
 * configuration is in the manager, and that's all it needs to guarantee.
 * @code{.c}
 *  status = bes_rpchan_init(RPCHAN_UNIQUE_ID);
 *  if (status) {
 *      return status;
 *  }
 * @endcode
 * @param priv_id priv id implement by lower layer
 * @return int - RPchan error code
 * @note This function should be implemented by lower layer
 */
int bes_rpchan_init(int priv_id);

/**
 * @brief Init all rpchan channel
 *
 * @details This function should guarantee that the registered channel
 * configuration is in the manager, and that's all it needs to guarantee.
 * @code{.c}
 *  status = bes_rpchan_init_all();
 *  if (status) {
 *      return status;
 *  }
 * @endcode
 * @return int - RPchan error code
 * @note This function should be implemented by lower layer
 */
int bes_rpchan_init_all(void);

/**
 * @brief Register channel to rpchan manager.
 *
 * @details It's designed for register the configuration of the rpchan
 * channel of lower layer implementation to rpchan channel manager, so
 * that, if you only want to send ipc messages over existing channels,
 * you don't need to pay attention to it.
 * @code{.c}
 *  static struct bes_rpchan_s rpchan_config = {
 *      .status = RPCHAN_STATUS_STOP,
 *      .rmt_id = RPCHAN_RMT_CORE_ID,
 *      .local_id = RPCHAN_LOCAL_CORE_ID,
 *      .priv_id = RPCHAN_UNIQUE_ID,
 *      .ops = {
 *          .start = lower_layer_start_impl,
 *          .stop = lower_layer_stop_impl,
 *          .send = lower_layer_send_impl,
 *          .panic = lower_layer_panic_impl,
 *          .rmt_name = lower_layer_rmt_name_impl,
 *          .local_name = lower_layer_local_name_impl,
 *      },
 *      .priv_rx = lower_layer_priv_rx_handler,
 *      .priv_tx = lower_layer_priv_tx_handler,
 *      },
 *  };
 *
 *  static struct lower_layer_priv_s lower_layer_priv_data;
 *
 *  int lower_layer_ipc_init(void)
 *  {
 *      status = bes_rpchan_register(&rpchan_config,
 *                                   &lower_layer_priv_data);
 *      if (status) {
 *          return status;
 *      }
 *  }
 * @endcode
 * @param chan - channel config
 * @param data - private data
 * @return int - RPchan error code
 */
int bes_rpchan_register(struct bes_rpchan_s *chan, void *data);

/**
 * @brief Start the channel by peer core id
 *
 * @details This function will start a rpchan channel, if start
 * success, channel's status should be transformed to
 * \b RPCHAN_STATUS_START. If start success, the callback registered
 * with \b RPCHAN_CB_START by \ref bes_rpchan_register_callback before start
 * will be automatically invoked.
 * @code{.c}
 *  // demo 1:
 *  int platform_ipc_start(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *
 *      // start rpchan channel with core mcuc1
 *      status = bes_rpchan_start(RPCHAN_CORE_MCUC1);
 *      if (status) {
 *          return status;
 *      }
 *
 *      // start rpchan channel with core sensc0
 *      status = bes_rpchan_start(RPCHAN_CORE_SENSC0);
 *      if (status) {
 *          return status;
 *      }
 *
 *      return status;
 *  }
 *  // demo 2:
 *  int app_ipc_start(void)
 *  {
 *      RPCHAN_STATUS_T channel_status = RPCHAN_STATUS_STOP;
 *
 *      bes_rpchan_start(RPCHAN_CORE_MCUC1);
 *      bes_rpchan_get_status(RPCHAN_CORE_MCUC1, &channel_status);
 *      if (channel_status != RPCHAN_STATUS_START) {
 *          // start failed;
 *          return -1;
 *      }
 *      // start success
 *      return 0;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @return int - RPchan error code
 */
int bes_rpchan_start(RPCHAN_CORE_ID_T core_id);

/**
 * @brief Start the channel by peer core name
 *
 * @details This function will start a rpchan channel by peer name,
 * if start success, channel's status should be transformed to
 * \b RPCHAN_STATUS_START. If start success, the callback registered
 * with \b RPCHAN_CB_START by \ref bes_rpchan_register_callback before start
 * will be automatically invoked.
 * @code{.c}
 *  // demo 1:
 *  int platform_ipc_start(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *
 *      // start rpchan channel with core mcuc1
 *      status = bes_rpchan_start_by_name("mcuc1");
 *      if (status) {
 *          return status;
 *      }
 *
 *      // start rpchan channel with core sensc0
 *      status = bes_rpchan_start_by_name("sensc0");
 *      if (status) {
 *          return status;
 *      }
 *
 *      return status;
 *  }
 *
 *  // demo 2:
 *  int app_ipc_start(void)
 *  {
 *      RPCHAN_STATUS_T channel_status = RPCHAN_STATUS_STOP;
 *
 *      bes_rpchan_start_by_name("mcuc1");
 *      bes_rpchan_get_status(RPCHAN_CORE_MCUC1, &channel_status);
 *      if (channel_status != RPCHAN_STATUS_START) {
 *          // start failed;
 *          return -1;
 *      }
 *
 *      return 0;
 *  }
 * @endcode
 * @param core_name - peer core name
 * @return int - RPchan error code
 */
int bes_rpchan_start_by_name(char *core_name);

/**
 * @brief Start all channels
 *
 * @details This function will start all the rpchan channels,
 * if start success, channels' status should be transformed to
 * \b RPCHAN_STATUS_START. If start success, the callback registered
 * with \b RPCHAN_CB_START by \ref bes_rpchan_register_callback before start
 * will be automatically invoked.
 * @code{.c}
 *  // demo 1:
 *  int platform_ipc_start(void)
 *  {
 *      // start rpchan channels
 *      return bes_rpchan_start_all();
 *  }
 *
 *  // demo 2:
 *  int app_ipc_start(void)
 *  {
 *      RPCHAN_STATUS_T channel_status = RPCHAN_STATUS_STOP;
 *
 *      bes_rpchan_start_all();
 *      bes_rpchan_get_status(RPCHAN_CORE_MCUC1, &channel_status);
 *      if (channel_status != RPCHAN_STATUS_START) {
 *          // start mcuc1 failed;
 *          return -1;
 *      }
 *
 *      bes_rpchan_get_status(RPCHAN_CORE_SENSC1, &channel_status);
 *      if (channel_status != RPCHAN_STATUS_START) {
 *          // start sensc0 failed;
 *          return -2;
 *      }
 *
 *      return 0;
 *  }
 * @endcode
 * @return int - RPchan error code
 */
int bes_rpchan_start_all(void);

/**
 * @brief Send data to specfied core
 *
 * @details This function will send data through rpchan channel
 * with zero copy, therefore, if you want to use this api send
 * data to specific core, you should pay attention to tx buffer's
 * management.
 * @code{.c}
 *  #define MESSAGE_MAX_LEN     128
 *  #defien MESSAGE_BUF_SIZE    3
 *
 *  struct app_message_s {
 *      uin32_t  in_use;
 *      uint32_t length;
 *      uint32_t crc_val;
 *      uint8_t  data[MESSAGE_MAX_LEN];
 *  };
 *
 *  SYNC_FLAG_LOC
 *  static struct app_message_s msg_buffer[MESSAGE_BUF_SIZE];
 *
 *  static
 *  platform_mutex_t mutex_lock;
 *  int app_ipc_send(const void *data, size_t lens)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *
 *      platform_mutex_lock(mutex_lock);
 *      for (int msg_index = 0; msg_index < MESSAGE_BUF_SIZE; msg_index++) {
 *          if (msg_buffer[msg_index].in_use == 1) {
 *              continue;
 *          }
 *
 *          msg_buffer[msg_index].in_use  = 1;
 *          msg_buffer[msg_index].crc_val = crc_cal(data, lens);
 *          msg_buffer[msg_index].length  = lens;
 *
 *          memcpy(msg_buffer[msg_index].data, data, lens);
 *          status = be_rpchan_send(&msg_buffer[msg_index],
 *                                  sizeof(msg_buffer[msg_index]));
 *          if (status) {
 *              platform_mutex_unlock(mutex_lock);
 *              return status;
 *          }
 *      }
 *      platform_mutex_unlock(mutex_lock);
 *
 *      return -1;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @param data - data start address
 * @param len - data length
 * @return int - RPchan error code
 */
int bes_rpchan_send(RPCHAN_CORE_ID_T core_id, const void *data, size_t len);

/**
 * @brief Close the channel by peer core id
 *
 * @details This function will stop rpchan channel with specific core,
 * if stop success, channel's status should be transformed to
 * \b RPCHAN_STATUS_STOP. If stop success, the callback registered
 * with \b RPCHAN_CB_STOP by \ref bes_rpchan_register_callback before
 * stop will be automatically invoked.
 * @code{.c}
 *  int platform_ipc_close(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *
 *      // stop rpchan channel with mcuc1
 *      status = bes_rpchan_close(RPCHAN_CORE_MCUC1);
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return status;
 *      }
 *
 *      // stop rpchan channel with sensc0
 *      status = bes_rpchan_close(RPCHAN_CORE_SENSC0);
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return status;
 *      }
 *
 *      return RPCHAN_STATUS_OK;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @return int - RPchan error code
 */
int bes_rpchan_close(RPCHAN_CORE_ID_T core_id);

/**
 * @brief Close the channel by peer core name
 *
 * @details This function will stop rpchan channel with specific core,
 * if stop success, channel's status should be transformed to
 * \b RPCHAN_STATUS_STOP. If stop success, the callback registered
 * with \b RPCHAN_CB_STOP by \ref bes_rpchan_register_callback before
 * stop will be automatically invoked.
 * @code{.c}
 *  int platform_ipc_close(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *
 *      // stop rpchan channel with mcuc1
 *      status = bes_rpchan_close_by_name("mcuc1");
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return status;
 *      }
 *
 *      // stop rpchan channel with sensc0
 *      status = bes_rpchan_close_by_name("sensc0");
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return status;
 *      }
 *
 *      return RPCHAN_STATUS_OK;
 *  }
 * @endcode
 * @param core_name - peer core name
 * @return int - RPchan error code
 */
int bes_rpchan_close_by_name(char *core_name);

/**
 * @brief Close all the rpchan channels
 *
 * @details This function will stop all the rpchan channels, if stop
 * success, channel's status should be transformed to \b RPCHAN_STATUS_STOP
 * .If stop success, the callback registered with \b RPCHAN_CB_STOP
 * by \ref bes_rpchan_register_callback before stop will be automatically
 * invoked.
 * @code{.c}
 *  int platform_ipc_close(void)
 *  {
 *      return bes_rpchan_close_all();
 *  }
 * @endcode
 * @return int - RPchan error code
 */
int bes_rpchan_close_all(void);

/**
 * @brief Panic peer by core id
 *
 * @details This function will send some message for triger the panic of peer
 * which is sometimes useful when debugging.
 * @code{.c}
 *  #define feedback_clear()        do {feedback = false;} while(0)
 *  #define feedback_trigger()      do {feedback = true;} while(0)
 *  #define is_remote_feedback()    (feedback == true ? feedback : feedback)
 *
 *  static bool feedback = false;
 *
 *  int rx_handler(const void *data, size_t lens)
 *  {
 *      feedback_trigger();
 *      return lens;
 *  }
 *
 *  int msg_proc(const void *data, size_t lens)
 *  {
 *      int times_out = 100;
 *
 *      bes_rpchan_send(RPCHAN_CORE_MCUC1, data, lens)
 *      while (is_remote_feedback() == false) {
 *          delay(100);
 *          times_out --;
 *          if (times_out) {
 *              continue;
 *          }
 *          bes_rpchan_panic(RPCHAN_CORE_MCUC1);
 *      }
 *      feedback_clear();
 *
 *      return 0;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @return int - RPchan error code
 */
int bes_rpchan_panic(RPCHAN_CORE_ID_T core_id);

/**
 * @brief Panic peer by core name
 *
 * @details This function will send some message for triger the panic of peer
 * which is sometimes useful when debugging.
 * @code{.c}
 *  #define PEER_CORE_NAME          "mcuc1"
 *  #define feedback_clear()        do {feedback = false;} while(0)
 *  #define feedback_trigger()      do {feedback = true;} while(0)
 *  #define is_remote_feedback()    (feedback == true ? feedback : feedback)
 *
 *  static bool feedback = false;
 *
 *  int rx_handler (const void *data, size_t lens)
 *  {
 *      feedback_trigger();
 *      return lens;
 *  }
 *
 *  int msg_proc(const void *data, size_t lens)
 *  {
 *      int times_out = 100;
 *
 *      bes_rpchan_send(PEER_CORE_NAME, data, lens)
 *      while (is_remote_feedback() == false) {
 *          delay(100);
 *          times_out --;
 *          if (times_out) {
 *              continue;
 *          }
 *          bes_rpchan_panic_by_name(PEER_CORE_NAME);
 *      }
 *      feedback_clear();
 *
 *      return 0;
 *  }
 * @endcode
 * @param core_name - peer core name
 * @return int - RPchan error code
 */
int bes_rpchan_panic_by_name(char *core_name);

/**
 * @brief Panic all the rpchan channels
 *
 * @details This function will panic all the rpchan channels, if close
 * success, channel's status should be transformed to \b RPCHAN_STATUS_READY_STOP
 * .
 * @code{.c}
 *  int platform_ipc_close(void)
 *  {
 *      return bes_rpchan_close_all();
 *  }
 * @endcode
 * @return int - RPchan error code
 */
int bes_rpchan_panic_all(void);

/**
 * @brief Register callbacks to rpchan callback manager of a specific channel
 *
 * @details If you want to register callback to a rpchan channel, first of
 * all, make sure config of the channel has been registered to rpchan. In most
 * cases, this step happend in \ref bes_rpchan_init. These functions which
 * registered in a channel, will be invoked if channel status transform to
 * specific \b TYPE by automatically.
 * @code{.c}
 *  // file: platform_ipc.c
 *
 *  int platform_ipc_init(int unique_id,
 *                          void *rx_handler, void *tx_handler)
 *  {
 *      status = bes_rpchan_init(unique_id);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *      status = bes_rpchan_register_callback(core_id, RPCHAN_CB_L4,
 *                                              RPCHAN_CB_RX, rx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *      status = bes_rpchan_register_callback(core_id, RPCHAN_CB_L4,
 *                                              RPCHAN_CB_TX, tx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      return 0;
 *  }
 *
 *  int platform_ipc_start(RPCHAN_CORE_ID_T core_id)
 *  {
 *      return bes_rpchan_start(core_id);
 *  }
 *
 *  // file: main.c
 *  int sys_msg_rx_handler(const void *data, size_t lens)
 *  {
 *      // data peocess
 *      return lens;
 *  }
 *
 *  void sys_msg_tx_handler(const void *data, size_t lens)
 *  {
 *      // ensure data trans success
 *  }
 *
 *  int platform_init(void)
 *  {
 *      return platform_ipc_init(UNIQUE_ID,
 *                                  sys_msg_rx_handler, sys_msg_tx_handler);
 *  }
 *
 *  int platform_start(void)
 *  {
 *      return platform_ipc_start(RPCHAN_CORE_MCUC1);
 *  }
 *
 *  int main(void)
 *  {
 *      platform_init();
 *      platform_start();
 *
 *      return 0;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @param level - the callback function level in manager
 * @param type - the callback type
 * @param callback - the callback function
 * @return int - RPchan error code
 */
int bes_rpchan_register_callback(RPCHAN_CORE_ID_T core_id, RPCHAN_CALLBACK_LEVEL_T level,
                                RPCHAN_CALLBACK_T type, void *callback);

/**
 * @brief Register callbacks to rpchan callback manager of all channels
 *
 * @details This function will be useful if you want to register callback
 * to all rpchan channels. It donnot need specify the channel you want for
 * register callback. It will register \b callback to all channels current
 * registered in rpchan channel manager.
 * @code{.c}
 *  // file: platform_ipc.c
 *
 *  int platform_ipc_init(void *rx_handler, void *tx_handler)
 *  {
 *      int status = 0;
 *      status = bes_rpchan_init_all();
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      status = bes_rpchan_register_callback_all(RPCHAN_CB_L4,
 *                                                  RPCHAN_CB_RX, rx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      status = bes_rpchan_register_callback_all(RPCHAN_CB_L4,
 *                                                  RPCHAN_CB_TX, tx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      return status;
 *  }
 *
 *  int platform_ipc_start()
 *  {
 *      return bes_rpchan_start_all();
 *  }
 *
 *  // file: main.c
 *  int sys_msg_rx_handler(const void *data, size_t lens)
 *  {
 *      // data peocess
 *      return lens;
 *  }
 *
 *  void sys_msg_tx_handler(const void *data, size_t lens)
 *  {
 *      // ensure data trans success
 *  }
 *
 *  int platform_init(void)
 *  {
 *      return platform_ipc_init(sys_msg_rx_handler, sys_msg_tx_handler);
 *  }
 *
 *  int platform_start(void)
 *  {
 *      return platform_ipc_start();
 *  }
 *
 *  int main(void)
 *  {
 *      platform_init();
 *      platform_start();
 *
 *      return 0;
 *  }
 * @endcode
 * @param level - the callback function level in manager
 * @param type - the callback type
 * @param callback - the callback function
 * @return int - RPchan error code
 */
int bes_rpchan_register_callback_all(RPCHAN_CALLBACK_LEVEL_T level,
                                    RPCHAN_CALLBACK_T type, void *callback);

/**
 * @brief Unregister callbacks to rpchan callback manager of a specific channel
 *
 * @details If you want to unregister callback to a rpchan channel, first of
 * all, make sure config of the channel has been registered to rpchan.
 * In most cases, this step happend in \ref bes_rpchan_init. These functions
 * which registered in a channel, will be invoked if channel status transform
 * to \b type by automatically.
 * @code{.c}
 *  // file: platform_ipc.c
 *
 *  int platform_ipc_init(int unique_id,
 *                          void *rx_handler, void *tx_handler)
 *  {
 *      status = bes_rpchan_init(unique_id);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *      status = bes_rpchan_register_callback(core_id, RPCHAN_CB_L4,
 *                                              RPCHAN_CB_RX, rx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *      status = bes_rpchan_register_callback(core_id, RPCHAN_CB_L4,
 *                                              RPCHAN_CB_TX, tx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      return 0;
 *  }
 *
 *  int platform_ipc_start(RPCHAN_CORE_ID_T core_id)
 *  {
 *      return bes_rpchan_start(core_id);
 *  }
 *
 *  // file: main.c
 *  int sys_msg_rx_handler(const void *data, size_t lens)
 *  {
 *      status = bes_rpchan_unregister_callback(core_id, RPCHAN_CB_L4,
 *                                              RPCHAN_CB_RX, sys_msg_rx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *      // data peocess
 *      return lens;
 *  }
 *
 *  void sys_msg_tx_handler(const void *data, size_t lens)
 *  {
 *      // ensure data trans success
 *      status = bes_rpchan_unregister_callback(core_id, RPCHAN_CB_L4,
 *                                              RPCHAN_CB_TX, sys_msg_tx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *  }
 *
 *  int platform_init(void)
 *  {
 *      return platform_ipc_init(UNIQUE_ID, sys_msg_rx_handler, sys_msg_tx_handler);
 *  }
 *
 *  int platform_start(void)
 *  {
 *      return platform_ipc_start(RPCHAN_CORE_MCUC1);
 *  }
 *
 *  int main(void)
 *  {
 *      platform_init();
 *      platform_start();
 *
 *      return 0;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @param level - the callback function level in manager
 * @param type - the callback type
 * @param callback - the callback function
 * @return int - RPchan error code
 */
int bes_rpchan_unregister_callback(RPCHAN_CORE_ID_T core_id,
                                RPCHAN_CALLBACK_LEVEL_T level,
                                RPCHAN_CALLBACK_T type, void *callback);

/**
 * @brief Unregister callbacks to rpchan callback manager of all channels
 *
 * @details If you want register callback to all rpchan channels, this API
 * will support an eaiser
 * @code{.c}
 *  // file: platform_ipc.c
 *
 *  int platform_ipc_init(void *rx_handler, void *tx_handler)
 *  {
 *      int status = 0;
 *      status = bes_rpchan_init_all();
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      status = bes_rpchan_register_callback_all(RPCHAN_CB_L4,
 *                                                  RPCHAN_CB_RX, rx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      status = bes_rpchan_register_callback_all(RPCHAN_CB_L4,
 *                                                  RPCHAN_CB_TX, tx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *
 *      return status;
 *  }
 *
 *  int platform_ipc_start()
 *  {
 *      return bes_rpchan_start_all();
 *  }
 *
 *  // file: main.c
 *  int sys_msg_rx_handler(const void *data, size_t lens)
 *  {
 *      status = bes_rpchan_unregister_callback_all(RPCHAN_CB_L4, RPCHAN_CB_RX,
 *                                                  sys_msg_rx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *      // data peocess
 *      return lens;
 *  }
 *
 *  void sys_msg_tx_handler(const void *data, size_t lens)
 *  {
 *      // ensure data trans success
 *      status = bes_rpchan_unregister_callback_all(RPCHAN_CB_L4, RPCHAN_CB_TX,
 *                                                  sys_msg_tx_handler);
 *      if (status) {
 *          // error process
 *          return status;
 *      }
 *  }
 *
 *  int platform_init(void)
 *  {
 *      return platform_ipc_init(sys_msg_rx_handler, sys_msg_tx_handler);
 *  }
 *
 *  int platform_start(void)
 *  {
 *      return platform_ipc_start();
 *  }
 *
 *  int main(void)
 *  {
 *      platform_init();
 *      platform_start();
 *
 *      return 0;
 *  }
 * @endcode
 * @param level - the callback function level in manager
 * @param type - the callback type(rx/tx)
 * @param callback - the callback function
 * @return int - RPchan error code
 */
int bes_rpchan_unregister_callback_all(RPCHAN_CALLBACK_LEVEL_T level,
                                    RPCHAN_CALLBACK_T type, void *callback);

/**
 * @brief Get current status of the specific channel
 *
 * @details RPchan defines four states, \b STOP , \b READY_STAT , \b START ,
 * \b READY_STOP but RPchan only provide channel status will be transformed to
 * \b START if start success, and will be transformed to \b CLOSE if close success.
 * Channel state transform depends on lower layer implementation.
 * @code{.c}
 *  int app_ipc_start(void)
 *  {
 *      int ret_status = RPCHAN_STATUS_OK;
 *      RPCHAN_STATUS_T channel_status = RPCHAN_STATUS_STOP;
 *
 *      bes_rpchan_start(RPCHAN_CORE_MCUC1);
 *      ret_status = bes_rpchan_get_status(RPCHAN_CORE_MCUC1,
 *                                          &channel_status);
 *      if (channel_status != RPCHAN_STATUS_START) {
 *          // start mcuc1 failed;
 *          return -1;
 *      }
 *
 *      bes_rpchan_close(RPCHAN_CORE_MCUC1);
 *      ret_status = bes_rpchan_get_status(RPCHAN_CORE_MCUC1,
 *                                          &channel_status);
 *      if (channel_status != RPCHAN_STATUS_STOP) {
 *          // stop mcuc1 failed;
 *          return -2;
 *      }
 *
 *      return 0;
 *  }
 * @endcode
 * @param core_id - specify the peer core id
 * @param chan_status - channel status
 * @return int - RPchan error code
 */
int bes_rpchan_get_status(RPCHAN_CORE_ID_T core_id, RPCHAN_STATUS_T *chan_status);

/**
 * @brief Get quantity of cores
 *
 * @details This function is designed for get quantity of channel which
 * registered in rpchan. So the count of the channel before and after
 * registration is different.
 * @code{.c}
 *  #define UNIQUE_ID_MCUC0_2_MCUC1     RPTUN_CHAN_M55C0_2_M55C1
 *  #define UNIQUE_ID_MCUC0_2_SENSC0    RPTUN_CHAN_M55C0_2_BTHC0
 *  int platform_ipc_init(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      int core_count;
 *
 *      bes_rpchan_init(UNIQUE_ID_MCUC0_2_MCUC1);
 *      status = bes_rpchan_get_core_count(&core_count);
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return status;
 *      } else (core_count != 1) {
 *          // core_count error
 *      }
 *
 *      bes_rpchan_init(UNIQUE_ID_MCUC0_2_SENSC0);
 *      status = bes_rpchan_get_core_count(&core_count);
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return status;
 *      } else (core_count != 2) {
 *          // core_count error
 *      }
 *
 *      return RPCHAN_STATUS_OK;
 *  }
 * @endcode
 * @param core_num - the count number
 * @return int - RPchan error code
 */
int bes_rpchan_get_core_count(int *core_num);

/**
 * @brief Get all registered core name list
 *
 * @details This function is designed for get the list of the channel
 * registered in rpchan. So the count of the channel before and after
 * registration is different.
 * @code{.c}
 *  #define UNIQUE_ID_MCUC0_2_MCUC1     RPTUN_CHAN_M55C0_2_M55C1
 *  #define UNIQUE_ID_MCUC0_2_SENSC0    RPTUN_CHAN_M55C0_2_BTHC0
 *
 *  int platform_ipc_init(void)
 *  {
 *      return bes_rpchan_init_all();
 *  }
 *
 *  void print_core_list(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      int core_count = 0;
 *      char *name_list = NULL;
 *
 *      status = bes_rpchan_get_core_count(&core_count);
 *      if (status != RPCHAN_STATUS_OK) {
 *          // error process
 *          return;
 *      }
 *
 *      name_list = malloc(RPCHAN_NAME_LENGTH * core_count);
 *      status = bes_rpchan_get_core_list(&name_list, core_count);
 *      for (int index = 0; index < core_count; index++) {
 *          printf("index/%d core name/%s\r\n",
 *                  index, name_list[index * RPCHAN_NAME_LENGTH]);
 *      }
 *  }
 *
 *  int main(void)
 *  {
 *      platform_ipc_init();
 *      print_core_list();
 *
 *      return 0;
 *  }
 * @endcode
 * @param name_list - `char*` for save core list
 * @param list_size - name_list buffer size
 * @return int - RPchan error code
 */
int bes_rpchan_get_core_list(char *name_list, size_t list_size);

/**
 * @brief Get core id with specified core name
 *
 * @details You can get core id by this API, either remote or local. First
 * of all, make sure config of the channel has been registered to rpchan.
 * RPchan will search channel config by peer core name, so that, it's necessary
 * no matter you want get peer core id or local core id.
 * @code{.c}
 *  #define SENSOR_CORE_NAME        "bthc0"
 *
 *  RPCHAN_CORE_ID_T get_local_core_id(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      RPCHAN_CORE_ID_T core_id;
 *
 *      status = bes_rpchan_get_core_id(SENSOR_CORE_NAME, &core_id, false);
 *      if (status) {
 *          // error process
 *          return 0;
 *      }
 *
 *      return core_id;
 *  }
 *
 *  RPCHAN_CORE_ID_T get_remote_core_id(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      RPCHAN_CORE_ID_T core_id;
 *
 *      status = bes_rpchan_get_core_id(SENSOR_CORE_NAME, &core_id, true);
 *      if (status) {
 *          // error process
 *          return 0;
 *      }
 *
 *      return core_id;
 *  }
 * @endcode
 *
 * @param core_name - specify the peer core name
 * @param core_id - core id
 * @param remote - true for get peer core id, false for get local core id
 * @return int - RPchan error code
 */
int bes_rpchan_get_core_id(const char *core_name, RPCHAN_CORE_ID_T *core_id, bool remote);

/**
 * @brief Get the peer cpu name by core id
 *
 * @details You can get core name by this API, either remote or local. First
 * of all, make sure config of the channel has been registered to rpchan.
 * RPchan will search channel config by peer core id, so that, it's necessary no
 * matter you want get peer core id or local core name.
 * @code{.c}
 *  #define SENSOR_CORE_ID        RPCHAN_CORE_BTHC0
 *
 *  const char *get_local_core_name(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      const char *core_name = NULL;
 *
 *      status = bes_rpchan_get_core_name(SENSOR_CORE_ID, &core_name, false);
 *      if (status) {
 *          // error process
 *          return 0;
 *      }
 *
 *      return core_name;
 *  }
 *
 *  const char *get_remote_core_name(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      const char *core_name = NULL;
 *
 *      status = bes_rpchan_get_core_name(SENSOR_CORE_ID, &core_name, true);
 *      if (status) {
 *          // error process
 *          return 0;
 *      }
 *
 *      return core_name;
 *  }
 * @endcode
 * @param core_id - peer core id
 * @param core_name - core name ptr
 * @param remote - true for get peer core name, false for get local core name
 * @return int - RPchan error code
 */
int bes_rpchan_get_core_name(RPCHAN_CORE_ID_T core_id, const char **core_name, bool remote);

/**
 * @brief Get the unique id between two core
 *
 * @details You can get unique id by this API, either remote or local.
 * RPchan will search channel config by peer core id for unique id, so that,
 * make sure config of the channel has been registered to rpchan.
 * @code{.c}
 *  #define SENSOR_CORE_ID        RPCHAN_CORE_BTHC0
 *
 *  const char *get_unique_id(void)
 *  {
 *      int status = RPCHAN_STATUS_OK;
 *      int unique_id = 0;
 *
 *      status = bes_rpchan_get_unique_id(SENSOR_CORE_ID, &unique_id);
 *      if (status) {
 *          // error process
 *          return 0;
 *      }
 *
 *      return core_name;
 *  }
 * @endcode
 * @param core_id - peer core id
 * @param unique_id - the unique id
 * @return int - RPchan error code
 */
int bes_rpchan_get_unique_id(RPCHAN_CORE_ID_T core_id, int *unique_id);

/**
 * @}
 */

#ifdef __cplusplus
}
#endif
#endif
