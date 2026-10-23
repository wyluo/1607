/***************************************************************************
 *
 * Copyright 2015-2022 BES.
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
#ifndef __PMU_BEST1700_H__
#define __PMU_BEST1700_H__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_chipid.h"

#define EXTPMU_REG(r)                       (((r) & 0x3FF) | 0x0000)
#define ANA_REG(r)                          (((r) & 0x3FF) | 0x1000)
#define RF_REG(r)                           (((r) & 0x3FF) | (0 << 10) | 0x2000)
#define RF1_REG(r)                          (((r) & 0x3FF) | (1 << 10) | 0x2000)
#define RF2_REG(r)                          (((r) & 0x3FF) | (2 << 10) | 0x2000)
#define RF3_REG(r)                          (((r) & 0x3FF) | (3 << 10) | 0x2000)
#define EXTANA_REG(r)                       (((r) & 0x3FF) | 0x3000)
#define RC_REG(r)                           (((r) & 0x3FF) | 0x4000)
#define PSRAMPHY_REG(r)                     (((r) & 0x3FF) | 0x5000)
#define USBPHY_REG(r)                       (((r) & 0x3FF) | 0x6000)
#define ITNPMU_REG(r)                       (((r) & 0x3FF) | 0x7000)

#define MAX_ITN_VMIC_CH_NUM                 2
#define MAX_EXT_VMIC_CH_NUM                 3
#define MAX_EXT_VMIC_CH_NUM_1806            2

#ifdef NO_EXT_PMU
#define MAX_VMIC_CH_NUM                     MAX_ITN_VMIC_CH_NUM
#else
#define MAX_VMIC_CH_NUM                     MAX_EXT_VMIC_CH_NUM
#endif

#ifdef  AUD_PLL_DOUBLE
#define SYSPLL_PLL_MULT                     2
#else
#define SYSPLL_PLL_MULT                     1
#endif

enum PMU_EFUSE_PAGE_T {
    PMU_EFUSE_PAGE_SECURITY         = 0,
    PMU_EFUSE_PAGE_BOOT             = 1,
    PMU_EFUSE_PAGE_FEATURE          = 2,
    PMU_EFUSE_PAGE_BATTER_LV        = 3,

    PMU_EFUSE_PAGE_BATTER_HV        = 4,
    PMU_EFUSE_PAGE_SW_CFG           = 5,
    PMU_EFUSE_PAGE_CODE_VER         = 6,
    PMU_EFUSE_PAGE_DCDC_CALIB       = 7,

    PMU_EFUSE_PAGE_DCDC_SMALL_BG    = 8,
    PMU_EFUSE_PAGE_LDO_CALIB        = 9,
    PMU_EFUSE_PAGE_RESERVED_10      = 10,
    PMU_EFUSE_PAGE_DCCALIB_L        = 11,

    PMU_EFUSE_PAGE_DCCALIB_L_LP     = 12,
    PMU_EFUSE_PAGE_RESERVED_13      = 13,
    PMU_EFUSE_PAGE_SAR_VREF         = 14,
    PMU_EFUSE_PAGE_TEMPERATURE      = 15,

    PMU_EFUSE_PAGE_GPADC_LV         = 0x10,
    PMU_EFUSE_PAGE_GPADC_MV         = 0x11,
    PMU_EFUSE_PAGE_GPADC_HV         = 0x12,
    PMU_EFUSE_PAGE_DCDC1_CALIB_NEW  = 0x13,

    PMU_EFUSE_PAGE_LDO_CALIB_NEW    = 0x14,
    PMU_EFUSE_PAGE_RESERVED_21      = 0x15,
    PMU_EFUSE_PAGE_RESERVED_22      = 0x16,
    PMU_EFUSE_PAGE_RESERVED_23      = 0x17,

    PMU_EFUSE_PAGE_RESERVED_24      = 0x18,
    PMU_EFUSE_PAGE_RESERVED_25      = 0x19,
    PMU_EFUSE_PAGE_RESERVED_26      = 0x1A,
    PMU_EFUSE_PAGE_RESERVED_27      = 0x1B,

    PMU_EFUSE_PAGE_RESERVED_28      = 0x1C,
    PMU_EFUSE_PAGE_VMIN_PVT         = 0x1D,
    PMU_EFUSE_PAGE_RESERVED_30      = 0x1E,
    PMU_EFUSE_PAGE_RESERVED_31      = 0x1F,
    PMU_EFUSE_PAGE_BUCK_BURST_THRESHOLD = 0x31,
    PMU_EFUSE_PAGE_RESERVED_50      = 0x32,
    PMU_EFUSE_PAGE_VBG_CALIB        = 0x33,
    PMU_EFUSE_PAGE_RESERVED_56      = 0x38,
    PMU_EFUSE_PAGE_RESERVED_57      = 0x39,
    PMU_EFUSE_PAGE_RESERVED_58      = 0x3A,
    PMU_EFUSE_PAGE_RESERVED_59      = 0x3B,
    PMU_EFUSE_PAGE_RESERVED_60      = 0x3C,
    PMU_EFUSE_PAGE_WIFI5G_TX_PWR    = 0x3E,
    PMU_EFUSE_PAGE_RESERVED_63      = 0x3F,
    PMU_EFUSE_PAGE_RESERVED_64      = 0x40,
    PMU_EFUSE_PAGE_RESERVED_65      = 0x41,
    PMU_EFUSE_PAGE_RESERVED_66      = 0x42,
    PMU_EFUSE_PAGE_RESERVED_67      = 0x43,
    PMU_EFUSE_PAGE_RESERVED_68      = 0x44,
    PMU_EFUSE_PAGE_RESERVED_70      = 0x46,

    PMU_EFUSE_PAGE_QTY              = 0x80,
};

enum PMU_EXT_EFUSE_PAGE_T {
    PMU_EXT_EFUSE_PAGE_RESERVED_0   = 0,
    PMU_EXT_EFUSE_PAGE_RESERVED_1   = 1,
    PMU_EXT_EFUSE_PAGE_RESERVED_2   = 2,
    PMU_EXT_EFUSE_PAGE_RESERVED_3   = 3,

    PMU_EXT_EFUSE_PAGE_RESERVED_4   = 4,
    PMU_EXT_EFUSE_PAGE_RESERVED_5   = 5,
    PMU_EXT_EFUSE_PAGE_RESERVED_6   = 6,
    PMU_EXT_EFUSE_PAGE_RESERVED_7   = 7,

    PMU_EXT_EFUSE_PAGE_LDO_VCORE    = 8,
    PMU_EXT_EFUSE_PAGE_RESERVED_9   = 9,
    PMU_EXT_EFUSE_PAGE_RESERVED_10  = 10,
    PMU_EXT_EFUSE_PAGE_RESERVED_11  = 11,

    PMU_EXT_EFUSE_PAGE_RESERVED_12  = 12,
    PMU_EXT_EFUSE_PAGE_RESERVED_13  = 13,
    PMU_EXT_EFUSE_PAGE_RESERVED_14  = 14,
    PMU_EXT_EFUSE_PAGE_RESERVED_15  = 15,

    PMU_EXT_EFUSE_PAGE_RESERVED_16  = 16,
    PMU_EXT_EFUSE_PAGE_RESERVED_17  = 17,
    PMU_EXT_EFUSE_PAGE_RESERVED_18  = 18,
    PMU_EXT_EFUSE_PAGE_RESERVED_19  = 19,

    PMU_EXT_EFUSE_PAGE_RESERVED_20  = 20,
    PMU_EXT_EFUSE_PAGE_RESERVED_21  = 21,
    PMU_EXT_EFUSE_PAGE_RESERVED_22  = 22,
    PMU_EXT_EFUSE_PAGE_RESERVED_23  = 23,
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

    PMU_IRQ_TYPE_QTY
};

enum PMU_PLL_DIV_TYPE_T {
    PMU_PLL_DIV_DIG,
    PMU_PLL_DIV_CODEC,
};

enum PMU_CHIP_TYPE_T {
    PMU_CHIP_TYPE_1803,
    PMU_CHIP_TYPE_1805,
    PMU_CHIP_TYPE_1806,
    PMU_CHIP_TYPE_1808,
    PMU_CHIP_TYPE_1809,
    PMU_CHIP_TYPE_1810,
    PMU_CHIP_TYPE_1806P,
};

enum PMU_GPIO_IRQ_TYPE_T {
    PMU_GPIO_IRQ_FALLING = 0,
    PMU_GPIO_IRQ_RISING,
    PMU_GPIO_IRQ_LOW_LEVEL,
    PMU_GPIO_IRQ_HIGH_LEVEL,
    PMU_GPIO_IRQ_NONE,
};

enum PMU_POWER_PROTECT_MODULE_T {
    PMU_POWER_PROTECT_MODULE_LDO_VBAT2VCORE = 0,
    PMU_POWER_PROTECT_MODULE_LDO_VCORE_L1   = 1,
    PMU_POWER_PROTECT_MODULE_LDO_VANA       = 2,
    PMU_POWER_PROTECT_MODULE_LDO_VIO        = 3,
    PMU_POWER_PROTECT_MODULE_LDO_VMEM       = 4,
    PMU_POWER_PROTECT_MODULE_LDO_VUSB       = 5,
    PMU_POWER_PROTECT_MODULE_LDO_VMEM2      = 6,
    PMU_POWER_PROTECT_MODULE_LDO_VMEM3      = 7,
    PMU_POWER_PROTECT_MODULE_LDO_VSENSOR    = 8,
    PMU_POWER_PROTECT_MODULE_BUCK_VCORE     = 9,
    PMU_POWER_PROTECT_MODULE_BUCK_VANA      = 10,
    PMU_POWER_PROTECT_MODULE_BUCK_VHPPA     = 11,
    PMU_POWER_PROTECT_MODULE_VBAT           = 12,
    PMU_POWER_PROTECT_MODULE_VMICA          = 13,
    PMU_POWER_PROTECT_MODULE_VMICB          = 14,
    PMU_POWER_PROTECT_MODULE_OTP            = 15,

    PMU_POWER_PROTECT_MODULE_QTY,
};

enum PMU_POWER_PROTECT_MODE_T {
    PMU_POWER_PROTECT_MODE_HW,
    PMU_POWER_PROTECT_MODE_SW,
};

enum PMU_POWER_PROTECT_HW_TYPE_T {
    PMU_POWER_PROTECT_HW_TYPE_PMU_OFF,
    PMU_POWER_PROTECT_HW_TYPE_LDO_OFF,
};

enum PMU_POWER_PROTECT_ABORT_SOURCE_T {
    PMU_POWER_PROTECT_ABORT_SOURCE_UNKNOW   = 0,
    PMU_POWER_PROTECT_ABORT_SOURCE_OC       = (1 << 0),
    PMU_POWER_PROTECT_ABORT_SOURCE_SC       = (1 << 1),
    PMU_POWER_PROTECT_ABORT_SOURCE_UV       = (1 << 2),
    PMU_POWER_PROTECT_ABORT_SOURCE_OV       = (1 << 3),
};

enum PMU_POWER_PROTECT_RET_T {
    PMU_POWER_PROTECT_RET_VALID             = 0,
    PMU_POWER_PROTECT_RET_INVALID_CHIP      = -1,
    PMU_POWER_PROTECT_RET_INVALID_EFUSE     = -2,
    PMU_POWER_PROTECT_RET_INVALID_MODULE    = -3,
    PMU_POWER_PROTECT_RET_INVALID_OSCP      = -4,
    PMU_POWER_PROTECT_RET_INVALID_UV        = -5,
    PMU_POWER_PROTECT_RET_INVALID_OV        = -6,
    PMU_POWER_PROTECT_RET_INVALID_TEMP      = -7,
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

enum PMU_BUCK_CLASSD_VOUT_LV_T {
    PMU_BUCK_CLASSD_VOUT_LV_0,
    PMU_BUCK_CLASSD_VOUT_LV_1,
    PMU_BUCK_CLASSD_VOUT_LV_2,
    PMU_BUCK_CLASSD_VOUT_LV_3,
    PMU_BUCK_CLASSD_VOUT_LV_4,
    PMU_BUCK_CLASSD_VOUT_LV_5,
    PMU_BUCK_CLASSD_VOUT_LV_6,
    PMU_BUCK_CLASSD_VOUT_LV_7,
    PMU_BUCK_CLASSD_VOUT_LV_8,
    PMU_BUCK_CLASSD_VOUT_LV_9,
    PMU_BUCK_CLASSD_VOUT_LV_10,
    PMU_BUCK_CLASSD_VOUT_LV_11,
    PMU_BUCK_CLASSD_VOUT_LV_12,
    PMU_BUCK_CLASSD_VOUT_LV_13,
    PMU_BUCK_CLASSD_VOUT_LV_14,
    PMU_BUCK_CLASSD_VOUT_LV_15,
    PMU_BUCK_CLASSD_VOUT_LV_16,
    PMU_BUCK_CLASSD_VOUT_LV_QTR,

    PMU_BUCK_CLASSD_VOUT_LV_QTY,
};

enum PMU_PSC_ANA_USER_T {
    PMU_PSC_ANA_USER_CODEC,
    PMU_PSC_ANA_USER_MIP,

    PMU_PSC_ANA_USER_QTY,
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

struct PMU_POWER_PROTECT_TYPE_T {
    bool ov_det_en;
    bool uv_det_en;
    bool osc_det_en;
    bool irq_en;
};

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

void pmu_codec_vad_save_power(void);

void pmu_codec_vad_restore_power(void);

void pmu_codec_clock_buf_config(int enable);

void pmu_usbpll_codec_clock_buf_config(int enable);

void pmu_rf_ana_init(void);

void pmu_vcorev_dig_enable(void);

void pmu_vcorev_dig_disable(void);

bool pmu_dig_set_volt_value(uint16_t dcdc_volt_mv, uint16_t logic_volt_mv, uint16_t ldo_volt_mv);

void syspll_pll_update(uint64_t pll_cfg_val);

void syspll_set_dig_div(uint32_t div);

void syspll_auto_calib_capbank(uint32_t codec_freq, uint32_t div);

bool pmu_codec_vcm_on(void);

void pmu_codec_vcm_enable(bool en);

void pmu_codec_vcm_enable_lpf(bool en);

void pmu_codec_lp_vcm(bool en);

void pmu_codec_set_vcm_low_vcm_lp(uint16_t v);

void pmu_codec_set_vcm_low_vcm_lpf(uint16_t v);

void pmu_codec_set_vcm_low_vcm(uint16_t v);

int pmu_gpadc_clear_chan_irq(unsigned short irq);

int pmu_gpadc_enable_chan(int ch, int enable);

void pmu_shipment_mode_enable(bool en);

void pmu_ldo_vio_enable(enum PMU_VIO_USER_T user);

void pmu_ldo_vio_disable(enum PMU_VIO_USER_T user);

void pmu_ldo_vsensor_enable(enum PMU_VSENSOR_USER_T user);

void pmu_ldo_vsensor_disable(enum PMU_VSENSOR_USER_T user);

void pmu_itn_reset_psram_itf(int set);

void pmu_itn_reset_usb_itf(int set);

void pmu_axi_freq_config(enum HAL_CMU_AXI_FREQ_T freq);

void pmu_wifi_freq_config(uint32_t freq);

void pmu_power_key_long_press(bool en);

int pmu_wdt_load_test(void);

void pmu_hw_uvp_vcore_disable(void);

void pmu_hw_uvp_vcore_enable(uint16_t vcore_mv);

void pmu_btc_freq_config(uint32_t freq);

void pmu_temperature_config(int temperature);

void pmu_rf_xtal_24m_output_buf_enable(int enable);

void pmu_wifi_rf_power_config(void);

void pmu_wifi_rf_power_deconfig(void);

void pmu_mip_power_config(bool on);

void pmu_mip_open(void (*cb)(void));

void pmu_mip_close(void);

void pmu_mip_start(void);

void pmu_mip_stop(void);

void pmu_mip_sleep(void);

void pmu_mip_wakeup(void);

int32_t pmu_read_temperature(void);

void pmu_buck_classd_enable(void);

void pmu_buck_classd_disable(void);

void pmu_buck_classd_set_dig_volt(enum PMU_BUCK_CLASSD_VOUT_LV_T lv, uint16_t mv);

bool pmu_get_dcdc_ramp_enable_status(void);

enum HAL_IOMUX_PIN_T pmu_get_uartcom_iomux_index(void);

void pmu_uartcom_iomux_init(bool func_uart);

void pmu_buck_vext_enable(enum PMU_VEXT_USER_T user, bool wait_stable);

void pmu_buck_vext_disable(enum PMU_VEXT_USER_T user);

void pmu_rc_fast_wakeup_enable(void);

void pmu_psc_ana_enable(enum PMU_PSC_ANA_USER_T user);

void pmu_psc_ana_disable(enum PMU_PSC_ANA_USER_T user);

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

uint32_t pmu_gpio_set_io_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel);

uint32_t pmu_gpio_set_io_drv(enum HAL_IOMUX_PIN_T pin, uint32_t val);

uint8_t pmu_gpio_setup_irq(enum HAL_GPIO_PIN_T pin, const struct HAL_GPIO_IRQ_CFG_T *cfg);

enum PMU_GPIO_IRQ_TYPE_T pmu_gpio_irq_type_get(void);

int pmu_gpio_lvshift_enable(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir);

int pmu_gpio_lvshift_disable(enum HAL_GPIO_PIN_T pin);

//=========================================================================
// APIs for pmu power protect
//=========================================================================

typedef void (*PMU_POWER_PROTECT_ABORT_IRQ_HANDLER_T)(enum PMU_POWER_PROTECT_MODULE_T module, enum PMU_POWER_PROTECT_ABORT_SOURCE_T source);

enum PMU_POWER_PROTECT_RET_T pmu_power_protect_config(enum PMU_POWER_PROTECT_MODULE_T module,
                            enum PMU_POWER_PROTECT_MODE_T mode,
                            enum PMU_POWER_PROTECT_HW_TYPE_T type,
                            const struct PMU_POWER_PROTECT_TYPE_T *cfg);

enum PMU_POWER_PROTECT_RET_T pmu_power_protect_irq_handler_set(PMU_POWER_PROTECT_ABORT_IRQ_HANDLER_T handler);

enum PMU_POWER_PROTECT_ABORT_SOURCE_T pmu_power_protect_abort_source_get(enum PMU_POWER_PROTECT_MODULE_T module);

#ifdef __cplusplus
}
#endif

#endif

