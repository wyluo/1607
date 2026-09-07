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
#ifndef __REG_SPIIP_V2_H__
#define __REG_SPIIP_V2_H__

#include "plat_types.h"

struct SPI_T {
    __O  uint32_t SPI_STOP;            // 0x000
    __O  uint32_t SPI_TXFLUSH;         // 0x004
    __O  uint32_t SPI_RXFLUSH;         // 0x008
    __IO uint32_t SPI_TXREQCTRL;       // 0x00C
    __IO uint32_t SPI_RXREQCTRL;       // 0x010
    __IO uint32_t SPI_SPIMODE;         // 0x014
    __IO uint32_t SPI_SPICTRL;         // 0x018
    __IO uint32_t SPI_DATABITS;        // 0x01C
    __IO uint32_t SPI_CLKFRQDIV;       // 0x020
    __IO uint32_t SPI_DATALEN;         // 0x020
    __IO uint32_t SPI_TXDUMMYREG;      // 0x028
    __IO uint32_t SPI_TIMEOUTTHLD;     // 0x02C
    __IO uint32_t SPI_DBGMONMUX;       // 0x030
    __O  uint32_t SPI_INTRMASK;        // 0x034
    __O  uint32_t SPI_SPISTART;        // 0x038
    __O  uint32_t SPI_INTRCLR;         // 0x03C
    __I  uint32_t SPI_RAWINTR;         // 0x040
    __I  uint32_t SPI_MASKEDINTR;      // 0x044
    __IO uint32_t SPI_SPICLKOPEN;      // 0x048
    __IO uint32_t SPI_DMAHSASYNC;      // 0x04C
    __I  uint32_t SPI_SRTXFIFONUM;     // 0x050
    __I  uint32_t SPI_SRRXFIFONUM;     // 0x054
    __I  uint32_t SPI_SRBUSY;          // 0x058
    uint32_t reserved_05c[0x9];        // 0x05C
    __IO uint32_t SPI_DATA;            // 0x080
};

struct SAVED_SPI_REGS_T {
    uint32_t SPI_TXREQCTRL;
    uint32_t SPI_RXREQCTRL;
    uint32_t SPI_SPIMODE;
    uint32_t SPI_SPICTRL;
    uint32_t SPI_DATABITS;
    uint32_t SPI_CLKFRQDIV;
    uint32_t SPI_DATALEN;
    uint32_t SPI_TXDUMMYREG;
};

#define MAX_SCR                             (0xFF)
#define MIN_SCR                             (0)
#define MAX_DATA_BITS                       (32)
#define MIN_DATA_BITS                       (4)
#define MAX_CPSDVSR                         (0xFE)
#define MIN_CPSDVSR                         (2)

// 0x000    SPI_STOP
#define SPI_STOP_SPI_STOP                   (1 << 0)

// 0x004    SPI_TXFLUSH
#define SPI_TXFLUSH_SPI_TXFIFOFLUSH         (1 << 0)

// 0x008    SPI_RXFLUSH
#define SPI_RXFLUSH_SPI_RXFIFOFLUSH         (1 << 0)

// 0x00C    SPI_TXREQCTRL
#define SPI_TXREQCTRL_TXREQTHLD_SHIFT       (1)
#define SPI_TXREQCTRL_TXREQTHLD_MASK        (0x1F << SPI_TXREQCTRL_TXREQTHLD_SHIFT)
#define SPI_TXREQCTRL_TXREQTHLD(n)          (((n) & 0x1F) << SPI_TXREQCTRL_TXREQTHLD_SHIFT)
#define SPI_TXREQCTRL_TXDMAENB              (1 << 0)

// 0x010    SPI_RXREQCTRL
#define SPI_RXREQCTRL_RXREQTHLD_SHIFT       (1)
#define SPI_RXREQCTRL_RXREQTHLD_MASK        (0x1F << SPI_RXREQCTRL_RXREQTHLD_SHIFT)
#define SPI_RXREQCTRL_RXREQTHLD(n)          (((n) & 0x1F) << SPI_RXREQCTRL_RXREQTHLD_SHIFT)
#define SPI_RXREQCTRL_RXDMAENB              (1 << 0)

// 0x014    SPI_SPIMODE
#define SPI_SPIMODE_SLVTMOWAITTRANS         (21)
#define SPI_SPIMODE_FIFOSTARTNUM_SHIFT      (16)
#define SPI_SPIMODE_FIFOSTARTNUM_MASK       (0x1F << SPI_SPIMODE_FIFOSTARTNUM_SHIFT)
#define SPI_SPIMODE_FIFOSTARTNUM(n)         (((n) & 0x1F) << SPI_SPIMODE_FIFOSTARTNUM_SHIFT)
#define SPI_SPIMODE_SLVTMOBYPASS            (1 << 15)
#define SPI_SPIMODE_DC                      (1 << 14)
#define SPI_SPIMODE_RXBYTEENDIAN            (1 << 13)
#define SPI_SPIMODE_TXBYTEENDIAN            (1 << 12)
#define SPI_SPIMODE_TXDUMMYENB              (1 << 11)
#define SPI_SPIMODE_TESTMODE                (1 << 10)
#define SPI_SPIMODE_LSBFIRST                (1 << 9)
#define SPI_SPIMODE_MULTMSTSTOP             (1 << 8)
#define SPI_SPIMODE_MSTCSMUX_SHIFT          (4)
#define SPI_SPIMODE_MSTCSMUX_MASK           (0xF << SPI_SPIMODE_MSTCSMUX_SHIFT)
#define SPI_SPIMODE_MSTCSMUX(n)             (((n) & 0xF) << SPI_SPIMODE_MSTCSMUX_SHIFT)
#define SPI_SPIMODE_TRANSMODE_SHIFT         (2)
#define SPI_SPIMODE_TRANSMODE_MASK          (0x3 << SPI_SPIMODE_TRANSMODE_SHIFT)
#define SPI_SPIMODE_TRANSMODE(n)            (((n) & 0x3) << SPI_SPIMODE_TRANSMODE_SHIFT)
#define SPI_SPIMODE_RXENB                   (1 << 3)
#define SPI_SPIMODE_TXENB                   (1 << 2)
#define SPI_SPIMODE_SLVOUTENB               (1 << 1)
#define SPI_SPIMODE_MSTORSLV                (1 << 0)

// 0x018    SPI_SPICTRL
#define SPI_SPICTRL_OVERFLOWBYPASS          (1 << 10)
#define SPI_SPICTRL_DATALENBYPASS           (1 << 9)
#define SPI_SPICTRL_CLKMASK                 (1 << 8)
#define SPI_SPICTRL_CSTOGGLE                (1 << 7)
#define SPI_SPICTRL_RXSAMPEDGE              (1 << 6)
#define SPI_SPICTRL_RXDLYNUM_SHIFT          (2)
#define SPI_SPICTRL_RXDLYNUM_MASK           (0xF << SPI_SPICTRL_RXDLYNUM_SHIFT)
#define SPI_SPICTRL_RXDLYNUM(n)             (((n) & 0xF) << SPI_SPICTRL_RXDLYNUM_SHIFT)
#define SPI_SPICTRL_SPICPHA                 (1 << 1)
#define SPI_SPICTRL_SPICPOL                 (1 << 0)

// 0x01C    SPI_DATABITS
#define SPI_DATABITS_DATABITS_SHIFT         (0)
#define SPI_DATABITS_DATABITS_MASK          (0x1F << SPI_DATABITS_DATABITS_SHIFT)
#define SPI_DATABITS_DATABITS(n)            (((n) & 0x1F) << SPI_DATABITS_DATABITS_SHIFT)

// 0x020    SPI_CLKFRQDIV
#define SPI_CLKFRQDIV_CLKFRQDIV_SHIFT       (0)
#define SPI_CLKFRQDIV_CLKFRQDIV_MASK        (0x7FFF << SPI_CLKFRQDIV_CLKFRQDIV_SHIFT)
#define SPI_CLKFRQDIV_CLKFRQDIV(n)          (((n) & 0x7FFF) << SPI_CLKFRQDIV_CLKFRQDIV_SHIFT)

// 0x024    SPI_DATALEN
#define SPI_DATALEN_DATALEN_SHIFT           (0)
#define SPI_DATALEN_DATALEN_MASK            (0xFFFF << SPI_DATALEN_DATALEN_SHIFT )
#define SPI_DATALEN_DATALEN(n)              (((n) & 0xFFFF) << SPI_DATALEN_DATALEN_SHIFT)

// 0x028    SPI_TXDUMMYREG
#define SPI_TXDUMMYREG_SHIFT                (0)
#define SPI_TXDUMMYREG_MASK                 (0xFFFFFFFF << SPI_TXDUMMYREG_TXDUMMYREG_SHIFT )
#define SPI_TXDUMMYREG(n)                   (((n) & 0xFFFFFFFF) << SPI_TXDUMMYREG_TXDUMMYREG_SHIFT)

// 0x02C    SPI_TIMEOUTTHLD
#define SPI_TIMEOUTTHLD_TIMEOUTTHLD_SHIFT   (0)
#define SPI_TIMEOUTTHLD_TIMEOUTTHLD_MASK    (0xFFFF << SPI_TIMEOUTTHLD_TIMEOUTTHLD_SHIFT)
#define SPI_TIMEOUTTHLD_TIMEOUTTHLD(n)      (((n) & 0xFFFF) << SPI_TIMEOUTTHLD_TIMEOUTTHLD_SHIFT)

// 0x030    SPI_DBGMONMUX
#define SPI_DBGMONMUX_DBGMONMUX_SHIFT       (0)
#define SPI_DBGMONMUX_DBGMONMUX_MASK        (0xF << SPI_DBGMONMUX_DBGMONMUX_SHIFT)
#define SPI_DBGMONMUX_DBGMONMUX(n)          (((n) & 0xF) << SPI_DBGMONMUX_DBGMONMUX_SHIFT)

// 0x038    SPI_SPISTART
#define SPI_SPISTART_SPISTART               (1 << 0)

// 0x03C    SPI_INTRCLR
#define SPI_INTRCLR_ICRXUNDERFLOW           (1 << 7)
#define SPI_INTRCLR_ICTXOVERFLOW            (1 << 6)
#define SPI_INTRCLR_ICRXOVERFLOW            (1 << 5)
#define SPI_INTRCLR_ICTXUNDERFLOW           (1 << 4)
#define SPI_INTRCLR_ICSLVREADY              (1 << 3)
#define SPI_INTRCLR_ICICTIMEOUT             (1 << 2)
#define SPI_INTRCLR_ICQSPIDONE              (1 << 1)
#define SPI_INTRCLR_ICMULTMSTERR            (1 << 0)

// 0x040    SPI_RAWINTR
#define SPI_RAWINTR_RIRXRDREQ               (1 << 9)
#define SPI_RAWINTR_RITXWRREQ               (1 << 8)
#define SPI_RAWINTR_RIRXUNDERFLOW           (1 << 7)
#define SPI_RAWINTR_RITXOVERFLOW            (1 << 6)
#define SPI_RAWINTR_RIRXOVERFLOW            (1 << 5)
#define SPI_RAWINTR_RITXUNDERFLOW           (1 << 4)
#define SPI_RAWINTR_RISLVREADY              (1 << 3)
#define SPI_RAWINTR_RITIMEOUT               (1 << 2)
#define SPI_RAWINTR_RIQSPIDONE              (1 << 1)
#define SPI_RAWINTR_RIMULTMSTERR            (1 << 0)

// 0x048    SPI_SPICLKOPEN
#define SPI_SPICLKOPEN_SPICLKOPEN           (1 << 0)

// 0x04C    SPI_DMAHSASYNC
#define SPI_DMAHSASYNC_SYNC                 (1 << 0)

// 0x058    SPI_SRBUSY
#define SPI_SRBUSY_BUSY                     (1 << 1)
#define SPI_SRBUSY_SRBUSY                   (1 << 0)

#define SPI_TX_FIFO_DEPTH                   8
#define SPI_RX_FIFO_DEPTH                   8
#define SPI_MAX_SAMPLEDELAY                 15
#define SPI_DUMMYDATA                       0xA5A5A5A5
#define MAX_SCR                             (0xFF)
#define MIN_SCR                             (0)
#define MAX_DATA_BITS                       (32)
#define MIN_DATA_BITS                       (4)

//FOR SPI INIT CTRL Compatibility
#define SPI_SSPCR0_DSS_MASK                 (0x1F << 27)
#define SPI_SSPCR0_DSS_SHIFT                27
#define SPI_SSPCR0_DSS(n)                   (((n) & 0x1F) << 27)
#define SPI_SSPCR0_SCR_SHIFT                SPI_CLKFRQDIV_CLKFRQDIV_SHIFT
#define SPI_SSPCR0_SCR_MASK                 SPI_CLKFRQDIV_CLKFRQDIV_MASK
#define SPI_SSPCR0_SCR(n)                   SPI_CLKFRQDIV_CLKFRQDIV(n)
#define SPI_SSPCR0_SPH                      SPI_SPICTRL_SPICPHA
#define SPI_SSPCR0_SPO                      SPI_SPICTRL_SPICPOL
#define SPI_SSPCR1_TX_BIG_ENDIAN            SPI_SPIMODE_TXBYTEENDIAN
#define SPI_SSPCR1_RX_BIG_ENDIAN            SPI_SPIMODE_RXBYTEENDIAN
#define SPI_SSPCR1_SLAVE_ASYNC              SPI_SPIMODE_SLVTMOBYPASS
#define SPI_SSPCR1_SOD                      SPI_SPIMODE_SLVOUTENB
#define SPI_SSPCR1_RX_SEL_EN                (1 << 0)
#define SPI_SSPRXCR_OEN_POLARITY            (1 << 0)
#define SPI_SSPRXCR_RXBITS_SHIFT            (0)
#define SPI_SSPRXCR_RXBITS_MASK             (0)
#define SPI_SSPRXCR_RXBITS(n)               (0)
#define SPI_SSPDMACR_TXDMAE                 SPI_TXREQCTRL_TXDMAENB
#define SPI_SSPDMACR_RXDMAE                 SPI_RXREQCTRL_RXDMAENB
#define SPI_SSPCR1_SLAVE_ID_SHIFT           SPI_SPIMODE_MSTCSMUX_SHIFT
#define SPI_SSPCR1_SLAVE_ID_MASK            SPI_SPIMODE_MSTCSMUX_MASK
#define SPI_SSPCR1_SLAVE_ID(n)              SPI_SPIMODE_MSTCSMUX(n)
#define SPI_SSPCR1_MS                       (1 << 10)
#define SPI_SSPCR1_SSE                      SPI_SPISTART_SPISTART
#define SPI_SSPCPSR_CPSDVSR_SHIFT           SPI_CLKFRQDIV_CLKFRQDIV_SHIFT
#define SPI_SSPCPSR_CPSDVSR_MASK            SPI_CLKFRQDIV_CLKFRQDIV_MASK
#define SPI_SSPCPSR_CPSDVSR(n)              SPI_CLKFRQDIV_CLKFRQDIV(n)
#define SPI_SSPRXCR_EN                      (0)
#define SPI_SSPRXCR_CMD_CTRL                (0)
#define SPI_SSPRXCR_EN                      (0)
#endif
