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
#include "cmsis.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "string.h"
#include "hal_psc.h"
#include "pmu.h"
#include "mipiphy.h"
#include "hal_sec.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hwtest.h"
#include "hal_timer.h"
#include "rpmsg_api.h"
#include "rpmsg_mbox.h"
#include "fw_linux_loader.h"
#ifdef SYS_USE_USB_DEVICE
#include "usbphy.h"
#endif
#ifdef RTOS
#include "cmsis_os.h"
#endif
#ifdef DDR_ENABLE
#include "ddr.h"
#endif
#include "boot_info.h"
#ifdef RPMSG_SND_CARD_SUPPORT
#include "rpmsg_dev_snd.h"
#endif

#define AP_BIN_LOC_OFFS     (0x300000)
#define AP_BIN_LOC_ADDR     (FLASH_BASE + AP_BIN_LOC_OFFS)

/* TODO: should be got from image header */
#ifdef AP_EXEC_IN_SRAM
/* ap programmer execute in SRAM memory space */
#define AP_CORE_VECTOR_ADDR (DSP_RAM_BASE)
#define AP_BIN_CODE_ADDR    (DSP_RAM_BASE)
#define AP_BIN_CODE_SIZE    (DSP_RAM_SIZE)
#else
/* ap programmer execute in DDR memory space */
#define AP_CORE_VECTOR_ADDR (0x80020000)
#define AP_BIN_CODE_ADDR    (0x80020000)
#define AP_BIN_CODE_SIZE    (0x00100000)
#endif

#ifdef A55PLL_MHZ
#define A55PLL_HZ           (A55PLL_MHZ*1000000)
#else
#define A55PLL_HZ           (800000000UL)
#endif

#ifdef DSIPLL_MHZ
#define DSIPLL_HZ           (DSIPLL_MHZ*1000000)
#else
#define DSIPLL_HZ           (2359296000UL) /* 24.576MHz * 96 */
#endif

#define DSIPLL_ANA_DIV      (2)

#ifndef BOOT_INFO_DDR_LOC
#define BOOT_INFO_DDR_LOC   (0x80000000)
#endif

#define BOOT_INFO_MAX_SIZE  (0x8000)

#define read32(a)           (*(volatile unsigned int *)(a))
#define write32(a, v)       (*(volatile unsigned int *)(a)=(v))

//#define EMMC_CLOCK_OUT_ENABLE

static void ap_periph_device_init(void)
{
#if defined(SYS_USE_USB_DEVICE)
#ifdef USB_HIGH_SPEED
#define USB_SYS_FREQ HAL_CMU_FREQ_104M
#else
#define USB_SYS_FREQ HAL_CMU_FREQ_52M
#endif
    TRACE(1, "sys use usb device");
    pmu_usb_config(PMU_USB_CONFIG_TYPE_DEVICE);
    hal_cmu_usb_clock_enable();
    hal_sysfreq_req(HAL_SYSFREQ_USER_USB, USB_SYS_FREQ);
    usbphy_open();
#endif

#if defined(SYS_USE_SDMMC_DEVICE)
    TRACE(1, "sys use sdmmc device");
    hal_iomux_set_sdmmc0();
    hal_cmu_sdmmc0_set_freq(HAL_CMU_PERIPH_FREQ_26M);
    hal_cmu_sdmmc0_clock_enable();
#endif
}

static struct sys_boot_info boot_info;
void ap_open(void)
{
    POSSIBLY_UNUSED struct HAL_DMA_CH_CFG_T dma_cfg;
    POSSIBLY_UNUSED enum HAL_DMA_RET_T dma_ret;
    POSSIBLY_UNUSED int ret;
    POSSIBLY_UNUSED uint64_t loadaddr;
    POSSIBLY_UNUSED uint32_t vect_addr, code_addr, code_size, loc_addr;

    TRACE(1, "%s", __FUNCTION__);

    vect_addr = AP_CORE_VECTOR_ADDR;

    TRACE(1, "CPU vector addr:    %X", vect_addr);

#ifdef A55PLL_ENABLE
    uint32_t a55_pll_freq = A55PLL_HZ;
    TRACE(1, "[%s]: A55 PLL freq=%u Hz", __func__, a55_pll_freq);
    pmu_a55_pll_freq_config(a55_pll_freq);
#endif

#ifdef DSIPLL_ENABLE
    uint32_t dsi_pll_freq = DSIPLL_HZ;
    pmu_dsi_itf_power_req();
    TRACE(1, "[%s]: DSI PLL freq=%u HZ, div=%d", __func__, dsi_pll_freq, DSIPLL_ANA_DIV);
    mipi_dsi_pll_clock_enable();
    mipi_dsi_pll_freq_config(dsi_pll_freq, DSIPLL_ANA_DIV);
#endif

#ifdef EMMC_CLOCK_OUT_ENABLE
    hal_iomux_set_clock_out();
    hal_cmu_clock_out_enable(HAL_CMU_CLOCK_OUT_SYS_EMMC);
#endif

#ifdef AP_EXEC_IN_SRAM
    // allocation SRAM memory for AP CPU
    hal_cmu_sys_ram_cfg();
#endif

    // enable power domain 0 & 1
    hal_psc_pd01_enable(HAL_PSC_PD01_USER_A55);

    // release power domain 0 & 1's bus clock
    hal_cmu_pd01_reset_clear(CMU_PD01_MOD_USER_A55);

    osDelay(5);

    // switch to pd01 auto control mode
    hal_psc_pd01_auto_mode_enable();

    osDelay(1);

    // bypass MPC(memory protection controller) module
    sys_cmu_init_mpc_bypass();
    hal_sec_cfg_port_bypass();

    /*
     * set axi_m and axi_mp frequency's divider.
     * If DSU is 800MHz as clock source, the axi_m and axi_mp
     * frequency should less than 500MHz; so the dsu clock
     * should divided by 2;
     */
    hal_sec_axi_m_set_divider(2);
    hal_sec_axi_mp_set_divider(2);

    sys_boot_info_init(&boot_info);
    sys_boot_info_dump(&boot_info);

#ifdef DDR_ENABLE
    hal_cmu_a55_tzc_bypass();
    ddr_init();
    // ddr_test();
    TRACE(1, "initialize DDR done");

    struct sys_boot_info *ptr_boot_info = (struct sys_boot_info *)BOOT_INFO_DDR_LOC;
    ASSERT(sizeof(*ptr_boot_info) <= BOOT_INFO_MAX_SIZE,
           "[%s]: boot info too large !", __func__);
    *ptr_boot_info = boot_info;
    sys_boot_info_dump(ptr_boot_info);
#endif

    vect_addr = AP_CORE_VECTOR_ADDR;
    // load binary data into SRAM memory before CPU jump in
#if defined(AP_BOOTLOADER_IN_FLASH)
    loc_addr = AP_BIN_LOC_ADDR;
    code_addr = AP_BIN_CODE_ADDR;
    code_size = AP_BIN_CODE_SIZE;
    TRACE(1, "load data from flash...");
    TRACE(1, "bin flash loc addr: %X", loc_addr);
    TRACE(1, "code location: %X, %X", code_addr, code_size);

    memset(&dma_cfg, 0, sizeof(dma_cfg));
    dma_cfg.dst_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.dst_periph = HAL_GPDMA_MEM;
    dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
    dma_cfg.handler = NULL;
    dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
    dma_cfg.src_periph = HAL_GPDMA_MEM;
    dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
    dma_cfg.type = HAL_DMA_FLOW_M2M_DMA;
    dma_cfg.try_burst = false;
    dma_cfg.ch = hal_dma_get_chan(dma_cfg.dst_periph, HAL_DMA_LOW_PRIO);
    ASSERT(dma_cfg.ch != HAL_DMA_CHAN_NONE, "%s: Failed to get dma chan", __func__);
    dma_cfg.dst = code_addr;
    dma_cfg.src = (uint32_t)loc_addr;

    while (code_size > 0) {
        if (code_size > HAL_DMA_MAX_DESC_XFER_SIZE) {
            dma_cfg.src_tsize = HAL_DMA_MAX_DESC_XFER_SIZE;
        } else {
            dma_cfg.src_tsize = code_size;
        }
        dma_ret = hal_dma_start(&dma_cfg);
        ASSERT(dma_ret == HAL_DMA_OK, "%s: Failed to start dma: %d", __func__, dma_ret);
        while (hal_dma_chan_busy(dma_cfg.ch));
        dma_cfg.dst += dma_cfg.src_tsize * 4;
        dma_cfg.src += dma_cfg.src_tsize * 4;
        code_size -= dma_cfg.src_tsize;
    }
    hal_dma_free_chan(dma_cfg.ch);
#elif defined(AP_BOOTLOADER_IN_EMMC)
    TRACE(1, "load data from emmc...");
    ret = load_ap_from_emmc(&boot_info, boot_info.rot_pub_key, &loadaddr);
    ASSERT(!ret, "load data from emmc failed %d", ret);
    vect_addr = (uint32_t)loadaddr;
#else
    TRACE(1, "download data ...");
#endif
    TRACE(1, "data done");

    ap_periph_device_init();

    // set CPU's vector base address
    TRACE(1, "cortex-a55 vector addr:0x%X", vect_addr);
    hal_cmu_set_a55_vectors(vect_addr);
    hal_cmu_pd01_reset_set(CMU_PD01_MOD_USER_A55);
    hal_cmu_pd01_reset_clear(CMU_PD01_MOD_USER_A55);
    osDelay(1);//min 130us

#if defined(AP_BOOTLOADER_IN_FLASH) || defined(AP_BOOTLOADER_IN_EMMC)
    // release CPU and jump in
    hal_psc_a55_start();
#endif

    TRACE(1, "[%s]: done", __func__);
}

void ap_enter_sleep(void)
{
    //TODO: need to send IPC message to CASYS ?

    TRACE(1, "WARNING: not support now");
}

void ap_exit_sleep(void)
{
    bool cpu_active = hal_psc_a55_active_state();

    if (!cpu_active) {
        hal_psc_a55_start();
    }
}

bool ap_cpu_is_active(void)
{
    return hal_psc_a55_active_state();
}

#if defined(SLEEP_TEST)
void ap_test_key_click(int flag)
{
    if (flag) {
        ap_exit_sleep();
    } else {
        ap_enter_sleep();
    }
}
#endif

int fw_linux_main(void)
{
#ifdef LOAD_LINUX
    ap_open();
#endif

#ifdef RPMSG_MBTEST
    rpmsg_mbox_test();
#endif

#ifdef FW_LOAD_KERNEL
    rpmsg_dev_slave_creat(0);
    rpmsg_regulator_driver_init();
    rpmsg_reset_driver_init();
#ifdef RPMSG_SND_CARD_SUPPORT
    rpmsg_dev_snd_driver_init();
#endif
#endif
    return 0;
}
