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
#ifndef __PMU_H__
#define __PMU_H__

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include "hal_analogif.h"
#include "hal_cmu.h"
#include "hal_gpio.h"
#include "hal_gpadc.h"
#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(pmu)
#include "system_utils.h"

#define PMU_DEBUG_TRACE(n, s, ...)          TR_DUMMY(n, s, ##__VA_ARGS__)
#define PMU_INFO_TRACE_IMM(n, s, ...)       TR_INFO((n) | TR_ATTR_IMM, s, ##__VA_ARGS__)
#define PMU_INFO_TRACE(n, s, ...)           TR_INFO(n, s, ##__VA_ARGS__)

#ifndef ISPI_PMU_REG
#define ISPI_PMU_REG(reg)                   (reg)
#endif
#define pmu_read(reg, val)                  hal_analogif_reg_read(ISPI_PMU_REG(reg), val)
#define pmu_write(reg, val)                 hal_analogif_reg_write(ISPI_PMU_REG(reg), val)

#define  PMU_MANUAL_MODE                    1
#define  PMU_AUTO_MODE                      0
#define  PMU_LDO_ON                         1
#define  PMU_LDO_OFF                        0
#define  PMU_LP_MODE_ON                     1
#define  PMU_LP_MODE_OFF                    0
#define  PMU_DSLEEP_MODE_ON                 1
#define  PMU_DSLEEP_MODE_OFF                0

#ifndef RTC_CALENDAR_YEAR_REF
#define RTC_CALENDAR_YEAR_REF               2000
#endif

#ifndef SECURITY_VALUE_T
union SECURITY_VALUE_T {
    struct {
        unsigned short security_en      :1;
        unsigned short key_id           :3;
        unsigned short key_chksum       :2;
        unsigned short vendor_id        :6;
        unsigned short vendor_chksum    :3;
        unsigned short chksum           :1;
    };
    unsigned short reg;
};
#endif

#ifndef BOOT_DEV_CFG_T
union BOOT_DEV_CFG_T {
    struct {
        unsigned short dev_type         :3;
        unsigned short page_type        :1;
        unsigned short ecc_type         :3;
        unsigned short plane_num        :2;
        unsigned short plane_offset_type:2;
        unsigned short sec_rsa_raw_key  :1;
        unsigned short chksum           :4;
    };
    unsigned short reg;
};
#endif

enum PMU_CHARGER_STATUS_T {
    PMU_CHARGER_PLUGIN,
    PMU_CHARGER_PLUGOUT,
    PMU_CHARGER_UNKNOWN,
};

enum PMU_POWER_ON_CAUSE_T {
    PMU_POWER_ON_CAUSE_NONE,
    PMU_POWER_ON_CAUSE_POWER_KEY,
    PMU_POWER_ON_CAUSE_RTC,
    PMU_POWER_ON_CAUSE_CHARGER_ACON,
    PMU_POWER_ON_CAUSE_CHARGER_ACOFF,
};

enum PMU_USB_PIN_CHK_STATUS_T {
    PMU_USB_PIN_CHK_NONE,
    // Chip acts as host
    PMU_USB_PIN_CHK_DEV_CONN,
    // Chip acts as host
    PMU_USB_PIN_CHK_DEV_DISCONN,
    // Chip acts as device
    PMU_USB_PIN_CHK_HOST_RESUME,

    PMU_USB_PIN_CHK_STATUS_QTY
};

enum PMU_USB_CONFIG_TYPE_T {
    PMU_USB_CONFIG_TYPE_NONE,
    PMU_USB_CONFIG_TYPE_DEVICE,
    PMU_USB_CONFIG_TYPE_HOST,
};

enum PMU_POWER_MODE_T {
    PMU_POWER_MODE_NONE,
    PMU_POWER_MODE_LDO,
    PMU_POWER_MODE_ANA_DCDC,
    PMU_POWER_MODE_DIG_DCDC,
};

enum PMU_VIORISE_REQ_USER_T {
   PMU_VIORISE_REQ_USER_PWL0,
   PMU_VIORISE_REQ_USER_PWL1,
   PMU_VIORISE_REQ_USER_FLASH,
   PMU_VIORISE_REQ_USER_CHARGER,
   PMU_VIORISE_REQ_USER_SDIO,
   PMU_VIORISE_REQ_USER_WIFI_VCO,

   PMU_VIORISE_REQ_USER_QTY
};

enum PMU_BOOT_CAUSE_T {
    PMU_BOOT_CAUSE_NULL                 = 0,
    PMU_BOOT_CAUSE_POWER_KEY            = (1 << 0),
    PMU_BOOT_CAUSE_DIG_WDT              = (1 << 1),
    PMU_BOOT_CAUSE_DIG_REBOOT           = (1 << 2),
    PMU_BOOT_CAUSE_AC_IN                = (1 << 3),
    PMU_BOOT_CAUSE_AC_OUT               = (1 << 4),
    PMU_BOOT_CAUSE_RTC                  = (1 << 5),
    PMU_BOOT_CAUSE_PMU_WDT              = (1 << 6),
    PMU_BOOT_CAUSE_RESET_KEY            = (1 << 7),
    PMU_BOOT_CAUSE_LONG_PRESS           = (1 << 8),
    PMU_BOOT_CAUSE_VCHG_COMMAND         = (1 << 9),
    PMU_BOOT_CAUSE_VCORE_LOW            = (1 << 10),
    PMU_BOOT_CAUSE_VBAT_OVP             = (1 << 11),
};

enum PMU_RAMP_MAP_T {
    PMU_RAMP_MAP_VCORE                  = (1 << 0),
    PMU_RAMP_MAP_VANA                   = (1 << 1),
    PMU_RAMP_MAP_VHPPA                  = (1 << 2),
    PMU_RAMP_MAP_VEXT                   = (1 << 3),
    PMU_RAMP_MAP_VCLASSD                = (1 << 4),
    PMU_RAMP_MAP_VCORE_L                = (1 << 5),
};

enum PMU_BIG_BANDGAP_USER_T {
    PMU_BIG_BANDGAP_USER_GPADC          = (1 << 0),
    PMU_BIG_BANDGAP_USER_SAR_VREF_OUTPUT = (1 << 1),
    PMU_BIG_BANDGAP_USER_PMU_REBOOT     = (1 << 2),
    PMU_BIG_BANDGAP_USER_VMIC1          = (1 << 3),
    PMU_BIG_BANDGAP_USER_VMIC2          = (1 << 4),
};

enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T {
    PMU_EXT_CRYSTAL_CLKOUT_PIN_0,
    PMU_EXT_CRYSTAL_CLKOUT_PIN_1,
    PMU_EXT_CRYSTAL_CLKOUT_PIN_2,
};

enum PMU_NTC_USER_T {
    PMU_NTC_USER_BT,
    PMU_NTC_USER_PMU,
    PMU_NTC_USER_WIFI,

    PMU_NTC_USER_QTY,
};

enum PMU_VUSB_USER_T {
    // Internal use
    PMU_VUSB_USER_SW1,
    PMU_VUSB_USER_SW2,
    PMU_VUSB_USER_SW3,
    PMU_VUSB_USER_SW4,
    PMU_VUSB_USER_SW5,

    PMU_VUSB_USER_USBPHY,
    PMU_VUSB_USER_WIFI,
    PMU_VUSB_USER_EMMC,
    PMU_VUSB_USER_LCD,
    PMU_VUSB_USER_BT,
    PMU_VUSB_USER_USB_APP,
    PMU_VUSB_USER_11,
    PMU_VUSB_USER_12,
    PMU_VUSB_USER_13,
    PMU_VUSB_USER_14,
    PMU_VUSB_USER_15,

    PMU_VUSB_USER_QTY,

    PMU_LDO_VUSB_USER_BT_RF_PA_BIAS = PMU_VUSB_USER_BT,
    PMU_LDO_VUSB_USER_WIFI_RF_PA_BIAS = PMU_VUSB_USER_WIFI,
    PMU_LDO_VUSB_USER_USB_APP = PMU_VUSB_USER_USB_APP,
    PMU_LDO_VUSB_USER_EMMC = PMU_VUSB_USER_EMMC,
    PMU_LDO_VUSB_USER_LCD = PMU_VUSB_USER_LCD,
};

struct PMU_NTC_MONITOR_CTX_T {
    uint32_t interval_ms;
    bool enable;
};

struct PMU_NTC_CTX_T {
    int temperature;
    uint32_t temperature_update_ms;
    uint32_t monitor_interval_ms;
};

#ifndef PMU_LED_BR_CFG_T
struct PMU_LED_BR_CFG_T {
    uint16_t off_time_ms;
    uint16_t on_time_ms;
    uint16_t fade_time_ms;
};
#endif

typedef void (*PMU_USB_PIN_CHK_CALLBACK)(enum PMU_USB_PIN_CHK_STATUS_T status);

typedef void (*PMU_CHARGER_IRQ_HANDLER_T)(enum PMU_CHARGER_STATUS_T status);

typedef void (*PMU_WDT_IRQ_HANDLER_T)(void);

typedef void (*PMU_CAP_IRQ_HANDLER_T)(void);

typedef void (*PMU_PRESSURE_IRQ_HANDLER_T)(void);

typedef void (*PMU_IRQ_UNIFIED_HANDLER_T)(uint16_t irq_status);

typedef void (*PMU_RTC_CALENDAR_IRQ_HANDLER_T)(struct RTC_CALENDAR_FORMAT_T *calendar);

typedef void (*PMU_RTC_IRQ_HANDLER_T)(uint32_t seconds);

struct LPO_CAL_CFG_T {
    uint16_t bias;
    uint16_t const_bias;
};

struct BUCK_CAL_CFG_T {
    uint16_t vhppa_is_gain;
    uint16_t vhppa_threshold;
    uint16_t vana_is_gain;
    uint16_t vana_threshold;
    uint16_t vcore_is_gain;
    uint16_t vcore_threshold;
    uint16_t vext_is_gain;
    uint16_t vext_threshold;
    uint16_t vclassd_is_gain;
    uint16_t vclassd_threshold;
};

struct PMU_MAIN_CTX_T {
    uint16_t vcodec_mv;
    uint16_t vana_mv;
    uint16_t vext_mv;
    uint32_t ext_metal_id;
};

struct PMU_DRV_BOOT_OPS_T {
    void (*boot_cause_init)(enum PMU_BOOT_CAUSE_T *cause, bool *first_pwr_up);
    void (*boot_init)(int usb_reopen, struct LPO_CAL_CFG_T *lpo_cfg);
    uint16_t (*ldo_dig_mv_to_val)(uint16_t mv);
    uint16_t (*dcdc_dig_mv_to_val)(uint16_t mv);
    uint16_t (*logic_mv_to_val)(uint16_t mv);
    void (*dig_init_volt)(uint16_t ldo_volt);
    void (*wdt_stop)(void);
    int (*wdt_config)(uint32_t irq_ms, uint32_t reset_ms);
    void (*wdt_start)(void);
    void (*wdt_feed)(void);
    int (*get_ext_efuse)(unsigned short page, unsigned short *efuse);
    void (*external_crystal_init)(int enable, int *p_inited);
    void (*clock_sel_ext32k)(int sel_ext32k);
    void (*shutdown)(bool enable);
    void (*boot_init_usb)(void);
    void (*get_main_ctx)(struct PMU_MAIN_CTX_T *ctx);
    void (*uart_enable)(void);
};

struct PMU_DRV_OPS_T {
    void (*config_irq)(void);
    void (*config_dcdc)(struct BUCK_CAL_CFG_T *buck_cfg);
    void (*config_ldo)(void);
    void (*config_load_sw)(void);
    void (*config_gpadc)(uint16_t gpadc_vref_volt);
    void (*config_bandgap)(void);
    void (*ldo_mode_en)(enum PMU_POWER_MODE_T mode);
    void (*dcdc_ana_mode_en)(enum PMU_POWER_MODE_T mode);
    void (*dcdc_dual_mode_en)(enum PMU_POWER_MODE_T mode);
    void (*vcore_l_bypass_cfg)(bool bypass, bool auto_mode);
    uint16_t (*vhppa_mv_to_val)(bool ldo, uint16_t mv);
    void (*dcdc_hppa_en)(int enable);
    void (*dcdc_hppa_set_volt)(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v);
    void (*dcdc_hppa_get_volt)(unsigned short *normal_vp, unsigned short *dsleep_vp);
    uint16_t (*dcdc_ana_mv_to_val)(uint16_t mv);
    void (*dcdc_ana_set_volt)(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v);
    void (*dcdc_ana_get_volt)(unsigned short *normal_vp, unsigned short *dsleep_vp);
    void (*dcdc_dig_set_volt)(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v);
    void (*dcdc_dig_get_volt)(unsigned short *normal_vp, unsigned short *dsleep_vp);
    void (*module_set_volt)(unsigned char module, unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v);
    void (*module_get_volt)(unsigned char module, unsigned short *normal_vp, unsigned short *sleep_vp);
    void (*module_config)(unsigned char module, unsigned short is_manual, unsigned short ldo_on, unsigned short lp_mode, unsigned short dpmode);
    void (*codec_mic_bias_noremap_enable)(uint32_t map, int enable);
    void (*codec_mic_bias_set_volt)(uint32_t map, uint32_t mv);
    uint16_t (*buck_vext_mv_to_val)(uint16_t mv);
    void (*buck_vext_set_volt)(unsigned short normal_v, unsigned short dsleep_v, unsigned short rc_v);
    void (*buck_vext_get_volt)(unsigned short *normal_vp, unsigned short *dsleep_vp);
    void (*buck_vext_enable)(int enable);
    void (*sleep_en)(unsigned char sleep_en);
    void (*sleep)(uint16_t ramp_map);
    void (*wakeup)(uint16_t ramp_map);
    void (*charger_init)(void);
    void (*charger_set_irq_handler)(PMU_CHARGER_IRQ_HANDLER_T handler);
    int (*capsensor_set_irq_handler)(PMU_CAP_IRQ_HANDLER_T handler);
    enum PMU_CHARGER_STATUS_T (*charger_get_status)(void);
    int (*pwrkey_set_irq)(enum HAL_PWRKEY_IRQ_T type);
    bool (*pwrkey_pressed)(void);
    enum HAL_PWRKEY_IRQ_T (*pwrkey_irq_value_to_state)(uint16_t irq_status);
    void (*pwrkey_hw_reset_enable)(uint8_t seconds);
    void (*pwrkey_hw_reset_disable)(void);
    void (*led_set_hiz)(enum HAL_GPIO_PIN_T pin);
    void (*led_set_direction)(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir);
    enum HAL_GPIO_DIR_T (*led_get_direction)(enum HAL_GPIO_PIN_T pin);
    void (*led_set_voltage_domains)(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt);
    void (*led_set_pull_select)(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel);
    void (*led_set_value)(enum HAL_GPIO_PIN_T pin, int data);
    int (*led_get_value)(enum HAL_GPIO_PIN_T pin);
    void (*led_breathing_enable)(enum HAL_IOMUX_PIN_T pin, const struct PMU_LED_BR_CFG_T *cfg);
    void (*led_breathing_disable)(enum HAL_IOMUX_PIN_T pin);
    int (*wdt_load_test)(void);
    void (*codec_vcm_enable)(bool en);
    void (*codec_vcm_enable_lpf)(bool en);
    void (*codec_lp_vcm)(bool en);
    void (*codec_set_vcm_low_vcm_lp)(uint16_t v);
    void (*codec_set_vcm_low_vcm_lpf)(uint16_t v);
    void (*codec_set_vcm_low_vcm)(uint16_t v);
    uint16_t (*vio_mv_to_val)(uint16_t mv);
    void (*vio_enable)(int enable);
    uint16_t (*vsensor_mv_to_val)(uint16_t mv);
    void (*vsensor_enable)(int enable);
    uint16_t (*vusb_mv_to_val)(uint16_t mv);
    void (*vusb_enable)(int enable);
    void (*vusb_switch_enable)(uint8_t sw_id, int enable);
    int (*get_gpadc_data_bits)(void);
    void (*sar_adc_vref_enable)(void);
    void (*sar_adc_vref_disable)(void);
    int (*gpadc_div_ctrl)(enum HAL_GPADC_CHAN_T channel, int enable);
    int (*sar_input_buf_enable)(int enable);
    void (*fast_wakeup_enable)(void);
    int (*set_irq_unified_handler)(enum PMU_IRQ_TYPE_T type, PMU_IRQ_UNIFIED_HANDLER_T hdlr);
    void (*reg_dump)(void);
    void (*module_force_lp_config)(void);
    void (*bandgap_cfg_reset)(void);
    void (*big_bandgap_enable)(enum PMU_BIG_BANDGAP_USER_T user, int enable);
    void (*external_crystal_enable)(void);
    void (*external_crystal_clkout_enable)(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin);
    void (*external_crystal_clkout_disable)(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin);
    void (*external_crystal_capbit_set)(uint32_t capbit);
    void (*external_crystal_capbit_get)(uint32_t *p_capbit);
    void (*rtc_calendar_init)(bool shutdown);
    int (*rtc_calendar_set_irq_handler)(PMU_RTC_CALENDAR_IRQ_HANDLER_T handler);
    int (*rtc_calendar_poweron_enable)(bool enable);
    int (*rtc_calendar_alarm_clear)(void);
    int (*rtc_calendar_set_alarm)(struct RTC_CALENDAR_FORMAT_T *p_calendar);
    int (*rtc_calendar_get_alarm)(struct RTC_CALENDAR_FORMAT_T *p_calendar);
    int (*rtc_calendar_set)(struct RTC_CALENDAR_FORMAT_T *p_calendar);
    int (*rtc_calendar_get)(struct RTC_CALENDAR_FORMAT_T *p_calendar);
};

void pmu_rf_ana_init(void);

void pmu_boot_init(void);

int pmu_open(void);

void pmu_sleep(void);

void pmu_wakeup(void);

void pmu_mode_change(enum PMU_POWER_MODE_T mode);

int pmu_get_security_value(union SECURITY_VALUE_T *val);

void pmu_shutdown(void);

void pmu_reboot(void);

int pmu_get_efuse(enum PMU_EFUSE_PAGE_T page, unsigned short *efuse);

void pmu_codec_config(int enable);

void pmu_anc_config(int enable);

void pmu_usb_config(enum PMU_USB_CONFIG_TYPE_T type);

void pmu_sleep_en(unsigned char sleep_en);

void pmu_flash_write_config(void);

void pmu_flash_read_config(void);

void pmu_flash_freq_config(uint32_t freq);

void pmu_psram_freq_config(uint32_t freq);

void pmu_psramuhs_freq_config(uint32_t freq);

void pmu_apsram_freq_config(uint32_t freq);

void pmu_fir_high_speed_config(int enable);

void pmu_fir_freq_config(uint32_t freq);

void pmu_iir_freq_config(uint32_t freq);

void pmu_iir_eq_freq_config(uint32_t freq);

void pmu_rs_freq_config(uint32_t freq);

void pmu_rs_adc_freq_config(uint32_t freq);

void pmu_sys_freq_config(enum HAL_CMU_FREQ_T freq);

void pmu_high_performance_mode_enable(bool enable);

void pmu_charger_init(void);

void pmu_charger_set_irq_handler(PMU_CHARGER_IRQ_HANDLER_T handler);

void pmu_charger_plugin_config(void);

void pmu_charger_plugout_config(void);

enum PMU_CHARGER_STATUS_T pmu_charger_get_status(void);

int pmu_usb_config_pin_status_check(enum PMU_USB_PIN_CHK_STATUS_T status, PMU_USB_PIN_CHK_CALLBACK callback, int enable);

void pmu_usb_enable_pin_status_check(void);

void pmu_usb_disable_pin_status_check(void);

void pmu_usb_get_pin_status(int *dp, int *dm);

void pmu_codec_mic_bias_set_volt(uint32_t map, uint32_t mv);

void pmu_viorise_req(enum PMU_VIORISE_REQ_USER_T user, bool rise);

enum PMU_POWER_ON_CAUSE_T pmu_get_power_on_cause(void);

int pmu_debug_config_ana(uint16_t volt);

int pmu_debug_config_codec(uint16_t volt);

int pmu_debug_config_audio_output(bool diff);

int pmu_debug_config_vcrystal(bool on);

void pmu_debug_reliability_test(int stage);

void pmu_at_skip_shutdown(bool enable);

void pmu_led_set_hiz(enum HAL_GPIO_PIN_T pin);

void pmu_led_set_direction(enum HAL_GPIO_PIN_T pin, enum HAL_GPIO_DIR_T dir);

enum HAL_GPIO_DIR_T pmu_led_get_direction(enum HAL_GPIO_PIN_T pin);

void pmu_led_set_voltage_domains(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_VOLTAGE_DOMAINS_T volt);

void pmu_led_set_pull_select(enum HAL_IOMUX_PIN_T pin, enum HAL_IOMUX_PIN_PULL_SELECT_T pull_sel);

void pmu_led_set_value(enum HAL_GPIO_PIN_T pin, int data);

int pmu_led_get_value(enum HAL_GPIO_PIN_T pin);

void pmu_led_breathing_enable(enum HAL_IOMUX_PIN_T pin, const struct PMU_LED_BR_CFG_T *cfg);

void pmu_led_breathing_disable(enum HAL_IOMUX_PIN_T pin);

int pmu_led_pwm_enable(enum HAL_IOMUX_PIN_T pin, uint8_t ratio);

int pmu_led_pwm_disable(enum HAL_IOMUX_PIN_T pin);

void pmu_uart_enable(void);

void pmu_wdt_set_irq_handler(PMU_WDT_IRQ_HANDLER_T handler);

int pmu_wdt_config(uint32_t irq_ms, uint32_t reset_ms);

void pmu_wdt_start(void);

void pmu_wdt_stop(void);

void pmu_wdt_feed(void);

int pmu_wdt_reboot(void);

void pmu_sar_adc_vref_enable(void);

void pmu_sar_adc_vref_disable(void);

int pmu_volt2temperature(const uint16_t volt);

int pmu_ntc_monitor_register(enum PMU_NTC_USER_T user, struct PMU_NTC_MONITOR_CTX_T *ctx);

int pmu_ntc_monitor_deregister(enum PMU_NTC_USER_T user);

int pmu_ntc_ctx_get(struct PMU_NTC_CTX_T *ctx);

int pmu_gpadc_div_ctrl(enum HAL_GPADC_CHAN_T channel, int enable);

int pmu_set_irq_unified_handler(enum PMU_IRQ_TYPE_T type, PMU_IRQ_UNIFIED_HANDLER_T hdlr);

enum HAL_PWRKEY_IRQ_T pmu_pwrkey_irq_value_to_state(uint16_t irq_status);

enum PMU_BOOT_CAUSE_T pmu_boot_cause_get(void);

bool pmu_boot_first_power_up(void);

void pmu_power_key_hw_reset_enable(uint8_t seconds);

void pmu_power_key_hw_reset_disable(void);

void pmu_charger_pattern_enable(bool enable);

void pmu_big_bandgap_enable(enum PMU_BIG_BANDGAP_USER_T user, int enable);

void pmu_external_crystal_enable(void);

void pmu_external_crystal_clkout_enable(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin);

void pmu_external_crystal_clkout_disable(enum PMU_EXT_CRYSTAL_CLKOUT_PIN_T pin);

void pmu_external_crystal_capbit_set(uint32_t capbit);

void pmu_external_crystal_capbit_get(uint32_t *p_capbit);

int pmu_external_crystal_calib(uint32_t *p_wait_ms);

void pmu_ldo_vusb_enable(enum PMU_VUSB_USER_T user);

void pmu_ldo_vusb_disable(enum PMU_VUSB_USER_T user);

//=========================================================================
// APIs for pmu tee processing
//=========================================================================

struct HAL_CMU_NS_BOOT_PARAM_T;

#ifdef ARM_CMSE
void pmu_set_ns_vcore_req(struct HAL_CMU_NS_BOOT_PARAM_T *param);

#elif defined(ARM_CMNS)
void pmu_get_ns_vcore_req(const struct HAL_CMU_NS_BOOT_PARAM_T *param);

#endif

//=========================================================================
// APIs for pmu rtc
//=========================================================================

#ifdef RTC_ENABLE

void pmu_rtc_enable(void);

void pmu_rtc_disable(void);

int pmu_rtc_enabled(void);

void pmu_rtc_set(uint32_t seconds);

uint32_t pmu_rtc_get(void);

void pmu_rtc_set_alarm(uint32_t seconds);

uint32_t pmu_rtc_get_alarm(void);

void pmu_rtc_clear_alarm(void);

int pmu_rtc_alarm_status_set(void);

int pmu_rtc_alarm_alerted();

void pmu_rtc_set_irq_handler(PMU_RTC_IRQ_HANDLER_T handler);

#elif defined(RTC_CALENDAR)

int pmu_rtc_calendar_alarm_irq_handler_set(PMU_RTC_CALENDAR_IRQ_HANDLER_T handler);

int pmu_rtc_calendar_alarm_clear(void);

int pmu_rtc_calendar_alarm_set(struct RTC_CALENDAR_FORMAT_T *alarm_set);

int pmu_rtc_calendar_alarm_get(struct RTC_CALENDAR_FORMAT_T *alarm_get);

int pmu_rtc_calendar_set(struct RTC_CALENDAR_FORMAT_T *calendar_set);

int pmu_rtc_calendar_get(struct RTC_CALENDAR_FORMAT_T *calendar_get);

int pmu_rtc_calendar_pwron_enable(bool en);
#endif

//=========================================================================
// APIs for internal use only
//=========================================================================

void pmu_wdt_save_context(void);

void pmu_wdt_restore_context(void);

void pmu_charger_save_context(void);

int pmu_get_gpadc_data_bits(void);

void pmu_bt_rcosc_cal(bool first_boot);

void pmu_capsensor_close(void);

void pmu_capsensor_open(uint8_t clk_cap_div);

int pmu_capsensor_set_irq_handler(PMU_CAP_IRQ_HANDLER_T handler);

int pmu_pressure_set_irq_handler(PMU_PRESSURE_IRQ_HANDLER_T handler);

#ifdef __cplusplus
}
#endif

#endif
