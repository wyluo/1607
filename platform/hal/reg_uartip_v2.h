/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#ifndef __REG_UARTIP_V2_H__
#define __REG_UARTIP_V2_H__

#include "plat_types.h"

// UART Registers
struct UART_T {
    union {
        __I uint32_t UARTRBR;                 // 0x000
        __O uint32_t UARTTHR;                 // 0x000
        __IO uint32_t UARTDLL;                // 0x000
    };
    union {
        __IO uint32_t UARTDLH;                // 0x004
        __IO uint32_t UARTIER;                // 0x004
    };
    union {
        __I uint32_t UARTIIR;                 // 0x008
        __O uint32_t UARTFCR;                 // 0x008
    };
    __IO uint32_t UARTLCR;                    // 0x00C
    __IO uint32_t UARTMCR;                    // 0x010
    __IO uint32_t UARTLSR;                    // 0x014
    __I  uint32_t UARTMSR;                    // 0x018
    __IO uint32_t UARTSCR;                    // 0x01C
    __IO uint32_t UARTLPDLL;                  // 0x020
    __IO uint32_t UARTLPDLH;                  // 0x024
    uint32_t RESERVED_028[2];                 // 0x028
    union {
        __I  uint32_t UARTSRBR[16];           // 0x030
        __O  uint32_t UARTSTHR[16];           // 0x030
    };
    __IO uint32_t UARTFAR;                    // 0x070
    __I  uint32_t UARTTFR;                    // 0x074
    __O  uint32_t UARTRFW;                    // 0x078
    __I  uint32_t UARTUSR;                    // 0x07C
    __I  uint32_t UARTTFL;                    // 0x080
    __I  uint32_t UARTRFL;                    // 0x084
    __O  uint32_t UARTSRR;                    // 0x088
    __IO uint32_t UARTSRTS;                   // 0x08C
    __IO uint32_t UARTSBCR;                   // 0x090
    __IO uint32_t UARTSDMA;                   // 0x094
    __IO uint32_t UARTSFE;                    // 0x098
    __IO uint32_t UARTSRT;                    // 0x09C
    __IO uint32_t UARTSTET;                   // 0x0A0
    __IO uint32_t UARTHTX;                    // 0x0A4
    __IO uint32_t UARTDMASA;                  // 0x0A8
    __IO uint32_t UARTTCR;                    // 0x0AC
    __IO uint32_t UARTDEEN;                   // 0x0B0
    __IO uint32_t UARTREEN;                   // 0x0B4
    __IO uint32_t UARTDET;                    // 0x0B8
    __IO uint32_t UARTTAT;                    // 0x0BC
    __IO uint32_t UARTDLF;                    // 0x0C0
    __IO uint32_t UARTRAR;                    // 0x0C4
    __IO uint32_t UARTTAR;                    // 0x0C8
    __IO uint32_t UARTLCR_EXT;                // 0x0CC
    __IO uint32_t UARTBITTIME;                // 0x0D0
#if (CHIP_UART_VER <= 2)
    uint32_t RESERVED_0D0[8];                 // 0x0D4
#else
    __IO uint32_t UARTOPEN;                   // 0X0D4
    __IO uint32_t UARTRX_TIMEOUT;             // 0X0D8
    __IO uint32_t UARTRX_SAMPLE;              // 0X0DC
    uint32_t RESERVED_0E0[5];                 // 0x0E0
#endif
    __I  uint32_t UARTCPR;                    // 0x0F4
    __I  uint32_t UARTUCV;                    // 0x0F8
    __I  uint32_t UARTCTR;                    // 0x0FC
};

struct SAVED_UART_REGS_T {
    uint32_t UARTMCR;
    uint32_t UARTLCR;
    uint32_t UARTIER;
    uint32_t UARTDLL;
    uint32_t UARTDLH;
    uint32_t UARTDLF;
    uint32_t UARTSRT;
    uint32_t UARTSTET;
    uint32_t UARTSDMAM;
    uint32_t UARTSFE;
    uint32_t UARTBITTIME;
#if (CHIP_UART_VER >= 3)
    uint32_t UARTOPEN;
    uint32_t UARTRX_TIMEOUT;
    uint32_t UARTRX_SAMPLE;
#endif
};

#if (CHIP_UART_VER >= 3)
// UARTOPEN Register Bits
#define UARTOPEN_DMARX_LAST_CLR      (1 << 5) // Backdoor to clear rx_dma_last
#define UARTOPEN_DMATX_EN            (1 << 4)
#define UARTOPEN_DMARX_EN            (1 << 3)
#define UARTOPEN_TX_EN               (1 << 2)
#define UARTOPEN_RX_EN               (1 << 1)
#define UARTOPEN_EN                  (1 << 0)
#endif

// UARTLCR Line Control Register Bits (_H just for compatibility with uart_v1)
#define UARTLCR_H_DLAB               (1 << 7) // Enable Divisor Latch Register
#define UARTLCR_H_BREAK              (1 << 6)
#define UARTLCR_H_SPS                (1 << 5) // Logic 0[(PEN、EPS、SPS)=1] Logic 1[(PEN、SPS)=1, EPS=0]
#define UARTLCR_H_EPS                (1 << 4) // Even Parity Select
#define UARTLCR_H_PEN                (1 << 3) // Parity Enable
#define UARTLCR_H_STOP_BITS_NOT_1    (1 << 2) // 1.5bits when DLS(LCR[1:0]) is 0, else 2bits
#define UARTLCR_H_WLEN_8             (3 << 0)
#define UARTLCR_H_WLEN_7             (2 << 0)
#define UARTLCR_H_WLEN_6             (1 << 0)
#define UARTLCR_H_WLEN_5             (0 << 0)

// UARTMCR Modem Control Register Bits
#define UARTMCR_SIRE                 (1 << 6)
#define UARTMCR_AFCE                 (1 << 5) // Auto FLow Control Enable
#define UARTMCR_LOOPBACK             (1 << 4)
#define UARTMCR_OUT2                 (1 << 3)
#define UARTMCR_OUT1                 (1 << 2)
#define UARTMCR_RTS                  (1 << 1)
#define UARTMCR_DTS                  (1 << 0)

// UARTFCR FIFO Control Register Bits
#if (CHIP_UART_VER <= 2)
#define UARTFCR_RXFIFO_LEVEL(n)      (((n) & 3) << 6)
#define UARTFCR_RXFIFO_LEVEL_MASK    (3 << 6)
#define UARTFCR_RXFIFO_LEVEL_SHIFT   (6)
#define UARTFCR_TXFIFO_LEVEL(n)      (((n) & 3) << 4)
#define UARTFCR_TXFIFO_LEVEL_MASK    (3 << 4)
#else
#define UARTFCR_RXFIFO_LEVEL(n)      (((n) & 7) << 7)
#define UARTFCR_RXFIFO_LEVEL_MASK    (7 << 7)
#define UARTFCR_RXFIFO_LEVEL_SHIFT   (7)
#define UARTFCR_TXFIFO_LEVEL(n)      (((n) & 7) << 4)
#define UARTFCR_TXFIFO_LEVEL_MASK    (7 << 4)
#endif
#define UARTFCR_TXFIFO_LEVEL_SHIFT   (4)
#define UARTFCR_DMAM                 (1 << 3)
#define UARTFCR_XFIFOR               (1 << 2) // Transmit FIFO Reset
#define UARTFCR_RFIFOR               (1 << 1) // Receiver FIFO Reset
#define UARTFCR_FIFOE                (1 << 0) // FIFO Enable

#define UARTSRR_XFR                  (1 << 2) // Shadow Transmit FIFO Reset
#define UARTSRR_RFR                  (1 << 1) // Shadow Receiver FIFO Reset
#define UARTSRR_UR                   (1 << 0) // Shadow UART Reset

#define UARTSFE_FIFOE                (1 << 0) // Shadow FIFO Enable

#define UARTSDMA_DMA_MODE            (1 << 0)
#define UARTSFE_FIFO_EN              (1 << 0)

// UARTSRT RXFIFO LEVEL
#define UART_RX_FIFO_LEVEL_1_16      0
#define UART_RX_FIFO_LEVEL_1_4       1
#define UART_RX_FIFO_LEVEL_1_2       2
#if (CHIP_UART_VER <= 2)
#define UART_RX_FIFO_LEVEL_7_8       3
#else
#define UART_RX_FIFO_LEVEL_3_4       3
#define UART_RX_FIFO_LEVEL_7_8       4
#endif
// UARTSTET TXFIFO LEVEL
#define UART_TX_FIFO_LEVEL_0_16      0
#define UART_TX_FIFO_LEVEL_1_8       1
#define UART_TX_FIFO_LEVEL_1_4       2
#define UART_TX_FIFO_LEVEL_1_2       3
#if (CHIP_UART_VER >= 3)
#define UART_TX_FIFO_LEVEL_3_4       4
#endif

#if (CHIP_UART_VER <= 2)
#define RX_LEVEL_MASK                3
#define TX_LEVEL_MASK                3
#else
#define RX_LEVEL_MASK                7
#define TX_LEVEL_MASK                7
#endif
// UARTSRT RXFIFO LEVEL FIELD
#define UARTSRT_RXFIFO_LEVEL_SHIFT   (0)
#define UARTSRT_RXFIFO_LEVEL_MASK    (RX_LEVEL_MASK << UARTSRT_RXFIFO_LEVEL_SHIFT)
#define UARTSRT_RXFIFO_LEVEL(n)      BITFIELD_VAL(UARTSRT_RXFIFO_LEVEL, n)
// UARTSTET TXFIFO LEVEL FIELD
#define UARTSTET_TXFIFO_LEVEL_SHIFT  (0)
#define UARTSTET_TXFIFO_LEVEL_MASK   (TX_LEVEL_MASK << UARTSTET_TXFIFO_LEVEL_SHIFT)
#define UARTSTET_TXFIFO_LEVEL(n)     BITFIELD_VAL(UARTSTET_TXFIFO_LEVEL, n)

// UARTFAR FIFO Access Bits
#define UARTFAR_FIFO_ACCESS          (1 << 0)

// UARTIIR Interrupt Identity Register Bits
#define UARTIIR_IID_MASK             (0xF << UARTIIR_IID_SHIFT)
#define UARTIIR_IID_SHIFT            (0)
#define UARTIIR_FIFOSE_MASK          (0x3 << UARTIIR_FIFOSE_SHIFT)
#define UARTIIR_FIFOSE_SHIFT         (6)
// UARTIIR Interrupt Identity
#define UARTIIR_IID_RT               1
#define UARTIIR_IID_TX               1
#define UARTIIR_IID_RX               1

// UARTUSR Status Reg Bits
#define UARTUSR_RFF                  (1 << 4)  // Receive  FIFO Full
#define UARTUSR_RFNE                 (1 << 3)  // Receive  FIFO Not Empty
#define UARTUSR_TFE                  (1 << 2)  // Transmit FIFO Empty
#define UARTUSR_TFNF                 (1 << 1)  // Transmit FIFO Not Full
#define UARTUSR_BUSY                 (1 << 0)  // UART Busy

// UARTLSR Line Status Reg Bits
#define UARTLSR_ADDR                 (1 << 8)
#define UARTLSR_RFE                  (1 << 7)
#define UARTLSR_TEMT                 (1 << 6)
#define UARTLSR_THRE                 (1 << 5)
#define UARTLSR_BE                   (1 << 4)
#define UARTLSR_FE                   (1 << 3)
#define UARTLSR_PE                   (1 << 2)
#define UARTLSR_OE                   (1 << 1)
#define UARTLSR_DR                   (1 << 0)

// UARTMSR Modem Status Reg Bits
#define UARTMSR_DCD                  (1 << 7)
#define UARTMSR_RI                   (1 << 6)
#define UARTMSR_DSR                  (1 << 5)
#define UARTMSR_CTS                  (1 << 4)
#define UARTMSR_DDCD                 (1 << 3)
#define UARTMSR_TERI                 (1 << 2)
#define UARTMSR_DDSR                 (1 << 1)
#define UARTMSR_DCTS                 (1 << 0)

// UARTIER Interrupt Enable Register
#define UARTIER_PTIME                (1 << 7)
#define UARTIER_ERBTO                (1 << 4)
#define UARTIER_EDSSI                (1 << 3)
#define UARTIER_ELSI                 (1 << 2)
#define UARTIER_ETBEI                (1 << 1)
#define UARTIER_ERBFI                (1 << 0)

// UARTBITTIME Rx/Tx Bit_Time_Sel
#define UARTBITTIME_TX_16            (1 << 0)
#define UARTBITTIME_RX_16            (1 << 1)
#define UARTBITTIME_FLOW_CTRL        (1 << 2)

// UART Reg Mask Define
#define UARTRBR_LSB_MASK             0xFF
#define UARTDLL_LSB_MASK             0xFF
#define UARTDLH_LSB_MASK             0xFF
#define UARTDLF_SIZE                 4
#endif
