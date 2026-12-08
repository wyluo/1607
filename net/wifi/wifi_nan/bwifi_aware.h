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

/*
 *                 ┌──       Initiator        ──┐    ┌──       Responder        ──┐
 *
 *                 ┌────────────────────────────┐    ┌────────────────────────────┐
 *                 │     bwa_service_start      │    │      bwa_service_start     │
 *                 └────────────────────────────┘    └────────────────────────────┘
 *                 │              ▼             │    │              ▼             │
 *
 *                 ╔════════════════════════════╗
 *                 │      bwa_discovery_peer    │
 *                 ╚════════════════════════════╝
 *
 *                paired == true |
 *   +- - - - - - - - - - -      │ paired == false
 *   |                           ▼
 *   |
 *   |             ┌────────────────────────────┐
 *   |             │  bwa_pairing_bootstrapping │
 *   |             └────────────────────────────┘
 *   |             │              ▼             │
 *   |
 *   |             ╔════════════════════════════╗    ╔════════════════════════════╗
 *   |             │   bwa_bootstrapping_done   │    │      bwa_gen_pin_code      │
 *   |             │                            |    │      PIN Code display      |
 *   |             ╚════════════════════════════╝    ╚════════════════════════════╝
 *   |
 *   |                                                             |
 *   |                                                             │  PIN Code OOB transmit
 *   |                                                             ▼
 *   |             ┌────────────────────────────┐
 *   |             │      bwa_pairing_setup     │
 *   |             |       PIN Code Input       |
 *   |             └────────────────────────────┘
 *   |
 *   |             ╔════════════════════════════╗    ╔════════════════════════════╗
 *   |             │      bwa_pairing_done      │    │      bwa_pairing_done      │
 *   |             ╚════════════════════════════╝    ╚════════════════════════════╝
 *   |             │              ▼             │    │              ▼             │
 *   |
 *   |             ┌────────────────────────────┐    ┌────────────────────────────┐
 *   |             │     bwa_service_start      │    │      bwa_service_start     │
 *   |             └────────────────────────────┘    └────────────────────────────┘
 *   |             │              ▼             │    │              ▼             │
 *   |
 *   |             ╔════════════════════════════╗
 *   |             │      bwa_discovery_peer    │
 *   |             ╚════════════════════════════╝
 *   |
 *   |                           |
 *   |                           │ paired == true
 *   |                           ▼
 *   |             ┌────────────────────────────┐
 *   + - - - - - > │   bwa_datapath_connect     │
 *                 └────────────────────────────┘
 *                 │              ▼             │
 *
 *                 ╔════════════════════════════╗    ╔════════════════════════════╗
 *                 │ bwa_datapath_connect_done  │    │ bwa_datapath_connect_done  │
 *                 ╚════════════════════════════╝    ╚════════════════════════════╝
 *                 │              ▼             │    │              ▼             │
 *
 *                 ┌─────────────────────────────────────────────────────────────-┐
 *                 │                     Datapath send/recv                       │
 *                 └──────────────────────────────────────────────────────────────┘
 */

#ifndef __BWIFI_AWARE_H__
#define __BWIFI_AWARE_H__

#include <stdint.h>
#include <stdbool.h>
#include "bwifi_nan_types.h"

#define BWA_SERVICE_NAME_MAX_SIZE (255)
#define BWA_PIN_CODE_LEN          (6)
#define BWA_PIN_CODE_MAX_SIZE     (BWA_PIN_CODE_LEN + 1)

enum bwa_role
{
    BWA_INITIATOR = 1,
    BWA_RESPONDER,
};

enum bwa_transport_protocol
{
    BWA_TRANSPORT_TCP = 1,
    BWA_TRANSPORT_UDP,
};

enum bwa_status
{
    BWA_SUCCESS = 0,
    BWA_FAIL,
};

struct bwa_service_cfg
{
    char service_name[BWA_SERVICE_NAME_MAX_SIZE];
    uint32_t service_name_len;
};

struct bwa_event
{
    /**
     * Generate on Initiator when discover the peer devices.
     * @nmi: nmi of peer.
     * @paired: indicate whether already paired, and only paired peer can setup datapath.
     * @connected: indicate whether already connected
     */
    void (*bwa_discover_peer)(uint8_t *nmi, bool paired, bool connected);

    /**
     * Generate on Initiator when bootstrapping completed.
     * @nmi: nmi of peer.
     * @status: bootstrapping is accept or reject.
     */
    void (*bwa_bootstrapping_done)(uint8_t *nmi, enum bwa_status status);

    /**
     * Generate on Responder when the pin code is generated for the OOB transmit after accept
     * the bootstrapping request from initiator.
     * @nmi: nmi of initiator.
     * @pin_code: 6-character string (7 bytes including '\0')
     */
    void (*bwa_gen_pin_code)(uint8_t *nmi, const char *pin_code);

    /**
     * Generate on Initiator or Responder when pairing completed with peer.
     * @nmi: nmi of peer.
     * @status: pairing success or fail.
     */
    void (*bwa_pairing_done)(uint8_t *nmi, enum bwa_status status);

    /**
     * Generate on Initiator or Responder when connect completed with peer.
     * @nmi: nmi of peer.
     * @status: connect success or fail.
     * @ndi: ndi of peer, required to derive link-local ipv6 address.
     * @peer_port: transport layer port number of peer.
     *             This port maybe 0 if peer serve as Initiator(Client in transport layer).
     * @local_ndi: ndi of local.
     * @local_port: transport layer port number of local.
     */
    void (*bwa_datapath_connect_done)(uint8_t *nmi, enum bwa_status status,
                                      uint8_t *ndi, uint16_t peer_port,
                                      uint8_t *local_ndi, uint16_t local_port);

    /**
     * Generate on Initiator or Responder when peer is disconnected.
     * @nmi: nmi of peer.
     */
    void (*bwa_datapath_disconnected)(uint8_t *nmi);
};

/**
 * Initialize the BES Wi-Fi Aware module and register the event callback.
 * Allocates internal resources and sets the module to its initial state.
 * Must be called once before using any other APIs in this module.
 *
 * @role: indicate the device role.
 * @protocol: indicate the transport layer protocol.
 * @evt: event callbacks.
 * @storage_ops: persistent storage operations.
 * Returns: 0 on success, others on failure
 */
int bwa_init(enum bwa_role role, enum bwa_transport_protocol protocol,
             struct bwa_event *evt, struct bwifi_nan_storage_ops *storage_ops);

/**
 * Deinitialize the BES Wi-Fi Aware module.
 * Releases all resources owned by the module and restores its uninitialized
 * state. The module must not be used after this call unless reinitialized.
 *
 * Returns: 0 on success, others on failure
 */
int bwa_deinit(void);

/**
 * Get the count of paired devices. After a successful pairing, a NIK is persistently stored.
 *
 * @count: [out] the count of the paired device.
 * Returns: 0 on success, others on failure
 */
int bwa_get_paired_device_count(uint32_t *count);

/**
 * Delete all paired device NIK from the storage.
 * In the current Wi-Fi Aware Spec, since local device share the same NIK across all paired devices
 * and do not support removing specific paired devices, users can only remove all paired devices at
 * once.
 *
 * Returns: 0 on success, others on failure
 */
int bwa_delete_all_paired_device(void);

/**
 * Initiator or Responder set transport layer port number.
 * For Responder can use this port to start the transport server before datapath setup and wait the
 * transport layer connection.
 * If not set, a random port number will be generated during datapath negotiation and be passed in
 * bwa_datapath_connect_done event.
 *
 * @port: transport layer port number.
 */
int bwa_set_transport_port(uint16_t port);

/**
 * Initiator or Responder start the service discover procedure before pairing or datapath setup.
 * The bwa_discover_peer event could be generated to Initiator if it discover the Responder.
 *
 * @cfg: service configuration. The service name shall be same on both side.
 */
int bwa_service_start(struct bwa_service_cfg *cfg);

/**
 * Initiator or Responder stop the service discover procedure.
 * The service will be automatically stopped internally once pairing is completed and the datapath
 * is established.
 */
int bwa_service_stop(void);

/**
 * Initiator select a discovered peer to start the pairing session.
 *
 * @nmi: nmi of responder that passed as part of earlier bwa_discover_peer event.
 */
int bwa_pairing_bootstrapping(uint8_t *nmi);

/**
 * Initiator setup the pairing with a pin code that is transmit from Responder OOB.
 *
 * @nmi: nmi of responder that is passed as part of earlier bwa_discover_peer event.
 * @pin_code: 6-character string (7 bytes including '\0')
 */
int bwa_pairing_setup(uint8_t *nmi, const char *pin_code);

/**
 * Initiator setup the datapath with Responder.
 *
 * @nmi: nmi of responder.
 */
int bwa_datapath_connect(uint8_t *nmi);

/**
 * Initiator or Responder disconnect with peer.
 *
 * @nmi: nmi of peer.
 */
int bwa_datapath_disconnect(uint8_t *nmi);

#endif /* __BWIFI_AWARE_H__ */
