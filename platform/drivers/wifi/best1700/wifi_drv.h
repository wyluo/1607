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
#ifndef __WIFI_DRV_H__
#define __WIFI_DRV_H__

#include "pmu.h"
#include "plat_addr_map.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_analogif.h"
#include "wifi_rf_test_def.h"
#include "wifi_drv_switch_channel.h"
#include "wifi_hook.h"
#include "wifi_drv_diag.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifndef WIFI_CPU_FREQ
#define WIFI_CPU_FREQ   120000000
#endif

#define IN
#define OUT
#define INOUT

#define HW_READ_REG(a) *(volatile uint32_t *)(a)
#define HW_WRITE_REG(a,v) *(volatile uint32_t *)(a) = v

#define wifidrv_delay(ms) osDelay(ms)

#define wifidrv_cali_delay_us(us) hal_sys_timer_delay(US_TO_TICKS(us))

#define WIFIDIGITAL_REG(a) (*(volatile uint32_t *)(a))
#define WIFIDIGITAL_REG_SET_FIELD(reg, mask, shift, v)\
                                                do{ \
                                                    volatile unsigned int tmp = *(volatile unsigned int *)(reg); \
                                                    tmp &= ~(mask<<shift); \
                                                    tmp |= (v<<shift); \
                                                    *(volatile unsigned int *)(reg) = tmp; \
                                                }while(0)

#define WIFIDIGITAL_REG_GET_FIELD(reg, mask, shift, v)\
                                                do{ \
                                                    volatile unsigned int tmp = *(volatile unsigned int *)(reg); \
                                                    v = (tmp>>shift)&mask; \
                                                }while(0)

#define wfrf_read(reg,val) \
                            do{ \
                                uint16_t page = (reg & 0x3000) >> 12; \
                                if (page == 0) { \
                                    hal_analogif_reg_read(RF_REG(reg),val); \
                                } else if(page == 1) { \
                                    hal_analogif_reg_read(RF1_REG(reg),val); \
                                } else if(page == 2) { \
                                    hal_analogif_reg_read(RF2_REG(reg),val); \
                                } else if(page == 3) { \
                                    hal_analogif_reg_read(RF3_REG(reg),val); \
                                }\
                            }while(0)

#define wfrf_write(reg,val) \
                            do{ \
                                uint16_t page = (reg & 0x3000) >> 12; \
                                if (page == 0) { \
                                    hal_analogif_reg_write(RF_REG(reg),val); \
                                } else if(page == 1) { \
                                    hal_analogif_reg_write(RF1_REG(reg),val); \
                                } else if(page == 2) { \
                                    hal_analogif_reg_write(RF2_REG(reg),val); \
                                } else if(page == 3) { \
                                    hal_analogif_reg_write(RF3_REG(reg),val); \
                                }\
                            }while(0)



// Possibles values for NX_PRINT
#define NX_PRINT_NONE               0   ///< All print macro are discarded
#define NX_PRINT_IPC                1   ///< Print are sent to IPC
#define NX_PRINT_PRINTF             2   ///< Print are sent to standard printf
#define NX_PRINT_PRINTK             3   ///< Print are sent to Linux printk

/* log method */
#define LOG_DISABLE                         0
#define LOG_IMMEDIATE_DIRIECT               1
#define LOG_IMMEDIATE_DMA                   2
#define LOG_IDLE                            3

/* wifi_cali_enable_flag bitmap */
#define WIFI_CALI_EN_FLG_GAIN_TEMPRTR_COMP     (1 << 0)
#define WIFI_CALI_EN_FLG_STEP3_BY_TEMPRTR      (1 << 1)
#define WIFI_CALI_EN_FLG_RFPLL_COMP            (1 << 2)
#define WIFI_CALI_EN_FLG_BBPLL_COMP            (1 << 3)

#define WIFI_SRAM_BLK0_SEL_BIT                 (1 << 7)
#define WIFI_SRAM_BLK1_SEL_BIT                 (1 << 8)
#define WIFI_SRAM_BLK2_SEL_BIT                 (1 << 9)
#define WIFI_SRAM_BLK3_SEL_BIT                 (1 << 10)
#define WIFI_SRAM_BLK4_SEL_BIT                 (1 << 11)
#define WIFI_SRAM_BLK5_SEL_BIT                 (1 << 12)

enum WIFI_DRV_CMU_RAM_CFG_SEL_T {
    WIFI_DRV_CMU_RAM_CFG_SEL_MCU  = HAL_CMU_RAM_CFG_SEL_SYS,
    WIFI_DRV_CMU_RAM_CFG_SEL_WIFI = HAL_CMU_RAM_CFG_SEL_WIFI,
    WIFI_DRV_CMU_RAM_CFG_SEL_BTC  = HAL_CMU_RAM_CFG_SEL_BTC
};

#define FW_VER_INFO_MAX    12
#if (WFROM_VER == 1)
#if (WIFI_FW_PATCH_MODE == 1)
#define FW_VER_INFO_OFFSET 12
#elif (WIFI_FW_PATCH_MODE == 2)
#define FW_VER_INFO_OFFSET 20
#else
#define FW_VER_INFO_OFFSET 16
#endif
#else //(WFROM_VER == 1)
#if defined(__WIFI_FW_PATCH__) && (WIFI_FW_PATCH_MODE > 1)
#define FW_VER_INFO_OFFSET (FW_VER_INFO_MAX + 4)  // patch1 size
#else
#define FW_VER_INFO_OFFSET FW_VER_INFO_MAX
#endif
#endif

#if (WIFI_BT_COEX_VER >= 2)
//First 4 bits stand for priority low, second 4 bits stand for priority high
#define COEX_WIFI_PRIORITY_SHIFT_BASE             4
#define COEX_WIFI_PRIORITY_LO_IDX                 0             // index in uint8, unit 4 bit
#define COEX_WIFI_PRIORITY_LO_MASK                (0xf << (COEX_WIFI_PRIORITY_SHIFT_BASE * COEX_WIFI_PRIORITY_LO_IDX))
#define COEX_WIFI_PRIORITY_HI_IDX                 1             // index in uint8, unit 4 bit
#define COEX_WIFI_PRIORITY_HI_MASK                (0xf << (COEX_WIFI_PRIORITY_SHIFT_BASE * COEX_WIFI_PRIORITY_LO_IDX))

enum
{
    COEX_VER_1 = 0,     // current coex ver1, may be deprecated in future
    COEX_VER_2,         // incoming coex ver2
};
#endif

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

#if (WIFI_BT_COEX_VER >= 2)
uint32_t wifi_coex_aon_base_addr_get(void);
#endif

void wifi_init(uint8_t band,uint8_t mode);
void wifi_deinit(void);
void wifi_patch(void);
void wifi_precomp_config(uint8_t comp_idx);
void wifi_dpd_config(uint8_t dpd_idx);
void fw_agc_upload(void);

int wifi_get_fw_verion_info(char *info);

#if USE_CCA_TIMEOUT_WORKAROUND
void rampup_detthr_set(void);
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

void wifi_agc_umac2lmac_addr(void);

void wifi_set_test_mode(uint8_t wifi_test_mode);

uint8_t wifi_get_test_mode(void);

#ifndef HAL_CMU_RAM_CFG_SEL_MCU
#define HAL_CMU_RAM_CFG_SEL_MCU    HAL_CMU_RAM_CFG_SEL_SYS
#endif
void wifi_mem_dump_sel_sram(uint8_t mem_mux, enum HAL_CMU_RAM_CFG_SEL_T sel);

void wifi_config_11b_shaping(void);

void wifi_platform_init(void);

void wifi_platform_deinit(void);

bool wifi_get_ull_wafer_flag(void);

/****** Set hook config dynamically, and place to the end ******/
/*
 * Make sure that wifi FW is awake when calling these functions !!!
 */
void wifi_set_tb_ppdu_disable(bool disable);

void wifi_set_ignore_bcn_edca(bool ignore);

void wifi_set_debug_gpio(uint8_t enable, uint8_t *gpio, int count);

void wifi_set_fw_diag(bool enable);

#ifdef WIFI_RF_USE_BTC_APB_EN
void wifi_rf_use_btc_apb_en(bool rf_apb_en);
#endif

__STATIC_FORCEINLINE void wifi_set_freq_shift_1M(bool enable){}

#if (WIFI_BT_COEX_VER == 2)
int wifi_set_coex_wifi_pri_map(uint16_t type, uint8_t priority);
#endif

#ifdef __cplusplus
}
#endif

#endif //__WIFI_DRV_H__

