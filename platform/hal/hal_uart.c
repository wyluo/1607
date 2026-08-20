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
#include "plat_addr_map.h"

#ifdef UART0_BASE

#if (CHIP_UART_VER <= 1)
#include "hal_uartip_v1.h"
#else
#include "hal_uartip_v2.h"
#endif
#include "hal_uart.h"
#include "cmsis_nvic.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "string.h"

#if (defined(AUDMA_BASE) || defined(DMA0_BASE) || defined(XDMA0_BASE)) && !defined(NO_UART_DMA)
#define UART_DMA_ENABLE
#endif

#if (CHIP_UART_VER != 2)
#define UART_FLUSH_DELAY_DEFAULT        2
#endif

#if (CHIP_UART_VER <= 1)
#define HAL_UART_DMA_TRANSFER_STEP      0xFFF
#else
#define HAL_UART_DMA_TRANSFER_STEP      0x3FFFFF
#endif

enum UART_RX_DMA_MODE_T {
    UART_RX_DMA_MODE_NORMAL,
    UART_RX_DMA_MODE_PINGPANG,
    UART_RX_DMA_MODE_STREAM,
    UART_RX_DMA_MODE_BUF_LIST,
};

struct HAL_UART_HW_DESC_T {
    struct UART_T *base;
    IRQn_Type irq;
    enum HAL_CMU_MOD_ID_T mod;
    enum HAL_CMU_MOD_ID_T apb;
#ifdef UART_DMA_ENABLE
    enum HAL_DMA_PERIPH_T rx_periph;
    enum HAL_DMA_PERIPH_T tx_periph;
#endif
};

static const struct HAL_UART_HW_DESC_T uart[HAL_UART_ID_QTY] = {
    {
        .base = (struct UART_T *)UART0_BASE,
        .irq = UART0_IRQn,
        .mod = HAL_CMU_MOD_O_UART0,
        .apb = HAL_CMU_MOD_P_UART0,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_GPDMA_UART0_RX,
        .tx_periph = HAL_GPDMA_UART0_TX,
#endif
    },
#ifdef UART1_BASE
    {
        .base = (struct UART_T *)UART1_BASE,
        .irq = UART1_IRQn,
        .mod = HAL_CMU_MOD_O_UART1,
        .apb = HAL_CMU_MOD_P_UART1,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_GPDMA_UART1_RX,
        .tx_periph = HAL_GPDMA_UART1_TX,
#endif
    },
#endif
#ifdef UART2_BASE
    {
        .base = (struct UART_T *)UART2_BASE,
        .irq = UART2_IRQn,
        .mod = HAL_CMU_MOD_O_UART2,
        .apb = HAL_CMU_MOD_P_UART2,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_GPDMA_UART2_RX,
        .tx_periph = HAL_GPDMA_UART2_TX,
#endif
    },
#endif
#ifdef UART3_BASE
    {
        .base = (struct UART_T *)UART3_BASE,
        .irq = UART3_IRQn,
        .mod = HAL_CMU_MOD_O_UART3,
        .apb = HAL_CMU_MOD_P_UART3,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_GPDMA_UART3_RX,
        .tx_periph = HAL_GPDMA_UART3_TX,
#endif
    },
#endif
#ifdef UART4_BASE
    {
        .base = (struct UART_T *)UART4_BASE,
        .irq = UART4_IRQn,
        .mod = HAL_CMU_MOD_O_UART4,
        .apb = HAL_CMU_MOD_P_UART4,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_GPDMA_UART4_RX,
        .tx_periph = HAL_GPDMA_UART4_TX,
#endif
    },
#endif
#ifdef UART5_BASE
    {
        .base = (struct UART_T *)UART5_BASE,
        .irq = UART5_IRQn,
        .mod = HAL_CMU_MOD_O_UART5,
        .apb = HAL_CMU_MOD_P_UART5,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_GPDMA_UART5_RX,
        .tx_periph = HAL_GPDMA_UART5_TX,
#endif
    },
#endif
#ifdef BT_UART
    {
        .base = (struct UART_T *)BT_UART_BASE,
        .irq = INVALID_IRQn,
        .mod = HAL_CMU_MOD_QTY,
        .apb = HAL_CMU_MOD_QTY,
#ifdef UART_DMA_ENABLE
        .rx_periph = HAL_DMA_PERIPH_NULL,
        .tx_periph = HAL_DMA_PERIPH_NULL,
#endif
    },
#endif
};

static HAL_UART_IRQ_HANDLER_T irq_handler[HAL_UART_ID_QTY] = { NULL };

#ifdef UART_DMA_ENABLE
static HAL_UART_IRQ_RXDMA_HANDLER_T rxdma_handler[HAL_UART_ID_QTY] = { NULL };
static HAL_UART_IRQ_TXDMA_HANDLER_T txdma_handler[HAL_UART_ID_QTY] = { NULL };

static uint8_t recv_dma_chan[HAL_UART_ID_QTY];
static uint8_t send_dma_chan[HAL_UART_ID_QTY];

static uint32_t recv_dma_size[HAL_UART_ID_QTY];
static uint32_t send_dma_size[HAL_UART_ID_QTY];

static union HAL_UART_IRQ_T recv_mask[HAL_UART_ID_QTY];

static enum UART_RX_DMA_MODE_T recv_dma_mode[HAL_UART_ID_QTY];

static bool init_done = false;
#endif

#ifdef CORE_SLEEP_POWER_DOWN
static bool uart_opened[HAL_UART_ID_QTY];
static struct SAVED_UART_REGS_T saved_uart_regs[HAL_UART_ID_QTY];
#endif

static const char * const err_invalid_id = "Invalid UART ID: %d";
#ifdef UART_DMA_ENABLE
static const char * const err_recv_dma_api = "%s: Set RT irq in hal_uart_dma_recv_mask... to avoid data lost";
#endif

static const struct HAL_UART_CFG_T default_cfg = {
    .parity = HAL_UART_PARITY_NONE,
    .stop = HAL_UART_STOP_BITS_1,
    .data = HAL_UART_DATA_BITS_8,
    .flow = HAL_UART_FLOW_CONTROL_NONE,
    .tx_level = HAL_UART_FIFO_LEVEL_1_2,
    .rx_level = HAL_UART_FIFO_LEVEL_1_4,
    .clk_div = HAL_UART_CLK_DIV_DEFAULT,
    .baud = 921600,
    .dma_rx = false,
    .dma_tx = false,
    .dma_rx_stop_on_err = false,
};

static void hal_uart_irq_handler(void)
{
    enum HAL_UART_ID_T id;
    union HAL_UART_IRQ_T state;

    for (id = HAL_UART_ID_0; id < HAL_UART_ID_QTY; id++) {
        if (NVIC_GetActive(uart[id].irq)) {
#if (CHIP_UART_VER <= 1)
            state.reg = hal_uartip_r_masked_irq_reg(uart[id].base);
            if (state.reg) {
                hal_uartip_w_irq_clear_reg(uart[id].base, state.reg);
            }
#else
            state = hal_uart_get_raw_irq(id);
            hal_uartip_r_usr_reg(uart[id].base);
#endif

            if (state.reg) {
                if (irq_handler[id] != NULL) {
                    irq_handler[id](id, state);
                }
            }
        }
    }
}

static void set_baud_rate(enum HAL_UART_ID_T id, uint32_t rate, enum HAL_UART_CLK_DIV_T user_div)
{
    uint32_t mod_clk;
    uint32_t ibrd, fbrd;
    uint32_t div;
    uint32_t clk_div = 16;

    if (0) {
    } else if (user_div == HAL_UART_CLK_DIV_16) {
        clk_div = 16;
    } else if (user_div == HAL_UART_CLK_DIV_8) {
        clk_div = 8;
#if (CHIP_UART_VER <= 1)
    } else if (user_div == HAL_UART_CLK_DIV_4) {
        // Clock divider 4 might not work stably
        clk_div = 4;
#endif
    } else if (user_div == HAL_UART_CLK_DIV_LAST) {
        clk_div = hal_uartip_r_clk_div(uart[id].base);
        ASSERT(((clk_div == 4) || (clk_div == 8) || (clk_div == 16)), "Invalid last clk div: %d", clk_div);
    } else {
        ASSERT(false, "Invalid user_div: %d", user_div);
    }

    mod_clk = 0;
#ifdef PERIPH_PLL_FREQ
    if (PERIPH_PLL_FREQ / 2 > 2 * hal_cmu_get_crystal_freq()) {
        // Init to OSC_X2
        mod_clk = 2 * hal_cmu_get_crystal_freq() / clk_div;
        if (rate > mod_clk) {
            mod_clk = PERIPH_PLL_FREQ / 2 / clk_div;

            if (id == HAL_UART_ID_0) {
                hal_cmu_uart0_set_div(2);
#ifdef UART1_BASE
            } else if (id == HAL_UART_ID_1) {
                hal_cmu_uart1_set_div(2);
#endif
#ifdef UART2_BASE
            } else if (id == HAL_UART_ID_2) {
                hal_cmu_uart2_set_div(2);
#endif
#ifdef UART3_BASE
            } else if (id == HAL_UART_ID_3) {
                hal_cmu_uart3_set_div(2);
#endif
#ifdef UART4_BASE
            } else if (id == HAL_UART_ID_4) {
                hal_cmu_uart4_set_div(2);
#endif
#ifdef UART5_BASE
            } else if (id == HAL_UART_ID_5) {
                hal_cmu_uart5_set_div(2);
#endif
            }
        } else {
            mod_clk = 0;
        }
    }
#endif
    if (mod_clk == 0) {
        enum HAL_CMU_PERIPH_FREQ_T periph_freq;

        // Init to OSC
        mod_clk = hal_cmu_get_crystal_freq() / clk_div;
        if (rate > mod_clk) {
            mod_clk *= 2;
            periph_freq = HAL_CMU_PERIPH_FREQ_52M;
        } else {
            periph_freq = HAL_CMU_PERIPH_FREQ_26M;
        }

        if (id == HAL_UART_ID_0) {
            hal_cmu_uart0_set_freq(periph_freq);
#ifdef UART1_BASE
        } else if (id == HAL_UART_ID_1) {
            hal_cmu_uart1_set_freq(periph_freq);
#endif
#ifdef UART2_BASE
        } else if (id == HAL_UART_ID_2) {
            hal_cmu_uart2_set_freq(periph_freq);
#endif
#ifdef UART3_BASE
        } else if (id == HAL_UART_ID_3) {
            hal_cmu_uart3_set_freq(periph_freq);
#endif
#ifdef UART4_BASE
        } else if (id == HAL_UART_ID_4) {
            hal_cmu_uart4_set_freq(periph_freq);
#endif
#ifdef UART5_BASE
        } else if (id == HAL_UART_ID_5) {
            hal_cmu_uart5_set_freq(periph_freq);
#endif
        }
    }

#if (CHIP_UART_VER <= 1)
    div = (mod_clk * 64 + rate / 2) / rate;
    ibrd = div / 64;
    fbrd = div % 64;
#else
    div = mod_clk * (1 << UARTDLF_SIZE) / rate;
    ibrd = div / (1 << UARTDLF_SIZE);
    fbrd = div % (1 << UARTDLF_SIZE);
#endif

    if (ibrd == 0 || ibrd >= 65535) {
        ASSERT(false, "Invalid baud param: %d, div %d, ibrd %d", rate, div, ibrd);
    }

    hal_uartip_w_clk_div(uart[id].base, clk_div, ibrd);
    hal_uartip_w_baudrate_cfg(uart[id].base, ibrd, fbrd);

    return;
}

static uint32_t hal_uart_tx_level_enum_to_val(enum HAL_UART_FIFO_LEVEL_T level)
{
    uint32_t tx_level;
#if (CHIP_UART_VER == 2)
    switch (level) {
        case HAL_UART_FIFO_LEVEL_1_8:
            tx_level = UART_TX_FIFO_LEVEL_1_8;
            break;
        case HAL_UART_FIFO_LEVEL_1_4:
            tx_level = UART_TX_FIFO_LEVEL_1_4;
            break;
        case HAL_UART_FIFO_LEVEL_1_2:
            tx_level = UART_TX_FIFO_LEVEL_1_2;
            break;
        default:
            ASSERT(false, "Invalid tx_level, only support HAL_UART_FIFO_LEVEL_1_8 || HAL_UART_FIFO_LEVEL_1_4 || HAL_UART_FIFO_LEVEL_1_2");
            break;
    }
#else
    tx_level = level;
#endif
    return tx_level;
}

static uint32_t hal_uart_rx_level_enum_to_val(enum HAL_UART_FIFO_LEVEL_T level)
{
    uint32_t rx_level;
#if (CHIP_UART_VER == 2)
    switch (level) {
        case HAL_UART_FIFO_LEVEL_1_4:
        case HAL_UART_FIFO_LEVEL_1_2:
            rx_level = level;
            break;
        case HAL_UART_FIFO_LEVEL_7_8:
            rx_level = UART_RX_FIFO_LEVEL_7_8;
            break;
        default:
            ASSERT(false, "Invalid rx_level, only support HAL_UART_FIFO_LEVEL_1_4 || HAL_UART_FIFO_LEVEL_1_2 || HAL_UART_FIFO_LEVEL_7_8");
            break;
    }
#else
    rx_level = level;
#endif
    return rx_level;
}

static int hal_uart_open_internal(enum HAL_UART_ID_T id, const struct HAL_UART_CFG_T *cfg, int reopen)
{
    uint32_t lcr = 0;
    uint32_t cfg_tx_level, cfg_rx_level;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

#ifdef UART_DMA_ENABLE
    if (!init_done) {
        int i;

        init_done = true;
        for (i = HAL_UART_ID_0; i < HAL_UART_ID_QTY; i++) {
            recv_dma_chan[i] = HAL_DMA_CHAN_NONE;
            send_dma_chan[i] = HAL_DMA_CHAN_NONE;
        }
    }
#endif

    if (!reopen && hal_uart_opened(id)) {
        hal_uart_close(id);
    }

    if (cfg == NULL) {
        cfg = &default_cfg;
    }

#ifdef CORE_SLEEP_POWER_DOWN
    uart_opened[id] = true;
#endif

    if (reopen) {
#if (CHIP_UART_VER <= 1)
        lcr = hal_uartip_r_fifo_en_status(uart[id].base);
#else
        lcr = hal_uartip_r_lcr_reg(uart[id].base);
#endif
    } else {
        hal_cmu_clock_enable(uart[id].mod);
        hal_cmu_clock_enable(uart[id].apb);
        hal_cmu_reset_clear(uart[id].mod);
        hal_cmu_reset_clear(uart[id].apb);

#if (CHIP_UART_VER <= 1)
        lcr = UARTLCR_H_FEN | UARTLCR_H_DMA_RT_CNT(9);
#endif
#if (CHIP_UART_VER >= 3)
        uint32_t clk_div = 16;
        uint32_t normal_single_char_len = 10;
        uint32_t char_count = 4;

        if (cfg->clk_div == HAL_UART_CLK_DIV_16) {
            clk_div = 16;
        } else if (cfg->clk_div == HAL_UART_CLK_DIV_8) {
            clk_div = 8;
        }
        hal_uartip_w_uart_rx_timeout(uart[id].base, clk_div * normal_single_char_len * char_count);
#endif

        switch (cfg->parity) {
            case HAL_UART_PARITY_NONE:
                break;
            case HAL_UART_PARITY_ODD:
                lcr |= UARTLCR_H_PEN;
                break;
            case HAL_UART_PARITY_EVEN:
                lcr |= UARTLCR_H_PEN
                    |  UARTLCR_H_EPS;
                break;
            case HAL_UART_PARITY_FORCE1:
                lcr |= UARTLCR_H_PEN
                    |  UARTLCR_H_SPS;
                break;
            case HAL_UART_PARITY_FORCE0:
                lcr |= UARTLCR_H_PEN
                    |  UARTLCR_H_EPS
                    |  UARTLCR_H_SPS;
                break;
            default:
                ASSERT(false, "Invalid parity param: %d", cfg->parity);
                break;
        }

        if (cfg->stop == HAL_UART_STOP_BITS_2) {
#if (CHIP_UART_VER <= 1)
            lcr |= UARTLCR_H_STP2;
#else
            if (cfg->data == HAL_UART_DATA_BITS_5) {
                ASSERT(false, "Invalid data bits param: %d", cfg->data);
            } else {
                lcr |= UARTLCR_H_STOP_BITS_NOT_1;
            }
#endif
        } else if (cfg->stop != HAL_UART_STOP_BITS_1) {
            ASSERT(false, "Invalid stop bits param: %d", cfg->stop);
        }

        switch (cfg->data) {
            case HAL_UART_DATA_BITS_5:
                lcr |= UARTLCR_H_WLEN_5;
                break;
            case HAL_UART_DATA_BITS_6:
                lcr |= UARTLCR_H_WLEN_6;
                break;
            case HAL_UART_DATA_BITS_7:
                lcr |= UARTLCR_H_WLEN_7;
                break;
            case HAL_UART_DATA_BITS_8:
                lcr |= UARTLCR_H_WLEN_8;
                break;
            default:
                ASSERT(false, "Invalid data bits param: %d", cfg->data);
                break;
        }
    }

#if (CHIP_UART_VER <= 1)
    uint32_t cr;
    cr = UARTCR_UARTEN | UARTCR_TXE | UARTCR_RXE;
#endif

    switch (cfg->flow) {
        case HAL_UART_FLOW_CONTROL_NONE:
            break;
#if (CHIP_UART_VER <= 1)
        case HAL_UART_FLOW_CONTROL_RTS:
            cr |= UARTCR_RTSEN;
            break;
        case HAL_UART_FLOW_CONTROL_CTS:
            cr |= UARTCR_CTSEN;
            break;
#else
        case HAL_UART_FLOW_CONTROL_RTS:
        case HAL_UART_FLOW_CONTROL_CTS:
            ASSERT(false, "Invalid flow control param: %d", cfg->flow);
            break;
#endif
        case HAL_UART_FLOW_CONTROL_RTSCTS:
#if (CHIP_UART_VER <= 1)
            cr |= UARTCR_RTSEN
               |  UARTCR_CTSEN;
#else
            hal_uartip_w_flow_ctrl_en(uart[id].base, true);
#endif
            break;
        default:
            ASSERT(false, "Invalid flow control param: %d", cfg->flow);
            break;
    }

    cfg_rx_level = hal_uart_rx_level_enum_to_val(cfg->rx_level);
    cfg_tx_level = hal_uart_tx_level_enum_to_val(cfg->tx_level);

#if (CHIP_UART_VER <= 1)
    uint32_t dmacr = 0;

    if (cfg->dma_rx) {
        lcr |= UARTLCR_H_DMA_RT_EN;
        dmacr |= UARTDMACR_RXDMAE;
    }
    if (cfg->dma_tx) {
        dmacr |= UARTDMACR_TXDMAE;
    }
    if (cfg->dma_rx_stop_on_err) {
        dmacr |= UARTDMACR_DMAONERR;
    }
#elif (CHIP_UART_VER == 2)
    if (cfg->dma_rx) {
        cfg_rx_level = 0;
    }
#endif

    // Disable UART
#if (CHIP_UART_VER != 2)
    hal_uartip_w_uart_enable(uart[id].base, false);
#endif
    // Empty FIFO
    hal_uartip_w_fifo_reset(uart[id].base);
    // Wait until UART becomes idle
    while (hal_uartip_r_busy_status(uart[id].base) != 0);
#if (CHIP_UART_VER <= 1)
    // Clear previous errors
    hal_uartip_w_err_clear(uart[id].base, 1);
    // Clear previous IRQs
    hal_uartip_w_mask_clear(uart[id].base, 0);
    hal_uartip_w_irq_clear(uart[id].base, ~0UL);
#endif
    // Configure UART
    if (!reopen) {
        set_baud_rate(id, cfg->baud, cfg->clk_div);
    }
#if (CHIP_UART_VER <= 1)
    hal_uartip_w_rxext_reg(uart[id].base, UARTRXEXT_BYPASS_HANDSHAKE | UARTRXEXT_USE_RXD_REG);
    hal_uartip_w_dmacr_reg(uart[id].base, dmacr);
    hal_uartip_w_cr_reg(uart[id].base, cr);
#else
    hal_uartip_w_fifo_enable(uart[id].base, true);
#endif
    hal_uartip_w_lcr_reg(uart[id].base, lcr);
    hal_uartip_w_fifo_level_reg(uart[id].base, cfg_tx_level, cfg_rx_level);
#if (CHIP_UART_VER >= 3)
    hal_uartip_w_uart_enable(uart[id].base, true);
    hal_uartip_w_uart_dma_enable(uart[id].base, cfg->dma_tx, cfg->dma_rx);
#endif

    if (uart[id].irq != INVALID_IRQn) {
        NVIC_SetVector(uart[id].irq, (uint32_t)hal_uart_irq_handler);
        // The priority should be the same as DMA's
        NVIC_SetPriority(uart[id].irq, IRQ_PRIORITY_NORMAL);
        NVIC_ClearPendingIRQ(uart[id].irq);
        NVIC_EnableIRQ(uart[id].irq);
    }

    return 0;
}

int hal_uart_open(enum HAL_UART_ID_T id, const struct HAL_UART_CFG_T *cfg)
{
    return hal_uart_open_internal(id, cfg, false);
}

int hal_uart_reopen(enum HAL_UART_ID_T id, const struct HAL_UART_CFG_T *cfg)
{
    return hal_uart_open_internal(id, cfg, true);
}

int hal_uart_close(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    if (uart[id].irq != INVALID_IRQn) {
        NVIC_DisableIRQ(uart[id].irq);
    }

#ifdef UART_DMA_ENABLE
    if (init_done) {
        uint32_t lock;

        lock = int_lock();
        if (recv_dma_chan[id] != HAL_DMA_CHAN_NONE) {
            hal_gpdma_cancel(recv_dma_chan[id]);
            hal_gpdma_free_chan(recv_dma_chan[id]);
            recv_dma_chan[id] = HAL_DMA_CHAN_NONE;
        }
        if (send_dma_chan[id] != HAL_DMA_CHAN_NONE) {
            hal_gpdma_cancel(send_dma_chan[id]);
            hal_gpdma_free_chan(send_dma_chan[id]);
            send_dma_chan[id] = HAL_DMA_CHAN_NONE;
        }
        int_unlock(lock);
    }
#endif

#if (CHIP_UART_VER != 2)
    // Disable UART
    hal_uartip_w_uart_enable(uart[id].base, false);
#endif
    // Empty FIFO
    hal_uartip_w_fifo_reset(uart[id].base);

    hal_cmu_reset_set(uart[id].apb);
    hal_cmu_reset_set(uart[id].mod);
    hal_cmu_clock_disable(uart[id].apb);
    hal_cmu_clock_disable(uart[id].mod);

#ifdef CORE_SLEEP_POWER_DOWN
    uart_opened[id] = false;
#endif

    return 0;
}

int hal_uart_opened(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    if (uart[id].apb < HAL_CMU_MOD_QTY &&
            hal_cmu_clock_get_status(uart[id].apb) != HAL_CMU_CLK_ENABLED) {
        return 0;
    }

#if (CHIP_UART_VER <= 1)
    if (hal_uartip_r_uart_enable(uart[id].base)) {
        return 1;
    }
#else
    if (hal_uartip_r_fifo_en_status(uart[id].base) != 0) {
        return 1;
    }
#endif

    return 0;
}

#ifdef CORE_SLEEP_POWER_DOWN
void hal_uart_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_UART_ID_T id;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (id = (enum HAL_UART_ID_T)0; id < HAL_UART_ID_QTY; id++) {
        if (uart_opened[id]) {
            hal_uartip_w_sleep_reg(uart[id].base, saved_uart_regs, id);
        }
    }
}

void hal_uart_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_UART_ID_T id;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (id = (enum HAL_UART_ID_T)0; id < HAL_UART_ID_QTY; id++) {
        if (uart_opened[id]) {
            hal_uartip_w_wakeup_reg(uart[id].base, saved_uart_regs, id);
        }
    }
}
#endif

static int change_baud_rate(enum HAL_UART_ID_T id, uint32_t rate, enum HAL_UART_CLK_DIV_T user_div)
{
    union HAL_UART_FLAG_T flag;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    if (!hal_uart_opened(id)) {
        return 1;
    }

    flag.reg = hal_uartip_r_uart_flag(uart[id].base);
    if (flag.BUSY) {
        return 2;
    }

#if (CHIP_UART_VER != 2)
    hal_uartip_w_uart_enable(uart[id].base, false);
#endif

    set_baud_rate(id, rate, user_div);

#if (CHIP_UART_VER <= 1)
    hal_uartip_w_back_lcr_h_reg(uart[id].base);
#endif
#if (CHIP_UART_VER != 2)
    hal_uartip_w_uart_enable(uart[id].base, true);
#endif

    return 0;
}

int hal_uart_change_baud_rate(enum HAL_UART_ID_T id, uint32_t rate)
{
    return change_baud_rate(id, rate, HAL_UART_CLK_DIV_LAST);
}

int hal_uart_change_baud_rate_ext(enum HAL_UART_ID_T id, uint32_t rate, enum HAL_UART_CLK_DIV_T user_div)
{
    return change_baud_rate(id, rate, user_div);
}

int hal_uart_pause(enum HAL_UART_ID_T id, enum HAL_UART_XFER_TYPE_T type)
{
#if (CHIP_UART_VER <= 1)
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    if (hal_uart_opened(id)) {
        hal_uartip_w_uart_pause(uart[id].base, type);
    }
#endif
    return 1;
}

int hal_uart_continue(enum HAL_UART_ID_T id, enum HAL_UART_XFER_TYPE_T type)
{
#if (CHIP_UART_VER <= 1)
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    if (hal_uart_opened(id)) {
        hal_uartip_w_uart_continue(uart[id].base, type);
    }
#endif
    return 1;
}

int hal_uart_readable(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    return hal_uartip_r_readable_status(uart[id].base);
}

int hal_uart_writable(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    return hal_uartip_r_writable_status(uart[id].base);
}

uint8_t hal_uart_getc(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
#if (CHIP_UART_VER != 2)
    ASSERT(hal_uartip_r_rx_dma_en(uart[id].base) == 0, "RX-DMA configured on UART %d", id);
#endif
    return hal_uartip_r_single_char(uart[id].base);
}

int hal_uart_putc(enum HAL_UART_ID_T id, uint8_t c)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
#if (CHIP_UART_VER != 2)
    ASSERT(hal_uartip_r_tx_dma_en(uart[id].base) == 0, "TX-DMA configured on UART %d", id);
#endif
    hal_uartip_w_single_char(uart[id].base, c);
    return 0;
}

uint8_t hal_uart_blocked_getc(enum HAL_UART_ID_T id)
{
    while (hal_uart_readable(id) == 0);
    return hal_uart_getc(id);
}

int hal_uart_blocked_putc(enum HAL_UART_ID_T id, uint8_t c)
{
    while (hal_uart_writable(id) == 0);
    return hal_uart_putc(id, c);
}

int hal_uart_busy(enum HAL_UART_ID_T id)
{
    return hal_uart_get_flag(id).BUSY;
}

union HAL_UART_FLAG_T hal_uart_get_flag(enum HAL_UART_ID_T id)
{
    union HAL_UART_FLAG_T flag;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    flag.reg = hal_uartip_r_uart_flag(uart[id].base);

    return flag;
}

union HAL_UART_STATUS_T hal_uart_get_status(enum HAL_UART_ID_T id)
{
    union HAL_UART_STATUS_T status;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    status.reg = hal_uartip_r_uart_status(uart[id].base);

    return status;
}

void hal_uart_clear_status(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

#if (CHIP_UART_VER <= 1)
    hal_uartip_w_err_clear(uart[id].base, 0);
#else
    hal_uartip_r_lsr_reg(uart[id].base);
#endif
}

void hal_uart_break_set(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    hal_uartip_w_break_status(uart[id].base, true);
}

void hal_uart_break_clear(enum HAL_UART_ID_T id)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    hal_uartip_w_break_status(uart[id].base, false);
}

void hal_uart_flush(enum HAL_UART_ID_T id, uint32_t ticks)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    if (!hal_uart_opened(id)) {
        return;
    }
    if (hal_uartip_r_fifo_en_status(uart[id].base) == 0) {
        return;
    }

#if (CHIP_UART_VER != 2)
    // Disable the UART
    hal_uartip_w_uart_enable(uart[id].base, false);
    // Wait for the end of transmission or reception of the current character
    hal_sys_timer_delay((ticks > 0) ? ticks : UART_FLUSH_DELAY_DEFAULT);
#endif

#if (CHIP_UART_VER <= 1)
    // Flush FIFO
    hal_uartip_w_fifo_enable(uart[id].base, false);
#else
    hal_uartip_w_fifo_reset(uart[id].base);
#endif
    hal_uartip_w_fifo_enable(uart[id].base, true);

#if (CHIP_UART_VER != 2)
    // Enable the UART
    hal_uartip_w_uart_enable(uart[id].base, true);
#endif
}

union HAL_UART_IRQ_T hal_uart_get_raw_irq(enum HAL_UART_ID_T id)
{
    union HAL_UART_IRQ_T irq;

    irq.reg = hal_uartip_r_irq_status(uart[id].base);

    return irq;
}

void hal_uart_clear_irq(enum HAL_UART_ID_T id, union HAL_UART_IRQ_T irq)
{
    hal_uartip_w_irq_clear_reg(uart[id].base, irq.reg);
}

union HAL_UART_IRQ_T hal_uart_irq_get_mask(enum HAL_UART_ID_T id)
{
    union HAL_UART_IRQ_T mask;

    mask.reg = hal_uartip_r_irq_mask_status(uart[id].base);

    return mask;
}

union HAL_UART_IRQ_T hal_uart_irq_set_mask(enum HAL_UART_ID_T id, union HAL_UART_IRQ_T mask)
{
    union HAL_UART_IRQ_T old_mask;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    old_mask = hal_uart_irq_get_mask(id);

#ifdef UART_DMA_ENABLE
    if (old_mask.RT == 0 && mask.RT) {
        ASSERT(recv_dma_chan[id] == HAL_DMA_CHAN_NONE, err_recv_dma_api, __FUNCTION__);
    }
#endif

    hal_uartip_w_irq_mask_status(uart[id].base, mask.reg);

    return old_mask;
}

HAL_UART_IRQ_HANDLER_T hal_uart_irq_set_handler(enum HAL_UART_ID_T id, HAL_UART_IRQ_HANDLER_T handler)
{
    HAL_UART_IRQ_HANDLER_T old_handler;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    old_handler = irq_handler[id];
    irq_handler[id] = handler;

    return old_handler;
}

#ifdef UART_DMA_ENABLE
static void dma_mode_uart_irq_handler(enum HAL_UART_ID_T id, union HAL_UART_IRQ_T status)
{
    uint32_t xfer = 0;

    if (status.RT || status.FE || status.OE || status.PE || status.BE) {
        if (recv_dma_chan[id] != HAL_DMA_CHAN_NONE) {
            if (recv_dma_mode[id] == UART_RX_DMA_MODE_NORMAL) {
                xfer = hal_uart_stop_dma_recv(id);
                if (recv_dma_size[id] > xfer) {
                    xfer = recv_dma_size[id] - xfer;
                } else {
                    xfer = 0;
                }
            }
        }

        if (rxdma_handler[id]) {
            rxdma_handler[id](xfer, 0, status);
        }
    }
}

void hal_uart_irq_set_dma_handler(enum HAL_UART_ID_T id, HAL_UART_IRQ_RXDMA_HANDLER_T rxdma, HAL_UART_IRQ_TXDMA_HANDLER_T txdma)
{
    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    rxdma_handler[id] = rxdma;
    txdma_handler[id] = txdma;
    irq_handler[id] = dma_mode_uart_irq_handler;
}

static void recv_dma_irq_handler(uint8_t chan, uint32_t remain_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    enum HAL_UART_ID_T id;
    uint32_t xfer;
    uint32_t lock;
    union HAL_UART_IRQ_T status;

    lock = int_lock();
    for (id = HAL_UART_ID_0; id < HAL_UART_ID_QTY; id++) {
        if (recv_dma_chan[id] == chan) {
            if (recv_dma_mode[id] == UART_RX_DMA_MODE_NORMAL) {
                recv_dma_chan[id] = HAL_DMA_CHAN_NONE;
            }
            break;
        }
    }
    int_unlock(lock);

    if (id == HAL_UART_ID_QTY) {
        return;
    }

    if (recv_dma_mode[id] == UART_RX_DMA_MODE_NORMAL) {
        // Get remain xfer size
        xfer = hal_gpdma_get_sg_remain_size(chan);
        hal_gpdma_free_chan(chan);
    } else {
        xfer = 0;
    }

    if (rxdma_handler[id]) {
        if (recv_dma_mode[id] == UART_RX_DMA_MODE_NORMAL) {
            // Already get xfer size
            if (recv_dma_size[id] > xfer) {
                xfer = recv_dma_size[id] - xfer;
            } else {
                xfer = 0;
            }
        } else if (recv_dma_mode[id] == UART_RX_DMA_MODE_PINGPANG) {
            xfer = recv_dma_size[id] / 2;
        }
        status.reg = 0;
        rxdma_handler[id](xfer, error, status);
    }
}

static void recv_dma_start_callback(uint8_t chan)
{
    enum HAL_UART_ID_T id;

    for (id = HAL_UART_ID_0; id < HAL_UART_ID_QTY; id++) {
        if (recv_dma_chan[id] == chan) {
            break;
        }
    }

    if (id == HAL_UART_ID_QTY) {
        return;
    }

    hal_uartip_w_irq_mask_status(uart[id].base, recv_mask[id].reg);
}

static int fill_buf_list_dma_desc(struct HAL_DMA_DESC_T *desc, uint32_t cnt, struct HAL_DMA_CH_CFG_T *cfg,
                                  const struct HAL_UART_BUF_T *ubuf, uint32_t ucnt, uint32_t step)
{
    enum HAL_DMA_RET_T ret;
    struct HAL_DMA_DESC_T *last_desc;
    int tc_irq;
    int i;
    int u;
    uint32_t remain;
    uint32_t dlen;

    last_desc = NULL;

    u = 0;
    remain = ubuf[0].len;

    for (i = 0, u = 0; i < cnt - 1; i++) {
        if (ubuf[u].loop_hdr && last_desc == NULL) {
            last_desc = &desc[i];
        }
        if (remain <= step) {
            dlen = remain;
            tc_irq = ubuf[u].irq;
        } else {
            dlen = step;
            tc_irq = 0;
        }
        cfg->src_tsize = dlen;
        ret = hal_gpdma_init_desc(&desc[i], cfg, &desc[i + 1], tc_irq);
        if (ret != HAL_DMA_OK) {
            return 1;
        }
        remain -= dlen;
        if (remain) {
            cfg->dst += dlen;
        } else {
            u++;
            if (u >= ucnt) {
                return 2;
            }
            cfg->dst = (uint32_t)ubuf[u].buf;
            remain = ubuf[u].len;
        }
    }

    cfg->src_tsize = remain;
    ret = hal_gpdma_init_desc(&desc[i], cfg, last_desc, ubuf[u].irq);
    if (ret != HAL_DMA_OK) {
        return 3;
    }

    return 0;
}

static int fill_dma_desc(struct HAL_DMA_DESC_T *desc, uint32_t cnt, struct HAL_DMA_CH_CFG_T *cfg,
                         uint32_t len, enum UART_RX_DMA_MODE_T mode, uint32_t step)
{
    enum HAL_DMA_RET_T ret;
    struct HAL_DMA_DESC_T *last_desc;
    int tc_irq;
    int i;

    for (i = 0; i < cnt - 1; i++) {
        cfg->src_tsize = step;
        tc_irq = 0;
        if (mode == UART_RX_DMA_MODE_PINGPANG) {
            tc_irq = (i == cnt / 2 - 1) ? 1 : 0;
        } else if (mode == UART_RX_DMA_MODE_STREAM) {
            tc_irq = 1;
        }
        ret = hal_gpdma_init_desc(&desc[i], cfg, &desc[i + 1], tc_irq);
        if (ret != HAL_DMA_OK) {
            return 1;
        }
        cfg->dst += step;
    }

    cfg->src_tsize = len - (step * i);
    last_desc = NULL;
    if (mode == UART_RX_DMA_MODE_PINGPANG || mode == UART_RX_DMA_MODE_STREAM) {
        last_desc = &desc[0];
    }
    ret = hal_gpdma_init_desc(&desc[i], cfg, last_desc, 1);
    if (ret != HAL_DMA_OK) {
        return 2;
    }

    return 0;
}

static int start_recv_dma_with_mask(enum HAL_UART_ID_T id, const struct HAL_UART_BUF_T *ubuf, uint32_t ucnt,
                                    struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt,
                                    const union HAL_UART_IRQ_T *mask,
                                    enum UART_RX_DMA_MODE_T mode, uint32_t step)
{
    uint8_t *buf;
    uint32_t len;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_RET_T ret = HAL_DMA_OK;
    uint32_t lock;
    uint32_t cnt;
    uint32_t i;
    enum HAL_DMA_PERIPH_T periph;
#if (CHIP_UART_VER != 2)
    enum HAL_UART_FIFO_LEVEL_T rx_level;
#endif
    enum HAL_DMA_BSIZE_T src_bsize;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    ASSERT(uart[id].irq != INVALID_IRQn, "DMA not supported on UART %d", id);
#if (CHIP_UART_VER != 2)
    ASSERT(hal_uartip_r_rx_dma_en(uart[id].base), "DMA not configured on UART %d", id);
#endif

    if (ucnt == 0) {
        return -1;
    }
    if (step > HAL_UART_DMA_TRANSFER_STEP || step == 0) {
        return -2;
    }

    buf = ubuf[0].buf;
    len = ubuf[0].len;

    if (buf == NULL) {
        return -3;
    }
    if (len == 0) {
        return -4;
    }

    if (0) {
    } else if (mode == UART_RX_DMA_MODE_NORMAL) {
        cnt = (len + step - 1) / step;
    } else if (mode == UART_RX_DMA_MODE_PINGPANG) {
        cnt = ((len / 2 + step - 1) / step) * 2;
        step = len / cnt;
        if (len % cnt != 0) {
            return -5;
        }
        if (step == 0) {
            return -6;
        }
    } else if (mode == UART_RX_DMA_MODE_STREAM) {
        cnt = (len + step - 1) / step;
        if (cnt == 1) {
            // cnt should >= 2
            cnt++;
        }
        step = (len + cnt - 1) / cnt;
        if (step == 0) {
            return -7;
        }
    } else if (mode == UART_RX_DMA_MODE_BUF_LIST) {
        cnt = 0;
        for (i = 0; i < ucnt; i++) {
            if (ubuf[i].buf == NULL) {
                return -8;
            }
            if (ubuf[i].len == 0) {
                return -9;
            }
            cnt += (ubuf[i].len + step - 1) / step;
        }
    } else {
        return -10;
    }

    // Return the required DMA descriptor count
    if (desc == NULL && desc_cnt) {
        *desc_cnt = (cnt == 1) ? 0 : cnt;
        return 0;
    }

    if (cnt > 1) {
        if (desc == NULL || desc_cnt == NULL) {
            return -11;
        }
        if (*desc_cnt < cnt) {
            return -12;
        }
    } else {
        // Use default desc
        desc = NULL;
    }
    if (desc_cnt) {
        *desc_cnt = (cnt == 1) ? 0 : cnt;
    }

    if (recv_dma_chan[id] != HAL_DMA_CHAN_NONE) {
        return 1;
    }

    periph = uart[id].rx_periph;
#if (CHIP_UART_VER == 2)
    src_bsize = HAL_DMA_BSIZE_1;
#else
    rx_level = (enum HAL_UART_FIFO_LEVEL_T)hal_uartip_r_rx_level(uart[id].base);
    // WARNING: this config is used for uart fifo length 16
    switch (rx_level) {
        case HAL_UART_FIFO_LEVEL_1_4:
            src_bsize = HAL_DMA_BSIZE_4;
            break;
        case HAL_UART_FIFO_LEVEL_1_2:
            src_bsize = HAL_DMA_BSIZE_8;
            break;
        case HAL_UART_FIFO_LEVEL_1_8:
        case HAL_UART_FIFO_LEVEL_3_4:
        case HAL_UART_FIFO_LEVEL_7_8:
        default:
            src_bsize = HAL_DMA_BSIZE_1;
            break;
    }
#endif

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst = (uint32_t)buf;
#if defined(XDMA0_BASE)
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_1;
#else
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_32;
#endif
    dma_cfg.dst_periph = 0; // useless
    dma_cfg.dst_width = HAL_DMA_WIDTH_BYTE;
    dma_cfg.handler = recv_dma_irq_handler;
    dma_cfg.src = 0; // useless
    dma_cfg.src_bsize = src_bsize;
    dma_cfg.src_periph = periph;
    dma_cfg.src_tsize = len;
    dma_cfg.src_width = HAL_DMA_WIDTH_BYTE;
    dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;
    dma_cfg.try_burst = 0;

    if (mask) {
        dma_cfg.start_cb = recv_dma_start_callback;
    } else {
#if (CHIP_UART_VER <= 1)
        union HAL_UART_IRQ_T irq_mask;
        irq_mask.reg = hal_uartip_r_irq_mask_status(uart[id].base);
        ASSERT(irq_mask.RT == 0, err_recv_dma_api, __FUNCTION__);
#else
        uint32_t ier;
        ier = hal_uartip_r_irq_en_status(uart[id].base);
        ASSERT((ier & UARTIER_ERBFI) == 0, err_recv_dma_api, __FUNCTION__);
#endif
    }

    if (desc) {
        if (mode == UART_RX_DMA_MODE_BUF_LIST) {
            ret = fill_buf_list_dma_desc(desc, cnt, &dma_cfg, ubuf, ucnt, step);
        } else {
            ret = fill_dma_desc(desc, cnt, &dma_cfg, len, mode, step);
        }
        if (ret) {
            return 2;
        }
    }

    lock = int_lock();
    if (recv_dma_chan[id] != HAL_DMA_CHAN_NONE) {
        int_unlock(lock);
        return 3;
    }
    dma_cfg.ch = hal_gpdma_get_chan(periph, HAL_DMA_HIGH_PRIO);
    if (dma_cfg.ch == HAL_DMA_CHAN_NONE) {
        int_unlock(lock);
        return 4;
    }
    recv_dma_chan[id] = dma_cfg.ch;
    recv_dma_mode[id] = mode;
    recv_dma_size[id] = len;
    if (mask) {
        recv_mask[id] = *mask;
    }

#if (CHIP_UART_VER <= 1)
    // Clear previous RT interrupt if any
    hal_uartip_w_irq_clear_reg(uart[id].base, UARTINTERRUPT_RT);
#endif

    if (desc) {
        ret = hal_gpdma_sg_start(desc, &dma_cfg);
    } else {
        ret = hal_gpdma_start(&dma_cfg);
    }
    if (ret == HAL_DMA_OK) {
        ret = 0;
    } else {
        hal_gpdma_free_chan(recv_dma_chan[id]);
        recv_dma_chan[id] = HAL_DMA_CHAN_NONE;
        ret = 5;
    }
    int_unlock(lock);

    return ret;
}

// Safe API to trigger receive timeout IRQ and DMA IRQ
int hal_uart_dma_recv_mask(enum HAL_UART_ID_T id, uint8_t *buf, uint32_t len,
                           struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt,
                           const union HAL_UART_IRQ_T *mask)
{
    struct HAL_UART_BUF_T uart_buf;

    uart_buf.buf = buf;
    uart_buf.len = len;
    uart_buf.irq = false;
    uart_buf.loop_hdr = false;
    return start_recv_dma_with_mask(id, &uart_buf, 1, desc, desc_cnt, mask, UART_RX_DMA_MODE_NORMAL, HAL_UART_DMA_TRANSFER_STEP);
}

// Safe API to trigger receive timeout IRQ and DMA IRQ
int hal_uart_dma_recv_mask_pingpang(enum HAL_UART_ID_T id, uint8_t *buf, uint32_t len,
                                    struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt,
                                    const union HAL_UART_IRQ_T *mask, uint32_t step)
{
    struct HAL_UART_BUF_T uart_buf;

    uart_buf.buf = buf;
    uart_buf.len = len;
    uart_buf.irq = false;
    uart_buf.loop_hdr = false;
    return start_recv_dma_with_mask(id, &uart_buf, 1, desc, desc_cnt, mask, UART_RX_DMA_MODE_PINGPANG, step);
}

// Safe API to trigger receive timeout IRQ and DMA IRQ
int hal_uart_dma_recv_mask_stream(enum HAL_UART_ID_T id, uint8_t *buf, uint32_t len,
                                  struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt,
                                  const union HAL_UART_IRQ_T *mask, uint32_t step)
{
    struct HAL_UART_BUF_T uart_buf;

    uart_buf.buf = buf;
    uart_buf.len = len;
    uart_buf.irq = false;
    uart_buf.loop_hdr = false;
    return start_recv_dma_with_mask(id, &uart_buf, 1, desc, desc_cnt, mask, UART_RX_DMA_MODE_STREAM, step);
}

// Safe API to trigger receive timeout IRQ and DMA IRQ
int hal_uart_dma_recv_mask_buf_list(enum HAL_UART_ID_T id, const struct HAL_UART_BUF_T *ubuf, uint32_t ucnt,
                                    struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt, const union HAL_UART_IRQ_T *mask)
{
    return start_recv_dma_with_mask(id, ubuf, ucnt, desc, desc_cnt, mask, UART_RX_DMA_MODE_BUF_LIST, HAL_UART_DMA_TRANSFER_STEP);
}

int hal_uart_dma_recv(enum HAL_UART_ID_T id, uint8_t *buf, uint32_t len,
                      struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt)
{
    struct HAL_UART_BUF_T uart_buf;

    uart_buf.buf = buf;
    uart_buf.len = len;
    uart_buf.irq = false;
    uart_buf.loop_hdr = false;
    return start_recv_dma_with_mask(id, &uart_buf, 1, desc, desc_cnt, NULL, UART_RX_DMA_MODE_NORMAL, HAL_UART_DMA_TRANSFER_STEP);
}

int hal_uart_dma_recv_pingpang(enum HAL_UART_ID_T id, uint8_t *buf, uint32_t len,
                               struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt)
{
    struct HAL_UART_BUF_T uart_buf;

    uart_buf.buf = buf;
    uart_buf.len = len;
    uart_buf.irq = false;
    uart_buf.loop_hdr = false;
    return start_recv_dma_with_mask(id, &uart_buf, 1, desc, desc_cnt, NULL, UART_RX_DMA_MODE_PINGPANG, HAL_UART_DMA_TRANSFER_STEP_PINGPANG);
}

uint32_t hal_uart_get_dma_recv_addr(enum HAL_UART_ID_T id)
{
    uint32_t lock;
    uint32_t addr;
    int i;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    addr = 0;

    lock = int_lock();
    if (recv_dma_chan[id] != HAL_DMA_CHAN_NONE) {
        for (i = 0; i < 2; i++) {
            addr = hal_dma_get_cur_dst_addr(recv_dma_chan[id]);
            if (addr) {
                break;
            }
        }
    }
    int_unlock(lock);

    return addr;
}

uint32_t hal_uart_stop_dma_recv(enum HAL_UART_ID_T id)
{
    uint32_t remains;
    uint32_t lock;
    uint8_t chan;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    lock = int_lock();
    chan = recv_dma_chan[id];
    recv_dma_chan[id] = HAL_DMA_CHAN_NONE;
    int_unlock(lock);

    if (chan == HAL_DMA_CHAN_NONE) {
        return 0;
    }

    // Save the data in DMA FIFO
    hal_gpdma_stop(chan);
    remains = hal_gpdma_get_sg_remain_size(chan);
    hal_gpdma_free_chan(chan);

    return remains;
}

static void send_dma_irq_handler(uint8_t chan, uint32_t remain_tsize, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    enum HAL_UART_ID_T id;
    uint32_t xfer;
    uint32_t lock;

    lock = int_lock();
    for (id = HAL_UART_ID_0; id < HAL_UART_ID_QTY; id++) {
        if (send_dma_chan[id] == chan) {
            send_dma_chan[id] = HAL_DMA_CHAN_NONE;
            break;
        }
    }
    int_unlock(lock);

    if (id == HAL_UART_ID_QTY) {
        return;
    }

    // Get remain xfer size
    xfer = hal_gpdma_get_sg_remain_size(chan);

    hal_gpdma_free_chan(chan);

    if (txdma_handler[id]) {
        // Get already xfer size
        if (send_dma_size[id] > xfer) {
            xfer = send_dma_size[id] - xfer;
        } else {
            xfer = 0;
        }
        txdma_handler[id](xfer, error);
    }
}

int hal_uart_dma_send(enum HAL_UART_ID_T id, const uint8_t *buf, uint32_t len,
                      struct HAL_DMA_DESC_T *desc, uint32_t *desc_cnt)
{
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_RET_T ret;
    uint32_t lock;
    uint32_t cnt;
    uint32_t i;
    enum HAL_DMA_PERIPH_T periph;
    enum HAL_UART_FIFO_LEVEL_T tx_level;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);
    ASSERT(uart[id].irq != INVALID_IRQn, "DMA not supported on UART %d", id);
#if (CHIP_UART_VER != 2)
    ASSERT(hal_uartip_r_tx_dma_en(uart[id].base), "DMA not configured on UART %d", id);
#endif

    cnt = (len + HAL_UART_DMA_TRANSFER_STEP - 1) / HAL_UART_DMA_TRANSFER_STEP;

    // Return the required DMA descriptor count
    if (desc == NULL && desc_cnt) {
        *desc_cnt = (cnt == 1) ? 0 : cnt;
        return 0;
    }

    if (cnt == 0) {
        return 0;
    }
    if (cnt > 1) {
        if (desc == NULL || desc_cnt == NULL) {
            return -1;
        }
        if (*desc_cnt < cnt) {
            return -2;
        }
    }
    if (desc_cnt) {
        *desc_cnt = (cnt == 1) ? 0 : cnt;
    }

    periph = uart[id].tx_periph;

    lock = int_lock();
    if (send_dma_chan[id] != HAL_DMA_CHAN_NONE) {
        int_unlock(lock);
        return 1;
    }
    send_dma_chan[id] = hal_gpdma_get_chan(periph, HAL_DMA_HIGH_PRIO);
    if (send_dma_chan[id] == HAL_DMA_CHAN_NONE) {
        int_unlock(lock);
        return 2;
    }
    int_unlock(lock);

    send_dma_size[id] = len;

    memset(&dma_cfg, 0, sizeof(dma_cfg));

    tx_level = (enum HAL_UART_FIFO_LEVEL_T)hal_uartip_r_tx_level(uart[id].base);
    if (0) {
#if (CHIP_UART_VER <= 1)
    } else if (tx_level == HAL_UART_FIFO_LEVEL_3_4) {
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    } else if (tx_level == HAL_UART_FIFO_LEVEL_7_8) {
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_1;
#elif (CHIP_UART_VER <= 2)
    } else if (tx_level > hal_uart_tx_level_enum_to_val(HAL_UART_FIFO_LEVEL_1_2)) {
        ASSERT(false, "Invalid tx_level");
#elif (CHIP_UART_VER <= 3)
    } else if (tx_level == HAL_UART_FIFO_LEVEL_7_8) {
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
#endif
    } else {
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_8;
    }

    dma_cfg.ch = send_dma_chan[id];
    dma_cfg.dst = 0; // useless
    dma_cfg.dst_periph = periph;
    dma_cfg.dst_width = HAL_DMA_WIDTH_BYTE;
    dma_cfg.handler = send_dma_irq_handler;
    dma_cfg.src = (uint32_t)buf;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_32;
    dma_cfg.src_periph = 0; // useless
    dma_cfg.src_tsize = len;
    dma_cfg.src_width = HAL_DMA_WIDTH_BYTE;
    dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;
    dma_cfg.try_burst = 0;

    if (cnt == 1) {
        ret = hal_gpdma_start(&dma_cfg);
    } else {
        for (i = 0; i < cnt - 1; i++) {
            dma_cfg.src_tsize = HAL_UART_DMA_TRANSFER_STEP;
            ret = hal_gpdma_init_desc(&desc[i], &dma_cfg, &desc[i + 1], 0);
            if (ret != HAL_DMA_OK) {
                goto _err_exit;
            }
            dma_cfg.src += HAL_UART_DMA_TRANSFER_STEP;
        }
        dma_cfg.src_tsize = len - (HAL_UART_DMA_TRANSFER_STEP * i);
        ret = hal_gpdma_init_desc(&desc[i], &dma_cfg, NULL, 1);
        if (ret != HAL_DMA_OK) {
            goto _err_exit;
        }
        ret = hal_gpdma_sg_start(desc, &dma_cfg);
    }

    if (ret != HAL_DMA_OK) {
_err_exit:
        hal_gpdma_free_chan(send_dma_chan[id]);
        send_dma_chan[id] = HAL_DMA_CHAN_NONE;
        return 3;
    }

    return 0;
}

uint32_t hal_uart_stop_dma_send(enum HAL_UART_ID_T id)
{
    uint32_t remains;
    uint32_t lock;
    uint8_t chan;

    ASSERT(id < HAL_UART_ID_QTY, err_invalid_id, id);

    lock = int_lock();
    chan = send_dma_chan[id];
    send_dma_chan[id] = HAL_DMA_CHAN_NONE;
    int_unlock(lock);

    if (chan == HAL_DMA_CHAN_NONE) {
        return 0;
    }

    // Not to keep the data in DMA FIFO
    hal_gpdma_cancel(chan);
    remains = hal_gpdma_get_sg_remain_size(chan);
    hal_gpdma_free_chan(chan);

    return remains;
}
#endif // UART_DMA_ENABLE

// ========================================================================
// Test function

#include "stdarg.h"
#include "stdio.h"

#ifndef UART_PRINTF_ID
#if 0
#elif defined(UART5_BASE) && (DEBUG_PORT == 6)
#define UART_PRINTF_ID                  HAL_UART_ID_5
#elif defined(UART4_BASE) && (DEBUG_PORT == 5)
#define UART_PRINTF_ID                  HAL_UART_ID_4
#elif defined(UART3_BASE) && (DEBUG_PORT == 4)
#define UART_PRINTF_ID                  HAL_UART_ID_3
#elif defined(UART2_BASE) && (DEBUG_PORT == 3)
#define UART_PRINTF_ID                  HAL_UART_ID_2
#elif defined(UART1_BASE) && (DEBUG_PORT == 2)
#define UART_PRINTF_ID                  HAL_UART_ID_1
#elif (DEBUG_PORT == 1)
#define UART_PRINTF_ID                  HAL_UART_ID_0
#else
#define UART_PRINTF_ID                  HAL_UART_ID_QTY
#endif
#endif

#ifndef TRACE_BAUD_RATE
#define TRACE_BAUD_RATE                 (921600)
#endif

#ifndef TRACE_PRINTF_LEN
#define TRACE_PRINTF_LEN                (120)
#endif

static enum HAL_UART_ID_T printf_uart = UART_PRINTF_ID;

enum HAL_UART_ID_T hal_uart_get_port(void)
{
    return printf_uart;
}

int hal_uart_set_port(enum HAL_UART_ID_T uart_id)
{
    if (uart_id >= HAL_UART_ID_QTY) {
        return 1;
    }
    printf_uart = uart_id;
    return 0;
}

int hal_uart_printf_init(void)
{
    static const struct HAL_UART_CFG_T uart_cfg = {
        .parity = HAL_UART_PARITY_NONE,
        .stop = HAL_UART_STOP_BITS_1,
        .data = HAL_UART_DATA_BITS_8,
        .flow = HAL_UART_FLOW_CONTROL_NONE,//HAL_UART_FLOW_CONTROL_RTSCTS,
        .tx_level = HAL_UART_FIFO_LEVEL_1_2,
        .rx_level = HAL_UART_FIFO_LEVEL_1_4,
        .clk_div = HAL_UART_CLK_DIV_DEFAULT,
        .baud = TRACE_BAUD_RATE,
        .dma_rx = false,
        .dma_tx = false,
        .dma_rx_stop_on_err = false,
    };

    if (0) {
    } else if (printf_uart == HAL_UART_ID_0) {
        hal_iomux_set_uart0();
#ifdef UART1_BASE
    } else if (printf_uart == HAL_UART_ID_1) {
        hal_iomux_set_uart1();
#endif
#ifdef UART2_BASE
    } else if (printf_uart == HAL_UART_ID_2) {
        hal_iomux_set_uart2();
#endif
#ifdef UART3_BASE
    } else if (printf_uart == HAL_UART_ID_3) {
        hal_iomux_set_uart3();
#endif
    } else {
        return 0;
    }

     return hal_uart_open(printf_uart, &uart_cfg);
}

int hal_uart_printf_busy(void)
{
    if (hal_uart_opened(printf_uart)) {
        return hal_uart_busy(printf_uart);
    }
    return 0;
}

int hal_uart_printf_switch(enum HAL_UART_ID_T uart_id)
{
    int ret = -1;
    uint32_t lock;

    lock = int_lock();
    if (uart_id == printf_uart) {
        goto _exit;
    } else {
        while (hal_uart_printf_busy());

        if (hal_uart_opened(printf_uart)) {
            hal_uart_close(printf_uart);
        }
        if ((uart_id < HAL_UART_ID_QTY) && !hal_uart_opened(uart_id)) {
            hal_uart_set_port(uart_id);
            ret = hal_uart_printf_init();
        }
    }

_exit:
    int_unlock(lock);

    return ret;
}

void hal_uart_printf_output(const uint8_t *buf, uint32_t len)
{
    uint32_t i;
    uint32_t lock;

    if (printf_uart >= HAL_UART_ID_QTY) {
        return;
    }
    if (!hal_uart_opened(printf_uart)) {
        return;
    }

    lock = int_lock();
    for (i = 0; i < len; i++) {
        hal_uart_blocked_putc(printf_uart, buf[i]);
    }
    int_unlock(lock);
}

int hal_uart_printf_va(const char *fmt, va_list ap)
{
    char buf[TRACE_PRINTF_LEN];
    int ret;

    ret = vsnprintf(buf, sizeof(buf), fmt, ap);

    if (ret < 0) {
        ret = 0;
    } else if (ret >= sizeof(buf)) {
        ret = (sizeof(buf) > 1) ? (sizeof(buf) - 1) : 0;
    }
#ifdef TRACE_CRLF
    if (sizeof(buf) < 2) {
        ret = 0;
    } else if (ret + 2 > sizeof(buf) && sizeof(buf) >= 2) {
        ret = sizeof(buf) - 2;
    }
    if (ret + 2 <= sizeof(buf)) {
        buf[ret++] = '\r';
        buf[ret++] = '\n';
    }
#else
    if (ret + 1 > sizeof(buf) && sizeof(buf) >= 1) {
        ret = sizeof(buf) - 1;
    }
    if (ret + 1 <= sizeof(buf)) {
        buf[ret++] = '\n';
    }
#endif

    if (ret > 0) {
        hal_uart_printf_output((const uint8_t *)buf, ret);
    }

    return ret;
}

void hal_uart_printf(const char *fmt, ...)
{
    va_list ap;

    va_start(ap, fmt);
    hal_uart_printf_va(fmt, ap);
    va_end(ap);
}

#else // !UART0_BASE

#ifdef CORE_SLEEP_POWER_DOWN
// Empty APIs for sleep process
void hal_uart_sleep(void)
{
}

void hal_uart_wakeup(void)
{
}
#endif

#endif // !UART0_BASE
