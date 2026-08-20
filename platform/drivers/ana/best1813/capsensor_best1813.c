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

#ifdef CAPSENSOR_ENABLE

#include "hal_trace.h"
#include "hal_timer.h"
#include "tgt_hardware_capsensor.h"
#include "reg_capsensor_best1813.h"
#include "capsensor_best1813.h"
#include "pmu.h"

enum CAP_IRQ_MODE_T
{
    FP_MODE_RD_INT,
    PRESS_INT,
};

static void capsensor_1813_sw_control_baseline_en(void)
{
    uint16_t value = 0;
    for (int i = 0; i < CAP_CHNUM; i++) {
        cap_reg_read(CAP_REG_0C + i, &value);
        value |= CDC_BASELINE_P_BIT_IN_CH0_DR;
        cap_reg_write(CAP_REG_0C + i, value);
    }
}

/* Length of baseline_value_p array must be >= CAP_CHNUM */
void capsensor_1813_baseline_reg_read(uint16_t *baseline_value_p)
{
    ASSERT(baseline_value_p != NULL, "[%s] baseline_value_p null!!!", __func__);

    uint16_t value = 0;

    for (int i = 0; i < CAP_CHNUM; i++) {
        cap_reg_read(CAP_REG_0C + i, &value);
        if (value & (CDC_BASELINE_P_BIT_IN_CH0_DR)) {
            baseline_value_p[i] = value & 0x3FF;
        } else {
            cap_reg_read(CAP_REG_14 + i, &value);
            baseline_value_p[i] = value & 0x3FF;
        }
    }
}

/* Length of baseline_value_p array must be >= CAP_CHNUM */
void capsensor_1813_baseline_dr(uint16_t *baseline_value_p)
{
    ASSERT(baseline_value_p != NULL, "[%s] baseline_value_p null!!!", __func__);

    for (int i = 0; i < CAP_CHNUM; i++) {
        TRACE(0, "[%s] baseline_value_p[%d] = %x", __func__, i, baseline_value_p[i]);
        if (((baseline_value_p[i] & 0x3FF) == 0) || ((baseline_value_p[i] & 0x3FF) == 0x3FF)) {
            ASSERT(false, "[%s] ERROR: (baseline_value_p[%d] & 0x3FF) == 0 or 0x3FF", __func__, i);
        }
    }

    for (int i = 0; i < CAP_CHNUM; i++) {
        cap_reg_write(CAP_REG_0C + i, (baseline_value_p[i] & 0x3FF));
    }

    capsensor_1813_sw_control_baseline_en();
}

void capsensor_1813_fp_mode_int(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_88, &value);
    value &= ~(FP_MODE_RD_INT_MASK);
    cap_reg_write(CAP_REG_88, value);

    cap_reg_read(CAP_REG_87, &value);
    value |= FP_MODE_RD_INT_RAW_EN_REG;
    cap_reg_write(CAP_REG_87, value);
}

static void capsensor_1813_fifo_num_and_capture_config(uint8_t cap_ch_num, uint8_t cap_conversion_num, uint16_t cap_samp_fs)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_80, &value);
    value |= FIFO_DATA_SDM_ONLY;
    value &= ~(FIFO_TAG_EN);
    cap_reg_write(CAP_REG_80, value);

    cap_reg_read(CAP_REG_02, &value);
    value |= CDC_RSTB;
    value = SET_BITFIELD(value, ACTIVE_CH_NUM, cap_ch_num);
    cap_reg_write(CAP_REG_02, value);

    cap_reg_read(CAP_REG_3E, &value);
    value = SET_BITFIELD(value, FIFO_DATA_NUM_TH, (cap_ch_num + 1) * cap_conversion_num);
    cap_reg_write(CAP_REG_3E, value);

    cap_reg_read(CAP_REG_3C, &value);
    value = SET_BITFIELD(value, LP_SLEEP_TIME, (cap_samp_fs * 33));
    cap_reg_write(CAP_REG_3C, value);
}

static void capsensor_1813_ch_map_config(uint8_t chan_num, uint8_t cap_ch_map)
{
    uint16_t value = 0;
    uint8_t ch_map[8] = {0};

    for (uint8_t i = 0,j = 0; i < 8; i++) {
        if (cap_ch_map & (1 << i)) {
            ch_map[j++] = i;
            if (j >= (chan_num + 1)) {
                break;
            }
        }
    }

    cap_reg_read(CAP_REG_55, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_0, ch_map[0]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_1, ch_map[1]);
    cap_reg_write(CAP_REG_55, value);
    cap_reg_read(CAP_REG_56, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_2, ch_map[2]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_3, ch_map[3]);
    cap_reg_write(CAP_REG_56, value);
    cap_reg_read(CAP_REG_57, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_4, ch_map[4]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_5, ch_map[5]);
    cap_reg_write(CAP_REG_57, value);
    cap_reg_read(CAP_REG_58, &value);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_6, ch_map[6]);
    value = SET_BITFIELD(value, CH_CONFIG_IDX_7, ch_map[7]);
    cap_reg_write(CAP_REG_58, value);
}

static void capsensor_1813_down_sel_and_cin_config(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_60, &value);
    value = SET_BITFIELD(value, DOWN_SEL_CH0, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH1, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH2, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH3, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH4, 0x0);
    cap_reg_write(CAP_REG_60, value);
    cap_reg_read(CAP_REG_61, &value);
    value = SET_BITFIELD(value, DOWN_SEL_CH5, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH6, 0x0);
    value = SET_BITFIELD(value, DOWN_SEL_CH7, 0x0);
    cap_reg_write(CAP_REG_61, value);

    cap_reg_read(CAP_REG_66, &value);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH0_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH1_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH2_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH3_REG, 0x1);
    cap_reg_write(CAP_REG_66, value);

    cap_reg_read(CAP_REG_67, &value);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH4_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH5_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH6_REG, 0x1);
    value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH7_REG, 0x1);
    cap_reg_write(CAP_REG_67, value);
}

static void capsensor_1813_fir_filter_and_smaple_point_config(void)
{
    uint16_t value = 0;


    value = (ADC_HBF1_BYPASS_CH0 |
             ADC_HBF1_BYPASS_CH1 |
             ADC_HBF1_BYPASS_CH2 |
             ADC_HBF1_BYPASS_CH3 |
             ADC_HBF1_BYPASS_CH4 |
             ADC_HBF1_BYPASS_CH5 |
             ADC_HBF1_BYPASS_CH6 |
             ADC_HBF1_BYPASS_CH7);
    cap_reg_write(CAP_REG_5F, value);

    cap_reg_read(CAP_REG_04, &value);
    value = SET_BITFIELD(value, CH_IDX_0_SAMPLE_POINT, 0xA);
    value = SET_BITFIELD(value, CH_IDX_1_SAMPLE_POINT, 0xA);
    cap_reg_write(CAP_REG_04, value);
    cap_reg_read(CAP_REG_05, &value);
    value = SET_BITFIELD(value, CH_IDX_2_SAMPLE_POINT, 0xA);
    value = SET_BITFIELD(value, CH_IDX_3_SAMPLE_POINT, 0xA);
    cap_reg_write(CAP_REG_05, value);
    cap_reg_read(CAP_REG_06, &value);
    value = SET_BITFIELD(value, CH_IDX_4_SAMPLE_POINT, 0xA);
    value = SET_BITFIELD(value, CH_IDX_5_SAMPLE_POINT, 0xA);
    cap_reg_write(CAP_REG_06, value);
    cap_reg_read(CAP_REG_07, &value);
    value = SET_BITFIELD(value, CH_IDX_6_SAMPLE_POINT, 0xA);
    value = SET_BITFIELD(value, CH_IDX_7_SAMPLE_POINT, 0xA);
    cap_reg_write(CAP_REG_07, value);

    cap_reg_read(CAP_REG_7F, &value);
    value = SET_BITFIELD(value, CH_SAMPLE_START, 0x9);
    cap_reg_write(CAP_REG_7F, value);
}

static const uint16_t capsensor_1813_cin_value_table[][3] =
{
    {0,  51,  0},
    {51, 320, 1},
    {320,691, 3},
    {691,800, 5},
    {800,1023,7},
};

static void capsensor_1813_cap_ch_cin_write(void)
{
    uint16_t value = 0;
    uint16_t baseline_val[8] = {0};

    for (int i = 0; i < 8; i++) {
        cap_reg_read(CAP_REG_0C + i, &value);
        if (value & (CDC_BASELINE_P_BIT_IN_CH0_DR)) {
            baseline_val[i] = value & 0x3FF;
        } else {
            cap_reg_read(CAP_REG_14 + i, &baseline_val[i]);
        }

        // TRACE(0, "baseline[%d]:%x ", i, baseline_val[i]);
    }

    const uint16_t (*capsensor_1813_cin_value_table_p)[3] = NULL;
    uint32_t tbl_size = 0;
    capsensor_1813_cin_value_table_p = &capsensor_1813_cin_value_table[0];
    tbl_size = sizeof(capsensor_1813_cin_value_table) / sizeof(capsensor_1813_cin_value_table[0]);

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[0] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH0_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[1] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH1_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[2] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH2_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[3] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_66, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH3_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_66, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[4] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH4_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_67, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[5] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH5_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_67, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[6] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH6_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_67, value);
            break;
        }
    }

    for (uint8_t j = 0; j < tbl_size; j++) {
        if (baseline_val[7] <= capsensor_1813_cin_value_table_p[j][1]) {
            cap_reg_read(CAP_REG_67, &value);
            value = SET_BITFIELD(value, CDC_SDM_OP_CIN1_CH7_REG, capsensor_1813_cin_value_table_p[j][2]);
            cap_reg_write(CAP_REG_67, value);
            break;
        }
    }
}

void capsensor_1813_setup_cfg(struct CAPSENSOR_CFG_T * cap_cfg)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_84, &value);
    value &= ~(PU_OSC_CAP_SENSOR_DR);
    cap_reg_write(CAP_REG_84, value);

    capsensor_1813_fp_mode_int();

    capsensor_1813_fifo_num_and_capture_config(cap_cfg->ch_num, cap_cfg->conversion_num, cap_cfg->samp_fs);
    capsensor_1813_ch_map_config(cap_cfg->ch_num, cap_cfg->ch_map);
    capsensor_1813_down_sel_and_cin_config();
    capsensor_1813_fir_filter_and_smaple_point_config();

    // Used cap chs are grounded when idle
    // Unused cap chs are configured as high-Z
    cap_reg_read(CAP_REG_8B, &value);
    uint8_t idle_chan = 0x0;
    for (uint8_t i = 0; i < 8; i++) {
        if (cap_cfg->ch_map & (1 << i)) {
            idle_chan |= (1 << i);
        }
    }
    value = SET_BITFIELD(value, CDC_PD_IDLE_CHAN, idle_chan);
    cap_reg_write(CAP_REG_8B, value);

    cap_reg_read(CAP_REG_92, &value);
    value |= CDC_PU_LDO2;
    cap_reg_write(CAP_REG_92, value);

    cap_reg_read(CAP_REG_01, &value);
    value |= CDC_PU_VREF0P7 | CDC_PU_LDO | CDC_PU_CDC_REG;
    cap_reg_write(CAP_REG_01, value);
    hal_sys_timer_delay(MS_TO_TICKS(50));
    value |= FSM_EN;
    value |= CDC_SAR_P_MODE_DR;
    value &= ~CDC_SAR_P_MODE_REG;
    cap_reg_write(CAP_REG_01, value);

    hal_sys_timer_delay(US_TO_TICKS(17 * (cap_cfg->ch_num + 1)));
    capsensor_1813_cap_ch_cin_write();
    cap_reg_read(CAP_REG_01, &value);
    value &= ~CDC_SAR_P_MODE_DR;
    cap_reg_write(CAP_REG_01, value);
}

int capsensor_1813_get_sample(struct capsensor_sample_data *sample, int i)
{
    uint32_t sdm_low;
    uint32_t sdm_high;
    uint16_t value = 0;

    cap_reg_read(CAP_REG_63, &value);
    cap_reg_read(CAP_REG_43, &value);
    sample[i].ch = value & (~0xFFF8);
    sdm_low = (value >> 4) & 0x0F;
    cap_reg_read(CAP_REG_44, &value);
    sdm_high = value;
    sample[i].sdm = (sdm_high << 4) | sdm_low;

    return 0;
}

int capsensor_1813_stop_hw_wr_start_sw_rd(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_54, &value);
    value |= FIFO_CLK_DR | FIFO_RD_DIRECTION_REG;
    value &= ~FIFO_RD_CLK_DR;
    cap_reg_write(CAP_REG_54, value);

    return 0;
}

int capsensor_1813_stop_sw_rd_start_hw_wr(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_54, &value);
    value &= ~(FIFO_CLK_DR| FIFO_RD_START_REG);
    cap_reg_write(CAP_REG_54, value);

    return 0;
}

void capsensor_1813_select_sort_sample_data(struct capsensor_sample_data *sample, int chnum)
{
    uint32_t swap;
    for (int i = 0; i < chnum; i++) {
        for (int j = i + 1 ; j < chnum; j++) {
            if (sample[j].ch < sample[i].ch) {
                swap = sample[i].ch;
                sample[i].ch = sample[j].ch;
                sample[j].ch = swap;

                swap = sample[i].sdm;
                sample[i].sdm = sample[j].sdm;
                sample[j].sdm = swap;
            }
        }
    }
}

void capsensor_1813_count_sdm_value(struct capsensor_sample_data *sample_value)
{
    float sdm_value = 0;

    sdm_value += ((sample_value->sdm) / 1048575.0 * 8.0);
    sample_value->sdm_int = (int)sdm_value;
    sample_value->sdm_float = (int)((sdm_value - (float)(sample_value->sdm_int)) * 1000000);
}

void capsensor_1813_calculate_sample_data(struct capsensor_sample_data *sample, uint8_t cap_num)
{
    for (int data = 0; data < cap_num; data++) {
        capsensor_1813_count_sdm_value(&sample[data]);
    }
}

int capsensor_1813_irq_type_judge(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_88, &value);
    if ((value & (FP_MODE_RD_INT_REG)) == (FP_MODE_RD_INT_REG)) {
        value |= FP_MODE_RD_INT_CLR_REG;
        cap_reg_write(CAP_REG_88, value);
        return FP_MODE_RD_INT;
    } else if ((value & (PRESS_INT_REG)) == (PRESS_INT_REG)) {
        return PRESS_INT;
    } else {
        return -1;
    }
}

void capsensor_1813_fifo_reset(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_91, &value);
    value &= ~RESETN_FIFO_REG;
    cap_reg_write(CAP_REG_91, value);
    value |= RESETN_FIFO_REG;
    cap_reg_write(CAP_REG_91, value);
}

void capsensor_1813_baseline_read(uint8_t num)
{
    uint16_t value = 0;
    uint16_t baseline_val[8] = {0};

    for (int i = 0; i < num; i++) {
        cap_reg_read(CAP_REG_0C + i, &value);
        if (value & (CDC_BASELINE_P_BIT_IN_CH0_DR)) {
            baseline_val[i] = value & 0x3FF;
        } else {
            cap_reg_read(CAP_REG_14 + i, &baseline_val[i]);
            baseline_val[i] |= CDC_BASELINE_P_BIT_IN_CH0_DR;
            cap_reg_write(CAP_REG_0C + i, baseline_val[i]);
        }
        TRACE(0, "baseline[%d]:%x ", i, baseline_val[i] & 0x3FF);
    }
}

int capsensor_1813_get_raw_data(struct capsensor_sample_data *sample, int num)
{
    POSSIBLY_UNUSED int cap_irq_mode = 0;
    static bool baseline_dr_flag = 0;

    cap_irq_mode = capsensor_1813_irq_type_judge();

    switch (cap_irq_mode) {
        case FP_MODE_RD_INT:
            capsensor_1813_stop_hw_wr_start_sw_rd();
            for (int i = 0; i < num; i++) {
                capsensor_1813_get_sample(sample, i);
            }
            capsensor_1813_fifo_reset();
            capsensor_1813_stop_sw_rd_start_hw_wr();

            capsensor_1813_select_sort_sample_data(sample, num);
            if (baseline_dr_flag == 0) {
                capsensor_1813_baseline_read(num);
                baseline_dr_flag = 1;
            }
#if 0
            capsensor_1813_calculate_sample_data(sample, num);

            for (int k = 0; k < num; k++) {
                TRACE(0 ,"cap_data:%d\t%x\t%d.%06d",
                sample[k].ch, sample[k].sdm, sample[k].sdm_int, sample[k].sdm_float);
            }
            TRACE(0, "\n");
#endif
            break;

        case PRESS_INT:
            break;

        default:
            break;
    }

    return 0;
}

void capsensor_1813_fp_mode_set_mask(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_88, &value);
    value |= FP_MODE_RD_INT_MASK;
    cap_reg_write(CAP_REG_88, value);
}

void capsensor_1813_fp_mode_clr_mask(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_88, &value);
    value &= ~FP_MODE_RD_INT_MASK;
    cap_reg_write(CAP_REG_88, value);
}

void capsensor_1813_fp_mode_clear_irq(void)
{
    uint16_t value = 0;

    cap_reg_read(CAP_REG_88, &value);
    value |= FP_MODE_RD_INT_CLR_REG;
    cap_reg_write(CAP_REG_88, value);
}

#endif /*CAPSENSOR_ENABLE*/
