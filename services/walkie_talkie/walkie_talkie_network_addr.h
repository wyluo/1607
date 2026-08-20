/**
 * @copyright Copyright (c) 2015-2022 BES Technic.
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
 */

#ifndef __WALKIE_TALKIE_NETWORK_ADDR_H__
#define __WALKIE_TALKIE_NETWORK_ADDR_H__

/// whitelist for testing
// If bis is used to transmit audio, the number of d addresses in the white list shall not exceed 4 groups
static const uint8_t wt_auto_build_net_addr[] =
{
    0x91, 0x33, 0x33, 0x23, 0x22, 0x11,
    0x90, 0x33, 0x33, 0x23, 0x22, 0x11,
    0x88, 0xaa, 0x33, 0x22, 0x11, 0x11,
    0x87, 0xaa, 0x33, 0x22, 0x11, 0x11,
    0x82, 0x35, 0x68, 0x24, 0x19, 0x17,
    0x81, 0x35, 0x68, 0x24, 0x19, 0x17,
#if !defined(CHIP_BEST1502X)
    0x81, 0x33, 0x33, 0x23, 0x22, 0x11,
    0x80, 0x33, 0x33, 0x23, 0x22, 0x11,
    0x71, 0x33, 0x33, 0x23, 0x22, 0x11,
    0x70, 0x33, 0x33, 0x23, 0x22, 0x11,
#endif
};

#endif /* __WALKIE_TALKIE_NETWORK_ADDR_H__ */
