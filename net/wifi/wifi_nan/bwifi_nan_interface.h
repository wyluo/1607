/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifndef __BWIFI_NAN_INTERFACE_H__
#define __BWIFI_NAN_INTERFACE_H__

#include "bwifi_nan_types.h"

/**
 * Initialize the NAN module and register the event callback.
 * Allocates internal resources and sets the module to its initial state.
 * Must be called once before using any other APIs in this module.
 *
 * The NAN protocol stack needs a persistent storage backend to keep the paired
 * device NIK/NPK information across reboots. The data is kept as a single
 * logical file named "nan_storage". The user layer provides its own file
 * backend (real filesystem, flash section emulation, KVDB, etc.) by filling the
 * @ops (open/read/write/flush/close) and registering it here. The ops stay on
 * the user side and are invoked directly in bwifi_nan_event_handler().
 *
 * Storage handling follows the event + command pattern: the protocol stack
 * notifies the user layer through EVENT_NAN_STORAGE_READ/WRITE, and the image
 * data is exchanged by value between the cores through the HAL commands
 * nan_storage_get()/nan_storage_set() (rpmsg IF_RMPSG_MGMT_NAN_STORAGE_GET/SET).
 * No cross-core shared pointer is used.
 *
 * @cb: event callbacks.
 * @ops: storage file operation callbacks. The user layer copies the ops,
 *       so the caller may release its own storage afterwards.
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_init(struct bwifi_nan_event_cb *cb, struct bwifi_nan_storage_ops *ops);

/**
 * Deinitialize the NAN module.
 * Releases all resources owned by the module and restores its uninitialized
 * state. The module must not be used after this call unless reinitialized.
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_deinit(void);

/**
 * Get the count of paired devices. After a successful pairing, a NIK is persistently stored.
 *
 * @count: [out] the count of the paired device.
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_get_paired_device_count(uint32_t *count);

/**
 * Delete all paired device NIK from the storage.
 * In the current Wi-Fi Aware Spec, since local device shares the same NIK across all paired devices
 * and do not support removing specific paired devices, users can only remove all paired devices at
 * once.
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_delete_all_paired_device(void);

/**
 * Config the NAN cluster and called before bwifi_nan_enable.
 *
 * @cfg: cluster configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_set_cluster_config(struct bwifi_nan_cluster_cfg *cfg);

/**
 * Config the NAN schedule and can be called at any time.
 *
 * @cfg: schedule configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_set_schedule_config(struct bwifi_nan_schedule_cfg *cfg);

/**
 * Start NAN function and synchronization.
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_enable(void);

/**
 * Stop NAN function and synchronization.
 *
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_disable(void);

/**
 * The application makes a service discoverable with given parameters for
 * other NAN Devices by publishing it.
 *
 * @cfg: publish configuration parameters
 * @publish_id: [out] the returned publish_id
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_publish(struct bwifi_nan_publish_cfg *cfg, int *publish_id);

/**
 * The application requests cancellation of an instance of the publish function
 *
 * @publish_id: The ID originally returned by an instance of the publish function
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_publish_cancel(int publish_id);

/**
 * The application requests that the NAN Discovery Engine to search for a
 * service based on parameters given from other NAN Devices.
 *
 * @cfg: subscribe configuration parameters
 * @subscribe_id: [out] the returned subscribe_id
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_subscribe(struct bwifi_nan_subscribe_cfg *cfg, int *subscribe_id);

/**
 * The application request cancellation of an instance of the Subscribe function.
 *
 * @subscribe_id: The ID originally returned by the instance of the subscribe function
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_subscribe_cancel(int subscribe_id);

/**
 * The application request the NAN Discovery Engine to transmit a follow-up message with a given
 * content to a given NAN Device and targeted to a given instance of the Publish function or the
 * Subscribe function in the given NAN Device.
 *
 * @cfg: transmit configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_transmit(struct bwifi_nan_transmit_cfg *cfg);

/**
 * The application requests the NAN Discovery Engine to indicate that the service specific information
 * corresponding to the instance of the Publish function has changed.
 *
 * @cfg: update publish configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_update_publish(struct bwifi_nan_update_publish_cfg *cfg);

/**
 * Initiator start the bootstrapping session and send a bootstrapping request frame.
 *
 * @cfg: bootstrapping request configuration parameters
 * @bp_ins_id: [out] the returned instance id of bootstrapping session.
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_bootstrapping_req(struct bwifi_nan_bootstrapping_req_cfg *cfg, int *bp_ins_id);

/**
 * Responder send a bootstrapping response frame.
 *
 * @cfg: bootstrapping response configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_bootstrapping_resp(struct bwifi_nan_bootstrapping_resp_cfg *cfg);

/**
 * Initiator start the pairing session and send a pairing request.
 *
 * @cfg: pairing request configuration parameters
 * @pairing_ins_id: [out] the returned instance id of pairing session.
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_pairing_req(struct bwifi_nan_pairing_req_cfg *cfg, int *pairing_ins_id);

/**
 * Responder send a pairing response frame.
 *
 * @cfg: pairing response configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_pairing_resp(struct bwifi_nan_pairing_resp_cfg *cfg);

/**
 * Initiator start the datapath setup session and send a datapath setup request frame.
 *
 * @cfg: datapath request configuration parameters
 * @ndp_ins_id: [out] the returned instance id of datapath session.
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_datapath_req(struct bwifi_nan_datapath_req_cfg *cfg, int *ndp_ins_id);

/**
 * Responder send a datapath setup response frame.
 *
 * @cfg: datapath response configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_datapath_resp(struct bwifi_nan_datapath_resp_cfg *cfg);

/**
 * Initiator or Responder stop datapath session and send datapath terminate frame.
 *
 * @cfg: datapath terminate configuration parameters
 * Returns: 0 on success, others on failure
 */
int bwifi_nan_datapath_end(struct bwifi_nan_datapath_end_cfg *cfg);

#endif
