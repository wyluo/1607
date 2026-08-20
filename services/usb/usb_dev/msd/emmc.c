/***************************************************************************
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
 ***************************************************************************/
#include "stdio.h"
#include "string.h"
#include "cmsis_os.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_timer.h"
#include "emmc_config.h"
#include "sdhci.h"
#include "sdhci_emphy.h"
#include "card.h"
#include "host.h"
#include "error.h"

#ifdef EMMC_ENABLE

static struct mmc_host emmc_gloable_op;
osSemaphoreDef(msd_device_emmc_wait_done);
static osSemaphoreId emmc_wait_done_id = NULL;

void msd_emmc_get_info(uint32_t *sector_count, uint32_t *sector_size)
{
    struct mmc_card_info card_info;
    get_card_info(&card_info);
    *sector_count = card_info.blocknbr;
    *sector_size = card_info.blocksize;
}

int msd_emmc_read(uint32_t start_block, uint32_t block_count, uint8_t *dest)
{
    int ret;
    ret = read_card_blks_dma_mode(&emmc_gloable_op, start_block, (void *)dest, block_count);
    if(ret == 0) {
        osSemaphoreWait(emmc_wait_done_id, osWaitForever);
        return 0;
    } else {
        return -1;
    }
}

int msd_emmc_write(uint32_t start_block, uint32_t block_count, uint8_t *dest)
{
    int ret;
    ret = write_card_blks_dma_mode(&emmc_gloable_op, start_block, (void *)dest, block_count);
    if(ret == 0) {
        osSemaphoreWait(emmc_wait_done_id, osWaitForever);
        return 0;
    } else {
        return -1;
    }
}

static void emmc_host_error(enum EMMC_HOST_ERR error)
{
    TRACE(0, "ret: 0x%d", error);
}

static void emmc_host_dma_done(void)
{
    if (emmc_wait_done_id)
        osSemaphoreRelease(emmc_wait_done_id);
}

static void emmc_delay(uint32_t ms)
{
    hal_sys_timer_delay(MS_TO_TICKS(ms));;
}

static struct emmc_config emmc_cfg = {
    /*pmu*/
    .vmin_begin = 1800,

    /*test*/
    .controller = DEV_TYPE_EMMC,
    .test_id = SDHCI_DATA_XFER_TEST,
    .subtest_id = 0,
    .real_card = 1,

    /*platform*/
    .src_region = 0,
    .dst_region = 0,
    .aligned = 4,

    .rst_pin = HAL_IOMUX_PIN_P3_6,
    /* BES EVB Core Board V1.2/1.3... */
    .pwr_3p3_pin = HAL_IOMUX_PIN_PMU_P2_3,
    .pwr_1p8_pin = HAL_IOMUX_PIN_PMU_P2_1,
    .pwr_on_level = 1,

    .clk_drv = 2,
    .cmd_drv = 2,
    .dat_drv = 2,
    .vcc_main = 1800,

    /*data transfer*/
    .blksz = CARD_BLOCK_LENGTH,        // max 4095
    .blks = 65536 / CARD_BLOCK_LENGTH, // max 65535

    .card_offset = 0,
    .seed = 0x12345678,
    .pattern = MMC_DATA_PATTERN_RANDOM,

    /*host mode*/
    .dma_mode = MM4_SDMA,
    .dma_bdry = MM4_HOST_DMA_BDRY_512KB,
    .auto_cmd_type = MM4_AUTO_CMD12, // SDMA does not support AutoCMD23
    .desc_type = ADMA2_DESC_FIXED_SZ,
    .desc_sz = CARD_BLOCK_LENGTH,
    .desc_nr = 1,

#ifdef EMMC_DDR_MODE
#if defined(EMMC_USE_PLL)
    .timing = HS400,
    .khz = F_HS400,
#else
    .timing = DDR52,
    .khz = F_DDR52,
#endif
#else
#if defined(EMMC_USE_PLL)
    .timing = HS200,
    .khz = F_HS200,
#elif defined(EMMC_HS_MODE)
    .timing = SDR52,
    .khz = F_SDR52,
#else
    .timing = DS,
    .khz = F_DS,
#endif
#endif

    .width = MMC_8BIT_WIDTH,
    .voltage = 1800,
    .strobe = 0, // 0 or 1 can, the software will automatically modify the value
    // according to the parameters of the EMMC.
    .quirks = MMC_QUIRKS_HW_TUNING | MMC_QUIRKS_PERFORMANCE,

    /*delay*/
    .delay = emmc_delay,

    /*callback*/
    .emmc_host_error = emmc_host_error,
    .emmc_host_dma_done = emmc_host_dma_done,
};

static void emmc_rst_pwr_pin_init(struct mmc_host *host)
{
    struct emmc_config *cfg;
    struct HAL_IOMUX_PIN_FUNCTION_MAP iomux[] = {
        {0, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    cfg = (struct emmc_config *)host->private;

    // emmc reset pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->rst_pin) < HAL_IOMUX_PIN_NUM) {
        iomux[0].pin = (enum HAL_IOMUX_PIN_T)(cfg->rst_pin);
        hal_iomux_init(iomux, ARRAY_SIZE(iomux));
    }

    if ((enum HAL_IOMUX_PIN_T)(cfg->rst_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        hal_gpio_pin_set_dir((enum HAL_IOMUX_PIN_T)(cfg->rst_pin), HAL_GPIO_DIR_OUT, 1);
    }

    // emmc 3.3v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < HAL_IOMUX_PIN_NUM) {
        iomux[0].pin = (enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin);
        hal_iomux_init(iomux, ARRAY_SIZE(iomux));
    }

    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin), HAL_GPIO_DIR_OUT, 1);
    }

    // emmc 1.8v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < HAL_IOMUX_PIN_NUM) {
        iomux[0].pin = (enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin);
        hal_iomux_init(iomux, ARRAY_SIZE(iomux));
    }

    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin), HAL_GPIO_DIR_OUT, 1);
    }
}

static void emmc_poweron_device(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    // emmc 3.3v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        } else {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        }
    }

    // emmc 1.8v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        } else {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        }
    }
}

static void emmc_reset_device(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->rst_pin));
    hal_sys_timer_delay_us(5);
    hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->rst_pin));
}

int msd_emmc_card_open(void)
{

    int ret = MMC_NO_ERR;

    struct mmc_host *host = &emmc_gloable_op;
    struct emmc_config *cfg;

    if (emmc_wait_done_id == NULL) {
        emmc_wait_done_id = osSemaphoreCreate(osSemaphore(msd_device_emmc_wait_done), 0);
    }

    memset((void *)host, 0, sizeof(struct mmc_host));
    host->id = emmc_cfg.controller;
    host->dma_mode = emmc_cfg.dma_mode;
    host->auto_cmd_type = emmc_cfg.auto_cmd_type;
    host->dma_bdry = emmc_cfg.dma_bdry;
    host->desc_sz = emmc_cfg.desc_sz;
    host->desc_nr = emmc_cfg.desc_nr;
    host->desc_type = emmc_cfg.desc_type;
    host->blksz = emmc_cfg.blksz;
    host->blks = emmc_cfg.blks;
    host->quirks = emmc_cfg.quirks;
    host->strobe = emmc_cfg.strobe;
    host->vmin_begin = emmc_cfg.vmin_begin;
    host->delay = emmc_cfg.delay;
    host->speed_mode = emmc_cfg.timing;
    host->emmc_host_error = emmc_cfg.emmc_host_error;
    host->emmc_host_dma_done = emmc_cfg.emmc_host_dma_done;
    host->private = (void *)&emmc_cfg;

    cfg = (struct emmc_config *)host->private;

    emmc_rst_pwr_pin_init(host);
    emmc_poweron_device(host);
    emmc_reset_device(host);

    hal_sys_timer_delay(MS_TO_TICKS(3));//Wait for emmc to power on and stabilize

    ret = sdhci_platform_init(true, host);
    if (ret != MMC_NO_ERR) {
        return ret;
    }

    ret = sdhci_host_init(true, host);
    if (ret != MMC_NO_ERR) {
        return ret;
    }

    ret = detect_card(host);
    if (ret != MMC_NO_ERR) {
        return ret;
    }

    ret = init_card(host);
    if (ret != MMC_NO_ERR) {
        return ret;
    }

    ret = config_card(host, cfg->timing, cfg->khz, cfg->width);
    if (ret != MMC_NO_ERR) {
        return ret;
    }

    return ret;
}

static void emmc_poweroff_device(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    // emmc 3.3v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        } else {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        }
    }

    // emmc 1.8v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < HAL_IOMUX_PIN_PMU_NUM) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        } else {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        }
    }
}


static void emmc_reset_pin_pull_down(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;
    hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->rst_pin));
}

void msd_emmc_card_close(void)
{
    struct mmc_host *host = &emmc_gloable_op;
    emmc_poweroff_device(host);
    emmc_reset_pin_pull_down(host);
    sdhci_host_init(false, host);   //close emmc controller
    sdhci_host_emphy_close(NULL);   //close phy
}

#endif
