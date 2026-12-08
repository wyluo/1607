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
#ifndef __NAN_IOS_APP_H__
#define __NAN_IOS_APP_H__

enum nan_ios_role
{
    NAN_IOS_CLIENT,
    NAN_IOS_SERVER,
};

enum nan_ios_protocol
{
    NAN_IOS_TCP,
    NAN_IOS_UDP,
};

struct nan_ios_evt
{
    void (*nan_ios_connected)(uint8_t *peer_nmi, uint8_t *peer_ndi);
    void (*nan_ios_disconnected)(uint8_t *peer_nmi, uint8_t *peer_ndi);
    void (*nan_ios_recv)(uint8_t *data, uint32_t len);
};

int nan_ios_init(enum nan_ios_role role, enum nan_ios_protocol protocol, struct nan_ios_evt *evt);

int nan_ios_deinit(void);

void nan_ios_ndp_connected_handle(uint8_t *peer_nmi, uint8_t *peer_ndi, uint16_t peer_port,
                                  uint8_t *local_ndi, uint16_t local_port);

void nan_ios_ndp_disconnected_handle(uint8_t *peer_ndi);

int nan_ios_tp_test(uint8_t *peer_ndi, bool tx, bool start);

#endif
