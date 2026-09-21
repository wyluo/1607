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
#include "plat_addr_map.h"

#if defined (SPICAM0_BASE)
#include "string.h"
#include "plat_types.h"
#include "cmsis_nvic.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_cmu.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include "hal_location.h"
#include "hal_spicam.h"
#if (CHIP_SPICAM_VER <= 1)
#include "hal_spicamip_v1.h"
#elif (CHIP_SPICAM_VER >= 2)
#include "hal_spicamip_v2.h"
#endif

#if (CHIP_SPICAM_VER >= 3)
// #define SPICAM_SPI2DVP_MODE
// #define SPICAM_SIMSPI_INPUT
#endif

static SRAM_DATA_LOC struct HAL_SPICAM_T spicam[HAL_SPICAM_ID_QTY] = {
    {
        .state = false,
        .irq = SPICAM0_IRQn,
        .base = (struct SPICAM_T *)SPICAM0_BASE,
        .iomux_func_spi = hal_iomux_set_spicam0,
        .iomux_func_dvp = hal_iomux_set_dvpcam0,
        .iomux_func_mclk = hal_iomux_set_camera0_mclk,
        .hal_spicam_irq_handler = NULL,
    },
#ifdef SPICAM1_BASE
    {
        .state = false,
        .irq = SPICAM1_IRQn,
        .base = (struct SPICAM_T *)SPICAM1_BASE,
        .iomux_func_spi = hal_iomux_set_spicam1,
        .iomux_func_dvp = hal_iomux_set_dvpcam1,
        .iomux_func_mclk = hal_iomux_set_camera1_mclk,
        .hal_spicam_irq_handler = NULL,
    },
#endif
#ifdef SPICAM2_BASE
    {
        .state = false,
        .irq = SPICAM2_IRQn,
        .base = (struct SPICAM_T *)SPICAM2_BASE,
        .iomux_func_spi = hal_iomux_set_spicam2,
        .iomux_func_dvp = hal_iomux_set_dvpcam2,
        .iomux_func_mclk = hal_iomux_set_camera2_mclk,
        .hal_spicam_irq_handler = NULL,
    },
#endif
};

static SRAM_BSS_LOC struct HAL_SPICAM_CTRL_T spicam_ctrl[HAL_SPICAM_ID_QTY];
static SRAM_BSS_LOC struct HAL_SPICAM_CONFIG_T spicam_cfg[HAL_SPICAM_ID_QTY];
#ifdef CORE_SLEEP_POWER_DOWN
static SRAM_BSS_LOC struct SAVED_SPICAM_REGS_T saved_spicam_regs[HAL_SPICAM_ID_QTY];
#endif

uint32_t hal_spicam_get_dma_addr0(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    return spicamip_r_dmaaddr0(spicam[id].base);
}

uint32_t hal_spicam_get_dma_addr1(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    return spicamip_r_dmaaddr1(spicam[id].base);
}

uint32_t hal_spicam_set_intr_mask(enum HAL_SPICAM_ID_T id, union HAL_SPICAM_IRQ_MASK_T mask)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    uint32_t val = 0;

#if (CHIP_SPICAM_VER <= 1)
    if (mask.RE) {
        val |= SPICAMIP_INT_MASK_RESP_ERR_MASK;
    }
    if (mask.FE) {
        val |= SPICAMIP_INT_MASK_FRM_ERR_MASK;
    }
    if (mask.OF) {
        val |= SPICAMIP_INT_MASK_OVERFLOW_MASK;
    }
    if (mask.TO) {
        val |= SPICAMIP_INT_MASK_TIME_OUT_MASK;
    }
    if (mask.CE) {
        val |= SPICAMIP_INT_MASK_CRC_ERR_MASK;
    }
#elif (CHIP_SPICAM_VER >= 2)
    val |= mask.reg;
#endif

    spicamip_w_set_intrmask(spicam[id].base, val);
    return 0;
}

uint32_t hal_spicam_clear_intr_mask(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

#if (CHIP_SPICAM_VER <= 1)
    spicamip_w_clear_intrmask(spicam[id].base, SPICAMIP_INT_MASK_FRM_DONE_MASK |
                             SPICAMIP_INT_MASK_FRM_ERR_MASK | SPICAMIP_INT_MASK_RESP_ERR_MASK |
                             SPICAMIP_INT_MASK_OVERFLOW_MASK | SPICAMIP_INT_MASK_CRC_ERR_MASK |
                             SPICAMIP_INT_MASK_TIME_OUT_MASK);
#elif (CHIP_SPICAM_VER >= 2)
    spicamip_w_clear_intrmask(spicam[id].base, SPICAMIP_INTRMASKFRMDONE_MASK |
                             SPICAMIP_INTRMASKRESPERR_MASK | SPICAMIP_INTRMASKFRMERR_MASK |
                             SPICAMIP_INTRMASKOVERFLOW_MASK | SPICAMIP_INTRMASKTIMEOUT_MASK);
#endif
    return 0;
}

static uint32_t hal_spicam_get_frame_done_addr(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

#if (CHIP_SPICAM_VER <= 1)
    if (spicamip_r_masked_intrstatus(spicam[id].base) & SPICAMIP_REG_WHICH_FRM_DONE_MASK)
        return hal_spicam_get_dma_addr1(id);
    else
        return hal_spicam_get_dma_addr0(id);
#elif (CHIP_SPICAM_VER >= 2)
    return spicamip_r_framedoneaddr(spicam[id].base);
#endif
}

static uint32_t hal_spicam_get_intr_masked_state(enum HAL_SPICAM_ID_T id, union HAL_SPICAM_STATUS_T *state)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    uint32_t irq_state = 0;

    irq_state = spicamip_r_masked_intrstatus(spicam[id].base);

#if (CHIP_SPICAM_VER <= 1)
    if (irq_state & SPICAMIP_INT_FRM_DONE_MASK) {
        state->FRAME_DONE |= 1;
    }
    if (irq_state & SPICAMIP_INT_RESP_ERR_MASK) {
        state->RESP_ERR |= 1;
    }
    if (irq_state & SPICAMIP_INT_FRM_ERR_MASK) {
        state->FRAME_ERR |= 1;
    }
    if (irq_state & SPICAMIP_INT_OVERFLOW_MASK) {
        state->OVER_FLOW |= 1;
    }
    if (irq_state & SPICAMIP_INT_TIME_OUT_MASK) {
        state->TIME_OUT |= 1;
    }
    if (irq_state & SPICAMIP_INT_CRC_ERR_MASK) {
        state->CRC_ERR |= 1;
    }
#elif (CHIP_SPICAM_VER >= 2)
    state->reg = irq_state;
    if (state->FRAME_ERR) {
        uint32_t frmerr_type = spicamip_r_spictrl_errtype(spicam[id].base);
        state->reg |= frmerr_type << 8;
    }
    state->CRCERRNUM = spicamip_r_crc_errnum(spicam[id].base);
#endif
    return 0;
}

static uint32_t hal_spicam_start(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    spicamip_w_enable_ip(spicam[id].base, 1);
#if (CHIP_SPICAM_VER >= 3)
#ifdef SPICAM_SPI2DVP_MODE
    spicamip_w_s2d_en(spicam[id].base, 1);
#endif
#ifdef SPICAM_SIMSPI_INPUT
    spicamip_w_spitesten(spicam[id].base, 1);
#endif
#endif
    return 0;
}

POSSIBLY_UNUSED
static uint32_t hal_spicam_stop(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    spicamip_w_enable_ip(spicam[id].base, 0);
#if (CHIP_SPICAM_VER >= 3)
#ifdef SPICAM_SPI2DVP_MODE
    spicamip_w_s2d_en(spicam[id].base, 0);
#endif
#ifdef SPICAM_SIMSPI_INPUT
    spicamip_w_spitesten(spicam[id].base, 0);
#endif
#endif
    return 0;
}

uint32_t hal_spicam_update_dmaaddr(enum HAL_SPICAM_ID_T id, uint32_t frame_buf)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    if (spicam_cfg[id].pp_mode) {
        spicamip_w_dmaaddr1(spicam[id].base, frame_buf);
    } else {
        spicamip_w_dmaaddr0(spicam[id].base, frame_buf);
        hal_spicam_start(id);
    }

    return 0;
}

static void hal_spicam_irq_callback(void)
{
    uint32_t framedone_addr = 0;
    enum HAL_SPICAM_ID_T id = 0;
    union HAL_SPICAM_STATUS_T irq_state;

    for (id = HAL_SPICAM_ID_0; id < HAL_SPICAM_ID_QTY; id++) {
        if (NVIC_GetActive(spicam[id].irq)){
            irq_state.reg = 0;
            hal_spicam_get_intr_masked_state(id, &irq_state);

            framedone_addr = hal_spicam_get_frame_done_addr(id);

            spicamip_w_clr_allintr(spicam[id].base);

#if (CHIP_SPICAM_VER >= 2)
            if(!spicam_cfg[id].pp_mode)
                hal_spicam_stop(id);
#endif
            if (irq_state.reg && spicam[id].hal_spicam_irq_handler)
                spicam[id].hal_spicam_irq_handler(irq_state, framedone_addr);
        }
    }
    return;
}

uint32_t hal_spicam_enable_mclk(enum HAL_SPICAM_ID_T id, uint32_t freq_mhz)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    spicam[id].iomux_func_mclk();
    hal_cmu_camera_mclk_enable((uint32_t)spicam[id].base, freq_mhz);

    return 0;
}

uint32_t hal_spicam_disable_mclk(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    hal_cmu_camera_mclk_disable((uint32_t)spicam[id].base);
    return 0;
}

static int hal_spicam_default_config_init(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    spicam_cfg[id].pp_mode    = 0x01;
    spicam_cfg[id].test_pixel = 0x5A5A;
    spicam_cfg[id].sync_id    = 0x01024000;
    spicam_cfg[id].sync_code  = 0x00FFFFFF;
    spicam_cfg[id].time_thid  = 0x3FFFFF;
    spicam_cfg[id].dump_type  = 0x00;
    spicam_cfg[id].shift_bits = 0x00;
    spicam_cfg[id].stride_len = 0x00;

    return 0;
}

uint32_t hal_spicam_default_config_get(enum HAL_SPICAM_ID_T id, struct HAL_SPICAM_CONFIG_T *cfg)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (cfg == NULL)
        return HAL_SPICAM_ERRCODE_NULL_PTR;

    hal_spicam_default_config_init(id);

    cfg->pp_mode    = spicam_cfg[id].pp_mode;
    cfg->test_pixel = spicam_cfg[id].test_pixel;
    cfg->sync_id    = spicam_cfg[id].sync_id;
    cfg->sync_code  = spicam_cfg[id].sync_code;
    cfg->time_thid  = spicam_cfg[id].time_thid;
    cfg->dump_type  = spicam_cfg[id].dump_type;
    cfg->shift_bits = spicam_cfg[id].shift_bits;
    cfg->stride_len = spicam_cfg[id].stride_len;

    return 0;
}

uint32_t hal_spicam_default_config_set(enum HAL_SPICAM_ID_T id, struct HAL_SPICAM_CONFIG_T *cfg)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (cfg == NULL)
        return HAL_SPICAM_ERRCODE_NULL_PTR;

    spicam_cfg[id].pp_mode    = cfg->pp_mode;
    spicam_cfg[id].test_pixel = cfg->test_pixel;
    spicam_cfg[id].sync_id    = cfg->sync_id;
    spicam_cfg[id].sync_code  = cfg->sync_code;
    spicam_cfg[id].time_thid  = cfg->time_thid;
    spicam_cfg[id].dump_type  = cfg->dump_type;
    spicam_cfg[id].shift_bits = cfg->shift_bits;
    spicam_cfg[id].stride_len = cfg->stride_len;

    return 0;
}

uint32_t hal_spicam_open(enum HAL_SPICAM_ID_T id, const struct HAL_SPICAM_CTRL_T *ctrl)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (ctrl == NULL)
        return HAL_SPICAM_ERRCODE_NULL_PTR;

    if (spicam[id].state)
        return HAL_SPICAM_ERRCODE_ALREADY_INIT;

    spicam[id].state = true;

#if (CHIP_SPICAM_VER <= 1)
    spicam[id].iomux_func_spi();
#elif (CHIP_SPICAM_VER >= 2)
    if(ctrl->dvp_sel)
        spicam[id].iomux_func_dvp();
    else
        spicam[id].iomux_func_spi();
#endif

    hal_cmu_spicam_clk_enable((uint32_t)spicam[id].base);

#if (CHIP_SPICAM_VER >= 2)

    uint32_t pitch;
    uint32_t bsize;

    if (ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_YUV422) {
        pitch = ctrl->pic_wid * 2;
    } else if (ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RGB565) {
        pitch = ctrl->pic_wid * 2;
    } else if (ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RAWBAYER8) {
        if(spicam_cfg[id].dump_type == 0x00 || spicam_cfg[id].dump_type == 0x01) {
            pitch = ctrl->pic_wid;
        } else if (spicam_cfg[id].dump_type == 0x02) {
            pitch = ctrl->pic_wid * 2;
        } else if (spicam_cfg[id].dump_type == 0x03) {
            pitch = ctrl->pic_wid * 4;
        } else {
            ASSERT(false, "spicam_cfg[id].dump_type %x not support", spicam_cfg[id].dump_type);
        }
    } else if (ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RAWBAYER10) {
        if(spicam_cfg[id].dump_type == 0x00) {
            ASSERT(!(ctrl->pic_wid % 4), "img width not aligned 0x%x", ctrl->pic_wid);
            pitch = (ctrl->pic_wid/4) * 5;
        } else if (spicam_cfg[id].dump_type == 0x01) {
            pitch = ctrl->pic_wid;
        } else if (spicam_cfg[id].dump_type == 0x02) {
            pitch = ctrl->pic_wid * 2;
        } else if (spicam_cfg[id].dump_type == 0x03) {
            pitch = ctrl->pic_wid * 4;
        } else {
            ASSERT(false, "spicam_cfg[id].dump_type %x not support", spicam_cfg[id].dump_type);
        }
    } else if (ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RAWBAYER12) {
        if(spicam_cfg[id].dump_type == 0x00) {
            ASSERT(!(ctrl->pic_wid % 2), "img width not aligned 0x%x", ctrl->pic_wid);
            pitch = (ctrl->pic_wid/2) * 3;
        } else if (spicam_cfg[id].dump_type == 0x01) {
            pitch = ctrl->pic_wid;
        } else if (spicam_cfg[id].dump_type == 0x02) {
            pitch = ctrl->pic_wid * 2;
        } else if (spicam_cfg[id].dump_type == 0x03) {
            pitch = ctrl->pic_wid * 4;
        } else {
            ASSERT(false, "spicam_cfg[id].dump_type %x not support", spicam_cfg[id].dump_type);
        }
    } else {
        ASSERT(false, "not support fmt");
    }
    bsize = pitch * ctrl->pic_higt;
    ASSERT(ctrl->data_size >= bsize, "[%s]: Bad data_size=%d, should be larger %d",
        __func__, ctrl->data_size, bsize);
#endif //CHIP_SPICAM_VER >= 2

    memset(&spicam_ctrl[id], 0, sizeof(struct HAL_SPICAM_CTRL_T));
    memcpy(&spicam_ctrl[id], ctrl, sizeof(struct HAL_SPICAM_CTRL_T));

    spicam[id].hal_spicam_irq_handler = ctrl->irq_handler;

    spicamip_w_frameformat(spicam[id].base, ctrl->frm_mode);
    spicamip_w_bitorder(spicam[id].base, ctrl->bit_order);
    spicamip_w_wirenum(spicam[id].base, ctrl->wire_num);
    spicamip_w_pixelformat(spicam[id].base, ctrl->pix_fmt);
    spicamip_w_datasequence(spicam[id].base, ctrl->data_seq);
    spicamip_w_ddrmode(spicam[id].base, ctrl->ddr_mode);
    spicamip_w_spicpol(spicam[id].base, ctrl->spi_cpol);
    spicamip_w_spicpha(spicam[id].base, ctrl->spi_cpha);
    spicamip_w_picsizewid(spicam[id].base, ctrl->pic_wid);
    spicamip_w_picsizehigh(spicam[id].base, ctrl->pic_higt);
    spicamip_w_dmaaddr0(spicam[id].base, ctrl->dma_addr0);
    spicamip_w_dmaaddr1(spicam[id].base, ctrl->dma_addr1);

#if (CHIP_SPICAM_VER <= 1)
    spicamip_w_startframe(spicam[id].base, 1);
    spicamip_w_dmaburst(spicam[id].base, SPICAMIP_REG_NX_BURST_VAL);
    spicamip_w_irqmode(spicam[id].base, 1);
    spicamip_w_clrreg(spicam[id].base);
#elif (CHIP_SPICAM_VER >= 2)
    /* if data is raw8 raw10 or raw12,select the data storage method */
    if(ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RAWBAYER8) {
        spicamip_w_dumptype(spicam[id].base, spicam_cfg[id].dump_type);
        if(spicam_cfg[id].dump_type == 0x00) {
            spicamip_w_outcontinual(spicam[id].base, SPICAMIP_CFGOUTPUTCONTINUAL_VAL);
        }else if(spicam_cfg[id].dump_type == 0x01) {
            spicamip_w_shiftbits(spicam[id].base, spicam_cfg[id].shift_bits);
        }
    } else if (ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RAWBAYER10 ||
        ctrl->pix_fmt == HAL_SPICAM_PIXEL_FORMAT_RAWBAYER12) {
        spicamip_w_rawtype(spicam[id].base, ctrl->pix_fmt);
        spicamip_w_dumptype(spicam[id].base, spicam_cfg[id].dump_type);
        spicamip_w_incontinual(spicam[id].base, SPICAMIP_CFGINPUTCONTINUAL_VAL);
        if(spicam_cfg[id].dump_type == 0x00) {
            spicamip_w_outcontinual(spicam[id].base, SPICAMIP_CFGOUTPUTCONTINUAL_VAL);
        }else if(spicam_cfg[id].dump_type == 0x01) {
            spicamip_w_shiftbits(spicam[id].base, spicam_cfg[id].shift_bits);
        }
    }
    spicamip_w_cfgdvpsel(spicam[id].base, ctrl->dvp_sel);
    spicamip_w_discardnum(spicam[id].base, SPICAMIP_CFGDISCARDNUM_VAL);
    spicamip_w_linestart_bypass(spicam[id].base, ctrl->lineid_bypass);
    if (ctrl->frm_mode == HAL_SPICAM_FRAME_FORMAT_BT656) {
        spicamip_w_bt656lineend(spicam[id].base, SPICAMIP_CFGBT656LINEEND_VAL);
    }
    spicamip_w_checklinepkt(spicam[id].base, SPICAMIP_CFGCHCKLINEPKT_VAL);
    if (ctrl->frm_mode == HAL_SPICAM_FRAME_FORMAT_MTK) {
        spicamip_w_crcinit(spicam[id].base, SPICAMIP_CFGCRCINIT_VAL);
        spicamip_w_crcendian(spicam[id].base, SPICAMIP_CFGCRCENDIAN_VAL);
        spicamip_w_crcenb(spicam[id].base, ctrl->crc_enb);
    }
    spicamip_w_synccode(spicam[id].base, spicam_cfg[id].sync_code);
    spicamip_w_syncid(spicam[id].base, spicam_cfg[id].sync_id);
    spicamip_w_timethid(spicam[id].base, spicam_cfg[id].time_thid);
    spicamip_w_cfgawlen(spicam[id].base, SPICAMIP_CFGAWLEN_VAL);
    spicamip_w_cfgostmax(spicam[id].base, SPICAMIP_CFGAWOSTMAX_VAL);
    spicamip_w_cfgawcache(spicam[id].base, 2);
#if (CHIP_SPICAM_VER >= 3)
    spicamip_w_cfgarcache(spicam[id].base, 2);
    if(spicam_cfg[id].stride_len){
        uint32_t stridelen = pitch * spicam_cfg[id].stride_len;
        uint32_t img_size = (pitch * (spicam_cfg[id].stride_len + 1)) * ctrl->pic_higt;
        ASSERT(ctrl->data_size >= img_size, "[%s]: Bad data_size=%d, should be larger %d", 
            __func__, ctrl->data_size, img_size);
        spicamip_w_stridectrl(spicam[id].base, stridelen);
    }

    if(ctrl->frm_mode == HAL_SPICAM_FRAME_FORMAT_ST){
        spicamip_w_st_en(spicam[id].base, 1);
        spicamip_w_st_line_cs(spicam[id].base, 0);
        spicamip_w_st_progid(spicam[id].base, 0);
        spicamip_w_empty_frm(spicam[id].base, 0);
        spicamip_w_line_header_bypass(spicam[id].base, 0);
        spicamip_w_frm_header_bypass(spicam[id].base, 0);
        spicamip_w_data_frm_check(spicam[id].base, 0);
        spicamip_w_pic_size_check(spicam[id].base, 1);
        spicamip_w_line_idx_check(spicam[id].base, 1);
        spicamip_w_frm_header_cs(spicam[id].base, 0);
        spicamip_w_lineid_num(spicam[id].base, 0);
    }
#ifdef SPICAM_SPI2DVP_MODE
    spicamip_w_s2d_hsync_pretime(spicam[id].base, SPICAMIP_CFGS2DHSYNCPRETIME_VAL);
    spicamip_w_s2d_hsync_posttime(spicam[id].base, SPICAMIP_CFGS2DHSYNCPOSTTIME_VAL);
    spicamip_w_s2d_hsync_interval(spicam[id].base, SPICAMIP_CFGS2DHSYNCINTERVAL_VAL);
#endif //SPICAM_SPI2DVP_MODE
#ifdef SPICAM_SIMSPI_INPUT
    spicamip_w_testpix(spicam[id].base, spicam_cfg[id].test_pix);
    spicamip_w_test_frameblank(spicam[id].base, SPICAMIP_CFGTESTFRAMEBLANK_VAL);
    spicamip_w_test_lineblank(spicam[id].base, SPICAMIP_CFGTESTLINEBLANK_VAL);
    spicamip_w_spitestmode(spicam[id].base, 1);
#endif //SPICAM_SIMSPI_INPUT
#endif //CHIP_SPICAM_VER >= 3
#endif //CHIP_SPICAM_VER >= 2

    //debug monitor select
    // spicamip_w_debug_monitor(spicam[id].base, 0x0);
    if (spicam[id].hal_spicam_irq_handler != NULL) {
        NVIC_SetVector(spicam[id].irq, (uint32_t)hal_spicam_irq_callback);
        NVIC_SetPriority(spicam[id].irq, IRQ_PRIORITY_NORMAL);
        NVIC_ClearPendingIRQ(spicam[id].irq);
        NVIC_EnableIRQ(spicam[id].irq);
    }

    hal_spicam_start(id);
    return 0;
}

uint32_t hal_spicam_close(enum HAL_SPICAM_ID_T id)
{
    if (id >= HAL_SPICAM_ID_QTY)
        return HAL_SPICAM_ERRCODE_INVALID_ID;

    if (!spicam[id].state)
        return HAL_SPICAM_ERRCODE_NOT_INIT;

    spicam[id].state = false;

    spicamip_w_enable_ip(spicam[id].base, 0);
    if (spicam[id].hal_spicam_irq_handler != NULL) {
        NVIC_DisableIRQ(spicam[id].irq);
        spicam[id].hal_spicam_irq_handler = NULL;
    }

    hal_cmu_spicam_clk_disable((uint32_t)spicam[id].base);
    return 0;
}

void hal_spicam_reg_dump(enum HAL_SPICAM_ID_T id)
{
    uint32_t *dump_reg_base = (uint32_t *)spicam[id].base;

    TRACE(0, "dump_reg_base: 0x%x", (uint32_t)dump_reg_base);
    for (int i = 0; i <= sizeof(struct SPICAM_T)/sizeof(uint32_t); i++) {
        TRACE(0, "reg: 0x%x val:0x%08x", (uint32_t)(dump_reg_base+i), *(dump_reg_base+i));
    }

    return;
}

#ifdef CORE_SLEEP_POWER_DOWN
void SRAM_TEXT_LOC hal_spicam_sleep(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_SPICAM_ID_T id = HAL_SPICAM_ID_0;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (id = HAL_SPICAM_ID_0; id < HAL_SPICAM_ID_QTY; id++) {
        if (!spicam[id].state)
            continue;
#if (CHIP_SPICAM_VER <= 1)
        saved_spicam_regs[id].SPICAM_00_CTRL = spicamip_r_ctrl_reg(spicam[id].base);
        saved_spicam_regs[id].SPICAM_04_SPICTRL = spicamip_r_spictrl_reg(spicam[id].base);
        saved_spicam_regs[id].SPICAM_08_PICSIZE = spicamip_r_picsize_reg(spicam[id].base);
        saved_spicam_regs[id].SPICAM_0C_DMABURST = spicamip_r_dmaburst(spicam[id].base);
        saved_spicam_regs[id].SPICAM_10_ADDR0 = spicamip_r_dmaaddr0(spicam[id].base);
        saved_spicam_regs[id].SPICAM_14_ADDR1 = spicamip_r_dmaaddr1(spicam[id].base);
#elif (CHIP_SPICAM_VER >= 2)
        saved_spicam_regs[id].SPICAM_00_PICSIZE = spicamip_r_picsize(spicam[id].base);
        saved_spicam_regs[id].SPICAM_04_CTRL = spicamip_r_ctrl(spicam[id].base);
        saved_spicam_regs[id].SPICAM_08_SPICTRL = spicamip_r_spictrl(spicam[id].base);
        saved_spicam_regs[id].SPICAM_0C_SYNCCODE = spicamip_r_synccode(spicam[id].base);
        saved_spicam_regs[id].SPICAM_10_SYNCID = spicamip_r_syncid(spicam[id].base);
        saved_spicam_regs[id].SPICAM_14_TIMETHID = spicamip_r_timethid(spicam[id].base);
        saved_spicam_regs[id].SPICAM_18_DMACTRL = spicamip_r_dmactrl(spicam[id].base);
        saved_spicam_regs[id].SPICAM_1C_CUADDR = spicamip_r_dmaaddr0(spicam[id].base);
        saved_spicam_regs[id].SPICAM_20_NXADDR = spicamip_r_dmaaddr1(spicam[id].base);
        saved_spicam_regs[id].SPICAM_24_INTRMASK = spicamip_r_intrmask(spicam[id].base);
        saved_spicam_regs[id].SPICAM_50_RAWEXPAND = spicamip_r_rawexpand(spicam[id].base);
#if (CHIP_SPICAM_VER >= 3)
        saved_spicam_regs[id].SPICAM_54_STRIDECTRL = spicamip_r_reg054(spicam[id].base);
        saved_spicam_regs[id].SPICAM_58_S2DCTRL1 = spicamip_r_s2dctrl1(spicam[id].base);
        saved_spicam_regs[id].SPICAM_5C_S2DCTRL2 = spicamip_r_s2dctrl2(spicam[id].base);
        saved_spicam_regs[id].SPICAM_60_SPITEST = spicamip_r_spitest(spicam[id].base);
        saved_spicam_regs[id].SPICAM_6C = spicamip_r_reg06c(spicam[id].base);
#endif
#endif
    }
    return;
}

void SRAM_TEXT_LOC hal_spicam_wakeup(enum HAL_CMU_LPU_SLEEP_MODE_T mode)
{
    enum HAL_SPICAM_ID_T id = HAL_SPICAM_ID_0;

    if (mode != HAL_CMU_LPU_SLEEP_MODE_SUBSYS_PD) {
        return;
    }

    for (id = HAL_SPICAM_ID_0; id < HAL_SPICAM_ID_QTY; id++) {
        if (!spicam[id].state)
            continue;
#if (CHIP_SPICAM_VER <= 1)
        spicamip_w_ctrl_reg(spicam[id].base, saved_spicam_regs[id].SPICAM_00_CTRL);
        spicamip_w_spictrl_reg(spicam[id].base, saved_spicam_regs[id].SPICAM_04_SPICTRL);
        spicamip_w_picsize_reg(spicam[id].base, saved_spicam_regs[id].SPICAM_08_PICSIZE);
        spicamip_w_dmaburst(spicam[id].base, saved_spicam_regs[id].SPICAM_0C_DMABURST);
        spicamip_w_dmaaddr0(spicam[id].base, saved_spicam_regs[id].SPICAM_10_ADDR0);
        spicamip_w_dmaaddr1(spicam[id].base, saved_spicam_regs[id].SPICAM_14_ADDR1);
        spicamip_w_clrreg(spicam[id].base);
#elif (CHIP_SPICAM_VER >= 2)
        spicamip_w_picsize(spicam[id].base, saved_spicam_regs[id].SPICAM_00_PICSIZE);
        spicamip_w_ctrl(spicam[id].base, saved_spicam_regs[id].SPICAM_04_CTRL);
        spicamip_w_spictrl(spicam[id].base, saved_spicam_regs[id].SPICAM_08_SPICTRL);
        spicamip_w_synccode(spicam[id].base, saved_spicam_regs[id].SPICAM_0C_SYNCCODE);
        spicamip_w_syncid(spicam[id].base, saved_spicam_regs[id].SPICAM_10_SYNCID);
        spicamip_w_timethid(spicam[id].base, saved_spicam_regs[id].SPICAM_14_TIMETHID);
        spicamip_w_dmactrl(spicam[id].base, saved_spicam_regs[id].SPICAM_18_DMACTRL);
        spicamip_w_dmaaddr0(spicam[id].base, saved_spicam_regs[id].SPICAM_1C_CUADDR);
        spicamip_w_dmaaddr1(spicam[id].base, saved_spicam_regs[id].SPICAM_20_NXADDR);
        spicamip_w_set_intrmask(spicam[id].base, saved_spicam_regs[id].SPICAM_24_INTRMASK);
        spicamip_w_rawexpand(spicam[id].base, saved_spicam_regs[id].SPICAM_50_RAWEXPAND);
#if (CHIP_SPICAM_VER >= 3)
        spicamip_w_reg054(spicam[id].base, saved_spicam_regs[id].SPICAM_54_STRIDECTRL);
        spicamip_w_s2dctrl1(spicam[id].base, saved_spicam_regs[id].SPICAM_58_S2DCTRL1);
        spicamip_w_s2dctrl2(spicam[id].base, saved_spicam_regs[id].SPICAM_5C_S2DCTRL2);
        spicamip_w_spitest(spicam[id].base, saved_spicam_regs[id].SPICAM_60_SPITEST);
        spicamip_w_reg06c(spicam[id].base, saved_spicam_regs[id].SPICAM_6C);
#endif
#endif
    }
    return;
}
#endif //CORE_SLEEP_POWER_DOWN
#endif //SPICAM0_BASE
