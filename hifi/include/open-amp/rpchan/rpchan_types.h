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
 * @file rpchan_types.h
 * @brief RPchan types decleration
 */

#ifndef __RPCHAN_TYPES_H__
#define __RPCHAN_TYPES_H__

#include "plat_addr_map.h"

#define _RPCHAN_CHIP_SPEC_HDR_NAME  CONSTRUCT_HDR_NAME(CHIP_ID_LITERAL, rpchan).h
#define _RPCHAN_CHIP_SPEC_HDR_A     rpchan/chips/_RPCHAN_CHIP_SPEC_HDR_NAME
#define _RPCHAN_CHIP_SPEC_HDR       _TO_STRING(_RPCHAN_CHIP_SPEC_HDR_A)

#ifdef __cplusplus
extern "C" {
#endif

#include _RPCHAN_CHIP_SPEC_HDR

typedef enum BES_RPCHAN_CORE_ID_E           BES_RPCHAN_CORE_ID;
typedef enum BES_RPCHAN_CORE_ID_E           RPCHAN_CORE_ID_T;

typedef struct bes_rpchan_s                 rpchan_t;
typedef struct bes_rpchan_ops_s             rpchan_ops_t;
typedef struct bes_rpchan_callback_s        rpchan_cb_t;

/**
 * @brief start callback type.
 * @details start callback will be invoked when rpchan_start interface
 * be invoked first time.
 * @param unique_id - unique id will be passed to callback as parameter.
 * @see struct bes_rpchan_callback_s
 * @see enum BES_RPCHAN_CALLBACK_MASK
 * @see enum BES_RPCHAN_CALLBACK_LEVEL
 */
typedef void (*RPCHAN_APP_START)(int unique_id);

/**
 * @brief close callback type.
 * @details close callback will be invoked when rpchan_close interface
 * be invoked first time, it also can be invoked when get `close`
 * message from peer.
 * @param unique_id unique id will be passed to callback as parameter.
 * @see struct bes_rpchan_callback_s
 * @see enum BES_RPCHAN_CALLBACK_MASK
 * @see enum BES_RPCHAN_CALLBACK_LEVEL
 */
typedef void (*RPCHAN_APP_CLOSE)(int unique_id);

/**
 * @brief tx done callback type.
 * @param data - send data address;
 * @param len - send data size;
 * @note It's not necessary to be implemented.
 * @see struct bes_rpchan_callback_s
 * @see enum BES_RPCHAN_CALLBACK_MASK
 * @see enum BES_RPCHAN_CALLBACK_LEVEL
 * @note tx done callback should be trigered if rpchan message send success.
 */
typedef void (*RPCHAN_APP_TX)(const void *data, unsigned int len);

/**
 * @brief rx recv callback type.
 * @param data - send data address
 * @param len - send data size
 * @see struct bes_rpchan_callback_s
 * @see enum BES_RPCHAN_CALLBACK_MASK
 * @see enum BES_RPCHAN_CALLBACK_LEVEL
 * @note rx recv callback should be trigered if get message from peer core.
 */
typedef unsigned int (*RPCHAN_APP_RX)(const void *data, unsigned int len);

/**
 * @brief rpchan start ops
 * @details rpchan_start will invoke this for start real channel
 * @param chan - rpchan object pointer
 * @note this func should be implemented by lower layer
 */
typedef int (*RPCHAN_START)(rpchan_t *chan);

/**
 * @brief rpchan stop ops
 * @details rpchan_stop will invoke this for stop real channel
 * @param chan - rpchan object pointer
 * @note this func should be implemented by lower layer
 */
typedef int (*RPCHAN_STOP)(rpchan_t *chan);

/**
 * @brief rpchan panic ops
 * @details rpchan_panic will invoke this for panic peer core
 * @param chan - rpchan object pointer
 * @note this func should be implemented by lower layer
 */
typedef int (*RPCHAN_PANIC)(rpchan_t *chan);

/**
 * @brief rpchan send ops
 * @details rpchan_send will invoke this for send message by real phy channel,
 * @param chan - rpchan object pointer
 * @param data - data address
 * @param len - data size
 * @note this func should be implemented by lower layer
 */
typedef int (*RPCHAN_SEND)(rpchan_t *chan, const void *data, uint32_t len);

/**
 * @brief rpchan get remote name ops
 * @details rpchan_get_core_name will invoke this to get remote core name
 * @param chan - rpchan object pointer
 * @note this func should be implemented by lower layer
 */
typedef const char *(*RPCHAN_GET_RMT_NAME)(rpchan_t *chan);

/**
 * @brief rpchan get local name ops
 * @details rpchan_get_core_name will invoke this to get local core name
 * @param chan - rpchan object pointer
 * @note this func should be implemented by lower layer
 */
typedef const char *(*RPCHAN_GET_LOCAL_NAME)(rpchan_t *chan);

/**
 * @defgroup RPchan_Callback_Level Callback Level
 * @details rpchan callback levels for priority callback level from
 * RPCHAN_CB_L0 to RPCHAN_CB_L4 will increase it's priority, and
 * RPCHAN_CB_PRIV level is designed for lower layer.
 * @{
 */
typedef enum BES_RPCHAN_CALLBACK_LEVEL {
    RPCHAN_CB_PRIV,                                 /*!< private callback level for lower layer's private callback */
    RPCHAN_CB_L0,                                   /*!< lowest prio callback level */
    RPCHAN_CB_L1,                                   /*!< lower prio callback level */
    RPCHAN_CB_L2,                                   /*!< mid prio callback level */
    RPCHAN_CB_L3,                                   /*!< higher prio callback level */
    RPCHAN_CB_L4,                                   /*!< highest prio callback level */
    RPCHAN_CB_L_QTY,                                /*!< callback prio level quantity */
} RPCHAN_CALLBACK_LEVEL_T;

/**
 * @}
 */

/**
 * @defgroup RPchan_Callback_Type Callback Type
 * @details callback type for app callbacks which registered in rpchan
 * @{
 */

/**
 * @brief rpchan callback types
 * @details rpchan has rx, tx, start, stop callback.
 * @note If you want get more details about callback, see RPCHAN_CALLBACK
 */
typedef enum BES_RPCHAN_CALLBACK_MASK {
    RPCHAN_CB_RX,                                   /*!< callback type is rx recv callback */
    RPCHAN_CB_TX,                                   /*!< callback type is tx done callback */
    RPCHAN_CB_START,                                /*!< callback type is start callback */
    RPCHAN_CB_STOP,                                 /*!< callback type is stop callback */

    RPCHAN_CB_UNSAFE_RX,                            /*!< callback type is unsafe rx recv callback */
    RPCHAN_CB_UNSAFE_TX,                            /*!< callback type is unsafe tx done callback */
    RPCHAN_CB_UNSAFE_START,                         /*!< callback type is unsafe start callback */
    RPCHAN_CB_UNSAFE_STOP,                          /*!< callback type is unsafe stop callback */
} RPCHAN_CALLBACK_T;

/**
 * @}
 */

/**
 * @defgroup RPchan_Channel_Status Channel Status
 * @details rpchan channel's running status
 * @{
 */

/**
 * @brief rpchan chennel status
 * @details rpchan has following status: stop -> ready for start -> start -> ready for stop
 * @note Lower layer implementation should ensure channel is
 * unblocked on RPCHAN_STATUS_START status
 */
typedef enum BES_RPCHAN_STATUS_MASK {
    RPCHAN_STATUS_STOP,                             /*!< channel is stop */
    RPCHAN_STATUS_READY_START,                      /*!< channel ready for start */
    RPCHAN_STATUS_START,                            /*!< channel is start */
    RPCHAN_STATUS_READY_STOP,                       /*!< channel ready for stop */
} RPCHAN_STATUS_T;

/**
 * @}
 */

/**
 * @brief operators implement by lower layer
 * @details see RPCHAN_OPERATOR to get details
 * @note all these operators should bt implemented by lower layer
 */
struct bes_rpchan_ops_s {
    RPCHAN_SEND             send;                   /*!< rpchan channel send operator */
    RPCHAN_START            start;                  /*!< rpchan channel start operator */
    RPCHAN_STOP             stop;                   /*!< rpchan channel stop operator */
    RPCHAN_PANIC            panic;                  /*!< rpchan channel get peer core name operator */
    RPCHAN_GET_RMT_NAME     rmt_name;               /*!< rpchan channel get local core name operator */
    RPCHAN_GET_LOCAL_NAME   local_name;             /*!< rpchan channel panic operator */
};

/**
 * @brief app layer's registered callbacks
 */
struct bes_rpchan_callback_s {
    RPCHAN_APP_RX       app_rx[RPCHAN_CB_L_QTY];    /*!< rpchan channel rx recv callback sets */
    RPCHAN_APP_TX       app_tx[RPCHAN_CB_L_QTY];    /*!< rpchan channel tx done callback sets */
    RPCHAN_APP_START    app_start[RPCHAN_CB_L_QTY]; /*!< rpchan channel start callback sets */
    RPCHAN_APP_CLOSE    app_close[RPCHAN_CB_L_QTY]; /*!< rpchan channel stop callback sets */
};

/**
 * @brief channel config, store rpchan running datas are all store in here.
 * @note After rpchan_init, all the members should be configed except callback,
 * callback will be set when app register callback.
 */
struct bes_rpchan_s {
    RPCHAN_STATUS_T         status;                 /*!< rpchan channel current status */
    RPCHAN_CORE_ID_T        rmt_id;                 /*!< peer core id */
    RPCHAN_CORE_ID_T        local_id;               /*!< local core id */
    struct metal_list       node;                   /*!< store list node */
    rpchan_ops_t            ops;                    /*!< rpchan operators collection */
    rpchan_cb_t             callback;               /*!< rpchan callback collection */
    rpchan_cb_t             unsafe_callback;        /*!< rpchan unsafe callback collection */
    void                   *priv;                   /*!< lower layer private data, register in
                                                        rpchan_register */
    int                     priv_id;                /*!< unique id for every rpchan channel which
                                                        is generated by lower layer, used by
                                                        rpchan_get_unique_id */
    RPCHAN_APP_RX           priv_rx;                /*!< lower layer's private rx recv callback */
    RPCHAN_APP_TX           priv_tx;                /*!< lower layer's private tx done callback */
};

#ifdef __cplusplus
}
#endif

#endif
