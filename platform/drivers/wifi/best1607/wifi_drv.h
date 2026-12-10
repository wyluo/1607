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
#ifndef __WIFI_DRV_H__
#define __WIFI_DRV_H__

#include "pmu.h"
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"
#include "wifi_drv_rf_init.h"
#include "wifi_drv_switch_channel.h"
#ifdef SIMU
#include "wifi_drv_simu_stub.h"
#endif
#include "wifi_drv_diag.h"
#include "wifi_hook.h"
#include "hal_location.h"

#ifdef __cplusplus
extern "C" {
#endif

/*************************   MACRO   *************************/
#define IN
#define OUT
#define INOUT

#define HW_READ_REG(a)    *(volatile uint32_t *)(a)

#define HW_WRITE_REG(a,v) *(volatile uint32_t *)(a) = v

#define wifidrv_delay(ms) osDelay(ms)

#define wifidrv_cali_delay_us(us) hal_sys_timer_delay(US_TO_TICKS(us))

#define WIFIDIGITAL_REG(a) (*(volatile uint32_t *)(a))

#define WIFIDIGITAL_REG_SET_FIELD(reg, mask, shift, v) \
    do { \
        volatile unsigned int tmp = *(volatile unsigned int *)(reg); \
        tmp &= ~(mask<<shift); \
        tmp |= (v<<shift); \
        *(volatile unsigned int *)(reg) = tmp; \
    } while(0)

#define WIFIDIGITAL_REG_GET_FIELD(reg, mask, shift, v) \
    do { \
        volatile unsigned int tmp = *(volatile unsigned int *)(reg); \
        v = (tmp>>shift)&mask; \
    } while(0)

#define wfrf_read(reg, val)              hal_analogif_reg_read(PSRAMPHY_REG(reg),val);

#define wfrf_write(reg, val)             hal_analogif_reg_write(PSRAMPHY_REG(reg),val);


#define btdrv_spi_read_rf_reg(reg, val) \
                                        do { \
                                            uint16_t page = (reg & 0x3000) >> 12; \
                                            if (page == 0) { \
                                                hal_analogif_reg_read(RF_REG(reg), val); \
                                            } else if(page == 1) { \
                                                hal_analogif_reg_read(RF1_REG(reg), val); \
                                            } else if(page == 2) { \
                                                hal_analogif_reg_read(RF2_REG(reg), val); \
                                            } else if(page == 3) { \
                                                hal_analogif_reg_read(RF3_REG(reg), val); \
                                            }\
                                        } while(0)

#define btdrv_spi_write_rf_reg(reg, val) \
                                        do { \
                                            uint16_t page = (reg & 0x3000) >> 12; \
                                            if (page == 0) { \
                                                hal_analogif_reg_write(RF_REG(reg), val); \
                                            } else if(page == 1) { \
                                                hal_analogif_reg_write(RF1_REG(reg), val); \
                                            } else if(page == 2) { \
                                                hal_analogif_reg_write(RF2_REG(reg), val); \
                                            } else if(page == 3) { \
                                                hal_analogif_reg_write(RF3_REG(reg), val); \
                                            }\
                                        } while(0)

#define btdrv_read_rf_reg(reg, val)        btdrv_spi_read_rf_reg(reg, val)

#define btdrv_write_rf_reg(reg, val)       btdrv_spi_write_rf_reg(reg, val)

#define SUBSTRATE_VER_0             0
#define SUBSTRATE_VER_1             1    //1.2nh substrate
#define SUBSTRATE_VER_2             2    //1.6nh substrate
#define SUBSTRATE_VER_3             3    //1.2nH+1.8nh substrate
#define INCREASE_PWR_GAIN           1    // increase power 2dB

/* Possibles values for NX_PRINT */
#define NX_PRINT_NONE               0   ///< All print macro are discarded
#define NX_PRINT_IPC                1   ///< Print are sent to IPC
#define NX_PRINT_PRINTF             2   ///< Print are sent to standard printf
#define NX_PRINT_PRINTK             3   ///< Print are sent to Linux printk
#define NX_PRINT_TRCID              4   ///< Print are sent to standard uart output in the format of trcid

/* Log print method */
#define LOG_DISABLE                 0
#define LOG_IMMEDIATE_DIRIECT       1
#define LOG_IMMEDIATE_DMA           2
#define LOG_IDLE                    3

#define FW_VER_INFO_MAX 12
#if defined(__WIFI_FW_PATCH__) && (WIFI_FW_PATCH_MODE > 1)
#define FW_VER_INFO_OFFSET (FW_VER_INFO_MAX + 4)  // patch1 size
#else
#define FW_VER_INFO_OFFSET FW_VER_INFO_MAX
#endif

#define PD_SLEEP_REG_LEN     41

#if (WIFI_BT_COEX_VER >= 2)
//First 4 bits stand for priority low, second 4 bits stand for priority high
#define COEX_WIFI_PRIORITY_SHIFT_BASE             4
#define COEX_WIFI_PRIORITY_LO_IDX                 0             // index in uint8, unit 4 bit
#define COEX_WIFI_PRIORITY_LO_MASK                (0xf << (COEX_WIFI_PRIORITY_SHIFT_BASE * COEX_WIFI_PRIORITY_LO_IDX))
#define COEX_WIFI_PRIORITY_HI_IDX                 1             // index in uint8, unit 4 bit
#define COEX_WIFI_PRIORITY_HI_MASK                (0xf << (COEX_WIFI_PRIORITY_SHIFT_BASE * COEX_WIFI_PRIORITY_LO_IDX))
#endif

/***********************   STRUCTURE   ***********************/

#if (WIFI_BT_COEX_VER >= 2)
enum
{
    COEX_VER_1 = 0,     // current coex ver1, may be deprecated in future
    COEX_VER_2,         // incoming coex ver2
};
#endif

enum WIFI_AGC_TABLE_IDX_T {
    WIFI_AGC_TABLE_IDX_0 = 0, // Default agc table
#ifdef HARQ_MODE_SUPPORT
    WIFI_AGC_TABLE_IDX_1,     // AGC table for HARQ mode
#endif
    WIFI_AGC_TABLE_IDX_MAX,
};

/* WiFi AGC set */
struct wifi_agc_set {
    const uint8_t *data;
    uint16_t len;
};

//#define WIFI_SRAM_BLK0_SEL_BIT      SRAM4_SEL_CFG_BIT
//#define WIFI_SRAM_BLK1_SEL_BIT      SRAM5_SEL_CFG_BIT
//#define WIFI_SRAM_BLK2_SEL_BIT      (SRAM6_0_SEL_CFG_BIT | SRAM6_1_SEL_CFG_BIT)
//#define WIFI_SRAM_BLK3_SEL_BIT      (SRAM7_0_SEL_CFG_BIT | SRAM7_1_SEL_CFG_BIT | SRAM7_2_SEL_CFG_BIT | SRAM7_3_SEL_CFG_BIT)

enum WIFI_DRV_CMU_RAM_CFG_SEL_T {
    WIFI_DRV_CMU_RAM_CFG_SEL_MCU  = HAL_CMU_RAM_CFG_SEL_SYS,
    WIFI_DRV_CMU_RAM_CFG_SEL_WIFI = HAL_CMU_RAM_CFG_SEL_WIFI,
    WIFI_DRV_CMU_RAM_CFG_SEL_BTC  = HAL_CMU_RAM_CFG_SEL_BTC
};

enum WIFI_DYN_CALI_FLAG {
    WIFI_DYN_CALI_TX_GAIN_BY_TMPRTR             = (1 << 0),
    WIFI_DYN_CALI_STEP3_BY_TMPRTR               = (1 << 1),
    WIFI_DYN_CALI_RFPLL_BY_TMPRTR               = (1 << 2),
    WIFI_DYN_CALI_BBPLL_BY_TMPRTR               = (1 << 3),
    WIFI_DYN_CALI_DAC_OUT_RES_GAIN_BY_TMPRTR    = (1 << 4),
};
struct wifi_exec_struct
{
    unsigned int entry;
    unsigned int patch_offset;
    unsigned int sp;
};

struct wifi_bin_struct
{
    unsigned int stack_top;
    unsigned int reset_handler;
};

/***********************   INTERFACE   ***********************/
#if (WIFI_BT_COEX_VER >= 2)
uint32_t wifi_coex_aon_base_addr_get(void);
#endif

void wifi_init(uint8_t band,uint8_t mode);

void wifi_deinit(void);

void wifi_patch(void);

int wifi_get_fw_verion_info(char *info);

#if (WIFI_FW_PATCH_MODE == 2)
void wifi_patch2_init(void);
#endif

void fw_BlockWF(void);

void fw_BlockWF_reset(void);

uint32_t * get_fw_patch_share_mem_addr(void);

/* wifi drv on cp */
typedef int (*WIFI_DRV_FUNC_T)(void);

int wifi_drv_cp_init(WIFI_DRV_FUNC_T wifi_func);

int wifi_drv_cp_deinit(void);

int wifi_drv_cp_sched(void);

void wifi_drv_set_invalid_ch(uint8_t channel);

void wifi_bg_pu_precharge_dr(uint8_t bg_pu_dr, uint8_t bg_precharge_dr);

void wifi_set_test_mode(uint8_t wifi_test_mode);

uint8_t wifi_get_test_mode(void);

#if WIFI_RF_REG_DUMP_ENABLE
void wifi_drv_dump_rf_reg(void);
#endif // WIFI_RF_REG_DUMP_ENABLE

void wifi_drv_rf_vcore_update(uint8_t bandwidth);

// @return true:special vco cfg 0xc8 for ch100~165
bool wifi_efuse_get_special_vco_cfg(void);

/****** Set hook config dynamically, and place to the end ******/
/*
 * Make sure that wifi FW is awake when calling these functions !!!
 */
void wifi_set_tb_ppdu_disable(bool disable);

void wifi_set_ignore_bcn_edca(bool ignore);

void wifi_set_debug_gpio(uint8_t enable, uint8_t *gpio, int count);

void wifi_drv_current_tmprtr_get(void);

void wifi_set_bcn_txq_enable(bool enable);

void wifi_set_freq_shift_1M(bool enable);

void wifi_set_cfg_clear_resp_to(bool enable);

void wifi_set_fw_diag(bool enable);

void wifi_disconn_force_flush_tx(bool enable);

void wifi_disconn_no_deauth(bool enable);

void wifi_disallow_skip_bcn(bool enable);

bool wifi_efuse_get_substrate_ver(uint8_t *substrate_ver);

bool wifi_efuse_get_2g_rx_pwr_sign(uint8_t *pwr_sign);

void wifi_drv_hook_phy_ctrl_set(void);

#if USE_AGCFM_UPLOAD
#ifdef WIFI_AGC_DYN_UPDATE
void wifi_drv_agc_bin_update(enum WIFI_AGC_TABLE_IDX_T idx);
uint16_t wifi_drv_agc_mem_len(enum WIFI_AGC_TABLE_IDX_T idx);
uint32_t wifi_drv_agc_mem_addr(void);
#endif
#endif

void wifi_drv_double_ant_agc_bin_upload(bool double_ant_en);

#if (WIFI_BT_COEX_VER == 2)
int wifi_set_coex_wifi_pri_map(uint16_t type, uint8_t priority);
#endif
#ifdef __cplusplus
}
#endif

#endif //__WIFI_DRV_H__

