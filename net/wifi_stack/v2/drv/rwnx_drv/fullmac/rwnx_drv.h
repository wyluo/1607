/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#ifndef _RWNX_DRV_H_
#define _RWNX_DRV_H_

#include "net_def.h"

/**
 * rwnx_pbkdf2_hsu_accelerate - Derive PSK in LMAC with HSU accelerating
 */
int rwnx_pbkdf2_hsu_accelerate(const char *passphrase, const u8 *ssid, size_t ssid_len,
                               int iterations, u8 *buf, size_t buf_len);

/**
 * rwnx_exp_mod_hsu_accelerate - Derive modular exponentiation in LMAC with HSU accelerating
 */
int rwnx_exp_mod_hsu_accelerate(const uint8_t *val, size_t val_len, const uint8_t *exponent,
                                size_t exponent_len, const uint8_t *modulus, size_t modulus_len,
                                uint8_t *res, size_t *res_len);

/**
 * rwnx_find_net_if - Find the network interface corresponding to a VIF
 *
 * @idx: vif index
 *
 * Return the pointer on network interface struct
 */
net_if_t *rwnx_find_net_if(int idx);

/**
 * rwnx_vif_name_from_idx - Get the name of a VIF identified by index
 *
 * @idx: vif index
 * @name: Pointer on the buffer to contain name string
 * @len: Size of the buffer
 *
 * Return the length of vif name, -1 if vif cannot be found.
 */
int rwnx_vif_name_from_idx(int idx, char *name, int len);

/**
 * rwnx_vif_idx_from_name - Get the index of a VIF identified by name
 *
 * @name: Pointer to the name string
 *
 * Return the index of corresponding vif, -1 if vif cannot be found.
 */
int rwnx_vif_idx_from_name(const char *name);

/**
 * rwnx_find_lmac_vif_idx - Get the lmac index of a VIF identified by driver index
 *
 * @idx: vif index in driver
 *
 * Return the vif index in lmac
 */
int rwnx_find_lmac_vif_idx(int idx);

/**
 * rwnx_wifi_init - Main entry of RWNX wifi initialization
 */
int rwnx_wifi_init(void);

/**
 * rwnx_wifi_deinit - Main entry of RWNX wifi deinitialization
 */
void rwnx_wifi_deinit(void);

/**
 * rwnx_wifi_reset - Main entry of RWNX wifi reset
 */
int rwnx_wifi_reset(void);

#endif /* _RWNX_DRV_H_ */
