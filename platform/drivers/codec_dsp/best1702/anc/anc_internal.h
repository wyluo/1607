/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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

#ifndef __ANC_INTERNAL_H__
#define __ANC_INTERNAL_H__

#include "plat_addr_map.h"
#include CHIP_SPECIFIC_HDR(reg_codec)
#include "anc_process.h"
#include "hwtimer_list.h"

#ifdef __cplusplus
extern "C" {
#endif

#define ANC_CODEC_REG_PTR(off)     ((volatile uint32_t *)((uint8_t *)codec + (off)))

#ifndef ANC_IIR_LINEAR_SMOOTH_MODE
#define ANC_IIR_LINEAR_SMOOTH_MODE
#endif

#define FIR_BASE_ADDR             (0x50310000)
#define CODEC_REG_FIR_PTR(off)    ((volatile int32_t *)(FIR_BASE_ADDR + (off)))

#define ANC_FIR0_SAMPLE           (CODEC_REG_FIR_PTR(0x0000))
#define ANC_FIR0_SAMPLE_SWAP      (CODEC_REG_FIR_PTR(0x8000))
#define ANC_FIR0_COEFS            (CODEC_REG_FIR_PTR(0x1000))
#define ANC_FIR0_COEFS_SWAP       (CODEC_REG_FIR_PTR(0x9000))

#define ANC_FIR1_SAMPLE           (CODEC_REG_FIR_PTR(0x2000))
#define ANC_FIR1_SAMPLE_SWAP      (CODEC_REG_FIR_PTR(0xA000))
#define ANC_FIR1_COEFS            (CODEC_REG_FIR_PTR(0x3000))
#define ANC_FIR1_COEFS_SWAP       (CODEC_REG_FIR_PTR(0xB000))

#define ANC_FIR2_SAMPLE           (CODEC_REG_FIR_PTR(0x4000))
#define ANC_FIR2_SAMPLE_SWAP      (CODEC_REG_FIR_PTR(0xC000))
#define ANC_FIR2_COEFS            (CODEC_REG_FIR_PTR(0x5000))
#define ANC_FIR2_COEFS_SWAP       (CODEC_REG_FIR_PTR(0xD000))

#define ANC_FIR3_SAMPLE           (CODEC_REG_FIR_PTR(0x6000))
#define ANC_FIR3_SAMPLE_SWAP      (CODEC_REG_FIR_PTR(0xE000))
#define ANC_FIR3_COEFS            (CODEC_REG_FIR_PTR(0x7000))
#define ANC_FIR3_COEFS_SWAP       (CODEC_REG_FIR_PTR(0xF000))

#define ANC_SAMP_RATE_DISABLE_PLL      (375000)
#define ANC_SAMP_RATE_ENABLE_PLL       (384000)

#define CODEC_EN_CLK_IIR_IIR0          (1<<0)
#define CODEC_EN_CLK_IIR_IIR1          (1<<1)
#define CODEC_EN_CLK_IIR_IIR2          (1<<2)
#define CODEC_EN_CLK_IIR_IIR3          (1<<3)
#define CODEC_EN_CLK_IIR_IIR4          (1<<4)
#define CODEC_EN_CLK_IIR_IIR5          (1<<5)
#define CODEC_EN_CLK_IIR_IIR6          (1<<6)
#define CODEC_EN_CLK_IIR_IIR7          (1<<7)
#define CODEC_EN_CLK_IIR_IIR8          (1<<8)
#define CODEC_EN_CLK_IIR_IIR9          (1<<9)
#define CODEC_EN_CLK_IIR_IIR10         (1<<10)
#define CODEC_EN_CLK_IIR_IIR11         (1<<11)
#define CODEC_EN_CLK_IIR_IIR12         (1<<12)
#define CODEC_EN_CLK_IIR_IIR13         (1<<13)
#define CODEC_EN_CLK_IIR_IIR14         (1<<14)
#define CODEC_EN_CLK_IIR_IIR15         (1<<15)
#define CODEC_EN_CLK_IIR_IIR16         (1<<16)
#define CODEC_EN_CLK_IIR_IIR17         (1<<17)

#define INVALID_ID                     (0xFFFF)

#define IIR_COUNTER                    (13)

#define IIR_FF_COUNTER                 (13)
#define IIR_FF1_COUNTER                (13)
#define IIR_FF2_COUNTER                (13)
#define IIR_FF3_COUNTER                (13)

#define IIR_TT_COUNTER                 (13)
#define IIR_FB_COUNTER                 (13)
#define IIR_FB1_COUNTER                (13)
#define IIR_MC_COUNTER                 (13)
#define IIR_MC1_COUNTER                (13)

#define IIR_SPKCALIB_COUNTER           (13)
#define IIR_PSAP_DEHOWLING_COUNTER     (13)
#define IIR_PSAP_EQ_COUNTER            (13)

#define ANC_IIR_CLK_BOOST_COUNTER      (6)
#define ANC_IIR_CLK_FREQ_24P576M       (24576000)
#define ANC_IIR_CLK_FREQ_24M           (24000000)

#define ANC_COEF_SWAP_POLL_INTERVAL_US (10)
#define ANC_COEF_SWAP_TIMEOUT          (50000)

#define ANC_REG_UPDATE_SETTLE_US       (1)
#define ANC_GAIN_SYNC_CHECK_WAIT_US    (10)

#define ANC_TIMER_STAGE_IDLE            0
#define ANC_TIMER_STAGE_WAIT_SET_GAIN   1
#define ANC_TIMER_STAGE_WAIT_RAMPING    2

#define GAIN_Q                          (9)
#define FIXED_GAIN_RAMP_Q               (1<<27)
#define ANC_GAIN_RAMP_DELAY             (4)  // 1.5s(4)
#define ANC_IIR_ID_MASK_ALL             (0xFFFFFFFF)

#define ANC_HW_GRP_NONE                 0x0
#define ANC_HW_GRP_FF                   (1U << 0)
#define ANC_HW_GRP_FB                   (1U << 1)
#define ANC_HW_GRP_MC                   (1U << 2)

#define ANC_BASE                          ((uint32_t)CODEC_BASE)
#define CODEC_REG_IIR_COEFS_PTR(off)      ((volatile struct _anc_iir_coefs *)((uint8_t *)ANC_BASE + (off)))

#define ANC_IIR_COEFS_BANK_SIZE           (0x200)
#define ANC_IIR_COEFS_BASE_OFF(id)        (0x1000 + (id) * (ANC_IIR_COEFS_BANK_NUM * ANC_IIR_COEFS_BANK_SIZE))
#define ANC_IIR_COEFS_OFF(id, bank)       (ANC_IIR_COEFS_BASE_OFF(id) + (bank) * ANC_IIR_COEFS_BANK_SIZE)

#define ANC_IIR_COEFS(id, bank)           (CODEC_REG_IIR_COEFS_PTR(ANC_IIR_COEFS_OFF(id, bank)))
#define ANC_IIR_GAIN_COEFS(id, bank)      (CODEC_REG_IIR_COEFS_PTR(ANC_IIR_COEFS_OFF(id, bank) + IIR_COUNTER*20))
#define ANC_IIR_LIMITER_COEFS(id, bank)   (CODEC_REG_IIR_COEFS_PTR(ANC_IIR_COEFS_OFF(id, bank) + IIR_COUNTER*20 + 1*20))

#define ANC_IIR_COEFS_A(id)               ANC_IIR_COEFS(id, ANC_IIR_COEFS_BANK_A)
#define ANC_IIR_COEFS_B(id)               ANC_IIR_COEFS(id, ANC_IIR_COEFS_BANK_B)
#define ANC_IIR_GAIN_COEFS_A(id)          ANC_IIR_GAIN_COEFS(id, ANC_IIR_COEFS_BANK_A)
#define ANC_IIR_GAIN_COEFS_B(id)          ANC_IIR_GAIN_COEFS(id, ANC_IIR_COEFS_BANK_B)
#define ANC_IIR_LIMITER_COEFS_A(id)       ANC_IIR_LIMITER_COEFS(id, ANC_IIR_COEFS_BANK_A)
#define ANC_IIR_LIMITER_COEFS_B(id)       ANC_IIR_LIMITER_COEFS(id, ANC_IIR_COEFS_BANK_B)

#define ANC_IIR_DESC_COEFS(id)            { ANC_IIR_COEFS_A(id), ANC_IIR_COEFS_B(id) }
#define ANC_IIR_DESC_LIMITER_COEFS(id)    { ANC_IIR_LIMITER_COEFS_A(id), ANC_IIR_LIMITER_COEFS_B(id) }
#define ANC_IIR_DESC_GAIN_COEFS(id)       { ANC_IIR_GAIN_COEFS_A(id), ANC_IIR_GAIN_COEFS_B(id) }
#define ANC_IIR_DESC_NO_COEFS             { NULL, NULL }

#define ANC_IIR_COEFS_MAP_CHECK(id, base) \
    STATIC_ASSERT((ANC_IIR_COEFS_OFF(id, ANC_IIR_COEFS_BANK_A) == (base)) && \
                  (ANC_IIR_COEFS_OFF(id, ANC_IIR_COEFS_BANK_B) == ((base) + ANC_IIR_COEFS_BANK_SIZE)), \
                  "ANC IIR coefs offset mismatch: " #id)

enum ANC_IIR_ID_T {
    ANC_IIR_ID_0 = 0,
    ANC_IIR_ID_1,
    ANC_IIR_ID_2,
    ANC_IIR_ID_3,
    ANC_IIR_ID_4,
    ANC_IIR_ID_5,
    ANC_IIR_ID_6,
    ANC_IIR_ID_7,
    ANC_IIR_ID_8,
    ANC_IIR_ID_9,
    ANC_IIR_ID_10,
    ANC_IIR_ID_11,
    ANC_IIR_ID_12,
    ANC_IIR_ID_13,
    ANC_IIR_ID_14,
    ANC_IIR_ID_15,
    ANC_IIR_ID_16,
    ANC_IIR_ID_17,

    ANC_IIR_ID_NUM,
};

enum ANC_IIR_COEFS_BANK_T {
    ANC_IIR_COEFS_BANK_A = 0,
    ANC_IIR_COEFS_BANK_B,

    ANC_IIR_COEFS_BANK_NUM,
};

enum CODEC_IIR_RAMP_INTVL_T {
    CODEC_IIR_RAMP_INTVL_1_SAMP = 0, //default:each sample update gain
    CODEC_IIR_RAMP_INTVL_2_SAMP,     // 2 sample
    CODEC_IIR_RAMP_INTVL_4_SAMP,
    CODEC_IIR_RAMP_INTVL_8_SAMP,
    CODEC_IIR_RAMP_INTVL_16_SAMP,

    CODEC_IIR_RAMP_INTVL_QTY,
};

/*
iir coefficients(b/a Q27)
b2
b1
b0
a2
a1
*/
struct _anc_iir_coefs
{
    int32_t a1;
    int32_t a2;

    int32_t b1;
    int32_t b2;
    int32_t b0;
};

typedef struct _iir_parameter
{
    int32_t total_gain;

    uint16_t iir_bypass_flag;
    uint16_t iir_counter;

    anc_iir_coefs iir_coef[IIR_COUNTER];

} iir_parameter;

struct _anc_coef_ctrl
{
    uint32_t fir0_coef_using : 2;
    uint32_t fir1_coef_using : 2;
    uint32_t fir2_coef_using : 2;
    uint32_t fir3_coef_using : 2;

    uint32_t iir0_coef_using : 1;
    uint32_t iir1_coef_using : 1;
    uint32_t iir2_coef_using : 1;
    uint32_t iir3_coef_using : 1;
    uint32_t iir4_coef_using : 1;
    uint32_t iir5_coef_using : 1;
    uint32_t iir6_coef_using : 1;
    uint32_t iir7_coef_using : 1;
    uint32_t iir8_coef_using : 1;
    uint32_t iir9_coef_using : 1;
    uint32_t iir10_coef_using : 1;
    uint32_t iir11_coef_using : 1;
    uint32_t iir12_coef_using : 1;
    uint32_t iir13_coef_using : 1;
    uint32_t iir14_coef_using : 1;
    uint32_t iir15_coef_using : 1;
    uint32_t iir16_coef_using : 1;
    uint32_t iir17_coef_using : 1;

    uint32_t reserved : 6;
};

typedef struct {
    uint8_t iir_id;
    const char *tag;
} anc_iir_desc_t;

typedef struct {
    uint32_t clk_bit;
    uint32_t gaincal_ext_bypass;
    uint32_t gainuse_ext_bypass;
    uint32_t gain_ext_sel_reg_off;
    uint32_t gain_ext_sel_bit;
    uint32_t auto_stop_bit;
    uint32_t enable_bit;
    uint32_t count_val;
    uint16_t notch_id;
    volatile int32_t *coef_using;

    volatile struct _anc_iir_coefs *gain_ramp_coefs[ANC_IIR_COEFS_BANK_NUM];

    const anc_iir_coefs *gain_ramp_normal;
    const anc_iir_coefs *gain_ramp_calib;
    const anc_iir_coefs *limiter_attack;
    const anc_iir_coefs *limiter_release;

    anc_iir_coefs *limiter_attack_old;
    anc_iir_coefs *limiter_release_old;

    uint32_t lmt_bypass_reg_off;
    uint32_t lmt_bypass_bit;

    uint32_t lmt_th_update_reg_off;
    uint32_t lmt_th_update_bit;
    uint32_t lmt_th_reg_off;
    uint32_t lmt_th_mask;
    uint32_t lmt_th_shift;
    uint32_t lmt_th_value;

    uint32_t lmt_la_delay_reg_off;
    uint32_t lmt_la_delay_mask;
    uint32_t lmt_la_delay_shift;
    uint32_t lmt_la_delay_value;

    void (*exp_smooth_prepare)(void);
    void (*limiter_prepare)(void);
} anc_iir_init_common_desc_t;

typedef struct {
    enum ANC_TYPE_T type;
    anc_iir_init_common_desc_t init_common_l;
    anc_iir_init_common_desc_t init_common_r;
    anc_iir_desc_t desc_l;
    anc_iir_desc_t desc_r;
} anc_type_iir_desc_group_t;

typedef struct {
    uint32_t reg_off;
    uint32_t update_bit;
    uint32_t mask;
    uint32_t shift;
    uint32_t pass0_bit;
} anc_mute_gain_desc_t;

typedef struct {
    bool limiter_enabled;
} anc_runtime_cfg_t;

typedef struct {
    enum ANC_TYPE_T type;
    volatile int *ch_map;
    volatile bool *using_flag;
    volatile bool *reserve_flag;
    volatile int *calib_gain_l;
    volatile int *calib_gain_r;
    aud_item *cfg_new_l;
    aud_item *cfg_new_r;
    aud_item *cfg_l;
    aud_item *cfg_r;
    HWTIMER_ID *common_timer;
    uint8_t timer_stage;
    const void *cfg_base;
    int *stable_delay;
    int *switching_delay;
    volatile int *open_flag;
    uint8_t open_bit;
    uint8_t hw_grp;
    volatile bool *ramping_flag;

    const anc_iir_init_common_desc_t *iir_init_common_l;
    const anc_iir_init_common_desc_t *iir_init_common_r;
    const anc_iir_desc_t *iir_desc_l;
    const anc_iir_desc_t *iir_desc_r;

    volatile int *max_gain_l;
    volatile int *max_gain_r;
    volatile int *ramp_gain_l;
    volatile int *ramp_gain_r;
    volatile int *ramp_coef_l;
    volatile int *ramp_coef_r;
    int iir_counter;
    volatile int *howling_gain_l;
    volatile int *howling_gain_r;

    volatile int *iir_coef_using_l;
    volatile int *iir_coef_using_r;

    anc_mute_gain_desc_t mute_gain_l;
    anc_mute_gain_desc_t mute_gain_r;

    iir_parameter *old_item_l;
    iir_parameter *old_item_r;

    const aud_item *(*extract_cfg_l)(const void *cfg);
    const aud_item *(*extract_cfg_r)(const void *cfg);
    void (*pre_set_cfg_hook)(const void *cfg);

    void (*open_post_fn)(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
    void (*close_post_fn)(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);

    uint32_t fir_ch_map;
    uint32_t tws_reg_mask;
    volatile bool *tws_route_r_to_l;
    bool is_psap_module;
    anc_runtime_cfg_t runtime_cfg;
} anc_type_config_t;

typedef struct {
    uint32_t reg_ctrl_off;
    uint32_t reg_gaina_off;
    uint32_t reg_gainb_off;
    uint32_t reg_gaina_sync_off;
    uint32_t reg_gainb_sync_off;
    const char *gaina_sync_tag;
    const char *gainb_sync_tag;
    uint32_t reg_gain_ext_update_off;
    uint32_t gain_ext_update_bit;
    uint32_t enable_bit;
    uint32_t iira_enable_bit;
    uint32_t iirb_enable_bit;
    uint32_t bypass_bit;
    uint32_t count_mask;
    uint32_t count_shift;
    uint32_t coef_swap_bit;
    uint32_t coef_swap_status_sync_bit;
    uint32_t auto_stop_bit;
    uint32_t lmt_bypass_bit;
    uint32_t ramp_en_reg_off;
    uint32_t ramp_en_bit;
    uint32_t ramp_cfg_update_bit;

    uint32_t gain_ext_th_reg_off;
    uint32_t gain_ext_th_mask;
    uint32_t gain_ext_th_shift;
    volatile struct _anc_iir_coefs *coefs[ANC_IIR_COEFS_BANK_NUM];
    volatile struct _anc_iir_coefs *limiter_coefs[ANC_IIR_COEFS_BANK_NUM];
} anc_iir_hw_t;

typedef struct {
    enum ANC_IIR_ID_T iir_id_l;
    enum ANC_IIR_ID_T iir_id_r;
    volatile int *gain_l;
    volatile int *gain_r;
} anc_howling_ctx_t;

const anc_iir_hw_t *anc_iir_hw_get(enum ANC_IIR_ID_T iir_id);
void anc_iir_ramp_cfg_apply(uint32_t id_mask);
int iir_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, const anc_iir_coefs * __restrict filtes_old);
int iir_filter_coef_copy(volatile struct _anc_iir_coefs *iir_coefs, iir_parameter * __restrict filtes_old);
void anc_iir_init_common_desc(const anc_iir_init_common_desc_t *common, const anc_iir_desc_t *desc, const anc_runtime_cfg_t *runtime_cfg);

uint32_t anc_get_linear_ramp_step_curr(void);

int32_t anc_get_type_ch_map(enum ANC_TYPE_T anc_type);
void anc_iir_gain_apply(enum ANC_IIR_ID_T iir_id);
void anc_iir_coef_using_reset_by_id(enum ANC_IIR_ID_T iir_id);

void anc_ctrl_reg_open_post_tt(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_open_post_fb(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_open_post_fb1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_open_post_mc(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_open_post_mc1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_close_post_fb(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_close_post_fb1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_close_post_mc(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_ctrl_reg_close_post_mc1(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);

void anc_howling_get_ctx(anc_howling_ctx_t *ctx);
void anc_howling_check_init(enum ANC_TYPE_T anc_type);
void anc_howling_check_hw_init(void);
void anc_howling_check_enable_hw(void);
void anc_howling_check_disable_hw(void);
void anc_howling_check_close_hw(enum ANC_TYPE_T anc_type, uint32_t ch_map);
void anc_howling_check_set_params(uint32_t recover_time_ms, uint32_t interval_time, int32_t gain_level);

anc_type_config_t *anc_get_type_config(enum ANC_TYPE_T type);
int anc_set_cfg_internal(const struct_anc_cfg *cfg, enum ANC_TYPE_T anc_type);
void anc_spkcalib_open_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_spkcalib_close_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);

void anc_dehowling_pre_set_cfg(const void *cfg);
void anc_dehowling_open_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);
void anc_dehowling_close_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);

void anc_psap_eq_open_post(enum ANC_TYPE_T anc_type, enum AUD_CHANNEL_MAP_T map);

void anc_fir_ctrl_reg_init(void);
void anc_fir_ctrl_reg_close(void);
void anc_fir_path_enable_set_all(bool enable);
bool anc_fir_opened(void);

#ifdef __cplusplus
}
#endif

#endif /* __ANC_INTERNAL_H__ */
