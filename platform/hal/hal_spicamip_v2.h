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
#ifndef __HAL_SPICAMIP_V2_H__
#define __HAL_SPICAMIP_V2_H__

#ifdef __cplusplus
extern "C"
{
#endif

#include "plat_types.h"
#include "reg_spicamip_v2.h"

static inline uint8_t spicamip_w_picsize(struct SPICAM_T *reg_base, uint32_t picsize)
{
    reg_base->SPICAM_00_PICSIZE = picsize;
    return 0;
}

static inline uint32_t spicamip_r_picsize(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_00_PICSIZE;
}

static inline uint8_t spicamip_w_picsizehigh(struct SPICAM_T *reg_base, int high)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_PICSIZE;
    val &= ~SPICAMIP_CFGPICHIGT_MASK;
    val |= SPICAMIP_CFGPICHIGT(high);
    reg_base->SPICAM_00_PICSIZE = val;
    return 0;
}

static inline uint8_t spicamip_w_picsizewid(struct SPICAM_T *reg_base, int wid)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_00_PICSIZE;
    val &= ~SPICAMIP_CFGPICWID_MASK;
    val |= SPICAMIP_CFGPICWID(wid);
    reg_base->SPICAM_00_PICSIZE = val;
    return 0;
}

static inline uint8_t spicamip_w_ctrl(struct SPICAM_T *reg_base, uint32_t ctrl)
{
    reg_base->SPICAM_04_CTRL = ctrl;
    return 0;
}

static inline uint32_t spicamip_r_ctrl(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_04_CTRL;
}

static inline uint8_t spicamip_w_test_mode(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_CTRL;
    if (enable)
        val |= SPICAMIP_TESTMODE_MASK;
    else
        val &= ~SPICAMIP_TESTMODE_MASK;
    reg_base->SPICAM_04_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgdvpsel(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_CTRL;
    if (enable)
        val |= SPICAMIP_CFGDVPSEL_MASK;
    else
        val &= ~SPICAMIP_CFGDVPSEL_MASK;
    reg_base->SPICAM_04_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgendian(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_CTRL;
    if (enable)
        val |= SPICAMIP_CFGENDIAN_MASK;
    else
        val &= ~SPICAMIP_CFGENDIAN_MASK;
    reg_base->SPICAM_04_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_discardnum(struct SPICAM_T *reg_base, int num)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_04_CTRL;
    val &= ~SPICAMIP_CFGDISCARDNUM_MASK;
    val |= SPICAMIP_CFGDISCARDNUM(num);
    reg_base->SPICAM_04_CTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_spictrl(struct SPICAM_T *reg_base, uint32_t spictrl)
{
    reg_base->SPICAM_08_SPICTRL = spictrl;
    return 0;
}

static inline uint32_t spicamip_r_spictrl(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_08_SPICTRL;
}

static inline uint8_t spicamip_w_lineid_num(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGLINEIDINITNUM_MASK;
    else
        val &= ~SPICAMIP_CFGLINEIDINITNUM_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_bt656_byp(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGBT656LINEENDBYP_MASK;
    else
        val &= ~SPICAMIP_CFGBT656LINEENDBYP_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_nocheck_frameheader(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGMTKNOCHECK_MASK;
    else
        val &= ~SPICAMIP_CFGMTKNOCHECK_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_linestart_bypass(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGLINESTARTBYPASS_MASK;
    else
        val &= ~SPICAMIP_CFGLINESTARTBYPASS_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_crcendian(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGCRCENDIAN_MASK;
    else
        val &= ~SPICAMIP_CFGCRCENDIAN_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_crcinit(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGCRCINIT_MASK;
    else
        val &= ~SPICAMIP_CFGCRCINIT_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_crcenb(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGCRCENABLE_MASK;
    else
        val &= ~SPICAMIP_CFGCRCENABLE_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_bt656lineend(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGBT656LINEEND_MASK;
    else
        val &= ~SPICAMIP_CFGBT656LINEEND_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_checklinepkt(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGCHCKLINEPKT_MASK;
    else
        val &= ~SPICAMIP_CFGCHCKLINEPKT_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_datasequence(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGBITORDER_N_MASK;
    else
        val &= ~SPICAMIP_CFGBITORDER_N_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_bitorder(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val &= ~SPICAMIP_CFGMSBFST_N_MASK;
    else
        val |= SPICAMIP_CFGMSBFST_N_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_wirenum(struct SPICAM_T *reg_base, int wire_num)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    val &= ~SPICAMIP_CFGWIRENUM_MASK;
    val |= SPICAMIP_CFGWIRENUM(wire_num);
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_pixelformat(struct SPICAM_T *reg_base, int pix_frm)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    val &= ~SPICAMIP_CFGPIXFMT_MASK;
    val |= SPICAMIP_CFGPIXFMT(pix_frm);
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_spicpha(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGSPICPHA_MASK;
    else
        val &= ~SPICAMIP_CFGSPICPHA_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_spicpol(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGSPICPOL_MASK;
    else
        val &= ~SPICAMIP_CFGSPICPOL_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_ddrmode(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (enable)
        val |= SPICAMIP_CFGDDRMODE_MASK;
    else
        val &= ~SPICAMIP_CFGDDRMODE_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_frameformat(struct SPICAM_T *reg_base, int format)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_08_SPICTRL;
    if (format)
        val |= SPICAMIP_CFGFRMMODE_MASK;
    else
        val &= ~SPICAMIP_CFGFRMMODE_MASK;
    reg_base->SPICAM_08_SPICTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_synccode(struct SPICAM_T *reg_base, int synccode)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_0C_SYNCCODE;
    val &= ~(SPICAMIP_CFGSYNCCODE3_MASK | SPICAMIP_CFGSYNCCODE2_MASK | SPICAMIP_CFGSYNCCODE1_MASK);
    val |= SPICAMIP_CFGSYNCCODE3(synccode >> SPICAMIP_CFGSYNCCODE3_SHIFT);
    val |= SPICAMIP_CFGSYNCCODE2(synccode >> SPICAMIP_CFGSYNCCODE2_SHIFT);
    val |= SPICAMIP_CFGSYNCCODE1(synccode >> SPICAMIP_CFGSYNCCODE1_SHIFT);
    reg_base->SPICAM_0C_SYNCCODE = val;
    return 0;
}

static inline uint32_t spicamip_r_synccode(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_0C_SYNCCODE;
}

static inline uint8_t spicamip_w_syncid(struct SPICAM_T *reg_base, int syncid)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_10_SYNCID;
    val &= ~(SPICAMIP_CFGFRMSTARTID_MASK | SPICAMIP_CFGLINESTARTID_MASK | SPICAMIP_CFGPKTDATAID_MASK | SPICAMIP_CFGFRMENDID_MASK);
    val |= SPICAMIP_CFGFRMSTARTID(syncid >> SPICAMIP_CFGFRMSTARTID_SHIFT);
    val |= SPICAMIP_CFGLINESTARTID(syncid >> SPICAMIP_CFGLINESTARTID_SHIFT);
    val |= SPICAMIP_CFGPKTDATAID(syncid >> SPICAMIP_CFGPKTDATAID_SHIFT);
    val |= SPICAMIP_CFGFRMENDID(syncid >> SPICAMIP_CFGFRMENDID_SHIFT);
    reg_base->SPICAM_10_SYNCID = val;
    return 0;
}

static inline uint32_t spicamip_r_syncid(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_10_SYNCID;
}

static inline uint8_t spicamip_w_timethid(struct SPICAM_T *reg_base, int timethid)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_14_TIMETHID;
    val &= ~SPICAMIP_CFGTIMETHLD_MASK;
    val |= SPICAMIP_CFGTIMETHLD(timethid);
    reg_base->SPICAM_14_TIMETHID = val;
    return 0;
}

static inline uint32_t spicamip_r_timethid(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_14_TIMETHID;
}

static inline uint8_t spicamip_w_dmactrl(struct SPICAM_T *reg_base, uint32_t dmactrl)
{
    reg_base->SPICAM_18_DMACTRL = dmactrl;
    return 0;
}

static inline uint32_t spicamip_r_dmactrl(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_18_DMACTRL;
}

static inline uint8_t spicamip_w_qosdynrange(struct SPICAM_T *reg_base, int qos)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    val &= ~SPICAMIP_CFGQOSDYNRANGE_MASK;
    val |= SPICAMIP_CFGQOSDYNRANGE(qos);
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_awostmaxexp(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    if (enable)
        val |= SPICAMIP_CFGAWOSTMAXEXP_MASK;
    else
        val &= ~SPICAMIP_CFGAWOSTMAXEXP_MASK;
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_qosdynamic(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    if (enable)
        val |= SPICAMIP_CFGQOSDYNAMIC_MASK;
    else
        val &= ~SPICAMIP_CFGQOSDYNAMIC_MASK;
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgawlen(struct SPICAM_T *reg_base, int awlen)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    val &= ~SPICAMIP_CFGAWLEN_MASK;
    val |= SPICAMIP_CFGAWLEN(awlen);
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgostmax(struct SPICAM_T *reg_base, int ostmax)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    val &= ~SPICAMIP_CFGAWOSTMAX_MASK;
    val |= SPICAMIP_CFGAWOSTMAX(ostmax);
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgqos(struct SPICAM_T *reg_base, int qos)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    val &= ~SPICAMIP_CFGAWQOS_MASK;
    val |= SPICAMIP_CFGAWQOS(qos);
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgawcache(struct SPICAM_T *reg_base, int awcache)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    val &= ~SPICAMIP_CFGAWCACHE_MASK;
    val |= SPICAMIP_CFGAWCACHE(awcache);
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_cfgawprot(struct SPICAM_T *reg_base, int awprot)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_18_DMACTRL;
    val &= ~SPICAMIP_CFGAWPROT_MASK;
    val |= SPICAMIP_CFGAWPROT(awprot);
    reg_base->SPICAM_18_DMACTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_dmaaddr0(struct SPICAM_T *reg_base, int addr)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_1C_CUADDR;
    val &= ~SPICAMIP_CFGDMAADDR_MASK;
    val |= SPICAMIP_CFGDMAADDR(addr);
    reg_base->SPICAM_1C_CUADDR = val;
    return 0;
}

static inline uint32_t spicamip_r_dmaaddr0(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_1C_CUADDR;
}

static inline uint8_t spicamip_w_dmaaddr1(struct SPICAM_T *reg_base, int addr)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_20_NXADDR;
    val &= ~SPICAMIP_CFGNXADDR_MASK;
    val |= SPICAMIP_CFGNXADDR(addr);
    reg_base->SPICAM_20_NXADDR = val;
    return 0;
}

static inline uint32_t spicamip_r_dmaaddr1(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_20_NXADDR;
}

static inline uint8_t spicamip_w_set_intrmask(struct SPICAM_T *reg_base, uint32_t mask)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_24_INTRMASK;
    val |= mask;
    reg_base->SPICAM_24_INTRMASK = val;
    return 0;
}

static inline uint8_t spicamip_w_clear_intrmask(struct SPICAM_T *reg_base, uint32_t mask)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_24_INTRMASK;
    val &= ~mask;
    reg_base->SPICAM_24_INTRMASK = val;
    return 0;
}

static inline uint32_t spicamip_r_intrmask(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_24_INTRMASK;
}

static inline bool spicamip_r_enable_ip(struct SPICAM_T *reg_base)
{
    return !!(reg_base->SPICAM_28_CFGENB & SPICAMIP_CFGENB_MASK);
}

static inline uint8_t spicamip_w_enable_ip(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_28_CFGENB;
    if (enable)
        val |= SPICAMIP_CFGENB_MASK;
    else
        val &= ~SPICAMIP_CFGENB_MASK;
    reg_base->SPICAM_28_CFGENB = val;
    return 0;
}

static inline uint8_t spicamip_w_clr_err_intr(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_2C_INTRCLR;
    val |= SPICAMIP_INTRERR_CLR;
    reg_base->SPICAM_2C_INTRCLR = val;
    return 0;
}

static inline uint8_t spicamip_w_clr_framdoneintr(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_2C_INTRCLR;
    val |= SPICAMIP_INTRCLRFRMDONE_MASK;
    reg_base->SPICAM_2C_INTRCLR = val;
    return 0;
}

static inline uint8_t spicamip_w_clr_allintr(struct SPICAM_T *reg_base)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_2C_INTRCLR;
    val |= SPICAMIP_INTRALL_CLR;
    reg_base->SPICAM_2C_INTRCLR = val;
    return 0;
}

static inline uint32_t spicamip_r_raw_intrstatus(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_30_RAWINTR;
}

static inline uint32_t spicamip_r_masked_intrstatus(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_34_MASKEDINTR;
}

static inline uint32_t spicamip_r_framedoneaddr(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_38_DONEADDR;
}

static inline uint16_t spicamip_r_crc_errnum(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_3C_CRCERRNUM;
}

static inline uint32_t spicamip_r_spictrl_errtype(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_40_ERRTYPE;
}

static inline uint32_t spicamip_r_fifosta(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_44_FIFOSTA;
}

static inline uint32_t spicamip_r_srfifonum(struct SPICAM_T *reg_base)
{
    return ((reg_base->SPICAM_44_FIFOSTA & SPICAMIP_FIFONUM_MASK) >> SPICAMIP_FIFONUM_SHIFT);
}

static inline uint32_t spicamip_r_srdmabusbusy(struct SPICAM_T *reg_base)
{
    return (reg_base->SPICAM_44_FIFOSTA & SPICAMIP_SRDMABUSY_MASK);
}

static inline uint8_t spicamip_w_debug_monitor(struct SPICAM_T *reg_base, int debug)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_48_DBGMUX;
    val &= ~SPICAMIP_CFGMONITORMUX_MASK;
    val |= SPICAMIP_CFGMONITORMUX(debug);
    reg_base->SPICAM_48_DBGMUX = val;
    return 0;
}

static inline uint32_t spicamip_r_debug_monitor(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_48_DBGMUX;
}

static inline uint8_t spicamip_w_testpix(struct SPICAM_T *reg_base, int testpix)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_4C_TESTPIX;
    val &= ~SPICAMIP_TESTPIXOUT_MASK;
    val |= SPICAMIP_TESTPIXOUT(testpix);
    reg_base->SPICAM_4C_TESTPIX = val;
    return 0;
}

static inline uint32_t spicamip_r_testpix(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_4C_TESTPIX;
}

static inline uint8_t spicamip_w_rawexpand(struct SPICAM_T *reg_base, uint32_t rawexpand)
{
    reg_base->SPICAM_50_RAWEXPAND = rawexpand;
    return 0;
}

static inline uint32_t spicamip_r_rawexpand(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_50_RAWEXPAND;
}

static inline uint8_t spicamip_w_dumptype(struct SPICAM_T *reg_base, int dumptype)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_50_RAWEXPAND;
    val &= ~SPICAMIP_CFGDUMPTYPE_MASK;
    val |= SPICAMIP_CFGDUMPTYPE(dumptype);
    reg_base->SPICAM_50_RAWEXPAND = val;
    return 0;
}

static inline uint8_t spicamip_w_shiftbits(struct SPICAM_T *reg_base, int shiftbits)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_50_RAWEXPAND;
    val &= ~SPICAMIP_CFGSHIFTBITS_MASK;
    val |= SPICAMIP_CFGSHIFTBITS(shiftbits);
    reg_base->SPICAM_50_RAWEXPAND = val;
    return 0;
}

static inline uint8_t spicamip_w_rawtype(struct SPICAM_T *reg_base, int rawtype)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_50_RAWEXPAND;
    val &= ~SPICAMIP_CFGRAWTYPE_MASK;
    val |= SPICAMIP_CFGRAWTYPE(rawtype);
    reg_base->SPICAM_50_RAWEXPAND = val;
    return 0;
}

static inline uint8_t spicamip_w_outcontinual(struct SPICAM_T *reg_base, int outcontinual)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_50_RAWEXPAND;
    if (outcontinual)
        val |= SPICAMIP_CFGINPUTCONTINUAL_MASK;
    else
        val &= ~SPICAMIP_CFGINPUTCONTINUAL_MASK;
    reg_base->SPICAM_50_RAWEXPAND = val;
    return 0;
}

static inline uint8_t spicamip_w_incontinual(struct SPICAM_T *reg_base, int incontinual)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_50_RAWEXPAND;
    if (incontinual)
        val |= SPICAMIP_CFGINPUTCONTINUAL_MASK;
    else
        val &= ~SPICAMIP_CFGINPUTCONTINUAL_MASK;
    reg_base->SPICAM_50_RAWEXPAND = val;
    return 0;
}

#if (CHIP_SPICAM_VER >= 3)
static inline uint8_t spicamip_w_reg054(struct SPICAM_T *reg_base, uint32_t ctrl)
{
    reg_base->SPICAM_54_STRIDECTRL = ctrl;
    return 0;
}

static inline uint32_t spicamip_r_reg054(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_54_STRIDECTRL;
}

static inline uint8_t spicamip_w_arstridectrl(struct SPICAM_T *reg_base, int stridectrl)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_54_STRIDECTRL;
    val &= ~SPICAMIP_CFGDMAARSTRIDELEN_MASK;
    val |= SPICAMIP_CFGDMAARSTRIDELEN(stridectrl);
    reg_base->SPICAM_54_STRIDECTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_stridectrl(struct SPICAM_T *reg_base, int stridectrl)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_54_STRIDECTRL;
    val &= ~SPICAMIP_CFGDMASTRIDELEN_MASK;
    val |= SPICAMIP_CFGDMASTRIDELEN(stridectrl);
    reg_base->SPICAM_54_STRIDECTRL = val;
    return 0;
}

static inline uint8_t spicamip_w_s2dctrl1(struct SPICAM_T *reg_base, uint32_t s2dctrl1)
{
    reg_base->SPICAM_58_S2DCTRL1 = s2dctrl1;
    return 0;
}

static inline uint32_t spicamip_r_s2dctrl1(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_58_S2DCTRL1;
}

static inline uint8_t spicamip_w_s2d_hsync_pretime(struct SPICAM_T *reg_base, int time)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_58_S2DCTRL1;
    val &= ~SPICAMIP_CFGS2DHSYNCPRETIME_MASK;
    val |= SPICAMIP_CFGS2DHSYNCPRETIME(time);
    reg_base->SPICAM_58_S2DCTRL1 = val;
    return 0;
}

static inline uint8_t spicamip_w_s2d_en(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_58_S2DCTRL1;
    if (enable)
        val |= SPICAMIP_CFGS2DEN_MASK;
    else
        val &= ~SPICAMIP_CFGS2DEN_MASK;
    reg_base->SPICAM_58_S2DCTRL1 = val;
    return 0;
}

static inline uint8_t spicamip_w_s2dctrl2(struct SPICAM_T *reg_base, uint32_t s2dctrl2)
{
    reg_base->SPICAM_5C_S2DCTRL2 = s2dctrl2;
    return 0;
}

static inline uint32_t spicamip_r_s2dctrl2(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_5C_S2DCTRL2;
}

static inline uint8_t spicamip_w_s2d_hsync_posttime(struct SPICAM_T *reg_base, int time)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_5C_S2DCTRL2;
    val &= ~SPICAMIP_CFGS2DHSYNCPOSTTIME_MASK;
    val |= SPICAMIP_CFGS2DHSYNCPOSTTIME(time);
    reg_base->SPICAM_5C_S2DCTRL2 = val;
    return 0;
}

static inline uint8_t spicamip_w_s2d_hsync_interval(struct SPICAM_T *reg_base, int interval)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_5C_S2DCTRL2;
    val &= ~SPICAMIP_CFGS2DHSYNCINTERVAL_MASK;
    val |= SPICAMIP_CFGS2DHSYNCINTERVAL(interval);
    reg_base->SPICAM_5C_S2DCTRL2 = val;
    return 0;
}

static inline uint8_t spicamip_w_spitest(struct SPICAM_T *reg_base, uint32_t spitest)
{
    reg_base->SPICAM_60_SPITEST = spitest;
    return 0;
}

static inline uint32_t spicamip_r_spitest(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_60_SPITEST;
}

static inline uint8_t spicamip_w_spitestincrpix(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_60_SPITEST;
    if (enable)
        val |= SPICAMIP_SPI_TEST_INCR_PIX_MASK;
    else
        val &= ~SPICAMIP_SPI_TEST_INCR_PIX_MASK;
    reg_base->SPICAM_60_SPITEST = val;
    return 0;
}

static inline uint8_t spicamip_w_spitestconmode(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_60_SPITEST;
    if (enable)
        val |= SPICAMIP_SPI_TEST_CON_MODE_MASK;
    else
        val &= ~SPICAMIP_SPI_TEST_CON_MODE_MASK;
    reg_base->SPICAM_60_SPITEST = val;
    return 0;
}

static inline uint8_t spicamip_w_test_frameblank(struct SPICAM_T *reg_base, int frameblank)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_60_SPITEST;
    val &= ~SPICAMIP_CFGTESTFRAMEBLANK_MASK;
    val |= SPICAMIP_CFGTESTFRAMEBLANK(frameblank);
    reg_base->SPICAM_60_SPITEST = val;
    return 0;
}

static inline uint8_t spicamip_w_test_lineblank(struct SPICAM_T *reg_base, int lineblank)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_60_SPITEST;
    val &= ~SPICAMIP_CFGTESTLINEBLANK_MASK;
    val |= SPICAMIP_CFGTESTLINEBLANK(lineblank);
    reg_base->SPICAM_60_SPITEST = val;
    return 0;
}

static inline uint8_t spicamip_w_spitestmode(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_60_SPITEST;
    if (enable)
        val |= SPICAMIP_CFGSPITESTMODE_MASK;
    else
        val &= ~SPICAMIP_CFGSPITESTMODE_MASK;
    reg_base->SPICAM_60_SPITEST = val;
    return 0;
}

static inline uint8_t spicamip_w_reg064(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_64_SPITESTEN;
    if (enable)
        val |= SPICAMIP_CFGSPITESTEN_MASK;
    else
        val &= ~SPICAMIP_CFGSPITESTEN_MASK;
    reg_base->SPICAM_64_SPITESTEN = val;
    return 0;
}

static inline uint32_t spicamip_r_reg064(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_64_SPITESTEN;
}

static inline uint8_t spicamip_w_cfgarcache(struct SPICAM_T *reg_base, int awcache)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_6C;
    val &= ~SPICAMIP_CFGDMAARCACHE_MASK;
    val |= SPICAMIP_CFGDMAARCACHE(awcache);
    reg_base->SPICAM_6C = val;
    return 0;
}

static inline uint8_t spicamip_w_reg06c(struct SPICAM_T *reg_base, uint32_t ctrl)
{
    reg_base->SPICAM_6C = ctrl;
    return 0;
}

static inline uint32_t spicamip_r_reg06c(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_6C;
}

static inline uint8_t spicamip_w_reg088(struct SPICAM_T *reg_base, uint32_t ctrl)
{
    reg_base->SPICAM_88_STCFG = ctrl;
    return 0;
}

static inline uint32_t spicamip_r_reg088(struct SPICAM_T *reg_base)
{
    return reg_base->SPICAM_88_STCFG;
}

static inline uint8_t spicamip_w_frm_header_cs(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_FRM_HEADER_CS_TOGGLE_MASK;
    else
        val &= ~SPICAMIP_FRM_HEADER_CS_TOGGLE_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_line_idx_check(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_ST_LINE_IDX_CHECK_EN_MASK;
    else
        val &= ~SPICAMIP_ST_LINE_IDX_CHECK_EN_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_pic_size_check(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_ST_PIC_SIZE_CHECK_EN_MASK;
    else
        val &= ~SPICAMIP_ST_PIC_SIZE_CHECK_EN_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_data_frm_check(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_ST_DATA_FMT_CHECK_EN_MASK;
    else
        val &= ~SPICAMIP_ST_DATA_FMT_CHECK_EN_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_frm_header_bypass(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_FRM_HEADER_BYPASS_MASK;
    else
        val &= ~SPICAMIP_FRM_HEADER_BYPASS_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_line_header_bypass(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_LINE_HEADER_BYPASS_MASK;
    else
        val &= ~SPICAMIP_LINE_HEADER_BYPASS_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_empty_frm(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_ST_EMPTY_FRM_MASK;
    else
        val &= ~SPICAMIP_ST_EMPTY_FRM_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_st_progid(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_SPI_PROG_ID_EN_MASK;
    else
        val &= ~SPICAMIP_SPI_PROG_ID_EN_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_st_line_cs(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_ST_LINE_CS_TOGGLE_MASK;
    else
        val &= ~SPICAMIP_ST_LINE_CS_TOGGLE_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}

static inline uint8_t spicamip_w_st_en(struct SPICAM_T *reg_base, int enable)
{
    uint32_t val = 0;
    val = reg_base->SPICAM_88_STCFG;
    if (enable)
        val |= SPICAMIP_SPI_ST_EN_MASK;
    else
        val &= ~SPICAMIP_SPI_ST_EN_MASK;
    reg_base->SPICAM_88_STCFG = val;
    return 0;
}
#endif

#ifdef __cplusplus
}
#endif

#endif /* __HAL_SPICAMIP_V2_H__ */
