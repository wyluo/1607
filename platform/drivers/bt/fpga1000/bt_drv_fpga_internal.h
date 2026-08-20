/***************************************************************************
 *
 * Copyright 2015-2019 BES.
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
#ifndef __BT_DRV_FPGA_INTERNAL_H__
#define __BT_DRV_FPGA_INTERNAL_H__

#if defined(__FPGA_BT_2300__)
#define BT_EM_ADDR_BASE (0xD021114A)
#define BT_EM_SIZE (110)
#define BLE_EM_CS_SIZE      (90)
#define EM_BT_PWRCNTL_ADDR (BT_EM_ADDR_BASE + 0x16)
#define EM_BT_BT_EXT1_ADDR (BT_EM_ADDR_BASE + 0x66)
#define EM_BT_BITOFF_ADDR   (BT_EM_ADDR_BASE + 0x02)
#define EM_BT_CLKOFF0_ADDR   (BT_EM_ADDR_BASE + 0x04)
#define EM_BT_CLKOFF1_ADDR   (BT_EM_ADDR_BASE + 0x06)
#define EM_BT_WINCNTL_ADDR   (BT_EM_ADDR_BASE + 0x1A)
#define EM_BT_RXBIT_ADDR    (BT_EM_ADDR_BASE + 0x56)
#define EM_BT_BTADDR1_ADDR    (BT_EM_ADDR_BASE + 0xC)
#define EM_BT_LINKCNTL_ADDR    (BT_EM_ADDR_BASE + 0x8)
#define EM_BT_RXDESCCNT_ADDR    (BT_EM_ADDR_BASE + 0x5A)

#define EM_BT_AUDIOBUF_OFF    0xd021449c
#define EM_BT_RXACLBUFPTR_ADDR  0xd02115a0
#define REG_EM_BT_RXDESC_SIZE 14

#define LBRT_TX_PWR_FIX     (3)
#define BT_CONTROLLER_CRASH_DUMP_ADDR_BASE  (0xc0000050)
#define DEFAULT_XTAL_FCAP                       0x8080

#define BT_ERRORTYPESTAT_ADDR   (0xd0220060)
#define MAX_NB_ACTIVE_ACL                   (3)

#elif defined(__FPGA_BT_1400__) || defined(CHIP_BEST1600SIMU)
#define BT_EM_ADDR_BASE (0xD02111A2)
#define BT_EM_SIZE (110)
#define BLE_EM_CS_SIZE      (90)
#define EM_BT_PWRCNTL_ADDR (BT_EM_ADDR_BASE + 0x16)
#define EM_BT_BT_EXT1_ADDR (BT_EM_ADDR_BASE + 0x66)
#define EM_BT_BT_EXT2_ADDR (BT_EM_ADDR_BASE + 0x68)
#define EM_BT_BITOFF_ADDR   (BT_EM_ADDR_BASE + 0x02)
#define EM_BT_CLKOFF0_ADDR   (BT_EM_ADDR_BASE + 0x04)
#define EM_BT_CLKOFF1_ADDR   (BT_EM_ADDR_BASE + 0x06)
#define EM_BT_WINCNTL_ADDR   (BT_EM_ADDR_BASE + 0x1A)
#define EM_BT_RXBIT_ADDR    (BT_EM_ADDR_BASE + 0x56)
#define EM_BT_BTADDR1_ADDR    (BT_EM_ADDR_BASE + 0xC)
#define EM_BT_LINKCNTL_ADDR    (BT_EM_ADDR_BASE + 0x8)
#define BLE_CRCINIT1_ADDR (0xd02100c2)
#define EM_BT_RXDESCCNT_ADDR    (BT_EM_ADDR_BASE + 0x5A)

#define BLE_MAXEVTIME_ADDR  (0xd02100d0)

#define EM_BT_AUDIOBUF_OFF    0xd02144fc
#define EM_BT_RXACLBUFPTR_ADDR  0xd02115f8
#define REG_EM_BT_RXDESC_SIZE 16

#define LBRT_TX_PWR_FIX     (3)
#define BT_CONTROLLER_CRASH_DUMP_ADDR_BASE  (0xc0000050)
#define BT_ERRORTYPESTAT_ADDR   (0xd0220060)
#define MAX_NB_ACTIVE_ACL                   (3)

#elif defined(__FPGA_BT_1500__)
#if defined(CHIP_BEST1501SIMU) || defined(CHIP_BEST1600SIMU)
#ifdef __FPGA_1501P__
#define BT_EM_ADDR_BASE (0xD0216F34)
#else
#define BT_EM_ADDR_BASE (0xD0216800)
#endif//fpga_1501p
#else
#define BT_EM_ADDR_BASE (0xD0215000)
#endif
#define BT_EM_SIZE (104)
#define BLE_EM_CS_SIZE      (112)
#define EM_BLE_CS_OFFSET    (0x178)
#define EM_BT_PWRCNTL_ADDR (BT_EM_ADDR_BASE + 0x14)
#define EM_BT_BT_EXT1_ADDR (BT_EM_ADDR_BASE + 0x60)
//#define EM_BT_BITOFF_ADDR  //1501 don't have bitoff reg
#define EM_BT_CLKOFF0_ADDR   (BT_EM_ADDR_BASE + 0x02)
#define EM_BT_CLKOFF1_ADDR   (BT_EM_ADDR_BASE + 0x04)
#define EM_BT_WINCNTL_ADDR   (BT_EM_ADDR_BASE + 0x18)
#define EM_BT_RXCLKN0_ADDR   (BT_EM_ADDR_BASE + 0x52)
#define EM_BT_RXCLKN1_ADDR   (BT_EM_ADDR_BASE + 0x54)
#define EM_BT_RXBIT_ADDR    (BT_EM_ADDR_BASE + 0x56)
#define EM_BT_BTADDR1_ADDR    (BT_EM_ADDR_BASE + 0x8)
#define EM_BT_LINKCNTL_ADDR    (BT_EM_ADDR_BASE + 0x6)
#define EM_BT_RXDESCCNT_ADDR    (BT_EM_ADDR_BASE + 0x5A)
#define BLE_MAXEVTIME_ADDR   (0xD0210030 + EM_BLE_CS_OFFSET)
#define BLE_CRCINIT1_ADDR    (0xD0210014 + EM_BLE_CS_OFFSET)

#define EM_BT_AUDIOBUF_OFF    0xd0218a70
#define EM_BT_RXACLBUFPTR_ADDR  0xD0215482
#define REG_EM_BT_RXDESC_SIZE 20

#define LBRT_TX_PWR_FIX     (3)
#define BT_CONTROLLER_CRASH_DUMP_ADDR_BASE  (0xc0004050)
#define BT_ERRORTYPESTAT_ADDR   (0xd0220460)
#define DEFAULT_XTAL_FCAP                       0x1300
#define MAX_NB_ACTIVE_ACL                   (4)
#else
#define BT_EM_ADDR_BASE (0xd0210190)
#define BT_EM_SIZE (96)
#define BT_CONTROLLER_CRASH_DUMP_ADDR_BASE  (0xc00064cc)
#endif
#define HCI_HANDLE_MIN         (0x80)
#define HCI_HANDLE_MAX         (HCI_HANDLE_MIN+ MAX_NB_ACTIVE_ACL - 1)

#ifdef __cplusplus
extern "C" {
#endif


#ifdef __cplusplus
}
#endif

#endif
