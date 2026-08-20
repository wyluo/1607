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
#ifndef __PMU_BEST1702_H__
#define __PMU_BEST1702_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_chipid.h"
#include CHIP_SPECIFIC_HDR(hal_analogif_ext1)
#include CHIP_SPECIFIC_HDR(hal_analogif_ext2)

#define ITNPMU_REG(r)                       (((r) & 0x3FF) | 0x0000)
#define ANA_REG(r)                          (((r) & 0x3FF) | 0x1000)
#define RF_REG(r)                           (((r) & 0x3FF) | (0 << 10) | 0x2000)
#define RF1_REG(r)                          (((r) & 0x3FF) | (1 << 10) | 0x2000)
#define RF2_REG(r)                          (((r) & 0x3FF) | (2 << 10) | 0x2000)
#define RF3_REG(r)                          (((r) & 0x3FF) | (3 << 10) | 0x2000)
#define USBPHY_REG(r)                       (((r) & 0x3FF) | 0x3000)
#define EXTPMU_REG(r)                       (((r) & 0x3FF) | 0x4000)
#define EXTCHG_REG(r)                       (((r) & 0x3FF) | 0x5000)
#define EXTANA_REG(r)                       (((r) & 0x3FF) | 0x5000)
#define PSRAMPHY_REG(r)                     (((r) & 0x3FF) | 0x6000)
#define RC_REG(r)                           (((r) & 0x3FF) | 0x7000)

// Ext1 spi
#define EXTPWM_REG(r)                       (((r) & 0x3FF) | 0x0000)
#define EXTCC_REG(r)                        (((r) & 0x3FF) | 0x1000)

// Ext2 spi
#define EXTVAD_REG(r)                       (((r) & 0x3FF) | 0x1000)

#define pmu_ext1_read(reg, val)             hal_analogif_ext1_reg_read(reg, val)
#define pmu_ext1_write(reg, val)            hal_analogif_ext1_reg_write(reg, val)

#define pmu_ext2_read(reg, val)             hal_analogif_ext2_reg_read(reg, val)
#define pmu_ext2_write(reg, val)            hal_analogif_ext2_reg_write(reg, val)

#define gpadc_reg_read(reg, val)            pmu_read(EXTPMU_REG(reg), val)
#define gpadc_reg_write(reg, val)           pmu_write(EXTPMU_REG(reg), val)

#define cap_reg_read(reg, val)              pmu_cap_reg_read(reg, val)
#define cap_reg_write(reg, val)             pmu_cap_reg_write(reg, val)

#define MAX_VMIC_CH_NUM                     2

enum PMU_MODULE_T {
    PMU_ANA,
    PMU_SENSOR,
    PMU_IO,
    PMU_MEM,
    PMU_USB,
    PMU_BAT2DIG,
    PMU_DIG_L,

    PMU_MODULE_QTY,
};

enum PMU_EFUSE_PAGE_T {
    PMU_EFUSE_PAGE_SECURITY     = 0x0,
    PMU_EFUSE_PAGE_BOOT         = 0x1,
    PMU_EFUSE_PAGE_FEATURE      = 0x2,
    PMU_EFUSE_PAGE_BATTER_LV    = 0x3,

    PMU_EFUSE_PAGE_BATTER_HV    = 0x4,
    PMU_EFUSE_PAGE_SW_CFG       = 0x5,
    PMU_EFUSE_PAGE_CODE_VER     = 0x6,
    PMU_EFUSE_PAGE_7            = 0x7,

    PMU_EFUSE_PAGE_8            = 0x8,
    PMU_EFUSE_PAGE_9            = 0x9,
    PMU_EFUSE_PAGE_A            = 0xA,
    PMU_EFUSE_PAGE_B            = 0xB,

    PMU_EFUSE_PAGE_C            = 0xC,
    PMU_EFUSE_PAGE_D            = 0xD,
    PMU_EFUSE_PAGE_E            = 0xE,
    PMU_EFUSE_PAGE_F            = 0xF,

    PMU_EFUSE_PAGE_GPADC_LV     = 0x10,
    PMU_EFUSE_PAGE_GPADC_MV     = 0x11,
    PMU_EFUSE_PAGE_GPADC_HV     = 0x12,
    PMU_EFUSE_PAGE_13           = 0x13,

    PMU_EFUSE_PAGE_14           = 0x14,
    PMU_EFUSE_PAGE_15           = 0x15,
    PMU_EFUSE_PAGE_16           = 0x16,
    PMU_EFUSE_PAGE_17           = 0x17,

    PMU_EFUSE_PAGE_18           = 0x18,
    PMU_EFUSE_PAGE_19           = 0x19,
    PMU_EFUSE_PAGE_1A           = 0x1A,
    PMU_EFUSE_PAGE_1B           = 0x1B,

    PMU_EFUSE_PAGE_1C           = 0x1C,
    PMU_EFUSE_PAGE_1D           = 0x1D,
    PMU_EFUSE_PAGE_1E           = 0x1E,
    PMU_EFUSE_PAGE_1F           = 0x1F,

    PMU_EFUSE_PAGE_30           = 0x30,
    PMU_EFUSE_PAGE_31           = 0x31,
    PMU_EFUSE_PAGE_32           = 0x32,
    PMU_EFUSE_PAGE_33           = 0x33,

    PMU_EFUSE_PAGE_34           = 0x34,
    PMU_EFUSE_PAGE_35           = 0x35,
    PMU_EFUSE_PAGE_3B           = 0x3B,
    PMU_EFUSE_PAGE_3C           = 0x3C,
    PMU_EFUSE_PAGE_3D           = 0x3D,
    PMU_EFUSE_PAGE_3E           = 0x3E,

    PMU_EFUSE_PAGE_QTY,
};

enum PMU_EXT_EFUSE_PAGE_T {
    PMU_EXT_EFUSE_PAGE_0        = 0x0,
    PMU_EXT_EFUSE_PAGE_1        = 0x1,
    PMU_EXT_EFUSE_PAGE_2        = 0x2,
    PMU_EXT_EFUSE_PAGE_3        = 0x3,

    PMU_EXT_EFUSE_PAGE_4        = 0x4,
    PMU_EXT_EFUSE_PAGE_5        = 0x5,
    PMU_EXT_EFUSE_PAGE_6        = 0x6,
    PMU_EXT_EFUSE_PAGE_7        = 0x7,

    PMU_EXT_EFUSE_PAGE_8        = 0x8,
    PMU_EXT_EFUSE_PAGE_9        = 0x9,
    PMU_EXT_EFUSE_PAGE_A        = 0xA,
    PMU_EXT_EFUSE_PAGE_B        = 0xB,

    PMU_EXT_EFUSE_PAGE_C        = 0xC,
    PMU_EXT_EFUSE_PAGE_D        = 0xD,
    PMU_EXT_EFUSE_PAGE_E        = 0xE,
    PMU_EXT_EFUSE_PAGE_F        = 0xF,

    PMU_EXT_EFUSE_PAGE_10       = 0x10,
    PMU_EXT_EFUSE_PAGE_11       = 0x11,
    PMU_EXT_EFUSE_PAGE_12       = 0x12,
    PMU_EXT_EFUSE_PAGE_13       = 0x13,

    PMU_EXT_EFUSE_PAGE_14       = 0x14,
    PMU_EXT_EFUSE_PAGE_15       = 0x15,
    PMU_EXT_EFUSE_PAGE_16       = 0x16,
    PMU_EXT_EFUSE_PAGE_17       = 0x17,

    PMU_EXT_EFUSE_PAGE_18       = 0x18,
    PMU_EXT_EFUSE_PAGE_19       = 0x19,
    PMU_EXT_EFUSE_PAGE_1A       = 0x1A,
    PMU_EXT_EFUSE_PAGE_1B       = 0x1B,

    PMU_EXT_EFUSE_PAGE_1C       = 0x1C,
    PMU_EXT_EFUSE_PAGE_1D       = 0x1D,
    PMU_EXT_EFUSE_PAGE_1E       = 0x1E,
    PMU_EXT_EFUSE_PAGE_1F       = 0x1F,

    PMU_EXT_EFUSE_PAGE_QTY,
};

enum PMU_IRQ_TYPE_T {
    PMU_IRQ_TYPE_PWRKEY,
    PMU_IRQ_TYPE_GPADC,
    PMU_IRQ_TYPE_RTC,
    PMU_IRQ_TYPE_CHARGER,
    PMU_IRQ_TYPE_GPIO,
    PMU_IRQ_TYPE_POWER_ABORT,
    PMU_IRQ_TYPE_CAPSENSOR,
    PMU_IRQ_TYPE_PRESSURE,
    PMU_IRQ_TYPE_MIP,
    PMU_IRQ_TYPE_AC_PRESENT,
    PMU_IRQ_TYPE_STANDBY,
    PMU_IRQ_TYPE_OVER_CHARGER,
    PMU_IRQ_TYPE_FUEL_GAUGE,

    PMU_IRQ_TYPE_QTY
};

enum PMU_PLL_DIV_TYPE_T {
    PMU_PLL_DIV_DIG,
    PMU_PLL_DIV_CODEC,
};

enum PMU_CHIP_TYPE_T {
    PMU_CHIP_TYPE_1810P,
    PMU_CHIP_TYPE_1813,
    PMU_CHIP_TYPE_1806P,
};

enum PMU_GPIO_IRQ_TYPE_T {
    PMU_GPIO_IRQ_FALLING = 0,
    PMU_GPIO_IRQ_RISING,
    PMU_GPIO_IRQ_LOW_LEVEL,
    PMU_GPIO_IRQ_HIGH_LEVEL,
    PMU_GPIO_IRQ_NONE,
};

enum PMU_VUSB_SW1_USER_T {
    PMU_VUSB_SW1_USER_USBPHY                = (1 << 0),
    PMU_VUSB_SW1_USER_1                     = (1 << 1),
};

enum PMU_VUSB_SW2_USER_T {
    PMU_VUSB_SW2_USER_BT_RF                 = (1 << 0),
    PMU_VUSB_SW2_USER_WIFI_RF               = (1 << 1),
    PMU_VUSB_SW2_USER_2                     = (1 << 2),
};

enum PMU_VIO_USER_T {
    PMU_VIO_USER_WIFI_RF                    = (1 << 0),
    PMU_VIO_USER_USER1                      = (1 << 1),
};

enum PMU_VSENSOR_USER_T {
    PMU_VSENSOR_USER_WIFI_RF                = (1 << 0),
    PMU_VSENSOR_USER_PMU_ANA_GPIO           = (1 << 1),
    PMU_VSENSOR_USER_PMU_ANA_MIP            = (1 << 2),
    PMU_VSENSOR_USER_USER1                  = (1 << 3),
    PMU_VSENSOR_USER_MIP                    = (1 << 4),
};

enum PMU_VEXT_USER_T {
    PMU_VEXT_USER_0                         = (1 << 0),
    PMU_VEXT_USER_VSENSOR2                  = (1 << 1),
    PMU_VEXT_USER_VSENSOR3                  = (1 << 2),
    PMU_VEXT_USER_VSENSOR4                  = (1 << 3),
    PMU_VEXT_USER_VSENSOR5                  = (1 << 4),
};

enum PMU_VEXT2VSENSOR_ID_T {
    PMU_VEXT2VSENSOR_ID_2,
    PMU_VEXT2VSENSOR_ID_3,
    PMU_VEXT2VSENSOR_ID_4,
    PMU_VEXT2VSENSOR_ID_5,
};

enum PMU_VEXT2VSENSOR2_USER_T {
    PMU_VEXT2VSENSOR2_USER_MIC_BIAS         = (1 << 0),
    PMU_VEXT2VSENSOR2_USER_1                = (1 << 1),
};

enum PMU_VEXT2VSENSOR3_USER_T {
    PMU_VEXT2VSENSOR3_USER_MIC_BIAS         = (1 << 0),
    PMU_VEXT2VSENSOR3_USER_1                = (1 << 1),
};

enum PMU_VEXT2VSENSOR4_USER_T {
    PMU_VEXT2VSENSOR4_USER_0                = (1 << 0),
    PMU_VEXT2VSENSOR4_USER_1                = (1 << 1),
};

enum PMU_VEXT2VSENSOR5_USER_T {
    PMU_VEXT2VSENSOR5_USER_0                = (1 << 0),
    PMU_VEXT2VSENSOR5_USER_1                = (1 << 1),
};

enum PMU_VAON_USER_T {
    PMU_VAON_USER_HALL                      = (1 << 0),
    PMU_VAON_USER_USER_1                    = (1 << 1),
};

enum PMU_POGO_AC_PRESENT_STATUS_T {
    PMU_POGO_AC_PRESENT_IN,
    PMU_POGO_AC_PRESENT_OUT,
};

enum PMU_POGO_STANDBY_STATUS_T {
    PMU_POGO_STANDBY_IN,
    PMU_POGO_STANDBY_OUT,
};

enum PMU_POGO_OVER_CHARGER_STATUS_T {
    PMU_POGO_OVER_CHARGER_IN,
    PMU_POGO_OVER_CHARGER_OUT,
};

union SECURITY_VALUE_T {
    struct {
        unsigned short security_en      :1;
        unsigned short mode             :1;
        unsigned short sig_type         :1;
        unsigned short reserved         :1;
        unsigned short key_id           :2;
        unsigned short vendor_id        :5;
        unsigned short flash_id         :1;
        unsigned short chksum           :4;
    } root;
    struct {
        unsigned short security_en      :1;
        unsigned short mode             :1;
        unsigned short sig_type         :1;
        unsigned short skip_romkey      :1;
        unsigned short key_id           :2;
        unsigned short reg_base         :2;
        unsigned short reg_size         :2;
        unsigned short reg_offset       :1;
        unsigned short flash_id         :1;
        unsigned short chksum           :4;
    } otp;
    unsigned short reg;
};
#define SECURITY_VALUE_T                    SECURITY_VALUE_T

struct PMU_LED_BR_CFG_T {
    uint16_t off_time_ms;
    uint16_t on_time_ms;
    uint16_t fade_time_ms;
    uint16_t max_brightness;
    uint16_t min_brightness;
    uint16_t fade_off_time_ms;
    uint16_t fade_on_time_ms;
    bool keep_on;
    bool keep_off;
};

#define PMU_LED_BR_CFG_T PMU_LED_BR_CFG_T

void pmu_rf_ana_init(void);

enum HAL_FLASH_ID_T pmu_get_boot_flash_ctrl_id(void);

enum PMU_CHIP_TYPE_T pmu_get_chip_type(void);

enum HAL_CHIP_METAL_ID_T pmu_get_metal_id(void);

void pmu_codec_hppa_enable(int enable);

uint32_t pmu_codec_mic_bias_remap(uint32_t map);

void pmu_codec_mic_bias_enable(uint32_t map, int enable);

void pmu_codec_mic_bias_noremap_enable(uint32_t map, int enable);

void pmu_codec_mic_bias_lowpower_mode(uint32_t map, int enable);

void pmu_codec_mic_bias_noremap_lowpower_mode(uint32_t map, int enable);

int pmu_codec_volt_ramp_up(void);

int pmu_codec_volt_ramp_down(void);

bool pmu_codec_vcm_on(void);

void pmu_codec_vcm_enable(bool en);

void pmu_codec_vcm_enable_lpf(bool en);

void pmu_codec_lp_vcm(bool en);

void pmu_codec_set_vcm_low_vcm_lp(uint16_t v);

void pmu_codec_set_vcm_low_vcm_lpf(uint16_t v);

void pmu_codec_set_vcm_low_vcm(uint16_t v);

int pmu_gpadc_clear_chan_irq(unsigned short irq);

int pmu_gpadc_enable_chan(int ch, int enable);

int pmu_sar_input_buf_enable(int enable);

void pmu_ldo_vusb_sw1_enable(enum PMU_VUSB_SW1_USER_T user);

void pmu_ldo_vusb_sw1_disable(enum PMU_VUSB_SW1_USER_T user);

void pmu_ldo_vusb_sw2_enable(enum PMU_VUSB_SW2_USER_T user);

void pmu_ldo_vusb_sw2_disable(enum PMU_VUSB_SW2_USER_T user);

void pmu_ldo_vio_enable(enum PMU_VIO_USER_T user);

void pmu_ldo_vio_disable(enum PMU_VIO_USER_T user);

void pmu_ldo_vsensor_enable(enum PMU_VSENSOR_USER_T user);

void pmu_ldo_vsensor_disable(enum PMU_VSENSOR_USER_T user);

void pmu_axi_freq_config(enum HAL_CMU_AXI_FREQ_T freq);

int pmu_wdt_load_test(void);

void pmu_btc_freq_config(uint32_t freq);

void pmu_temperature_config(int temperature);

int32_t pmu_read_temperature(void);

void pmu_vcore_l_ramp_map_ctrl(int set);

void pmu_buck_vext_enable(enum PMU_VEXT_USER_T user, bool wait_stable);

void pmu_buck_vext_disable(enum PMU_VEXT_USER_T user);

void pmu_fast_wakeup_enable(void);

int pmu_ext_get_efuse(enum PMU_EXT_EFUSE_PAGE_T page, unsigned short *efuse);

typedef void (*PMU_DIG_SET_VOLT_CALLBACK_T)(bool tx2p_mode);

void pmu_set_dig_set_volt_callback(PMU_DIG_SET_VOLT_CALLBACK_T cb);

void pmu_shipment_mode_enable(bool en);

void pmu_subsys_freq_config(enum HAL_CMU_CPU_ID_T cpu_id, enum HAL_CMU_FREQ_T freq);

void pmu_psc_codec_enable(void);

void pmu_psc_codec_disable(void);

void pmu_cap_reg_read(unsigned short reg, unsigned short *val);

void pmu_cap_reg_write(unsigned short reg, unsigned short val);

int pmu_gpadc_adc2volt(uint16_t gpadcVal, enum HAL_GPADC_CHAN_T channel, int32_t *voltage);

void pmu_bt_tx2p_init(void);

//=========================================================================
// APIs for main chip interface
//=========================================================================

void pmu_itn_reset_psram_itf(int set);

void pmu_itn_reset_usb_itf(int set);

void pmu_rf_xtal_24m_output_buf_enable(int enable);

void pmu_usbpll_codec_clock_buf_config(int enable);

uint16_t pmu_bbpll_get_ref(void);

void pmu_bbpll_pll_update(uint64_t pll_cfg_val);

void pmu_bbpll_set_dig_div(uint32_t div);

//=========================================================================
// APIs for 1810p pmu
//=========================================================================

typedef void (*PMU_POGO_AC_PRESENT_IRQ_HANDLER_T)(enum PMU_POGO_AC_PRESENT_STATUS_T status);

typedef void (*PMU_POGO_STANDBY_IRQ_HANDLER_T)(enum PMU_POGO_STANDBY_STATUS_T status);

typedef void (*PMU_POGO_OVER_CHARGER_IRQ_HANDLER_T)(enum PMU_POGO_OVER_CHARGER_STATUS_T status);

void pmu_psc_capsensor_enable(void);

void pmu_psc_capsensor_disable(void);

void pmu_psc_fuel_gauge_enable(void);

void pmu_psc_fuel_gauge_disable(void);

void pmu_psc_pwm_enable(void);

void pmu_psc_pwm_disable(void);

void pmu_psc_sdio_enable(void);

void pmu_psc_sdio_disable(void);

void pmu_vext2vsensor2_enable(enum PMU_VEXT2VSENSOR2_USER_T user, int enable);

void pmu_vext2vsensor3_enable(enum PMU_VEXT2VSENSOR3_USER_T user, int enable);

void pmu_vext2vsensor4_enable(enum PMU_VEXT2VSENSOR4_USER_T user, int enable);

void pmu_vext2vsensor5_enable(enum PMU_VEXT2VSENSOR5_USER_T user, int enable);

void pmu_ldo_vaon_enable(enum PMU_VAON_USER_T user);

void pmu_ldo_vaon_disable(enum PMU_VAON_USER_T user);

void pmu_pogo_ac_present_set_irq_handler(PMU_POGO_AC_PRESENT_IRQ_HANDLER_T handler);

void pmu_pogo_ac_present_init(void);

void pmu_pogo_standby_set_irq_handler(PMU_POGO_STANDBY_IRQ_HANDLER_T handler);

void pmu_pogo_standby_init(void);

void pmu_pogo_over_charger_set_irq_handler(PMU_POGO_OVER_CHARGER_IRQ_HANDLER_T handler);

void pmu_pogo_over_charger_init(void);

//=========================================================================
// APIs for pmu gpio
//=========================================================================

enum HAL_GPIO_DIR_T pmu_gpio_pin_get_dir(enum HAL_GPIO_PIN_T pin);

void pmu_gpio_pin_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir);

void pmu_gpio_pin_set_dir(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir, uint8_t val_for_out);

void pmu_gpio_pin_set(enum HAL_GPIO_PIN_T pin);

void pmu_gpio_pin_clr(enum HAL_GPIO_PIN_T pin);

uint8_t pmu_gpio_pin_get_input_val(enum HAL_GPIO_PIN_T pin);

uint8_t pmu_gpio_pin_get_output_val(enum HAL_GPIO_PIN_T pin);

uint8_t pmu_gpio_setup_irq(enum HAL_GPIO_PIN_T pin, const struct HAL_GPIO_IRQ_CFG_T *cfg);

enum HAL_GPIO_BOTH_EDGE_IRQ_TYPE_T pmu_gpio_both_edge_irq_type_get(enum HAL_GPIO_PIN_T pin);

uint32_t pmu_gpio_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel);

uint32_t pmu_gpio_set_io_drv(enum HAL_IOMUX_PIN_T pin, uint32_t val);

//=========================================================================
// APIs for mem_test
//=========================================================================

bool pmu_dig_set_volt_value(uint16_t dcdc_volt_mv, uint16_t logic_volt_mv, uint16_t ldo_volt_mv);

int pmu_reg_test(void);

#ifdef __cplusplus
}
#endif

#endif

