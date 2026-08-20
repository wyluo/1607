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
#include "string.h"
#include "stdlib.h"
#include "core.h"
#include "host.h"
#include "card.h"
#include "error.h"
#include "sdhci.h"
#include "card_mmc.h"
#include "card_sdio.h"
#include "sdhci_emphy.h"
#include "hal_iomux.h"
#include "hal_gpio.h"
#include "hal_trace.h"
#include "partition.h"
#include "heap_api.h"
#include "gpt.h"
#include "rsa.h"
#include "boot_info.h"
#include "file_header.h"

#if 0
    #define LOADER_TRACE(s, ...)      TRACE(0, s , ##__VA_ARGS__)
#else
    #define LOADER_TRACE(s, ...)      TRACE_DUMMY(0, s , ##__VA_ARGS__)
#endif

#if 1
    #define LOADER_ERROR(s, ...)      TRACE(0, s , ##__VA_ARGS__)
#else
    #define LOADER_ERROR(s, ...)      TRACE_DUMMY(0, s , ##__VA_ARGS__)
#endif

#if defined(CHIP_BEST2009)
#define GPIO_PIN_NUM_MAX    HAL_IOMUX_PIN_NUM
#else
#define GPIO_PIN_NUM_MAX    HAL_IOMUX_PIN_PMU_NUM
#endif

/* Used for temporary buffer */
#define TEMP_BUF_ADDR       (0x84000000U)

struct secure_boot_struct_t {
    struct boot_struct_t boot_struct;           /* OEM pub key and its signature */
    struct code_sig_struct_t code_sig_struct;   /* image signature */
    struct norflash_cfg_struct_t norflash_cfg;  /* only for norflash cfg */
    struct code_ver_struct_t code_ver_struct;   /* image version for anti-rollback */
    uint32_t ext_hdr_magic;                     /* identification of the extended version structure */
    uint64_t load_addr;                         /* image load address */
    uint8_t  padding[0];                        /* padding bytes */
} __attribute__((aligned(8)));

static void emmc_delay(uint32_t ms)
{
    hal_sys_timer_delay(MS_TO_TICKS(ms));
}

static struct emmc_config emmc_cfg = {
    /*pmu*/
    .vmin_begin = 1800,
    .controller = DEV_TYPE_EMMC,
    .real_card = 1,

    /*platform*/
    .src_region = 0,
    .dst_region = 0,
    .aligned = 4,

    .rst_pin = HAL_IOMUX_PIN_P7_1,
    .pwr_3p3_pin = GPIO_PIN_NUM_MAX,
    .pwr_1p8_pin = GPIO_PIN_NUM_MAX,
    .pwr_on_level = 1,

    .clk_drv = 2,
    .cmd_drv = 2,
    .dat_drv = 2,
    .vcc_main = 1800,

    /*data transfer*/
    .blksz = CARD_BLOCK_LENGTH,
    .card_offset = 0,
    .seed = 0x12345678,
    .pattern = MMC_DATA_PATTERN_RANDOM,

    /*host mode*/
    .dma_mode = MM4_SDMA,
    .dma_bdry = MM4_HOST_DMA_BDRY_512KB,
    .auto_cmd_type = MM4_AUTO_CMD12,//SDMA does not support AutoCMD23
    .desc_type = ADMA2_DESC_FIXED_SZ,
    .desc_sz = ADMA2_DESC_MAX_LEN,
    .desc_nr = 1,
    .clk_gating_en = 1,
    .resp_polling_mode = 1,

    /*bus io*/
#ifdef EMMC_USE_PLL
    .timing = HS200,
    .khz = F_HS200,
#else
    .timing = DS,
    .khz = F_DS,
#endif

    .width = MMC_8BIT_WIDTH,
    .voltage = 1800,
    .strobe = 0,//0 or 1 can, the software will automatically modify the value according to the parameters of the EMMC.
    .quirks = MMC_QUIRKS_HW_TUNING | MMC_QUIRKS_PERFORMANCE,

    /*delay*/
    .delay = emmc_delay,

    /*callback*/
    .emmc_host_dma_done = NULL,
};

static void emmc_rst_pwr_pin_init(struct mmc_host *host)
{
    struct emmc_config *cfg;
    struct HAL_IOMUX_PIN_FUNCTION_MAP iomux[] = {
        {HAL_IOMUX_PIN_NUM, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    cfg = (struct emmc_config *)host->private;
    //emmc reset pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->rst_pin) < HAL_IOMUX_PIN_NUM) {
        iomux[0].pin = (enum HAL_IOMUX_PIN_T)(cfg->rst_pin);
        hal_iomux_init(iomux, ARRAY_SIZE(iomux));
    } else if ((enum HAL_IOMUX_PIN_T)(cfg->rst_pin) < GPIO_PIN_NUM_MAX) {
        //pmu gpio does not require hal_iomux_init
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)(cfg->rst_pin), HAL_GPIO_DIR_OUT, 1);
    }

    //emmc 3.3v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < HAL_IOMUX_PIN_NUM) {
        iomux[0].pin = (enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin);
        hal_iomux_init(iomux, ARRAY_SIZE(iomux));
    } else if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < GPIO_PIN_NUM_MAX) {
        //pmu gpio does not require hal_iomux_init
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin), HAL_GPIO_DIR_OUT, 0);
    }

    //emmc 1.8v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < HAL_IOMUX_PIN_NUM) {
        iomux[0].pin = (enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin);
        hal_iomux_init(iomux, ARRAY_SIZE(iomux));
    } else if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < GPIO_PIN_NUM_MAX) {
        //pmu gpio does not require hal_iomux_init
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin), HAL_GPIO_DIR_OUT, 0);
    }
}

static void emmc_poweron_device(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    //emmc 3.3v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < GPIO_PIN_NUM_MAX) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        } else {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        }
    }

    //emmc 1.8v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < GPIO_PIN_NUM_MAX) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        } else {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        }
    }

    LOADER_TRACE("%s: done", __FUNCTION__);
}

static void emmc_reset_pin_pull_down(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->rst_pin));

    LOADER_TRACE("%s: done", __FUNCTION__);
}

static void emmc_reset_pin_pull_up(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->rst_pin));

    LOADER_TRACE("%s: done", __FUNCTION__);
}

static void emmc_reset_device(struct mmc_host *host)
{
    emmc_reset_pin_pull_down(host);
    hal_sys_timer_delay(US_TO_TICKS(30));
    emmc_reset_pin_pull_up(host);

    LOADER_TRACE("%s: done", __FUNCTION__);
}

static void emmc_poweroff_device(struct mmc_host *host)
{
    struct emmc_config *cfg;
    cfg = (struct emmc_config *)host->private;

    //emmc 3.3v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_3p3_pin) < GPIO_PIN_NUM_MAX) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        } else {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_3p3_pin));
        }
    }

    //emmc 1.8v power contrl pin
    if ((enum HAL_IOMUX_PIN_T)(cfg->pwr_1p8_pin) < GPIO_PIN_NUM_MAX) {
        if (cfg->pwr_on_level) {
            hal_gpio_pin_clr((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        } else {
            hal_gpio_pin_set((enum HAL_GPIO_PIN_T)(cfg->pwr_1p8_pin));
        }
    }

    LOADER_TRACE("%s: done", __FUNCTION__);
}

static int emmc_open(struct mmc_host *host)
{
    int ret = MMC_NO_ERR;
    struct emmc_config *cfg;

    emmc_rst_pwr_pin_init(host);
    emmc_poweron_device(host);
    emmc_reset_device(host);
    host->delay(1);//Wait for emmc to power on and stabilize

    ret = sdhci_platform_init(true, host);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: sdhci platform init failed, %d", __FUNCTION__, ret);
        return ret;
    }

    ret = sdhci_host_init(true, host);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: sdhci host init failed, %d", __FUNCTION__, ret);
        return ret;
    }

    ret = detect_card(host);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: detect card failed, %d", __FUNCTION__, ret);
        return ret;
    }

    ret = init_card(host);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: init card failed, %d", __FUNCTION__, ret);
        return ret;
    }

    cfg = (struct emmc_config *)host->private;
    ret = config_card(host, cfg->timing, cfg->khz, cfg->width);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: config card failed, %d", __FUNCTION__, ret);
        return ret;
    }

    switch (host->speed_mode) {
        case DS:
            LOADER_ERROR("EMMC DS mode");
            break;
        case SDR52:
            LOADER_ERROR("EMMC SDR52 mode");
            break;
        case DDR26:
            LOADER_ERROR("EMMC DDR26 mode");
            break;
        case DDR52:
            LOADER_ERROR("EMMC DDR52 mode");
            break;
        case HS25:
            LOADER_ERROR("EMMC HS25 mode");
            break;
        case HS50:
            LOADER_ERROR("EMMC HS50 mode");
            break;
        case HS100:
            LOADER_ERROR("EMMC HS100 mode");
            break;
        case HS200:
            LOADER_ERROR("EMMC HS200 mode");
            break;
        case HS400:
            LOADER_ERROR("EMMC HS400 mode");
            break;
        case EHS400:
            LOADER_ERROR("EMMC EHS400 mode");
            break;
        default:
            break;
    }

    return ret;
}

static int emmc_close(struct mmc_host *host)
{
    int ret = MMC_NO_ERR;

    emmc_poweroff_device(host);     //close emmc device
    emmc_reset_pin_pull_down(host); //reset pin pull down

    ret = sdhci_host_init(false, host);//close emmc controller
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: sdhci host init failed, %d", __FUNCTION__, ret);
        return ret;
    }

    ret = sdhci_host_emphy_close(NULL);//close phy
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: sdhci host emphy close failed, %d", __FUNCTION__, ret);
        return ret;
    }

    return ret;
}

static int verify_rsa_signature(int eng_en, const unsigned char *key, const unsigned char *sig,
                                const unsigned char *data, unsigned int len)
{
    int ret;

#if (MAX_SIG_LEN < RSANUMBYTES)
#error "Invalid signature configuration"
#endif

    ret = RSA_verify(eng_en, (const RSAPublicKey *)key, sig, RSANUMBYTES, data, len);
    if (ret == 0) {
        return 1;
    }

    return 0;
}

static int verify_signature(int eng_en, unsigned int type, const unsigned char *key,
                            const unsigned char *sig, const unsigned char *data, unsigned int len)
{
    return verify_rsa_signature(eng_en, key, sig, data, len);
}

static int verify_secure_boot_struct(const void *data, unsigned int len, int check_sig, const unsigned char *key)
{
    struct boot_struct_t *boot;

    if (len < (sizeof(struct boot_struct_t))) {
        return -1000;
    }

    boot = (struct boot_struct_t *)data;
    if (boot->hdr.magic != HEADER_MAGIC_NUMBER) {
        LOADER_ERROR("Bad secure boot struct magic: 0x%08X", boot->hdr.magic);
        return -1001;
    }
    if ((boot->hdr.flag & BOOT_STRUCT_FLAG_SECURE_BOOT) == 0) {
        LOADER_ERROR("Bad secure boot struct flag");
        return -1002;
    }

    if (check_sig) {
        int ret;
        ret = verify_signature(0, SECURE_BOOT_SIG_RSA, key, &((struct boot_struct_t *)data)->sig[0],
                               BOOT_STRUCT_OFFSET_TO_SIGN(data), BOOT_STRUCT_LEN_TO_SIGN);
        if (ret) {
            LOADER_ERROR("Failed to verify vendor key");
            return -1003;
        }
    }

    return 0;
}

static int verify_image_signature(const struct sys_boot_info *bootinfo, const char *image, const unsigned char *key)
{
    int ret = 0;
    struct secure_boot_struct_t *header;

    /* check bootinfo magic number */
    if (bootinfo->magic != BOOT_INFO_MAGIC_NUMBER) {
        LOADER_ERROR("bootinfo information error");
        return -100;
    }

    /* check the flag to decide whether to verify */
    if (bootinfo->verify_sign_en == DONT_VERIFY_SIGN_MAGIC_NUMBER) {
        LOADER_ERROR("Not secure boot mode, no code verification");
        return ret;
    } else {
        if (bootinfo->verify_sign_en != VERIFY_SIGN_MAGIC_NUMBER) {
            LOADER_ERROR("bootinfo verify sign magic number error");
            return -101;
        } else {
            LOADER_ERROR("secure boot mode, start verification...");
        }
    }

    /* verify pub key */
    header = (struct secure_boot_struct_t *)image;
    ret = verify_secure_boot_struct((const uint8_t *)&header->boot_struct, sizeof(struct boot_struct_t), 1, key);
    if (ret) {
        LOADER_ERROR("Failed to verify secure boot struct: %d", ret);
        return -102;
    } else {
        LOADER_ERROR("verification of secure boot struct successful");
    }

    if (header->code_sig_struct.code_size < sizeof(struct norflash_cfg_struct_t) + MIN_SIGNED_CODE_SIZE) {
        LOADER_ERROR("Code size too small: %u (expecting >= %u)", header->code_sig_struct.code_size,
                     sizeof(struct norflash_cfg_struct_t) + MIN_SIGNED_CODE_SIZE);
        return -103;
    }

    /* verify code */
    ret = verify_signature(0, SECURE_BOOT_SIG_RSA, (const unsigned char *)&header->boot_struct.key[0],
                           (const unsigned char *)&header->code_sig_struct.sig[0],
                           (const unsigned char *)&header->norflash_cfg, header->code_sig_struct.code_size);
    if (ret) {
        LOADER_ERROR("Failed to verify code sig: %d", ret);
        return -104;
    } else {
        LOADER_ERROR("verification of code successful");
    }

    return ret;
}

static int load_image_from_emmc(struct mmc_host *host, partition_info_t *partition_info, const char *name,
                                const void *bootinfo, const void *key, uint64_t *loadaddr)
{
    int ret;
    uint32_t i;
    uint32_t addr;
    uint32_t size;
    uint32_t offset;
    struct secure_boot_struct_t *header;

    LOADER_ERROR("  ");
    LOADER_ERROR("%s %s", __func__, name);
    header = (struct secure_boot_struct_t *)TEMP_BUF_ADDR;
    addr = TEMP_BUF_ADDR;
    for (i = 0; i < PARTITION_NUM; i++) {
        if (strcmp(name, (const char *)partition_info[i].name) == 0) {
            offset = partition_info[i].start_block;

            //step 1: Read the file header
            ret = read_card_ext(host, offset, (void *)addr, CODE_HEADER_LEN);
            if (ret) {
                LOADER_ERROR("emmc read error1 %d", ret);
                return ret;
            }

            //step 2: Check the file header
            struct boot_struct_t *boot;
            boot = (struct boot_struct_t *)addr;
            if (boot->hdr.magic != HEADER_MAGIC_NUMBER) {
                LOADER_ERROR("Bad secure boot struct magic: 0x%08X", boot->hdr.magic);
                return -3000;
            }
            if ((boot->hdr.flag & BOOT_STRUCT_FLAG_SECURE_BOOT) == 0) {
                LOADER_ERROR("Bad secure boot struct flag");
                return -3001;
            }

            //step 3: Read the code
            size = header->code_sig_struct.code_size - UESLESS_CODE_LEN;
            addr += CODE_HEADER_LEN;
            offset += CODE_HEADER_LEN / host->blksz;
            ret = read_card_ext(host, offset, (void *)(addr), size);
            if (ret) {
                LOADER_ERROR("emmc read error2 %d", ret);
                return ret;
            }

            //step 4: verify signature
            ret = verify_image_signature((struct sys_boot_info *)bootinfo, (const char *)TEMP_BUF_ADDR, key);

            //step 5: copy image to loadaddr
            if ((!ret) && (header->ext_hdr_magic == EXT_HDR_MAGIC_NUMBER)) {
                if (loadaddr && (strcmp(name, "bl31") == 0)) {
                    *loadaddr = header->load_addr;
                    //memset((void *)((uint32_t)header->load_addr), 0, 896 * 1024);
                }
                memcpy((void *)((uint32_t)header->load_addr), (void *)(TEMP_BUF_ADDR + CODE_HEADER_LEN), size);
                LOADER_ERROR("load addr:0x%X%X, code size:%u", (uint32_t)((header->load_addr >> 32) & 0xFFFFFFFF),
                             (uint32_t)(header->load_addr & 0xFFFFFFFF), size);
            }
#if 0
            //step 6: clear buffer
            size += CODE_HEADER_LEN;
            memset((void *)TEMP_BUF_ADDR, 0, size);
            LOADER_ERROR("clear addr:0x%x, size:%d", TEMP_BUF_ADDR, size);
#endif
            return ret;
        }
    }

    return -3002;
}

int load_ap_from_emmc(const void *bootinfo, const void *key, uint64_t *loadaddr)
{
    int ret = MMC_NO_ERR;
    struct mmc_host *host = NULL;
    partition_info_t *partition_info = NULL;
    uint8_t *readbuf = NULL;

    LOADER_TRACE("%s %d", __func__, __LINE__);
    syspool_init();
    syspool_get_buff((uint8_t **) & (host), sizeof(struct mmc_host));
    syspool_get_buff(&readbuf, LBA_SIZE);
    syspool_get_buff((uint8_t **) & (partition_info), sizeof(partition_info_t)*PARTITION_NUM);
    memset((void *)host, 0, sizeof(struct mmc_host));
    memset((void *)readbuf, 0, LBA_SIZE);
    memset((void *)partition_info, 0, sizeof(partition_info_t)*PARTITION_NUM);

    host->id       = emmc_cfg.controller;
    host->dma_mode = emmc_cfg.dma_mode;
    host->auto_cmd_type = emmc_cfg.auto_cmd_type;
    host->dma_bdry  = emmc_cfg.dma_bdry;
    host->desc_sz   = emmc_cfg.desc_sz;
    host->desc_nr   = emmc_cfg.desc_nr;
    host->desc_type = emmc_cfg.desc_type;
    host->blksz     = emmc_cfg.blksz;
    host->blks      = 0;
    host->quirks    = emmc_cfg.quirks;
    host->strobe    = emmc_cfg.strobe;
    host->vmin_begin = emmc_cfg.vmin_begin;
    host->speed_mode = emmc_cfg.timing;
    host->delay      = emmc_cfg.delay;
    host->clk_gating_en     = emmc_cfg.clk_gating_en;
    host->resp_polling_mode = emmc_cfg.resp_polling_mode;
    host->emmc_host_error   = emmc_cfg.emmc_host_error;
    host->emmc_host_dma_done = emmc_cfg.emmc_host_dma_done;
    host->private    = (void *)&emmc_cfg;
    host->error_code = MMC_NO_ERR;

    ret = emmc_open(host);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: emmc open failed, %d", __FUNCTION__, ret);
        return ret;
    }

    ret = partition_publish(readbuf, host, partition_info, 0);
    if (ret) {
        LOADER_ERROR("partition publish fail");
        return ret;
    }

    ret = load_image_from_emmc(host, partition_info, "bl31", bootinfo, key, loadaddr);
    if (ret) {
        LOADER_ERROR("load bl31 fail");
        return ret;
    }

    ret = load_image_from_emmc(host, partition_info, "tee", bootinfo, key, NULL);
    if (ret) {
        LOADER_ERROR("load tee fail");
        return ret;
    }

    ret = load_image_from_emmc(host, partition_info, "lk", bootinfo, key, NULL);
    if (ret) {
        LOADER_ERROR("load lk fail");
        return ret;
    }

    ret = emmc_close(host);
    if (ret != MMC_NO_ERR) {
        LOADER_ERROR("%s: emmc close failed, %d", __FUNCTION__, ret);
        return ret;
    }

    return ret;
}
