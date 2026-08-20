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
#include "plat_addr_map.h"
#include <stdio.h>
#include "hal_dma.h"
#include "hal_sdmmc.h"
#include "hal_iomux.h"
#include "hal_sysfreq.h"
#include "string.h"
#include "hal_trace.h"
#include "fs/fs.h"
#include "pmu_best1700.h"
#include "hal_iomux.h"
#include "hal_gpio.h"

#define MAX_SDMMC_PART_NUM 4

#ifndef AOS_SDMMC_PART_NUM
#define AOS_SDMMC_PART_NUM MAX_SDMMC_PART_NUM
#endif

#if AOS_SDMMC_PART_NUM > MAX_SDMMC_PART_NUM
#  error MAX_SDMMC_PART_NUM is 4
#endif

#ifndef AOS_SDMMCPART1_BLOCK_NUM
#define AOS_SDMMCPART1_BLOCK_NUM 102400
#endif

#ifndef AOS_SDMMCPART2_BLOCK_NUM
#define AOS_SDMMCPART2_BLOCK_NUM 102400
#endif

#ifndef AOS_SDMMCPART3_BLOCK_NUM
#define AOS_SDMMCPART3_BLOCK_NUM 102400
#endif

#ifndef AOS_SDMMCPART4_BLOCK_NUM
#define AOS_SDMMCPART4_BLOCK_NUM 102400
#endif

#ifndef SDMMC_POWER_ON_PIN
#define SDMMC_POWER_ON_PIN    HAL_IOMUX_PIN_P9_2
#endif

static uint32_t g_sdmmc_partition[MAX_SDMMC_PART_NUM] = {AOS_SDMMCPART1_BLOCK_NUM, AOS_SDMMCPART2_BLOCK_NUM,
                                                         AOS_SDMMCPART3_BLOCK_NUM, AOS_SDMMCPART4_BLOCK_NUM
                                                        };

struct fs_sdmmc_conf {
    int opened;
    struct HAL_SDMMC_CONFIG_T cfg;
    enum HAL_SDMMC_ID_T id;
    uint32_t ref;
    void *mutex;
};

static void fs_device_sdmmc_power_on(bool en)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP cfg_hw_gpio;
    cfg_hw_gpio.pin = SDMMC_POWER_ON_PIN;
    cfg_hw_gpio.function = HAL_IOMUX_FUNC_AS_GPIO;
    cfg_hw_gpio.volt = HAL_IOMUX_PIN_VOLTAGE_VIO;
    cfg_hw_gpio.pull_sel = HAL_IOMUX_PIN_NOPULL;
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)&cfg_hw_gpio, 1);

    if (en) {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, 1);
    } else {
        hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)cfg_hw_gpio.pin, HAL_GPIO_DIR_OUT, 0);
    }
}

static struct fs_sdmmc_conf *g_sdmmc_priv[HAL_SDMMC_ID_NUM];

static int fs_device_sdmmc_card_open(struct inode *inode)
{
    struct fs_sdmmc_conf *conf = (struct fs_sdmmc_conf *)(inode->i_private);

    fs_mutex_lock(conf->mutex);
    if (conf->opened == 1) {
        fs_mutex_unlock(conf->mutex);
        return 0;
    }

    int32_t ret = 0;
    fs_device_sdmmc_power_on(true);
    ret = hal_sdmmc_open(conf->id, &conf->cfg);
    if (ret != 0) {
        AOS_FS_TRACE(0, FS_ERR_TAG"ret: 0x%d", __FS_ERR_WHERE__, ret);
        fs_mutex_unlock(conf->mutex);
        return -1;
    }
    hal_sdmmc_cache_control(conf->id, 1);
    conf->opened = 1;
    AOS_FS_TRACE(1, FS_DEBUG_TAG"sdmmc %d opened", __FS_ERR_WHERE__, conf->id);
    fs_mutex_unlock(conf->mutex);
    return 0;
}

static int fs_device_sdmmc_card_close(struct inode *inode)
{
    struct fs_sdmmc_conf *conf = (struct fs_sdmmc_conf *)(inode->i_private);

    fs_mutex_lock(conf->mutex);
    conf->ref--;
    AOS_FS_TRACE(1, FS_DEBUG_TAG"priv=%p priv->ref=%d inode=%p", __FS_ERR_WHERE__, conf, conf->ref, inode);
    if (conf->ref == 0) {
        AOS_FS_TRACE(1, FS_DEBUG_TAG"sdmmc %d closed", __FS_ERR_WHERE__, conf->id);
        hal_sdmmc_close(conf->id);
        conf->opened = 0;
        fs_device_sdmmc_power_on(false);
    }
    fs_mutex_unlock(conf->mutex);
    return 0;
}

static int fs_device_sdmmc_card_write(struct inode *inode, unsigned int card_offset, void *buf, unsigned int block_cnt)
{
    int32_t wsize = 0;
    struct fs_sdmmc_conf *conf = (struct fs_sdmmc_conf *)(inode->i_private);

    fs_mutex_lock(conf->mutex);
    wsize = hal_sdmmc_write_blocks(conf->id, card_offset, block_cnt, (uint8_t *)buf);
    fs_mutex_unlock(conf->mutex);

    if (wsize != block_cnt)
        return -1;

    return 0;
}

static int fs_device_sdmmc_card_read(struct inode *inode, unsigned int card_offset, void *buf, unsigned int block_cnt)
{
    int32_t rsize = 0;
    struct fs_sdmmc_conf *conf = (struct fs_sdmmc_conf *)(inode->i_private);

    fs_mutex_lock(conf->mutex);
    rsize = hal_sdmmc_read_blocks(conf->id, card_offset, block_cnt, (uint8_t *)buf);
    fs_mutex_unlock(conf->mutex);

    if (rsize != block_cnt)
        return -1;

    return 0;
}

static unsigned int fs_get_sdmmc_card_sector_count(struct inode *inode)
{
    uint32_t sector_count = 0;
    uint32_t sector_size = 0;
    struct fs_sdmmc_conf *conf = (struct fs_sdmmc_conf *)(inode->i_private);

    fs_mutex_lock(conf->mutex);
    hal_sdmmc_info(conf->id, &sector_count, &sector_size);
    fs_mutex_unlock(conf->mutex);

    return sector_count;
}

static unsigned int fs_get_sdmmc_card_sector_size(struct inode *inode)
{
    uint32_t sector_count = 0;
    uint32_t sector_size = 0;
    struct fs_sdmmc_conf *conf = (struct fs_sdmmc_conf *)(inode->i_private);

    fs_mutex_lock(conf->mutex);
    hal_sdmmc_info(conf->id, &sector_count, &sector_size);
    fs_mutex_unlock(conf->mutex);

    return sector_size;
}

static int sdemmc_card_open(struct inode *inode)
{
    int ret;
    ret = fs_device_sdmmc_card_open(inode);
    return ret;
}

static ssize_t sdemmc_card_write(struct inode *inode,
                                 const unsigned char *buffer,
                                 blkcnt_t start_sector, unsigned int nsectors)
{
    int ret;
#ifdef PSRAM_ENABLE
    uint32_t sector_size = 0;

    if ((uintptr_t)buffer >= PSRAM_BASE && (uintptr_t)buffer < (PSRAM_BASE + PSRAM_SIZE)) {
        sector_size = fs_get_sdmmc_card_sector_size(inode);
        hal_dma_sync_for_cpu(buffer, nsectors * sector_size);
    }
#endif
    ret = fs_device_sdmmc_card_write(inode, start_sector, (void *)buffer, nsectors);
    return (ret == 0) ? nsectors : -1;
}

static ssize_t sdemmc_card_read(struct inode *inode, FAR unsigned char *buffer,
                                blkcnt_t start_sector, unsigned int nsectors)
{
    int ret;
#ifdef PSRAM_ENABLE
    uint32_t sector_size = 0;

    if ((uintptr_t)buffer >= PSRAM_BASE && (uintptr_t)buffer < (PSRAM_BASE + PSRAM_SIZE)) {
        sector_size = fs_get_sdmmc_card_sector_size(inode);
        hal_dma_sync_for_cpu(buffer, nsectors * sector_size);
    }
#endif
    ret = fs_device_sdmmc_card_read(inode, start_sector, buffer, nsectors);
    return (ret == 0) ? nsectors : -1;
}

static int sdemmc_card_close(struct inode *inode)
{
    fs_device_sdmmc_card_close(inode);
    return 0;
}

static int sdemmc_card_ioctl(struct inode *inode, int cmd, unsigned long arg)
{
    switch (cmd) {
        case BIOC_FLUSH:
            return 0;
        default:
            break;
    }
    AOS_FS_TRACE(0, FS_ERR_TAG"unknown cmd, cmd: %d", __FS_ERR_WHERE__, cmd);
    return -1;
}

static int sdemmc_card_geometry(struct inode *inode, struct geometry *geometry)
{
    sdemmc_card_open(inode);

    geometry->geo_available     = true;
    geometry->geo_mediachanged  = false;
    geometry->geo_writeenabled  = true;
    geometry->geo_nsectors      = fs_get_sdmmc_card_sector_count(inode);
    geometry->geo_sectorsize    = fs_get_sdmmc_card_sector_size(inode);
    return 0;
}

static int sdemmc_card_priv_conf_init(struct HAL_SDMMC_CONFIG_T *cfg, enum HAL_SDMMC_ID_T id, struct fs_sdmmc_conf **ppriv)
{
    struct fs_sdmmc_conf *priv = NULL;

    if (g_sdmmc_priv[id] != NULL) {
        priv = g_sdmmc_priv[id];
        fs_mutex_lock(priv->mutex);
        priv->ref++;
        priv->cfg.ddr_mode = cfg->ddr_mode;
        priv->cfg.bus_speed = cfg->ddr_mode;
        priv->cfg.bus_width = cfg->ddr_mode;
        priv->cfg.device_type = cfg->ddr_mode;
        priv->cfg.callback = NULL;
        fs_mutex_unlock(priv->mutex);
        *ppriv = priv;
        AOS_FS_TRACE(1, FS_DEBUG_TAG"priv=%p priv->ref=%d", __FS_ERR_WHERE__, priv, priv->ref);
        return 0;
    }

    priv = (struct fs_sdmmc_conf *)fs_mm_zalloc(sizeof(struct fs_sdmmc_conf));
    if (priv == NULL) {
        AOS_FS_TRACE(0, FS_ERR_TAG"no more memory", __FS_ERR_WHERE__);
        return -ENOMEM;
    }

    g_sdmmc_priv[id] = priv;
    priv->mutex = fs_mutex_create(NULL);
    fs_mutex_lock(priv->mutex);
    if (cfg == NULL) {
        priv->cfg.ddr_mode = false;
        priv->cfg.bus_speed = 48 * 1000 * 1000;
        priv->cfg.bus_width = HAL_SDMMC_BUS_WIDTH_8;
        priv->cfg.device_type = HAL_SDMMC_DEVICE_TYPE_EMMC;
        priv->cfg.callback = NULL;
        priv->id = id;
    } else {
        priv->cfg.ddr_mode = cfg->ddr_mode;
        priv->cfg.bus_speed = cfg->ddr_mode;
        priv->cfg.bus_width = cfg->ddr_mode;
        priv->cfg.device_type = cfg->ddr_mode;
        priv->cfg.callback = NULL;
        priv->id = id;
    }
    priv->ref++;
    fs_mutex_unlock(priv->mutex);
    *ppriv = priv;
    AOS_FS_TRACE(1, FS_DEBUG_TAG"priv=%p priv->ref=%d", __FS_ERR_WHERE__, priv, priv->ref);
    return 0;
}

/****************************************************************************
 * Private Data
 ****************************************************************************/

static const struct block_operations g_sdemmc_bops = {
    sdemmc_card_open,     /* open     */
    sdemmc_card_close,    /* close    */
    sdemmc_card_read,     /* read     */
    sdemmc_card_write,    /* write    */
    sdemmc_card_geometry, /* geometry */
    sdemmc_card_ioctl     /* ioctl    */
};

#if defined(CONFIG_GPT_PARTITION)
void bes_sdemmc_partition_handler(struct partition_s *part, void *path)
{
    char dev[PATH_MAX];
    int ret;
    format_string(dev, sizeof(dev), "/%s", part->name);
    ret = register_blockpartition(dev, 0, path, part->firstblock, part->nblocks);
    if (ret < 0) {
        AOS_FS_TRACE(0, FS_ERR_TAG"Failed to register block device: %s %d", __FS_ERR_WHERE__, part->name, ret);
    }
    AOS_FS_TRACE(1, FS_DEBUG_TAG"Register block device:%s, first:%d, nblocks:%d, blocksize:%d",
                 __FS_DEBUG_WHERE__,
                 part->name, part->firstblock, part->nblocks, part->blocksize);
}
#endif

/****************************************************************************
 * Name: bes_sdemmc_slotinitialize
 *
 * Description:
 *   Initialize one slot for operation using the EMMC interface
 *
 * Input Parameters:
 *   minor - The SDEMMC minor device number.  The SDEMMC device will be
 *     registered as /emmcN where N is the minor number
 *   dev - And instance of an SDEMMC interface.  The SDEMMC hardware should
 *     be initialized and ready to use.
 *
 ****************************************************************************/
int bes_sdemmc_slotinitialize(struct HAL_SDMMC_CONFIG_T *cfg, enum HAL_SDMMC_ID_T id, int minor)
{
    int ret = -ENOMEM;
    struct fs_sdmmc_conf *priv = NULL;
    char devname[16];

    if (minor < 0 || minor > 255) {
        AOS_FS_TRACE(0, FS_ERR_TAG"param error, minor: %d", __FS_ERR_WHERE__, minor);
        return -EINVAL;
    }

    ret = sdemmc_card_priv_conf_init(cfg, id, &priv);
    if (ret != 0) {
        return ret;
    }

    snprintf(devname, 16, "/dev/emmc%d", minor);
    ret = register_blockdriver(devname, &g_sdemmc_bops, 0, priv);
    if (ret < 0) {
        AOS_FS_TRACE(0, FS_ERR_TAG"register_blockdriver error, ret: %d", __FS_ERR_WHERE__, ret);
        fs_mm_free(priv);
        return ret;
    }
    return 0;
}

int bes_sdemmc_slotinitialize_partition(struct HAL_SDMMC_CONFIG_T *cfg, enum HAL_SDMMC_ID_T id, int minor, int part, off_t firstsector, off_t nsectors)
{
    int ret = -ENOMEM;
    struct fs_sdmmc_conf *priv = NULL;
    char devname[32];
    char pdevname[32];

    if (minor < 0 || minor > 255) {
        AOS_FS_TRACE(0, FS_ERR_TAG"param error, minor: %d", __FS_ERR_WHERE__, minor);
        return -EINVAL;
    }

    if (part < 0 || minor > 16) {
        AOS_FS_TRACE(0, FS_ERR_TAG"param error, part: %d", __FS_ERR_WHERE__, minor);
        return -EINVAL;
    }

    ret = sdemmc_card_priv_conf_init(cfg, id, &priv);
    if (ret != 0) {
        return ret;
    }

    snprintf(devname, sizeof(devname) - 1, "/dev/emmc%d", minor);
    snprintf(pdevname, sizeof(pdevname) - 1, "/dev/emmc%d_%d", minor, part);
    ret = register_blockdriver(devname, &g_sdemmc_bops, 0, priv);
    if (ret < 0) {
        if (ret != -EEXIST) {
            AOS_FS_TRACE(0, FS_ERR_TAG"register_blockdriver error, ret: %d", __FS_ERR_WHERE__, ret);
            fs_mm_free(priv);
            return ret;
        }
    }
    ret = register_blockpartition(pdevname, 0, devname, firstsector, nsectors);
    if (ret < 0) {
        AOS_FS_TRACE(0, FS_ERR_TAG"register_blockpartition error, ret: %d", __FS_ERR_WHERE__, ret);
        fs_mm_free(priv);
        return ret;
    }
    AOS_FS_TRACE(1, FS_DEBUG_TAG"devname=[%s] pdevname=[%s]", __FS_ERR_WHERE__, devname, pdevname);
    return 0;
}

int bes_sdmmc_slotinitialize_partition_offset(int idx)
{
    int offset = 0;
    for (int i = 0; i < idx; i++) {
        offset += g_sdmmc_partition[i];
    }
    return offset;
}

void bes_sdmmc_drivers_register(void)
{
    int minor = 0;
    struct HAL_SDMMC_CONFIG_T cfg;
    enum HAL_SDMMC_ID_T id = HAL_SDMMC_ID_0;

    cfg.ddr_mode = false;
    cfg.bus_speed = 48 * 1000 * 1000;
#ifndef EVB_2800HP_SDMMC_SUPPORT
    cfg.bus_width = HAL_SDMMC_BUS_WIDTH_8;

    // DM503 TX board sdemmc power control.
#if defined(HW_DM503_TX)
    cfg.bus_width = HAL_SDMMC_BUS_WIDTH_4;
    const struct HAL_IOMUX_PIN_FUNCTION_MAP emmc_power_pin_cfg[] = {
        {HAL_IOMUX_PIN_P8_3, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };
    hal_iomux_init((struct HAL_IOMUX_PIN_FUNCTION_MAP *)emmc_power_pin_cfg, sizeof(emmc_power_pin_cfg)/sizeof(emmc_power_pin_cfg[0]));
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)emmc_power_pin_cfg[0].pin, HAL_GPIO_DIR_OUT, 1);
#endif

#else
    extern void pmu_ldo_vusb_enable(enum PMU_VUSB_USER_T user);
    pmu_ldo_vusb_enable(PMU_LDO_VUSB_USER_EMMC);
    cfg.bus_width = HAL_SDMMC_BUS_WIDTH_4;
#endif
    cfg.device_type = HAL_SDMMC_DEVICE_TYPE_EMMC;
    cfg.callback = NULL;
#ifdef SDEMMC_PARTITION_ENABLE
    int boffset = 0;
    int bnum = 0;
    for (int i = 0; i < AOS_SDMMC_PART_NUM; i++) {
        boffset = bes_sdmmc_slotinitialize_partition_offset(i);
        bnum = g_sdmmc_partition[i];
        bes_sdemmc_slotinitialize_partition(&cfg, id, minor, i + 1, boffset, bnum); // /dev/emmc0_i+1
    }
#else
    bes_sdemmc_slotinitialize(&cfg, id, minor);
#endif
}

