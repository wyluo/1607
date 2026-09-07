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
#include "plat_addr_map.h"
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_location.h"
#include "hal_sleep.h"
#include "hal_spi.h"
#include "hal_trace.h"
#if (CHIP_SPI_VER <= 19)
#include "hal_spiip_v1.h"
#else
#include "hal_spiip_v20.h"
#endif
#include "string.h"
#include "system_utils.h"

// TODO:
// 1) Add transfer timeout control

#if (defined(AUDMA_BASE) || defined(GPDMA_BASE) || defined(DMA0_BASE) || defined(XDMA0_BASE))
#define SPI_DMA_ENABLE
#endif

#ifdef SPI_ROM_ONLY
#ifdef SPI_SLAVE_ENABLE
#error "SPI_ROM_ONLY conflicts with SPI_SLAVE_ENABLE"
#endif
#define SPI_ASSERT(c, ...)                  ASSERT_NODUMP(c)
#else
#define SPI_ASSERT(c, ...)                  ASSERT(c, ##__VA_ARGS__)
#endif

#if defined(CHIP_BEST2000) || defined(CHIP_BEST2001) || defined(CHIP_BEST2300) || defined(CHIP_BEST2300A) || defined(CHIP_BEST2300P)
// ISPI operations are required during deep sleep (to enable/disable PLLs)
#define ISPI_API_LOC                        BOOT_TEXT_SRAM_LOC
#else
#define ISPI_API_LOC
#endif

#if (CHIP_SPI_VER >= 5)
#define MAX_SPI_CS_QTY                      16
#else
#define MAX_SPI_CS_QTY                      HAL_SPI_CS_QTY
#endif

// Valid values: 1, 4, 8, 16 (consistent with AHB burst size)
#ifndef SPI_DMA_TX_FIFO_LEVEL
#if (CHIP_SPI_VER <= 19)
#define SPI_DMA_TX_FIFO_LEVEL               (SPI_TX_FIFO_DEPTH / 2)
#else
#define SPI_DMA_TX_FIFO_LEVEL               (SPI_TX_FIFO_DEPTH / 2 - 1)
#endif
#endif
#ifndef SPI_DMA_RX_FIFO_LEVEL
#if (CHIP_SPI_VER <= 19)
#define SPI_DMA_RX_FIFO_LEVEL               (SPI_RX_FIFO_DEPTH / 2)
#else
#define SPI_DMA_RX_FIFO_LEVEL               (SPI_RX_FIFO_DEPTH / 2 - 1)
#endif
#endif

enum HAL_SPI_ID_T {
#ifndef NO_ISPI
    HAL_SPI_ID_INTERNAL,
#endif
#ifdef SPI_BASE
    HAL_SPI_ID_0,
#endif
#ifdef SPILCD_BASE
    HAL_SPI_ID_SLCD,
#endif
#ifdef SPIPHY_BASE
    HAL_SPI_ID_PHY,
#endif
#ifdef SPIDPD_BASE
    HAL_SPI_ID_DPD,
#endif

    HAL_SPI_ID_QTY
};

enum HAL_SPI_CS_T {
    HAL_SPI_CS_0,
#if (CHIP_SPI_VER >= 2)
    HAL_SPI_CS_1,
    HAL_SPI_CS_2,
#if (CHIP_SPI_VER >= 3)
    HAL_SPI_CS_3,
#if (CHIP_SPI_VER >= 4)
    //HAL_SPI_CS_4,
#endif
#endif
#endif

    HAL_SPI_CS_QTY
};

enum HAL_SPI_XFER_TYPE_T {
    HAL_SPI_XFER_TYPE_SEND,
    HAL_SPI_XFER_TYPE_RECV,

    HAL_SPI_XFER_TYPE_QTY
};

struct HAL_SPI_MOD_NAME_T {
    enum HAL_CMU_MOD_ID_T mod;
    enum HAL_CMU_MOD_ID_T apb;
};

#ifdef CORE_SLEEP_POWER_DOWN
BOOT_RODATA_SRAM_LOC
#endif
static struct SPI_T * const spi[HAL_SPI_ID_QTY] = {
#ifndef NO_ISPI
    (struct SPI_T *)ISPI_BASE,
#endif
#ifdef SPI_BASE
    (struct SPI_T *)SPI_BASE,
#endif
#ifdef SPILCD_BASE
    (struct SPI_T *)SPILCD_BASE,
#endif
#ifdef SPIPHY_BASE
    (struct SPI_T *)SPIPHY_BASE,
#endif
#ifdef SPIDPD_BASE
    (struct SPI_T *)SPIDPD_BASE,
#endif
};

static const struct HAL_SPI_MOD_NAME_T spi_mod[HAL_SPI_ID_QTY] = {
#ifndef NO_ISPI
    {
        .mod = HAL_CMU_MOD_O_SPI_ITN,
        .apb = HAL_CMU_MOD_P_SPI_ITN,
    },
#endif
#ifdef SPI_BASE
    {
        .mod = HAL_CMU_MOD_O_SPI,
        .apb = HAL_CMU_MOD_P_SPI,
    },
#endif
#ifdef SPILCD_BASE
    {
        .mod = HAL_CMU_MOD_O_SLCD,
        .apb = HAL_CMU_MOD_P_SLCD,
    },
#endif
#ifdef SPIPHY_BASE
    {
        .mod = HAL_CMU_MOD_O_SPI_PHY,
        .apb = HAL_CMU_MOD_P_SPI_PHY,
    },
#endif
#ifdef SPIDPD_BASE
    {
        .mod = HAL_CMU_MOD_O_SPI_DPD,
        .apb = HAL_CMU_MOD_P_SPI_DPD,
    },
#endif
};

#ifndef NO_ISPI
static BOOT_BSS_LOC struct HAL_SPI_CTRL_T ispi_ctrl;
#ifdef SPIPHY_BASE
static BOOT_BSS_LOC struct HAL_SPI_CTRL_T spiphy_ctrl;
#endif
#endif

#ifndef SPI_ROM_ONLY
#ifdef SPI_BASE
static struct HAL_SPI_CTRL_T spi0_ctrl[HAL_SPI_CS_QTY];
#if (CHIP_SPI_VER >= 2)
static enum HAL_SPI_CS_T spi0_cs = HAL_SPI_CS_0;
#else
static const enum HAL_SPI_CS_T spi0_cs = HAL_SPI_CS_0;
#endif
#endif
#ifdef SPILCD_BASE
static struct HAL_SPI_CTRL_T spilcd_ctrl[HAL_SPI_CS_QTY];
#if (CHIP_SPI_VER >= 2)
static enum HAL_SPI_CS_T spilcd_cs = HAL_SPI_CS_0;
#else
static const enum HAL_SPI_CS_T spilcd_cs = HAL_SPI_CS_0;
#endif
#endif
#ifdef SPIDPD_BASE
static struct HAL_SPI_CTRL_T spidpd_ctrl;
#endif

#ifdef CORE_SLEEP_POWER_DOWN
static SRAM_BSS_LOC struct SAVED_SPI_REGS_T saved_spi_regs[HAL_SPI_ID_QTY];
#endif

static uint8_t BOOT_BSS_LOC spi_cs_map[HAL_SPI_ID_QTY];
STATIC_ASSERT(sizeof(spi_cs_map[0]) * 8 >= HAL_SPI_CS_QTY, "spi_cs_map size too small");

static MUTEX_FLAG_T BOOT_BSS_LOC in_use[HAL_SPI_ID_QTY];

#ifdef SPI_DMA_ENABLE
static HAL_SPI_DMA_HANDLER_T BOOT_BSS_LOC spi_txdma_handler[HAL_SPI_ID_QTY];
static HAL_SPI_DMA_HANDLER_T BOOT_BSS_LOC spi_rxdma_handler[HAL_SPI_ID_QTY];
static uint8_t BOOT_BSS_LOC spi_txdma_chan[HAL_SPI_ID_QTY];
static uint8_t BOOT_BSS_LOC spi_rxdma_chan[HAL_SPI_ID_QTY];
#endif

static enum HAL_SPI_MOD_CLK_SEL_T BOOT_BSS_LOC clk_sel[HAL_SPI_ID_QTY];

static bool BOOT_BSS_LOC spi_init_done;

static int hal_spi_activate_cs_id(enum HAL_SPI_ID_T id, uint32_t cs);
#ifdef SPI_DMA_ENABLE
static void hal_spi_stop_dma_recv_id_prt(enum HAL_SPI_ID_T id);
static void hal_spi_stop_dma_send_id_prt(enum HAL_SPI_ID_T id);
#endif
#endif  /* #ifndef SPI_ROM_ONLY */

//static const char *invalid_id = "Invalid SPI ID: %d";

static inline uint8_t get_frame_bytes(enum HAL_SPI_ID_T id, uint32_t sspcr0)
{
    uint8_t bits, cnt;

    bits = spiip_r_databit(spi[id]) + 1;
    if (0) {
#if (CHIP_SPI_VER == 6)
    } else if (bits <= 3) {
        cnt = 4;
#endif
    } else if (bits <= 8) {
        cnt = 1;
    } else if (bits <= 16) {
        cnt = 2;
    } else {
        cnt = 4;
    }

    return cnt;
}

static inline void copy_frame_from_bytes(uint32_t *val, const uint8_t *data, uint8_t cnt)
{
#ifdef UNALIGNED_ACCESS
    if (cnt == 1) {
        *val = *(const uint8_t *)data;
    } else if (cnt == 2) {
        *val = *(const uint16_t *)data;
    } else {
        *val = *(const uint32_t *)data;
    }
#else
    if (cnt == 1) {
        *val = data[0];
    } else if (cnt == 2) {
        *val = data[0] | (data[1] << 8);
    } else {
        *val = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
    }
#endif
}

static inline void copy_bytes_from_frame(uint8_t *data, uint32_t val, uint8_t cnt)
{
#ifdef UNALIGNED_ACCESS
    if (cnt == 1) {
        *(uint8_t *)data = (uint8_t)val;
    } else if (cnt == 2) {
        *(uint16_t *)data = (uint16_t)val;
    } else {
        *(uint32_t *)data = (uint32_t)val;
    }
#else
    data[0] = (uint8_t)val;
    if (cnt == 1) {
        return;
    } else if (cnt == 2) {
        data[1] = (uint8_t)(val >> 8);
    } else {
        data[1] = (uint8_t)(val >> 8);
        data[2] = (uint8_t)(val >> 16);
        data[3] = (uint8_t)(val >> 24);
    }
#endif
}

uint32_t hal_spi_get_dma_desc_cnt(uint32_t frame_bits, uint32_t len)
{
    uint32_t cnt;

    if (frame_bits <= 8) {
        cnt = 1;
    } else if (frame_bits <= 16) {
        cnt = 2;
    } else {
        cnt = 4;
    }

    return ((len / cnt + HAL_DMA_MAX_DESC_XFER_SIZE - 1) / HAL_DMA_MAX_DESC_XFER_SIZE);
}

int hal_spi_init_ctrl(const struct HAL_SPI_CFG_T *cfg, struct HAL_SPI_CTRL_T *ctrl)
{
    uint32_t div;
    uint32_t dss;
    uint32_t val;
    uint32_t mod_clk;
    POSSIBLY_UNUSED uint16_t cpsdvsr, scr;

#ifdef SPI_ROM_ONLY
    // Assume default crystal -- Never access global versatile data to ensure reentrance
    mod_clk = HAL_CMU_DEFAULT_CRYSTAL_FREQ;
#else // !SPI_ROM_ONLY
    uint32_t min_div = 2;
    uint32_t min_mod_clk;
    uint32_t crystal_freq;

    mod_clk = 0;

#ifdef SPI_SLAVE_ENABLE
    if (cfg->slave) {
#if (CHIP_SPI_VER >= 7)
        min_div = 2;
#else
        min_div = 8;
#endif
    }
#else
    SPI_ASSERT(!cfg->slave, "SPI_SLAVE_ENABLE macro undefined");
#endif

    min_mod_clk = cfg->rate * min_div;
    crystal_freq = hal_cmu_get_crystal_freq();

#ifdef PERIPH_PLL_FREQ
    uint32_t max_pll_mod_clk;
    uint32_t max_osc_mod_clk;

#ifdef SPI_HAS_PLL_BYPASS
    max_pll_mod_clk = PERIPH_PLL_FREQ;
#else
    max_pll_mod_clk = PERIPH_PLL_FREQ / 2;
#endif
#if defined(PERIPH_HAS_OSC_X4) && defined(OSC_26M_X4_AUD2BB)
    max_osc_mod_clk = crystal_freq * 4;
#else
    max_osc_mod_clk = crystal_freq * 2;
#endif

    if (max_pll_mod_clk > max_osc_mod_clk && min_mod_clk > max_osc_mod_clk) {
        if (0) {
#ifdef SPI_HAS_PLL_BYPASS
        } else if (min_mod_clk > PERIPH_PLL_FREQ / 2) {
            mod_clk = PERIPH_PLL_FREQ;
            ctrl->clk_sel = HAL_SPI_MOD_CLK_SEL_PLL_BYPASS;
#endif
        } else {
            mod_clk = PERIPH_PLL_FREQ / 2;
            ctrl->clk_sel = HAL_SPI_MOD_CLK_SEL_PLL_DIV2;
        }
    }
#endif
    if (mod_clk == 0) {
        if (0) {
#if defined(PERIPH_HAS_OSC_X4) && defined(OSC_26M_X4_AUD2BB)
        } else if (min_mod_clk > crystal_freq * 2) {
            mod_clk = crystal_freq * 4;
            ctrl->clk_sel = HAL_SPI_MOD_CLK_SEL_OSC_X4;
#endif
        } else if (min_mod_clk > crystal_freq) {
            mod_clk = crystal_freq * 2;
            ctrl->clk_sel = HAL_SPI_MOD_CLK_SEL_OSC_X2;
        } else {
            mod_clk = crystal_freq;
            ctrl->clk_sel = HAL_SPI_MOD_CLK_SEL_OSC;
        }
    }
#endif // !SPI_ROM_ONLY

#ifdef SPI_SLAVE_ENABLE
    if (cfg->slave) {
        val = mod_clk / min_div;
        SPI_ASSERT(cfg->rate <= val, "SPI rate too large: %u > %u", cfg->rate, val);
    } else
#endif
    {
        val = mod_clk / (MIN_CPSDVSR * (1 + MIN_SCR));
        SPI_ASSERT(cfg->rate <= val, "SPI master rate too large: %u > %u", cfg->rate, val);
        val = mod_clk / (MAX_CPSDVSR * (1 + MAX_SCR));
        SPI_ASSERT(cfg->rate >= val, "SPI master rate too small: %u < %u", cfg->rate, val);
    }
    SPI_ASSERT(cfg->tx_bits <= MAX_DATA_BITS && cfg->tx_bits >= MIN_DATA_BITS, "Bad SPI TX bits: %d", cfg->tx_bits);
    SPI_ASSERT(cfg->rx_bits <= MAX_DATA_BITS && cfg->rx_bits >= MIN_DATA_BITS, "Bad SPI RX bits: %d", cfg->rx_bits);
#if (CHIP_SPI_VER >= 6)
    SPI_ASSERT(!cfg->ext_dss_rw || cfg->tx_bits <= (MAX_DATA_BITS - 1), "Bad SPI TX bits: %d", cfg->tx_bits);
    SPI_ASSERT(!cfg->ext_dss_rw || (cfg->rx_bits <= (MAX_DATA_BITS - 1) && cfg->rx_frame_bits <= (MAX_DATA_BITS - 1)),
        "Bad SPI RX bits: %d / %d", cfg->rx_bits, cfg->rx_frame_bits);
#endif
    SPI_ASSERT(cfg->rx_frame_bits <= MAX_DATA_BITS && (cfg->rx_frame_bits == 0 || cfg->rx_frame_bits > cfg->rx_bits),
        "Invalid SPI RX FRAME bits: %d", cfg->rx_frame_bits);
    SPI_ASSERT(cfg->cs < MAX_SPI_CS_QTY, "SPI cs bad: %d", cfg->cs);

#ifdef SPI_SLAVE_ENABLE
    if (cfg->slave) {
        div = 0;
        cpsdvsr = MIN_CPSDVSR;
        scr = 0;
#if (CHIP_SPI_VER >= 6)
        ctrl->max_samp_delay = 0;
        ctrl->samp_delay = 0;
#endif
    } else
#endif
    {
        // V1 Actual div = cpsdvsr * (1 + scr), v2 use div to set
        // V1 Actual rate = mod_clk / (cpsdvsr * (1 + scr))
        // V2 Actual rate = mod_clk / 2 * (div + 1)
        div = (mod_clk + cfg->rate - 1) / cfg->rate;
#if (CHIP_SPI_VER <= 19)
        cpsdvsr = (div + MAX_SCR) / (MAX_SCR + 1);
        if (cpsdvsr < MIN_CPSDVSR) {
            cpsdvsr = MIN_CPSDVSR;
        } else {
            if (cpsdvsr & 0x1) {
                cpsdvsr += 1;
            }
            if (cpsdvsr > MAX_CPSDVSR) {
                cpsdvsr = MAX_CPSDVSR;
            }
        }
        scr = (div + cpsdvsr - 1) / cpsdvsr;
        if (scr > MIN_SCR) {
            scr -= 1;
        }
        if (scr > MAX_SCR) {
            scr = MAX_SCR;
        }
#else
        scr = 0;
        div >>= 1;
        if (div >= 1) {
            div -= 1;
        }
#endif

#if (CHIP_SPI_VER >= 6)
        uint32_t max_samp_delay;
#if (CHIP_SPI_VER <= 19)
        max_samp_delay = cpsdvsr * (scr + 1) - 1;
#else
        max_samp_delay = SPI_MAX_SAMPLEDELAY;
#endif
        ctrl->max_samp_delay = max_samp_delay;
        SPI_ASSERT(max_samp_delay == ctrl->max_samp_delay, "Bad SPI max samp delay: %d", max_samp_delay);
        SPI_ASSERT(cfg->samp_delay <= ctrl->max_samp_delay, "Bad SPI samp delay: %d (should <= %d)", cfg->samp_delay, ctrl->max_samp_delay);
        ctrl->samp_delay = cfg->samp_delay;
#endif
    }

    dss = cfg->tx_bits - 1;
#if (CHIP_SPI_VER == 6)
    if (dss == 31) {
        dss = 0;
    }
#endif
    ctrl->sspcr0_tx = SPI_SSPCR0_SCR(scr) |
                    (cfg->clk_delay_half ? SPI_SSPCR0_SPH : 0) |
                    (cfg->clk_polarity ? SPI_SSPCR0_SPO : 0) |
                    SPI_SSPCR0_DSS(dss);
    ctrl->sspcr1 =
#if (CHIP_SPI_VER >= 7)
                    (cfg->tx_big_endian ? SPI_SSPCR1_TX_BIG_ENDIAN : 0) |
                    (cfg->rx_big_endian ? SPI_SSPCR1_RX_BIG_ENDIAN : 0) |
                    (cfg->slave ? SPI_SSPCR1_SLAVE_ASYNC : 0) |
#endif
                    (cfg->rx_sep_line ? SPI_SSPCR1_RX_SEL_EN : 0) |
                    SPI_SSPCR1_SLAVE_ID(cfg->cs) |
#ifdef SPI_MULTI_SLAVE
                    SPI_SSPCR1_SOD |
#endif
                    (cfg->slave ? SPI_SSPCR1_MS : 0) |
                    (cfg->skip_en ? 0 : SPI_SSPCR1_SSE);
#if (CHIP_SPI_VER <= 19)
    ctrl->sspcpsr = SPI_SSPCPSR_CPSDVSR(cpsdvsr);
#else
    ctrl->sspcpsr = SPI_SSPCPSR_CPSDVSR(div);
#endif
    ctrl->sspdmacr = (cfg->dma_tx ? SPI_SSPDMACR_TXDMAE : 0) |
                     (cfg->dma_rx ? SPI_SSPDMACR_RXDMAE : 0);
    ctrl->ssprxcr_tx =
#if (CHIP_SPI_VER >= 6)
        (cfg->ext_dss_rw ? SPI_SSPRXCR_CMD_CTRL : 0) |
#endif
        0;
    if (cfg->rx_frame_bits > 0) {
        dss = cfg->rx_frame_bits - 1;
#if (CHIP_SPI_VER == 6)
        if (dss == 31) {
            dss = 0;
        }
#endif
        ctrl->sspcr0_rx = SET_BITFIELD(ctrl->sspcr0_tx, SPI_SSPCR0_DSS, dss);
        ctrl->ssprxcr_rx = ctrl->ssprxcr_tx | SPI_SSPRXCR_EN |
            SPI_SSPRXCR_OEN_POLARITY | SPI_SSPRXCR_RXBITS(cfg->rx_bits - 1);
    } else {
        dss = cfg->rx_bits - 1;
#if (CHIP_SPI_VER == 6)
        if (dss == 31) {
            dss = 0;
        }
#endif
        ctrl->sspcr0_rx = SET_BITFIELD(ctrl->sspcr0_tx, SPI_SSPCR0_DSS, dss);
        ctrl->ssprxcr_rx = ctrl->ssprxcr_tx;
    }

    return 0;
}

POSSIBLY_UNUSED
static void NOINLINE hal_spi_set_xfer_type_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, enum HAL_SPI_XFER_TYPE_T type)
{
    uint32_t sspcr0;
    uint32_t ssprxcr;

    if (type == HAL_SPI_XFER_TYPE_SEND) {
        sspcr0 = ctrl->sspcr0_tx;
        ssprxcr = ctrl->ssprxcr_tx;
    } else {
        sspcr0 = ctrl->sspcr0_rx;
        ssprxcr = ctrl->ssprxcr_rx;
    }

    spiip_w_cr0(spi[id], sspcr0);
    spiip_w_rxcr(spi[id], ssprxcr);
}

static void NOINLINE hal_spi_enable_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, enum HAL_SPI_XFER_TYPE_T type)
{
    hal_spi_set_xfer_type_id(id, ctrl, type);

    spiip_w_cr1(spi[id], ctrl->sspcr1);
    spiip_w_cpsr(spi[id], ctrl->sspcpsr);
    spiip_w_dmacr(spi[id], ctrl->sspdmacr);

#if (CHIP_SPI_VER >= 6)
    // For rx only
    if (ctrl->samp_delay) {
        spiip_w_maxdly(spi[id], ctrl->max_samp_delay);
        spiip_w_dlycr(spi[id], ctrl->samp_delay);
    } else {
        spiip_w_dlycr(spi[id], 0);
    }
#endif

    // SPI_ROM_ONLY=1: Assume spi clock uses h/w default 26M
    // Otherwise     : Configure spi clock based on ctrl->clk_sel
#ifndef SPI_ROM_ONLY
    if (clk_sel[id] != ctrl->clk_sel) {
        clk_sel[id] = ctrl->clk_sel;
        if (0) {
#ifdef PERIPH_PLL_FREQ
        } else if (ctrl->clk_sel == HAL_SPI_MOD_CLK_SEL_PLL_DIV2
#ifdef SPI_HAS_PLL_BYPASS
                || ctrl->clk_sel == HAL_SPI_MOD_CLK_SEL_PLL_BYPASS
#endif
                ) {
            POSSIBLY_UNUSED uint32_t pll_div;

#ifdef SPI_HAS_PLL_BYPASS
            pll_div = (ctrl->clk_sel == HAL_SPI_MOD_CLK_SEL_PLL_DIV2) ? 2 : 1;
#else
            pll_div = 2;
#endif
            if (0) {
#ifdef SPI_BASE
            } else if (id == HAL_SPI_ID_0) {
                hal_cmu_spi_set_div(pll_div);
#endif
#ifdef SPILCD_BASE
            } else if (id == HAL_SPI_ID_SLCD) {
                hal_cmu_slcd_set_div(pll_div);
#endif
            }
            // ISPI cannot use PLL clock
#endif
        } else {
            POSSIBLY_UNUSED enum HAL_CMU_PERIPH_FREQ_T periph_freq;

            if (0) {
#if defined(PERIPH_HAS_OSC_X4) && defined(OSC_26M_X4_AUD2BB)
            } else if (ctrl->clk_sel == HAL_SPI_MOD_CLK_SEL_OSC_X4) {
                periph_freq = HAL_CMU_PERIPH_FREQ_104M;
#endif
            } else if (ctrl->clk_sel == HAL_SPI_MOD_CLK_SEL_OSC_X2) {
                periph_freq = HAL_CMU_PERIPH_FREQ_52M;
            } else {
                periph_freq = HAL_CMU_PERIPH_FREQ_26M;
            }

            if (0) {
#ifndef NO_ISPI
            } else if (id == HAL_SPI_ID_INTERNAL) {
                hal_cmu_ispi_set_freq(periph_freq);
#endif
#ifdef SPI_BASE
            } else if (id == HAL_SPI_ID_0) {
                hal_cmu_spi_set_freq(periph_freq);
#endif
#ifdef SPILCD_BASE
            } else if (id == HAL_SPI_ID_SLCD) {
                hal_cmu_slcd_set_freq(periph_freq);
#endif
            }
        }
    }
#endif // !SPI_ROM_ONLY
}

static void hal_spi_disable_id(enum HAL_SPI_ID_T id)
{
    spiip_w_enable(spi[id], false);

#if (!defined(SPI_ROM_ONLY) && defined(SPI_DMA_ENABLE))
    if (spi_rxdma_chan[id] != HAL_DMA_CHAN_NONE) {
        hal_spi_stop_dma_recv_id_prt(id);
    }

    if (spi_txdma_chan[id] != HAL_DMA_CHAN_NONE) {
        hal_spi_stop_dma_send_id_prt(id);
    }
#endif
}

POSSIBLY_UNUSED
static int NOINLINE hal_spi_open_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CFG_T *cfg, struct HAL_SPI_CTRL_T *ctrl)
{
    int ret;
    struct HAL_SPI_CTRL_T ctrl_regs;
    bool cfg_clk = true;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);

    if (ctrl == NULL) {
        ctrl = &ctrl_regs;
    }

    ret = hal_spi_init_ctrl(cfg, ctrl);
    if (ret) {
        return ret;
    }

#ifndef SPI_ROM_ONLY
    if (!spi_init_done) {
        spi_init_done = true;
#ifdef SPI_DMA_ENABLE
        for (int i = 0; i < HAL_SPI_ID_QTY; i++) {
            spi_txdma_chan[i] = HAL_DMA_CHAN_NONE;
            spi_rxdma_chan[i] = HAL_DMA_CHAN_NONE;
        }
#endif
    }

    if (spi_cs_map[id]) {
        cfg_clk = false;
    }
    spi_cs_map[id] |= (1 << cfg->cs);
#endif

    if (cfg_clk) {
        hal_cmu_clock_enable(spi_mod[id].mod);
        hal_cmu_clock_enable(spi_mod[id].apb);
        hal_cmu_reset_clear(spi_mod[id].mod);
        hal_cmu_reset_clear(spi_mod[id].apb);
    }

    hal_spi_enable_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);

#if (CHIP_SPI_VER >= 7)
#if (SPI_DMA_TX_FIFO_LEVEL != (SPI_TX_FIFO_DEPTH / 2))
#if (CHIP_SPI_VER >= 20)
    spiip_w_txwaterlevel(spi[id], SPI_TX_FIFO_DEPTH / 2 - 1);
#else
    spiip_w_txwaterlevel(spi[id], SPI_DMA_TX_FIFO_LEVEL);
#endif
#if (SPI_DMA_RX_FIFO_LEVEL != (SPI_RX_FIFO_DEPTH / 2))
#if (CHIP_SPI_VER >= 20)
    spiip_w_rxwaterlevel(spi[id], SPI_TX_FIFO_DEPTH / 2 - 1);
#else
    spiip_w_rxwaterlevel(spi[id], SPI_DMA_RX_FIFO_LEVEL);
#endif
#endif
#endif
#endif

    return 0;
}

POSSIBLY_UNUSED
static int hal_spi_close_id(enum HAL_SPI_ID_T id, uint32_t cs)
{
    int ret = 0;
    bool cfg_clk = true;

#ifndef SPI_ROM_ONLY
    if (spi_cs_map[id] & (1 << cs)) {
        spi_cs_map[id] &= ~(1 << cs);
#if (CHIP_SPI_VER >= 2)
        if (spi_cs_map[id]) {
            cfg_clk = false;
        }
#endif
    } else {
        ret = 1;
        cfg_clk = false;
    }
#endif

    if (cfg_clk) {
        hal_spi_disable_id(id);

        hal_cmu_reset_set(spi_mod[id].apb);
        hal_cmu_reset_set(spi_mod[id].mod);
        hal_cmu_clock_disable(spi_mod[id].apb);
        hal_cmu_clock_disable(spi_mod[id].mod);
    }

    return ret;
}

static POSSIBLY_UNUSED void hal_spi_reset_module_state(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, enum HAL_SPI_XFER_TYPE_T type)
{
#if defined(CHIP_BEST1600) || defined(CHIP_BEST1603)
        // Workaround:
        // Sample delay mode might cause the increment of RX-FIFO immediately after
        // the mode is enabled, if SPI MODULE reset is cleared
        hal_cmu_reset_set(spi_mod[id].apb);
        hal_cmu_reset_set(spi_mod[id].mod);
        hal_cmu_reset_clear(spi_mod[id].apb);
#else
        // Reset SPI MODULE might cause the increment of the FIFO pointer
        hal_cmu_reset_pulse(spi_mod[id].mod);
        // Reset SPI APB will reset the FIFO pointer
        hal_cmu_reset_pulse(spi_mod[id].apb);
#endif
        // hal_spi_set_xfer_type_id() is not enough, for all the registers have been reset by APB reset
        hal_spi_enable_id(id, ctrl, type);
#if defined(CHIP_BEST1600) || defined(CHIP_BEST1603)
        hal_cmu_reset_clear(spi_mod[id].mod);
#endif
}

POSSIBLY_UNUSED
static void ISPI_API_LOC hal_spi_set_cs_id(enum HAL_SPI_ID_T id, uint32_t cs)
{
    spiip_w_cs(spi[id], cs);
}

static bool ISPI_API_LOC hal_spi_busy_id(enum HAL_SPI_ID_T id)
{
    return (spiip_r_enable(spi[id]) && spiip_r_busy(spi[id]));
}

static void ISPI_API_LOC hal_spi_enable_slave_output_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl)
{
#ifdef SPI_MULTI_SLAVE
    if (spiip_r_mstorslv(spi[id])) {
        spiip_w_slave_output(spi[id], false);
    }
#endif
}

static void ISPI_API_LOC hal_spi_disable_slave_output_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl)
{
#ifdef SPI_MULTI_SLAVE
    if (spiip_r_mstorslv(spi[id])) {
        spiip_w_slave_output(spi[id], true);
    }
#endif
}

POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_send_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    uint8_t cnt;
    uint32_t sent, value;
    int ret;
    POSSIBLY_UNUSED uint32_t slave_tx_data = 0;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);
    SPI_ASSERT((ctrl->sspdmacr & SPI_SSPDMACR_TXDMAE) == 0, "TX-DMA configured on SPI %d", id);

    cnt = get_frame_bytes(id, ctrl->sspcr0_tx);

    if (len == 0 || (len & (cnt - 1)) != 0) {
        return -1;
    }

#if (CHIP_SPI_VER >= 7 && CHIP_SPI_VER <= 19) && defined(SPI_SLAVE_ENABLE)
    if (spiip_r_mstorslv(spi[id])) {
        // Flush the TX FIFO by reset
        hal_spi_reset_module_state(id, ctrl, HAL_SPI_XFER_TYPE_SEND);
        // Avoid spi slave exiting busy state in asynchronous mode
        if (cnt == 1 && len == 1) {
            slave_tx_data = *(uint8_t *)data;
            data = &slave_tx_data;
            len = 2;
        }
    }
#endif

    sent = 0;

#if (CHIP_SPI_VER >= 8)
    spiip_w_tx_only(spi[id], true);
#endif

    hal_spi_enable_slave_output_id(id, ctrl);
    spiip_w_xfer_enable(spi[id]);

    while (sent < len) {
        if (!spiip_r_enable(spi[id])) {
            break;
        }
        if (spiip_r_txfifo_status(spi[id])) {
            value = 0;
            copy_frame_from_bytes(&value, (uint8_t *)data + sent, cnt);
            spiip_w_data(spi[id], value);
            sent += cnt;
        }
    }

    if (sent >= len) {
        ret = 0;
    } else {
        ret = 1;
    }

    while (hal_spi_busy_id(id));

    hal_spi_disable_slave_output_id(id, ctrl);

    return ret;
}

POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_recv_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    uint8_t cnt;
    uint32_t sent, recv, value;
    int ret;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);
    SPI_ASSERT((ctrl->sspdmacr & (SPI_SSPDMACR_TXDMAE | SPI_SSPDMACR_RXDMAE)) == 0, "RX/TX-DMA configured on SPI %d", id);

    cnt = get_frame_bytes(id, ctrl->sspcr0_rx);

    if (len == 0 || (len & (cnt - 1)) != 0) {
        return -1;
    }

    // Rx transaction should start from idle state
    if (spiip_r_busy(spi[id])) {
        return -11;
    }

    sent = 0;
#ifdef SPI_SLAVE_ENABLE
    if (spiip_r_mstorslv(spi[id])) {
        // No need to send data in slave mode
        sent = len;
    }
#endif
    recv = 0;

    // Flush the RX FIFO by FIFO-read (SPI clock will toggle if SPI module is reset)
    spiip_w_rxflush(spi[id], false);
    spiip_w_clearint(spi[id]);

#if (CHIP_SPI_VER >= 8)
    spiip_w_tx_only(spi[id], false);
#endif

    hal_spi_enable_slave_output_id(id, ctrl);
    spiip_w_xfer_enable(spi[id]);

    while (recv < len || sent < len) {
        if (!spiip_r_enable(spi[id])) {
            break;
        }
        if (sent < len && sent < (recv + SPI_RX_FIFO_DEPTH) && (spiip_r_txfifo_status(spi[id]))) {
            value = ~0UL;
            if (cmd) {
                copy_frame_from_bytes(&value, (uint8_t *)cmd + sent, cnt);
            }
            spiip_w_data(spi[id], value);
            sent += cnt;
        }
        if (recv < len && (spiip_r_rxfifo_status(spi[id]))) {
            value = spiip_r_data(spi[id]);
            copy_bytes_from_frame((uint8_t *)data + recv, value, cnt);
            recv += cnt;
        }
    }

    if (recv >= len && sent >= len) {
        ret = 0;
    } else {
        ret = 1;
    }

    while (hal_spi_busy_id(id));

    hal_spi_disable_slave_output_id(id, ctrl);

    return ret;
}

#if (CHIP_SPI_VER >= 7)
POSSIBLY_UNUSED
static int hal_spi_recv_only_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len)
{
    uint8_t cnt;
    uint32_t recv, value;
    int ret;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);
    SPI_ASSERT((ctrl->sspdmacr & SPI_SSPDMACR_RXDMAE) == 0, "RX-DMA configured on SPI %d", id);

    cnt = get_frame_bytes(id, ctrl->sspcr0_rx);

    if (len == 0 || (len & (cnt - 1)) != 0) {
        return -1;
    }

    // Rx transaction should start from idle state
    if (spiip_r_busy(spi[id])) {
        return -11;
    }

    recv = 0;

    // Flush the RX FIFO by FIFO-read (SPI clock will toggle if SPI module is reset)
    spiip_w_rxflush(spi[id], false);
    spiip_w_clearint(spi[id]);

#if (CHIP_SPI_VER >= 8)
    spiip_w_tx_only(spi[id], false);
#endif

    value = len / cnt;
    spiip_w_rxonly(spi[id], value, true);

    hal_spi_enable_slave_output_id(id, ctrl);
    spiip_w_xfer_enable(spi[id]);

    while (recv < len) {
        if (!spiip_r_enable(spi[id])) {
            break;
        }
        if (recv < len && (spiip_r_rxfifo_status(spi[id]))) {
            value = spiip_r_data(spi[id]);
            copy_bytes_from_frame((uint8_t *)data + recv, value, cnt);
            recv += cnt;
        }
    }

    if (recv >= len) {
        ret = 0;
    } else {
        ret = 1;
    }

    while (hal_spi_busy_id(id));

    spiip_w_rxonly(spi[id], 0, false);

    hal_spi_disable_slave_output_id(id, ctrl);

    return ret;
}
#endif // (CHIP_SPI_VER >= 7)

#ifdef SPI_ROM_ONLY

#ifndef NO_ISPI
//------------------------------------------------------------
// ISPI ROM functions
//------------------------------------------------------------

int hal_ispi_rom_open(const struct HAL_SPI_CFG_T *cfg)
{
    SPI_ASSERT(cfg->tx_bits == cfg->rx_bits && cfg->rx_frame_bits == 0, "ISPI_ROM: Bad bits cfg");

    return hal_spi_open_id(HAL_SPI_ID_INTERNAL, cfg, &ispi_ctrl);
}

void hal_ispi_rom_activate_cs(uint32_t cs)
{
    SPI_ASSERT(cs < MAX_SPI_CS_QTY, "ISPI_ROM: SPI cs bad: %d", cs);

    hal_spi_set_cs_id(HAL_SPI_ID_INTERNAL, cs);
}

int hal_ispi_rom_enable_ctrl(const struct HAL_SPI_CTRL_T *ctrl)
{
    hal_spi_enable_id(HAL_SPI_ID_INTERNAL, ctrl, HAL_SPI_XFER_TYPE_SEND);
    return 0;
}

int hal_ispi_rom_restore_ctrl(void)
{
    hal_spi_enable_id(HAL_SPI_ID_INTERNAL, &ispi_ctrl, HAL_SPI_XFER_TYPE_SEND);
    return 0;
}

int hal_ispi_rom_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_INTERNAL);
}

int hal_ispi_rom_send(const void *data, uint32_t len)
{
    return hal_spi_send_id(HAL_SPI_ID_INTERNAL, &ispi_ctrl, data, len);
}

int hal_ispi_rom_recv(const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id(HAL_SPI_ID_INTERNAL, &ispi_ctrl, cmd, data, len);
}

int hal_ispi_rom_send_ex(const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    return hal_spi_send_id(HAL_SPI_ID_INTERNAL, ctrl, data, len);
}

int hal_ispi_rom_recv_ex(const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id(HAL_SPI_ID_INTERNAL, ctrl, cmd, data, len);
}

#ifdef SPIPHY_BASE
//------------------------------------------------------------
// SPI PHY ROM functions
//------------------------------------------------------------

int hal_spiphy_rom_open(const struct HAL_SPI_CFG_T *cfg)
{
    SPI_ASSERT(cfg->tx_bits == cfg->rx_bits && cfg->rx_frame_bits == 0, "SPIPHY_ROM: Bad bits cfg");

    return hal_spi_open_id(HAL_SPI_ID_PHY, cfg, &spiphy_ctrl);
}

int hal_spiphy_rom_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_PHY);
}

int hal_spiphy_rom_send(const void *data, uint32_t len)
{
    return hal_spi_send_id(HAL_SPI_ID_PHY, &spiphy_ctrl, data, len);
}

int hal_spiphy_rom_recv(const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id(HAL_SPI_ID_PHY, &spiphy_ctrl, cmd, data, len);
}

void hal_spiphy_rom_activate_cs(uint32_t cs)
{
    SPI_ASSERT(cs < MAX_SPI_CS_QTY, "SPIPHY_ROM: SPI cs bad: %d", cs);

    hal_spi_set_cs_id(HAL_SPI_ID_PHY, cs);
}
#endif

#endif // !NO_ISPI

#else // !SPI_ROM_ONLY

POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_send_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    ret = hal_spi_send_id(id, ctrl, data, len);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}

POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_recv_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    ret = hal_spi_recv_id(id, ctrl, cmd, data, len);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}

POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_recv_id_prt_xt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_RECV);
    ret = hal_spi_recv_id(id, ctrl, cmd, data, len);
    hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}

#if (CHIP_SPI_VER >= 7)
POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_recv_only_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    ret = hal_spi_recv_only_id(id, ctrl, data, len);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}

POSSIBLY_UNUSED
static int ISPI_API_LOC hal_spi_recv_only_id_prt_xt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_RECV);
    ret = hal_spi_recv_only_id(id, ctrl, data, len);
    hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}
#endif // (CHIP_SPI_VER >= 7)

POSSIBLY_UNUSED
static int hal_spi_activate_cs_id(enum HAL_SPI_ID_T id, uint32_t cs)
{
    struct HAL_SPI_CTRL_T *ctrl = NULL;

    SPI_ASSERT(cs < HAL_SPI_CS_QTY, "SPI cs bad: %d", cs);
    SPI_ASSERT(spi_cs_map[id] & (1 << cs), "SPI cs not opened: %d", cs);

#if (CHIP_SPI_VER >= 2)
    if (0) {
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        spi0_cs = cs;
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        spilcd_cs = cs;
#endif
    }
#endif

    if (0) {
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        ctrl = &spi0_ctrl[spi0_cs];
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        ctrl = &spilcd_ctrl[spilcd_cs];
#endif
    }
    if (ctrl) {
        hal_spi_enable_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);
    }

    return 0;
}

POSSIBLY_UNUSED
static void hal_spi_get_ctrl_id(enum HAL_SPI_ID_T id, struct HAL_SPI_CTRL_T *ctrl)
{
    // TODO: Zero *ctrl

    // Only get paramters used by hal_spi_enable_id() with HAL_SPI_XFER_TYPE_SEND
    ctrl->sspcr0_tx = spiip_r_cr0(spi[id]);
    ctrl->ssprxcr_tx = spiip_r_rxcr(spi[id]);
    ctrl->sspcr1 = spiip_r_cr1(spi[id]);
    ctrl->sspcpsr = spiip_r_cpsr(spi[id]);
    ctrl->sspdmacr = spiip_r_dmacr(spi[id]);
#if (CHIP_SPI_VER >= 6)
   ctrl->samp_delay = spiip_r_sampledly(spi[id]);
    if (ctrl->samp_delay) {
        ctrl->max_samp_delay = spiip_r_srcnt(spi[id]);
    }
#endif
    ctrl->clk_sel = clk_sel[id];
}

POSSIBLY_UNUSED
static int hal_spi_enable_and_send_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    int ret;
    struct HAL_SPI_CTRL_T saved;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_get_ctrl_id(id, &saved);
    hal_spi_enable_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);
    ret = hal_spi_send_id(id, ctrl, data, len);
    hal_spi_enable_id(id, &saved, HAL_SPI_XFER_TYPE_SEND);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}

POSSIBLY_UNUSED
static int hal_spi_enable_and_recv_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    int ret;
    struct HAL_SPI_CTRL_T saved;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_get_ctrl_id(id, &saved);
    hal_spi_enable_id(id, ctrl, HAL_SPI_XFER_TYPE_RECV);
    ret = hal_spi_recv_id(id, ctrl, cmd, data, len);
    hal_spi_enable_id(id, &saved, HAL_SPI_XFER_TYPE_SEND);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}

#if (CHIP_SPI_VER >= 7)
POSSIBLY_UNUSED
static int hal_spi_enable_and_recv_only_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len)
{
    int ret;
    struct HAL_SPI_CTRL_T saved;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_get_ctrl_id(id, &saved);
    hal_spi_enable_id(id, ctrl, HAL_SPI_XFER_TYPE_RECV);
    ret = hal_spi_recv_only_id(id, ctrl, data, len);
    hal_spi_enable_id(id, &saved, HAL_SPI_XFER_TYPE_SEND);

    mutex_flag_unlock(&in_use[id]);

    return ret;
}
#endif

#ifdef SPI_DMA_ENABLE
static void hal_spi_txdma_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    enum HAL_SPI_ID_T id;
    uint32_t lock;
    struct HAL_SPI_CTRL_T *ctrl = NULL;

    lock = int_lock();
    for (id = (enum HAL_SPI_ID_T)0; id < HAL_SPI_ID_QTY; id++) {
        if (spi_txdma_chan[id] == chan) {
            spi_txdma_chan[id] = HAL_DMA_CHAN_NONE;
            break;
        }
    }
    int_unlock(lock);

    if (id >= HAL_SPI_ID_QTY) {
        return;
    }

    hal_gpdma_free_chan(chan);

    if (0) {
        // ISPI has the same config for both recv and send
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        ctrl = &spi0_ctrl[spi0_cs];
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        ctrl = &spilcd_ctrl[spilcd_cs];
#endif
    }
    if (ctrl) {
        hal_spi_disable_slave_output_id(id, ctrl);
    }

    mutex_flag_unlock(&in_use[id]);

    if (spi_txdma_handler[id]) {
        spi_txdma_handler[id](error);
    }
}

static int hal_spi_dma_send_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len,
                               struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    uint8_t cnt;
    uint32_t dcnt = 0;
    int ret = 0;
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_WIDTH_T dma_width;
    uint32_t lock;
    enum HAL_DMA_PERIPH_T dst_periph = HAL_DMA_PERIPH_NULL;
    POSSIBLY_UNUSED uint32_t slave_tx_data = 0;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);
    SPI_ASSERT((ctrl->sspdmacr & SPI_SSPDMACR_TXDMAE), "TX-DMA not configured on SPI %d", id);

    cnt = get_frame_bytes(id, ctrl->sspcr0_tx);

    if ((len & (cnt - 1)) != 0) {
        return -1;
    }
    if (((uint32_t)data & (cnt - 1)) != 0) {
        return -2;
    }
    if (desc && desc_cnt) {
        dcnt = (len / cnt + HAL_DMA_MAX_DESC_XFER_SIZE - 1) / HAL_DMA_MAX_DESC_XFER_SIZE;
        if (dcnt > desc_cnt) {
            return -21;
        }
    }

    if (0) {
#ifndef NO_ISPI
    } else if (id == HAL_SPI_ID_INTERNAL) {
        dst_periph = HAL_GPDMA_ISPI_TX;
#endif
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        dst_periph = HAL_GPDMA_SPI_TX;
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        dst_periph = HAL_GPDMA_SPILCD_TX;
#endif
    } else {
        return -3;
    }

    // Tx transaction should start from idle state for SPI mode 1 and 3 (SPH=1)
    if (spiip_r_sph(spi[id]) && spiip_r_busy(spi[id])) {
        return -4;
    }

#if (CHIP_SPI_VER >= 7 && CHIP_SPI_VER <20) && defined(SPI_SLAVE_ENABLE)
    if (ctrl->sspcr1 & SPI_SSPCR1_MS) {
        // Flush the TX FIFO by reset
        hal_spi_reset_module_state(id, ctrl, HAL_SPI_XFER_TYPE_SEND);
        // Avoid spi slave exiting busy state in asynchronous mode
        if (cnt == 1 && len == 1) {
            slave_tx_data = *(uint8_t *)data;
            data = &slave_tx_data;
            len = 2;
        }
    }
#endif

    spi_txdma_handler[id] = handler;

    lock = int_lock();
    if (spi_txdma_chan[id] != HAL_DMA_CHAN_NONE) {
        ret = -5;
        goto _unlock;
    }
    spi_txdma_chan[id] = hal_gpdma_get_chan(dst_periph, HAL_DMA_HIGH_PRIO);
    if (spi_txdma_chan[id] == HAL_DMA_CHAN_NONE) {
        ret = -6;
        goto _unlock;
    }
_unlock:
    int_unlock(lock);

    if (ret) {
        return ret;
    }

    if (cnt == 1) {
        dma_width = HAL_DMA_WIDTH_BYTE;
    } else if (cnt == 2) {
        dma_width = HAL_DMA_WIDTH_HALFWORD;
    } else {
        dma_width = HAL_DMA_WIDTH_WORD;
    }

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.ch = spi_txdma_chan[id];
    dma_cfg.dst = 0; // useless
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.dst_periph = dst_periph;
    dma_cfg.dst_width = dma_width;
    dma_cfg.handler = handler ? hal_spi_txdma_handler : NULL;
    dma_cfg.src = (uint32_t)data;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_16;
    //dma_cfg.src_periph = HAL_GPDMA_PERIPH_QTY; // useless
    dma_cfg.src_tsize = len / cnt;
    dma_cfg.src_width = dma_width;
    dma_cfg.try_burst = 0;
    dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;

    if (desc && dcnt > 1) {
        uint32_t i;
        int tc_irq = 0;

        for (i = 0; i < dcnt - 1; i++) {
            dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
            ret = hal_dma_init_desc(&desc[i], &dma_cfg, &desc[i + 1], tc_irq);
            if (ret != HAL_DMA_OK) {
                ret = -31;
                goto _exit;
            }
            dma_cfg.src += HAL_DMA_MAX_DESC_XFER_SIZE * cnt;
        }
        dma_cfg.src_tsize = len / cnt - HAL_DMA_MAX_DESC_XFER_SIZE * i;
        if (handler) {
            tc_irq = 1;
        }
        ret = hal_dma_init_desc(&desc[i], &dma_cfg, NULL, tc_irq);
        if (ret != HAL_DMA_OK) {
            ret = -32;
            goto _exit;
        }
    }

#if (CHIP_SPI_VER >= 8)
    spiip_w_tx_only(spi[id], true);
#endif

    hal_spi_enable_slave_output_id(id, ctrl);
    spiip_w_xfer_enable(spi[id]);

    if (desc && dcnt > 1) {
        dma_ret = hal_dma_sg_start(desc, &dma_cfg);
    } else {
        dma_ret = hal_dma_start(&dma_cfg);
    }
    if (dma_ret != HAL_DMA_OK) {
        ret = -7;
        goto _exit;
    }

    if (handler == NULL) {
        uint8_t ch;

        while ((spiip_r_enable(spi[id])) &&
            (ch = spi_txdma_chan[id]) != HAL_DMA_CHAN_NONE &&
            hal_gpdma_chan_busy(ch));

        if (!spiip_r_enable(spi[id])) {
            // SPI is disabled
            ret = -10;
        }
        if (spi_txdma_chan[id] == HAL_DMA_CHAN_NONE) {
            // DMA is stopped
            ret = -11;
        }
    }

_exit:
    if (ret || handler == NULL) {
        lock = int_lock();
        if (spi_txdma_chan[id] != HAL_DMA_CHAN_NONE) {
            hal_gpdma_free_chan(spi_txdma_chan[id]);
            spi_txdma_chan[id] = HAL_DMA_CHAN_NONE;
        }
        int_unlock(lock);

        while (hal_spi_busy_id(id));
        hal_spi_disable_slave_output_id(id, ctrl);
    }

    return ret;
}

POSSIBLY_UNUSED
static int hal_spi_dma_send_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len,
                                   struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    ret = hal_spi_dma_send_id(id, ctrl, data, len, desc, desc_cnt, handler);

    if (ret || handler == NULL) {
        mutex_flag_unlock(&in_use[id]);
    }

    return ret;
}

static void hal_spi_stop_dma_send_id_prt(enum HAL_SPI_ID_T id)
{
    uint32_t lock;
    uint8_t tx_chan;
    bool has_hdlr = false;
    struct HAL_SPI_CTRL_T *ctrl = NULL;

    lock = int_lock();
    tx_chan = spi_txdma_chan[id];
    spi_txdma_chan[id] = HAL_DMA_CHAN_NONE;
    has_hdlr = (spi_txdma_handler[id] != NULL);
    int_unlock(lock);

    if (tx_chan == HAL_DMA_CHAN_NONE) {
        return;
    }

    hal_gpdma_cancel(tx_chan);
    hal_gpdma_free_chan(tx_chan);

    if (0) {
        // ISPI has the same config for both recv and send
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        ctrl = &spi0_ctrl[spi0_cs];
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        ctrl = &spilcd_ctrl[spilcd_cs];
#endif
    }
    if (ctrl) {
        while (hal_spi_busy_id(id));
        hal_spi_disable_slave_output_id(id, ctrl);
    }

    if (has_hdlr) {
        mutex_flag_unlock(&in_use[id]);
    }
}

static void hal_spi_rxdma_handler(uint8_t chan, uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
    enum HAL_SPI_ID_T id;
    uint32_t lock;
    uint8_t tx_chan = HAL_DMA_CHAN_NONE;
    struct HAL_SPI_CTRL_T *ctrl = NULL;

    lock = int_lock();
    for (id = (enum HAL_SPI_ID_T)0; id < HAL_SPI_ID_QTY; id++) {
        if (spi_rxdma_chan[id] == chan) {
            tx_chan = spi_txdma_chan[id];
            spi_rxdma_chan[id] = HAL_DMA_CHAN_NONE;
            spi_txdma_chan[id] = HAL_DMA_CHAN_NONE;
            break;
        }
    }
    int_unlock(lock);

    if (id >= HAL_SPI_ID_QTY) {
        return;
    }

    hal_gpdma_free_chan(chan);
    if (tx_chan != HAL_DMA_CHAN_NONE) {
        hal_gpdma_cancel(tx_chan);
        hal_gpdma_free_chan(tx_chan);
    }

    if (0) {
        // ISPI has the same config for both recv and send
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        ctrl = &spi0_ctrl[spi0_cs];
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        ctrl = &spilcd_ctrl[spilcd_cs];
#endif
    }
    if (ctrl) {
        if (tx_chan != HAL_DMA_CHAN_NONE) {
            hal_spi_disable_slave_output_id(id, ctrl);
        }
        hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);
    }
#if (CHIP_SPI_VER >= 7)
    spiip_w_rxonly(spi[id], 0, false);
#endif
    mutex_flag_unlock(&in_use[id]);

    if (spi_rxdma_handler[id]) {
        spi_rxdma_handler[id](error);
    }
}

static int hal_spi_dma_recv_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len,
                               struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    uint8_t cnt;
    uint32_t dcnt = 0;
    int ret = 0;
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_WIDTH_T dma_width;
    uint32_t lock;
    enum HAL_DMA_PERIPH_T src_periph = HAL_DMA_PERIPH_NULL;
    enum HAL_DMA_PERIPH_T dst_periph = HAL_DMA_PERIPH_NULL;
    bool slave;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);
    SPI_ASSERT((ctrl->sspdmacr & (SPI_SSPDMACR_TXDMAE | SPI_SSPDMACR_RXDMAE)) ==
        (SPI_SSPDMACR_TXDMAE | SPI_SSPDMACR_RXDMAE), "RX/TX-DMA not configured on SPI %d", id);

    cnt = get_frame_bytes(id, ctrl->sspcr0_rx);

    if (((uint32_t)cmd & (cnt - 1)) != 0) {
        return -1;
    }
    if (((uint32_t)data & (cnt - 1)) != 0) {
        return -2;
    }
    if ((len & (cnt - 1)) != 0) {
        return -3;
    }

    if (0) {
#ifndef NO_ISPI
    } else if (id == HAL_SPI_ID_INTERNAL) {
        src_periph = HAL_GPDMA_ISPI_RX;
        dst_periph = HAL_GPDMA_ISPI_TX;
#endif
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        src_periph = HAL_GPDMA_SPI_RX;
        dst_periph = HAL_GPDMA_SPI_TX;
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        src_periph = HAL_GPDMA_SPILCD_RX;
        dst_periph = HAL_GPDMA_SPILCD_TX;
#endif
    } else {
        return -4;
    }

    spi_rxdma_handler[id] = handler;

    // Rx transaction should start from idle state
    if (spiip_r_busy(spi[id])) {
        return -5;
    }

    slave = false;
#ifdef SPI_SLAVE_ENABLE
    if (spiip_r_mstorslv(spi[id])) {
        slave = true;
    }
#endif

    if (desc && desc_cnt) {
        dcnt = (len / cnt + HAL_DMA_MAX_DESC_XFER_SIZE - 1) / HAL_DMA_MAX_DESC_XFER_SIZE;
        if (slave) {
            if (dcnt > desc_cnt) {
                return -21;
            }
        } else {
            if (dcnt * 2 > desc_cnt) {
                return -22;
            }
        }
    }

    lock = int_lock();
    if (spi_txdma_chan[id] != HAL_DMA_CHAN_NONE || spi_rxdma_chan[id] != HAL_DMA_CHAN_NONE) {
        ret = -6;
        goto _unlock;
    }
    spi_rxdma_chan[id] = hal_gpdma_get_chan(src_periph, HAL_DMA_HIGH_PRIO);
    if (spi_rxdma_chan[id] == HAL_DMA_CHAN_NONE) {
        ret = -7;
        goto _unlock;
    }
    if (!slave) {
        spi_txdma_chan[id] = hal_gpdma_get_chan(dst_periph, HAL_DMA_HIGH_PRIO);
        if (spi_txdma_chan[id] == HAL_DMA_CHAN_NONE) {
            hal_gpdma_free_chan(spi_rxdma_chan[id]);
            spi_rxdma_chan[id] = HAL_DMA_CHAN_NONE;
            ret = -8;
            goto _unlock;
        }
    }
_unlock:
    int_unlock(lock);

    if (ret) {
        return ret;
    }

    if (cnt == 1) {
        dma_width = HAL_DMA_WIDTH_BYTE;
    } else if (cnt == 2) {
        dma_width = HAL_DMA_WIDTH_HALFWORD;
    } else {
        dma_width = HAL_DMA_WIDTH_WORD;
    }

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.ch = spi_rxdma_chan[id];
    dma_cfg.dst = (uint32_t)data;
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_16;
    //dma_cfg.dst_periph = HAL_GPDMA_PERIPH_QTY; // useless
    dma_cfg.dst_width = dma_width;
    dma_cfg.handler = handler ? hal_spi_rxdma_handler : NULL;
    dma_cfg.src = 0; // useless
    dma_cfg.src_periph = src_periph;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_tsize = len / cnt;
    dma_cfg.src_width = dma_width;
    dma_cfg.try_burst = 0;
    dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;

    if (desc && dcnt > 1) {
        uint32_t i;
        int tc_irq = 0;

        for (i = 0; i < dcnt - 1; i++) {
            dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
            ret = hal_dma_init_desc(&desc[i], &dma_cfg, &desc[i + 1], tc_irq);
            if (ret != HAL_DMA_OK) {
                ret = -31;
                goto _exit;
            }
            dma_cfg.dst += HAL_DMA_MAX_DESC_XFER_SIZE * cnt;
        }
        dma_cfg.src_tsize = len / cnt - HAL_DMA_MAX_DESC_XFER_SIZE * i;
        if (handler) {
            tc_irq = 1;
        }
        ret = hal_dma_init_desc(&desc[i], &dma_cfg, NULL, tc_irq);
        if (ret != HAL_DMA_OK) {
            ret = -32;
            goto _exit;
        }
    }

    // Flush the RX FIFO by FIFO-read (SPI clock will toggle if SPI module is reset)
    spiip_w_rxflush(spi[id], true);
    spiip_w_clearint(spi[id]);

#ifdef SPI_SLAVE_ENABLE
    if (slave) {
        spiip_w_xfer_enable(spi[id]);
    }
#endif

    if (desc && dcnt > 1) {
        dma_ret = hal_dma_sg_start(desc, &dma_cfg);
    } else {
        dma_ret = hal_dma_start(&dma_cfg);
    }
    if (dma_ret != HAL_DMA_OK) {
        ret = -9;
        goto _exit;
    }

    if (!slave) {
        if (cmd == NULL) {
            cmd = data;
            memset(data, 0xff, len);
        }
        dma_cfg.ch = spi_txdma_chan[id];
        dma_cfg.dst = 0; // useless
        dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
        dma_cfg.dst_periph = dst_periph;
        dma_cfg.dst_width = dma_width;
        dma_cfg.handler = NULL;
        dma_cfg.src = (uint32_t)cmd;
        dma_cfg.src_bsize = HAL_DMA_BSIZE_16;
        //dma_cfg.src_periph = HAL_GPDMA_PERIPH_QTY; // useless
        dma_cfg.src_tsize = len / cnt;
        dma_cfg.src_width = dma_width;
        dma_cfg.try_burst = 0;
        dma_cfg.type = HAL_DMA_FLOW_M2P_DMA;

        if (desc && dcnt > 1) {
            uint32_t i;

            for (i = 0; i < dcnt - 1; i++) {
                dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
                ret = hal_dma_init_desc(&desc[dcnt + i], &dma_cfg, &desc[dcnt + i + 1], 0);
                if (ret != HAL_DMA_OK) {
                    ret = -31;
                    goto _exit;
                }
                dma_cfg.src += HAL_DMA_MAX_DESC_XFER_SIZE * cnt;
            }
            dma_cfg.src_tsize = len / cnt - HAL_DMA_MAX_DESC_XFER_SIZE * i;
            ret = hal_dma_init_desc(&desc[dcnt + i], &dma_cfg, NULL, 0);
            if (ret != HAL_DMA_OK) {
                ret = -32;
                goto _exit;
            }
        }

#if (CHIP_SPI_VER >= 8)
        spiip_w_tx_only(spi[id], false);
#endif

        hal_spi_enable_slave_output_id(id, ctrl);
        spiip_w_xfer_enable(spi[id]);

        if (desc && dcnt > 1) {
            dma_ret = hal_dma_sg_start(&desc[dcnt], &dma_cfg);
        } else {
            dma_ret = hal_dma_start(&dma_cfg);
        }
        if (dma_ret != HAL_DMA_OK) {
            ret = -10;
            goto _exit;
        }
    }

    if (handler == NULL) {
        uint8_t ch;

        while ((spiip_r_enable(spi[id])) &&
            (ch = spi_rxdma_chan[id]) != HAL_DMA_CHAN_NONE &&
            hal_gpdma_chan_busy(ch));

        if (!spiip_r_enable(spi[id])) {
            // SPI is disabled
            ret = -10;
        }
        if (spi_rxdma_chan[id] == HAL_DMA_CHAN_NONE) {
            // DMA is stopped
            ret = -11;
        }
    }

_exit:
    if (ret || handler == NULL) {
        lock = int_lock();
        if (spi_txdma_chan[id] != HAL_DMA_CHAN_NONE) {
            hal_gpdma_cancel(spi_txdma_chan[id]);
            hal_gpdma_free_chan(spi_txdma_chan[id]);
            spi_txdma_chan[id] = HAL_DMA_CHAN_NONE;
        }
        int_unlock(lock);

        while (hal_spi_busy_id(id));
        hal_spi_disable_slave_output_id(id, ctrl);

        lock = int_lock();
        if (spi_rxdma_chan[id] != HAL_DMA_CHAN_NONE) {
            hal_gpdma_cancel(spi_rxdma_chan[id]);
            hal_gpdma_free_chan(spi_rxdma_chan[id]);
            spi_rxdma_chan[id] = HAL_DMA_CHAN_NONE;
        }
        int_unlock(lock);
    }

    return ret;
}

POSSIBLY_UNUSED
static int hal_spi_dma_recv_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    ret = hal_spi_dma_recv_id(id, ctrl, cmd, data, len, NULL, 0, handler);

    if (ret || handler == NULL) {
        mutex_flag_unlock(&in_use[id]);
    }

    return ret;
}

POSSIBLY_UNUSED
static int hal_spi_dma_recv_id_prt_xt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len,
                                      struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_RECV);

    ret = hal_spi_dma_recv_id(id, ctrl, cmd, data, len, desc, desc_cnt, handler);

    if (ret || handler == NULL) {
        hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);

        mutex_flag_unlock(&in_use[id]);
    }

    return ret;
}

#if (CHIP_SPI_VER >= 7)
static int hal_spi_dma_recv_only_id(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len,
                                    struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    uint8_t cnt;
    uint32_t dcnt = 0;
    int ret = 0;
    enum HAL_DMA_RET_T dma_ret;
    struct HAL_DMA_CH_CFG_T dma_cfg;
    enum HAL_DMA_WIDTH_T dma_width;
    uint32_t lock;
    enum HAL_DMA_PERIPH_T src_periph = HAL_DMA_PERIPH_NULL;

    //SPI_ASSERT(id < HAL_SPI_ID_QTY, invalid_id, id);
    SPI_ASSERT((ctrl->sspdmacr & SPI_SSPDMACR_RXDMAE) == SPI_SSPDMACR_RXDMAE,
        "RX-DMA not configured on SPI %d", id);

    cnt = get_frame_bytes(id, ctrl->sspcr0_rx);

    if (((uint32_t)data & (cnt - 1)) != 0) {
        return -2;
    }
    if ((len & (cnt - 1)) != 0) {
        return -3;
    }
    if (desc && desc_cnt) {
        dcnt = (len / cnt + HAL_DMA_MAX_DESC_XFER_SIZE - 1) / HAL_DMA_MAX_DESC_XFER_SIZE;
        if (dcnt > desc_cnt) {
            return -21;
        }
    }

    if (0) {
#ifndef NO_ISPI
    } else if (id == HAL_SPI_ID_INTERNAL) {
        src_periph = HAL_GPDMA_ISPI_RX;
#endif
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        src_periph = HAL_GPDMA_SPI_RX;
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        src_periph = HAL_GPDMA_SPILCD_RX;
#endif
    } else {
        return -4;
    }

    spi_rxdma_handler[id] = handler;

    // Rx transaction should start from idle state
    if (spiip_r_busy(spi[id])) {
        return -5;
    }

    lock = int_lock();
    if (spi_rxdma_chan[id] != HAL_DMA_CHAN_NONE) {
        ret = -6;
        goto _unlock;
    }
    spi_rxdma_chan[id] = hal_gpdma_get_chan(src_periph, HAL_DMA_HIGH_PRIO);
    if (spi_rxdma_chan[id] == HAL_DMA_CHAN_NONE) {
        ret = -7;
        goto _unlock;
    }
_unlock:
    int_unlock(lock);

    if (ret) {
        return ret;
    }

    if (cnt == 1) {
        dma_width = HAL_DMA_WIDTH_BYTE;
    } else if (cnt == 2) {
        dma_width = HAL_DMA_WIDTH_HALFWORD;
    } else {
        dma_width = HAL_DMA_WIDTH_WORD;
    }

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.ch = spi_rxdma_chan[id];
    dma_cfg.dst = (uint32_t)data;
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_16;
    //dma_cfg.dst_periph = HAL_GPDMA_PERIPH_QTY; // useless
    dma_cfg.dst_width = dma_width;
    dma_cfg.handler = handler ? hal_spi_rxdma_handler : NULL;
    dma_cfg.src = 0; // useless
    dma_cfg.src_periph = src_periph;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_tsize = len / cnt;
    dma_cfg.src_width = dma_width;
    dma_cfg.try_burst = 0;
    dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;

    if (desc && dcnt > 1) {
        uint32_t i;
        int tc_irq = 0;

        for (i = 0; i < dcnt - 1; i++) {
            dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
            ret = hal_dma_init_desc(&desc[i], &dma_cfg, &desc[i + 1], tc_irq);
            if (ret != HAL_DMA_OK) {
                ret = -31;
                goto _exit;
            }
            dma_cfg.dst += HAL_DMA_MAX_DESC_XFER_SIZE * cnt;
        }
        dma_cfg.src_tsize = len / cnt - HAL_DMA_MAX_DESC_XFER_SIZE * i;
        if (handler) {
            tc_irq = 1;
        }
        ret = hal_dma_init_desc(&desc[i], &dma_cfg, NULL, tc_irq);
        if (ret != HAL_DMA_OK) {
            ret = -32;
            goto _exit;
        }
    }

    // Flush the RX FIFO by FIFO-read (SPI clock will toggle if SPI module is reset)
    spiip_w_rxflush(spi[id], true);
    spiip_w_clearint(spi[id]);

#if (CHIP_SPI_VER >= 8)
    spiip_w_tx_only(spi[id], false);
#endif
    spiip_w_rxonly(spi[id], dma_cfg.src_tsize, true);

    spiip_w_xfer_enable(spi[id]);

    if (desc && dcnt > 1) {
        dma_ret = hal_dma_sg_start(desc, &dma_cfg);
    } else {
        dma_ret = hal_dma_start(&dma_cfg);
    }
    if (dma_ret != HAL_DMA_OK) {
        ret = -9;
        goto _exit;
    }

    if (handler == NULL) {
        uint8_t ch;

        while ((spiip_r_enable(spi[id])) &&
            (ch = spi_rxdma_chan[id]) != HAL_DMA_CHAN_NONE &&
            hal_gpdma_chan_busy(ch));

        spiip_w_rxonly(spi[id], 0, false);

        if (!spiip_r_enable(spi[id])) {
            // SPI is disabled
            ret = -10;
        }
        if (spi_rxdma_chan[id] == HAL_DMA_CHAN_NONE) {
            // DMA is stopped
            ret = -11;
        }
    }

_exit:
    if (ret || handler == NULL) {
        lock = int_lock();
        if (spi_rxdma_chan[id] != HAL_DMA_CHAN_NONE) {
            hal_gpdma_cancel(spi_rxdma_chan[id]);
            hal_gpdma_free_chan(spi_rxdma_chan[id]);
            spi_rxdma_chan[id] = HAL_DMA_CHAN_NONE;
        }
        int_unlock(lock);
    }

    return ret;
}

POSSIBLY_UNUSED
static int hal_spi_dma_recv_only_id_prt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    ret = hal_spi_dma_recv_only_id(id, ctrl, data, len, NULL, 0, handler);

    if (ret || handler == NULL) {
        mutex_flag_unlock(&in_use[id]);
    }

    return ret;
}

POSSIBLY_UNUSED
static int hal_spi_dma_recv_only_id_prt_xt(enum HAL_SPI_ID_T id, const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len,
                                           struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    int ret;

    if (mutex_flag_lock(&in_use[id])) {
        return -31;
    }

    hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_RECV);

    ret = hal_spi_dma_recv_only_id(id, ctrl, data, len, desc, desc_cnt, handler);

    if (ret || handler == NULL) {
        hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);

        mutex_flag_unlock(&in_use[id]);
    }

    return ret;
}
#endif // (CHIP_SPI_VER >= 7)

POSSIBLY_UNUSED
static uint32_t hal_spi_get_dma_recv_addr_id(enum HAL_SPI_ID_T id)
{
    uint32_t lock;
    uint32_t addr;
    int i;

    addr = 0;

    lock = int_lock();
    if (spi_rxdma_chan[id] != HAL_DMA_CHAN_NONE) {
        for (i = 0; i < 2; i++) {
            addr = hal_dma_get_cur_dst_addr(spi_rxdma_chan[id]);
            if (addr) {
                break;
            }
        }
    }
    int_unlock(lock);

    return addr;
}

static void hal_spi_stop_dma_recv_id_prt(enum HAL_SPI_ID_T id)
{
    uint32_t lock;
    uint8_t rx_chan, tx_chan;
    bool has_hdlr = false;
    struct HAL_SPI_CTRL_T *ctrl = NULL;

    lock = int_lock();
    rx_chan = spi_rxdma_chan[id];
    spi_rxdma_chan[id] = HAL_DMA_CHAN_NONE;
    tx_chan = spi_txdma_chan[id];
    spi_txdma_chan[id] = HAL_DMA_CHAN_NONE;
    has_hdlr = (spi_rxdma_handler[id] != NULL);
    int_unlock(lock);

    if (rx_chan == HAL_DMA_CHAN_NONE && tx_chan == HAL_DMA_CHAN_NONE) {
        return;
    }

    if (rx_chan != HAL_DMA_CHAN_NONE) {
        hal_gpdma_cancel(rx_chan);
        hal_gpdma_free_chan(rx_chan);
    }
    if (tx_chan != HAL_DMA_CHAN_NONE) {
        hal_gpdma_cancel(tx_chan);
        hal_gpdma_free_chan(tx_chan);
    }

    if (0) {
        // ISPI has the same config for both recv and send
#ifdef SPI_BASE
    } else if (id == HAL_SPI_ID_0) {
        ctrl = &spi0_ctrl[spi0_cs];
#endif
#ifdef SPILCD_BASE
    } else if (id == HAL_SPI_ID_SLCD) {
        ctrl = &spilcd_ctrl[spilcd_cs];
#endif
    }
    if (ctrl) {
        if (tx_chan != HAL_DMA_CHAN_NONE) {
            while (hal_spi_busy_id(id));
            hal_spi_disable_slave_output_id(id, ctrl);
        }
        hal_spi_set_xfer_type_id(id, ctrl, HAL_SPI_XFER_TYPE_SEND);
    }

    if (has_hdlr) {
#if (CHIP_SPI_VER >= 7)
        spiip_w_rxonly(spi[id], 0, false);
#endif
        mutex_flag_unlock(&in_use[id]);
    }
}
#endif

#ifndef NO_ISPI
//------------------------------------------------------------
// ISPI functions
//------------------------------------------------------------

int BOOT_TEXT_FLASH_LOC hal_ispi_open(const struct HAL_SPI_CFG_T *cfg)
{
    SPI_ASSERT(cfg->tx_bits == cfg->rx_bits && cfg->rx_frame_bits == 0, "ISPI: Bad bits cfg");

    return hal_spi_open_id(HAL_SPI_ID_INTERNAL, cfg, &ispi_ctrl);
}

int hal_ispi_close(uint32_t cs)
{
    return hal_spi_close_id(HAL_SPI_ID_INTERNAL, cs);
}

void ISPI_API_LOC hal_ispi_activate_cs(uint32_t cs)
{
    SPI_ASSERT(cs < MAX_SPI_CS_QTY, "ISPI: SPI cs bad: %d", cs);

    hal_spi_set_cs_id(HAL_SPI_ID_INTERNAL, cs);
}

int ISPI_API_LOC hal_ispi_enable_ctrl(const struct HAL_SPI_CTRL_T *ctrl)
{
    hal_spi_enable_id(HAL_SPI_ID_INTERNAL, ctrl, HAL_SPI_XFER_TYPE_SEND);
    return 0;
}

int ISPI_API_LOC hal_ispi_restore_ctrl(void)
{
    hal_spi_enable_id(HAL_SPI_ID_INTERNAL, &ispi_ctrl, HAL_SPI_XFER_TYPE_SEND);
    return 0;
}

int hal_ispi_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_INTERNAL);
}

int ISPI_API_LOC hal_ispi_send(const void *data, uint32_t len)
{
    // ISPI access from hal_analogif has been protected by int_lock()
    return hal_spi_send_id(HAL_SPI_ID_INTERNAL, &ispi_ctrl, data, len);
}

int ISPI_API_LOC hal_ispi_recv(const void *cmd, void *data, uint32_t len)
{
    // ISPI access from hal_analogif has been protected by int_lock()
    return hal_spi_recv_id(HAL_SPI_ID_INTERNAL, &ispi_ctrl, cmd, data, len);
}

int ISPI_API_LOC hal_ispi_send_ex(const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    return hal_spi_send_id(HAL_SPI_ID_INTERNAL, ctrl, data, len);
}

int ISPI_API_LOC hal_ispi_recv_ex(const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id(HAL_SPI_ID_INTERNAL, ctrl, cmd, data, len);
}

#ifdef SPI_DMA_ENABLE
int hal_ispi_dma_send(const void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_send_id_prt(HAL_SPI_ID_INTERNAL, &ispi_ctrl, data, len, NULL, 0, handler);
}

int hal_ispi_dma_recv(const void *cmd, void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_id_prt(HAL_SPI_ID_INTERNAL, &ispi_ctrl, cmd, data, len, handler);
}

void hal_ispi_stop_dma_send(void)
{
    hal_spi_stop_dma_send_id_prt(HAL_SPI_ID_INTERNAL);
}

void hal_ispi_stop_dma_recv(void)
{
    hal_spi_stop_dma_recv_id_prt(HAL_SPI_ID_INTERNAL);
}
#endif
#endif // !NO_ISPI

#ifdef SPI_BASE
//------------------------------------------------------------
// SPI peripheral functions
//------------------------------------------------------------

int hal_spi_open(const struct HAL_SPI_CFG_T *cfg)
{
    int ret;
    uint32_t lock;

    if (cfg->cs >= HAL_SPI_CS_QTY) {
        return -1;
    }

    lock = int_lock();

    ret = hal_spi_open_id(HAL_SPI_ID_0, cfg, &spi0_ctrl[cfg->cs]);

#if (CHIP_SPI_VER >= 2)
    if (ret == 0) {
        spi0_cs = cfg->cs;
    }
#endif

    int_unlock(lock);

    return ret;
}

int hal_spi_close(uint32_t cs)
{
    int ret;
    uint32_t lock;

    lock = int_lock();

    ret = hal_spi_close_id(HAL_SPI_ID_0, cs);

#if (CHIP_SPI_VER >= 2)
    if (ret == 0 && spi0_cs == cs) {
        uint32_t lowest_cs;

        lowest_cs = get_lsb_pos(spi_cs_map[HAL_SPI_ID_0]);
        if (lowest_cs < HAL_SPI_CS_QTY) {
            hal_spi_activate_cs_id(HAL_SPI_ID_0, lowest_cs);
        } else {
            lowest_cs = HAL_SPI_CS_0;
        }
        spi0_cs = lowest_cs;
    }
#endif

    int_unlock(lock);

    return ret;
}

int hal_spi_activate_cs(uint32_t cs)
{
    return hal_spi_activate_cs_id(HAL_SPI_ID_0, cs);
}

int hal_spi_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_0);
}

int hal_spi_send(const void *data, uint32_t len)
{
    return hal_spi_send_id_prt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], data, len);
}

int hal_spi_recv(const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id_prt_xt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], cmd, data, len);
}

#if (CHIP_SPI_VER >= 7)
int hal_spi_recv_only(void *data, uint32_t len)
{
    return hal_spi_recv_only_id_prt_xt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], data, len);
}
#endif

#ifdef SPI_DMA_ENABLE
int hal_spi_dma_send(const void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_send_id_prt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], data, len, NULL, 0, handler);
}

int hal_spi_dma_send_desc(const void *data, uint32_t len, struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_send_id_prt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], data, len, desc, desc_cnt, handler);
}

int hal_spi_dma_recv(const void *cmd, void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_id_prt_xt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], cmd, data, len, NULL, 0, handler);
}

int hal_spi_dma_recv_desc(const void *cmd, void *data, uint32_t len, struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_id_prt_xt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], cmd, data, len, desc, desc_cnt, handler);
}

#if (CHIP_SPI_VER >= 7)
int hal_spi_dma_recv_only(void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_only_id_prt_xt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], data, len, NULL, 0, handler);
}

int hal_spi_dma_recv_only_desc(void *data, uint32_t len, struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_only_id_prt_xt(HAL_SPI_ID_0, &spi0_ctrl[spi0_cs], data, len, desc, desc_cnt, handler);
}
#endif

void hal_spi_stop_dma_send(void)
{
    hal_spi_stop_dma_send_id_prt(HAL_SPI_ID_0);
}

uint32_t hal_spi_get_dma_recv_addr(void)
{
    return hal_spi_get_dma_recv_addr_id(HAL_SPI_ID_0);
}

void hal_spi_stop_dma_recv(void)
{
    hal_spi_stop_dma_recv_id_prt(HAL_SPI_ID_0);
}
#endif

int hal_spi_enable_and_send(const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    return hal_spi_enable_and_send_id_prt(HAL_SPI_ID_0, ctrl, data, len);
}

int hal_spi_enable_and_recv(const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    return hal_spi_enable_and_recv_id_prt(HAL_SPI_ID_0, ctrl, cmd, data, len);
}

#if (CHIP_SPI_VER >= 7)
int hal_spi_enable_and_recv_only(const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len)
{
    return hal_spi_enable_and_recv_only_id_prt(HAL_SPI_ID_0, ctrl, data, len);
}
#endif
#endif // SPI_BASE

#ifdef SPILCD_BASE
//------------------------------------------------------------
// SPI LCD functions
//------------------------------------------------------------

int hal_spilcd_open(const struct HAL_SPI_CFG_T *cfg)
{
    int ret;
    uint32_t lock;

    if (cfg->cs >= HAL_SPI_CS_QTY) {
        return -1;
    }

    lock = int_lock();

    ret = hal_spi_open_id(HAL_SPI_ID_SLCD, cfg, &spilcd_ctrl[cfg->cs]);

#if (CHIP_SPI_VER >= 2)
    if (ret == 0) {
        spilcd_cs = cfg->cs;
    }
#endif

    int_unlock(lock);

    return ret;
}

int hal_spilcd_close(uint32_t cs)
{
    int ret;
    uint32_t lock;

    lock = int_lock();

    ret = hal_spi_close_id(HAL_SPI_ID_SLCD, cs);

#if (CHIP_SPI_VER >= 2)
    if (ret == 0 && spilcd_cs == cs) {
        uint32_t lowest_cs;

        lowest_cs = get_lsb_pos(spi_cs_map[HAL_SPI_ID_SLCD]);
        if (lowest_cs < HAL_SPI_CS_QTY) {
            hal_spi_activate_cs_id(HAL_SPI_ID_SLCD, lowest_cs);
        } else {
            lowest_cs = HAL_SPI_CS_0;
        }
        spilcd_cs = lowest_cs;
    }
#endif

    int_unlock(lock);

    return ret;
}

int hal_spilcd_activate_cs(uint32_t cs)
{
    return hal_spi_activate_cs_id(HAL_SPI_ID_SLCD, cs);
}

int hal_spilcd_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_SLCD);
}

int hal_spilcd_send(const void *data, uint32_t len)
{
    return hal_spi_send_id_prt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], data, len);
}

int hal_spilcd_recv(const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id_prt_xt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], cmd, data, len);
}

#if (CHIP_SPI_VER >= 7)
int hal_spilcd_recv_only(void *data, uint32_t len)
{
    return hal_spi_recv_only_id_prt_xt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], data, len);
}
#endif

#ifdef SPI_DMA_ENABLE
int hal_spilcd_dma_send(const void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_send_id_prt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], data, len, NULL, 0, handler);
}

int hal_spilcd_dma_send_desc(const void *data, uint32_t len, struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_send_id_prt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], data, len, desc, desc_cnt, handler);
}

int hal_spilcd_dma_recv(const void *cmd, void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_id_prt_xt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], cmd, data, len, NULL, 0, handler);
}

int hal_spilcd_dma_recv_desc(const void *cmd, void *data, uint32_t len, struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_id_prt_xt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], cmd, data, len, desc, desc_cnt, handler);
}

#if (CHIP_SPI_VER >= 7)
int hal_spilcd_dma_recv_only(void *data, uint32_t len, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_only_id_prt_xt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], data, len, NULL, 0, handler);
}

int hal_spilcd_dma_recv_only_desc(void *data, uint32_t len, struct HAL_DMA_DESC_T *desc, uint32_t desc_cnt, HAL_SPI_DMA_HANDLER_T handler)
{
    return hal_spi_dma_recv_only_id_prt_xt(HAL_SPI_ID_SLCD, &spilcd_ctrl[spilcd_cs], data, len, desc, desc_cnt, handler);
}
#endif

void hal_spilcd_stop_dma_send(void)
{
    hal_spi_stop_dma_send_id_prt(HAL_SPI_ID_SLCD);
}

uint32_t hal_spilcd_get_dma_recv_addr(void)
{
    return hal_spi_get_dma_recv_addr_id(HAL_SPI_ID_SLCD);
}

void hal_spilcd_stop_dma_recv(void)
{
    hal_spi_stop_dma_recv_id_prt(HAL_SPI_ID_SLCD);
}
#endif

int hal_spilcd_set_data_mode(void)
{
    if (mutex_flag_lock(&in_use[HAL_SPI_ID_SLCD])) {
        return -31;
    }

    spiip_w_data_mode(spi[HAL_SPI_ID_SLCD]);

    mutex_flag_unlock(&in_use[HAL_SPI_ID_SLCD]);
    return 0;
}

int hal_spilcd_set_cmd_mode(void)
{
    if (mutex_flag_lock(&in_use[HAL_SPI_ID_SLCD])) {
        return -31;
    }

    spiip_w_cmd_mode(spi[HAL_SPI_ID_SLCD]);

    mutex_flag_unlock(&in_use[HAL_SPI_ID_SLCD]);
    return 0;
}

int hal_spilcd_enable_and_send(const struct HAL_SPI_CTRL_T *ctrl, const void *data, uint32_t len)
{
    return hal_spi_enable_and_send_id_prt(HAL_SPI_ID_SLCD, ctrl, data, len);
}

int hal_spilcd_enable_and_recv(const struct HAL_SPI_CTRL_T *ctrl, const void *cmd, void *data, uint32_t len)
{
    return hal_spi_enable_and_recv_id_prt(HAL_SPI_ID_SLCD, ctrl, cmd, data, len);
}

#if (CHIP_SPI_VER >= 7)
int hal_spilcd_enable_and_recv_only(const struct HAL_SPI_CTRL_T *ctrl, void *data, uint32_t len)
{
    return hal_spi_enable_and_recv_only_id_prt(HAL_SPI_ID_SLCD, ctrl, data, len);
}
#endif
#endif // SPILCD_BASE

#if defined(SPIPHY_BASE) && !defined(NO_ISPI)
//------------------------------------------------------------
// SPI PHY functions
//------------------------------------------------------------

int hal_spiphy_open(const struct HAL_SPI_CFG_T *cfg)
{
    SPI_ASSERT(cfg->tx_bits == cfg->rx_bits && cfg->rx_frame_bits == 0, "SPIPHY: Bad bits cfg");

    return hal_spi_open_id(HAL_SPI_ID_PHY, cfg, &spiphy_ctrl);
}

int hal_spiphy_close(uint32_t cs)
{
    return hal_spi_close_id(HAL_SPI_ID_PHY, cs);
}

void hal_spiphy_activate_cs(uint32_t cs)
{
    SPI_ASSERT(cs < HAL_SPI_CS_QTY, "SPIPHY: SPI cs bad: %d", cs);

    hal_spi_set_cs_id(HAL_SPI_ID_PHY, cs);
}

int hal_spiphy_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_PHY);
}

int hal_spiphy_send(const void *data, uint32_t len)
{
    // SPIPHY access from hal_phyif has been protected by int_lock()
    return hal_spi_send_id(HAL_SPI_ID_PHY, &spiphy_ctrl, data, len);
}

int hal_spiphy_recv(const void *cmd, void *data, uint32_t len)
{
    // SPIPHY access from hal_phyif has been protected by int_lock()
    return hal_spi_recv_id(HAL_SPI_ID_PHY, &spiphy_ctrl, cmd, data, len);
}
#endif // SPIPHY_BASE

#ifdef SPIDPD_BASE
//------------------------------------------------------------
// SPI DPD functions
//------------------------------------------------------------

int hal_spidpd_open(const struct HAL_SPI_CFG_T *cfg)
{
    SPI_ASSERT(cfg->rx_frame_bits == 0, "SPIDPD: Bad bits cfg");

    return hal_spi_open_id(HAL_SPI_ID_DPD, cfg, &spidpd_ctrl);
}

int hal_spidpd_close(uint32_t cs)
{
    return hal_spi_close_id(HAL_SPI_ID_DPD, cs);
}

void hal_spidpd_activate_cs(uint32_t cs)
{
    SPI_ASSERT(cs < HAL_SPI_CS_QTY, "SPIDPD: SPI cs bad: %d", cs);

    hal_spi_set_cs_id(HAL_SPI_ID_DPD, cs);
}

int hal_spidpd_busy(void)
{
    return hal_spi_busy_id(HAL_SPI_ID_DPD);
}

int hal_spidpd_send(const void *data, uint32_t len)
{
    return hal_spi_send_id_prt(HAL_SPI_ID_DPD, &spidpd_ctrl, data, len);
}

int hal_spidpd_recv(const void *cmd, void *data, uint32_t len)
{
    return hal_spi_recv_id_prt_xt(HAL_SPI_ID_DPD, &spidpd_ctrl, cmd, data, len);
}
#endif // SPIDPD_BASE

#ifdef CORE_SLEEP_POWER_DOWN
void SRAM_TEXT_LOC hal_spi_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_SPI_ID_T id;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (id = (enum HAL_SPI_ID_T)0; id < HAL_SPI_ID_QTY; id++) {
#if !defined(NO_ISPI) && defined(CHIP_ROLE_CP)
        if (id == HAL_SPI_ID_INTERNAL) {
            continue;
        }
#endif
        if (spi_cs_map[id]) {
            spiip_w_sleep_reg(spi[id], saved_spi_regs, id);
        }
    }
}

void SRAM_TEXT_LOC hal_spi_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_SPI_ID_T id;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (id = (enum HAL_SPI_ID_T)0; id < HAL_SPI_ID_QTY; id++) {
#if !defined(NO_ISPI) && defined(CHIP_ROLE_CP)
        if (id == HAL_SPI_ID_INTERNAL) {
            continue;
        }
#endif
        if (spi_cs_map[id]) {
            spiip_w_wakeup_reg(spi[id], saved_spi_regs, id);
        }
    }
}
#endif

#endif // !SPI_ROM_ONLY

