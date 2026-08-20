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
#include <stdio.h>
#include "string.h"
#include "plat_types.h"
#include "plat_addr_map.h"
#include "hal_i2c.h"
#include "hal_uart.h"
#include "hal_timer.h"
#include "hal_intersys.h"
#include "hal_trace.h"
#include "hal_cmu.h"
#include "hal_sysfreq.h"
#include "hal_chipid.h"
#include "hal_iomux.h"
#include "pmu.h"
#include "bt_drv.h"
#include "bt_drv_internal.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "hal_intersys.h"
#include "bt_drv_1501simu_internal.h"
void btdrv_hciopen(void)
{
}

////open intersys interface for hci data transfer
void btdrv_hcioff(void)
{
}

/*  btdrv power on or off the bt controller*/
void btdrv_poweron(uint8_t en)
{
}

void btdrv_rf_init_ext(void)
{
}

void bt_drv_extra_config_after_init(void)
{
}

///start active bt controller
void btdrv_start_bt(void)
{
}

void btdrv_testmode_start(void)
{
}

void btdrv_write_localinfo(const char *name, uint8_t len, const uint8_t *addr)
{
}

void btdrv_enable_dut(void)
{
}

void btdrv_enable_autoconnector(void)
{
}

void btdrv_enable_nonsig_tx(uint8_t index)
{
}

void btdrv_enable_nonsig_rx(uint8_t index)
{
}

void btdrv_vco_test_start(uint8_t chnl)
{
}

void btdrv_vco_test_stop(void)
{
}

void btdrv_stop_bt(void)
{
}

void btdrv_SendData(const uint8_t *buff,uint8_t len)
{

    hal_intersys_send(HAL_INTERSYS_ID_0, HAL_INTERSYS_MSG_HCI, buff, len);
    BT_DRV_TRACE(1,"%s", __func__);
    BT_DRV_DUMP("%02x ", buff, len);
    btdrv_delay(1);
}

extern "C" void btdrv_write_memory(uint8_t wr_type,uint32_t address,const uint8_t *value,uint8_t length)
{
    uint8_t buff[256];
    if(length ==0 || length >128)
        return;
    buff[0] = 0x01;
    buff[1] = 0x02;
    buff[2] = 0xfc;
    buff[3] = length + 6;
    buff[4] = address & 0xff;
    buff[5] = (address &0xff00)>>8;
    buff[6] = (address &0xff0000)>>16;
    buff[7] = address>>24;
    buff[8] = wr_type;
    buff[9] = length;
    memcpy(&buff[10],value,length);
    btdrv_SendData(buff,length+10);
    btdrv_delay(2);


}

const uint8_t hci_cmd_hci_reset[] =
{
    0x01,0x03,0x0c,0x00
};

void btdrv_hci_reset(void)
{
    btdrv_SendData(hci_cmd_hci_reset, sizeof(hci_cmd_hci_reset));
    btdrv_delay(10);
}

const uint8_t hci_cmd_hci_patch_init[] =
{
    0x01,0xB8,0xFc,0x00
};

void btdrv_hci_send_patch_init_cmd(void)
{
    btdrv_SendData(hci_cmd_hci_patch_init, sizeof(hci_cmd_hci_patch_init));
    btdrv_delay(100);
}

extern "C" void btdrv_send_cmd(uint16_t opcode,uint8_t cmdlen,const uint8_t *param)
{
}

#if defined(TX_RX_PCM_MASK)
uint8_t  btdrv_is_pcm_mask_enable(void)
{
    return 0;
}
#endif
//below only for FPGA

//[26:0] 0x07ffffff
//[27:0] 0x0fffffff
uint32_t btdrv_syn_get_curr_ticks(void)
{
    uint32_t value;

    value = BTDIGITAL_REG(0xD0220e04) & 0x0fffffff;
    //BT_DRV_TRACE(1,"get curr ticks:%d\n",value);

    return value;
}

// Clear trigger signal with software
void  btdrv_syn_clr_trigger(uint8_t trig_route)
{
    BTDIGITAL_REG(0xd0220c08) |= (1<<4);
    BT_DRV_TRACE(1,"[%s] 0xd0220c08=%x\n",__func__,*(volatile uint32_t *)(0xd0220c08));
}

#ifdef __SW_TRIG__

uint16_t Tbit_M_ori_flag = 456;
#define RF_DELAY  20

#define ROUNDDOWN(x)   ((int)(x))
#define ROUNDUP(x)     ((int)(x) + ((x-(int)(x)) > 0 ? 1 : 0))
#define ROUND(x)       ((int)((x) + ((x) > 0 ? 0.5 : -0.5)))

uint16_t btdrv_Tbit_M_h_get(uint32_t Tclk_M, int16_t Tbit_M_h_ori)
{
    uint16_t Tbit_M_h;
    Tbit_M_h = Tbit_M_h_ori;
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tbit_M_h);
    return Tbit_M_h;
}


uint16_t btdrv_Tbit_M_get(uint32_t Tclk_M, uint16_t Tbit_M_h)
{
    uint16_t Tbit_M;
    if(Tbit_M_h % 2)///if Tbit_M_h is odd
    {
        Tbit_M = (uint16_t)ROUNDUP(Tbit_M_h/2) + 1;
    }
    else
    {
        Tbit_M = (uint16_t)ROUNDUP(Tbit_M_h/2);
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tbit_M);
    return Tbit_M;
}


uint16_t btdrv_rxbit_1us_get(uint16_t conhdl)
{
    uint8_t conidx;
    conidx = btdrv_conhdl_to_linkid(conhdl);
    uint32_t evt_ptr = 0;
    uint32_t acl_par_ptr = 0;
    uint16_t rxbit_1us = 0;

    uint32_t value_store_flag = 0;
    uint32_t ld_acl_env_store = 0;
    value_store_flag = *(uint32_t *)(DEBUG_ADDR_VALUE_STORE);
    if(value_store_flag == 0xffffffff)
    {
        ld_acl_env_store = *(uint32_t *)(DEBUG_ADDR_VALUE_STORE+4);
    }

    evt_ptr = *(uint32_t *)(ld_acl_env_store + conidx*4);//ld_acl_env
    if(evt_ptr)
    {
        acl_par_ptr = evt_ptr;
        rxbit_1us = *(uint16_t *)(acl_par_ptr+0xb6);//acl_par->rxbit_1us
    }

    BT_DRV_TRACE(1,"[%s] rxbit_1us=%d value_store=0x%x ld_acl_env=0x%x\n",__func__,rxbit_1us,value_store_flag,ld_acl_env_store);
    return rxbit_1us;
}

extern "C" int32_t bt_syn_get_clkoffset(uint16_t conhdl)
{
    int32_t offset;

    if(conhdl>=0x80)
        offset = bt_drv_reg_op_get_clkoffset(conhdl-0x80);
    else
        offset = 0;

    return offset;
}

int32_t btdrv_slotoff_get(uint16_t conhdl,int32_t clkoff)
{
    int32_t slotoff;

    if(clkoff < 0)
    {
        slotoff = -(int32_t)ROUNDDOWN((-clkoff)/2);
    }
    else
    {
        if(clkoff % 2)
        {
            slotoff = (int32_t)ROUNDUP(clkoff/2) + 1;
        }
        else
        {
            slotoff = (int32_t)ROUNDUP(clkoff/2);
        }
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,slotoff);
    return slotoff;
}

int16_t btdrv_bitoff_get(uint16_t rxbit_1us,int32_t clkoff)
{
    int16_t bitoff;

    bitoff = rxbit_1us - 68 - RF_DELAY;
    BT_DRV_TRACE(1,"[%s] bitoff=%d\n",__func__,bitoff);
    if((bitoff < 0) && (clkoff % 2))
    {
        bitoff += 624;
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,bitoff);
    return bitoff;
}


uint8_t btdrv_clk_adj_M_get(uint16_t Tbit_M,int16_t bitoff)
{
    uint8_t clk_adj_M;

    if(bitoff >= Tbit_M)
    {
        clk_adj_M = 1;
    }
    else
    {
        clk_adj_M = 0;
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,clk_adj_M);
    return clk_adj_M;
}

uint8_t btdrv_clk_adj_S_get(uint8_t clk_adj_M,uint16_t Tbit_M,int16_t bitoff)
{
    uint8_t clk_adj_S;

    if(clk_adj_M > 0)
    {
        int16_t temp = (bitoff - Tbit_M)*2;
        if(temp > 624)
        {
            clk_adj_S = 1;
        }
        else
        {
            clk_adj_S = 0;
        }
    }
    else
    {
        clk_adj_S = 0;
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,clk_adj_S);
    return clk_adj_S;
}

uint32_t btdrv_Tclk_S_get(uint32_t Tclk_M, uint8_t clk_adj_M,
                                uint8_t clk_adj_S, int32_t slotoff)
{
    uint32_t Tclk_S;
    Tclk_S = Tclk_M - slotoff*2 + clk_adj_M + clk_adj_S;
    Tclk_S &= 0x0fffffff;
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tclk_S);
    return Tclk_S;
}


uint16_t btdrv_Tclk_S_h_get(uint8_t clk_adj_M,uint8_t clk_adj_S,
                                    uint16_t Tbit_M,int16_t bitoff)
{
    uint16_t Tclk_S_h;
    if(clk_adj_M == 0)
    {
        Tclk_S_h = (Tbit_M - bitoff)*2;
    }
    else
    {
        if(clk_adj_S == 1)
        {
            Tclk_S_h = (1248-(bitoff-Tbit_M)*2);
        }
        else
        {
            Tclk_S_h = (624-(bitoff-Tbit_M)*2);
        }
    }
    BT_DRV_TRACE(1,"[%s]:%d\n",__func__,Tclk_S_h);
    return Tclk_S_h;
}

void btdrv_sw_trig_tg_finecnt_set(uint16_t tg_bitcnt,uint8_t trig_route)
{
    switch(trig_route)
    {
        case 0:
        {
            //0xc98 bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] 0xd0220c98=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR), tg_bitcnt);
            break;
        }
        case 1:
        {
            //0xd0c bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] 0xd0220d0c=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR), tg_bitcnt);
            break;
        }
        case 2:
        {
            //0xd14 bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] 0xd0220d14=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR), tg_bitcnt);
            break;
        }
        case 3:
        {
            //0xd1c bit[9:0]
            BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) = (BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) & 0xFFFFFC00) | tg_bitcnt;
            BT_DRV_TRACE(1,"[%s] 0xd0220d1c=%x, tg_bitcnt=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR), tg_bitcnt);
            break;
        }
    }

}

uint16_t btdrv_sw_trig_tg_finecnt_get(uint8_t trig_route)
{
    uint16_t finecnt = 0;
    switch(trig_route)
    {
        case 0:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR) & 0x000003FF;
            break;
        }
        case 1:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) & 0x000003FF;
            break;
        }
        case 2:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) & 0x000003FF;
            break;
        }
        case 3:
        {
            finecnt = BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) & 0x000003FF;
            break;
        }
    }
    BT_DRV_TRACE(1,"[%s] finecnt=%d\n",__func__,finecnt);
    return finecnt;
}

void btdrv_sw_trig_tg_clkncnt_set(uint32_t num, uint8_t trig_route)
{
    switch(trig_route)
    {
        case 0:
        {
            //0xc94 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] 0xd0220c94=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR), num);
            break;
        }
        case 1:
        {
            //0xd08 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] 0xd0220d08=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR), num);
            break;
        }
        case 2:
        {
            //0xd10 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] 0xd0220d10=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR), num);
            break;
        }
        case 3:
        {
            //0xd18 bit[27:0]
            BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR) = (BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR) & 0xf0000000) | (num & 0x0fffffff);
            BT_DRV_TRACE(1,"[%s] 0xd0220d18=0x%x, num=%d\n",__func__,BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR), num);
            break;
        }
    }

}

void btdrv_sw_trig_en_set(uint8_t trig_route)
{
    switch(trig_route)
    {
        case 0:
        {
            BTDIGITAL_REG(BT_BES_CNTLX_ADDR) |= 0x1;
            BT_DRV_TRACE(1,"[%s] 0xd0220c7c=0x%x,0xd0220c94=0x%x,0xd0220c98=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_CNTLX_ADDR),BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR));
            break;
        }
        case 1:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] 0xd0220d08=0x%x,0xd0220d0c=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR));
            break;
        }
        case 2:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] 0xd0220d10=0x%x,0xd0220d14=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR));
            break;
        }
        case 3:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) |= (1<<31);
            BT_DRV_TRACE(1,"[%s] 0xd0220d18=0x%x,0xd0220d1c=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR));
            break;
        }
    }
}

void btdrv_sw_trig_disable_set(uint8_t trig_route)
{
    switch(trig_route)
    {
        case 0:
        {
            BTDIGITAL_REG(BT_BES_CNTLX_ADDR) &= ~0x1;
            BT_DRV_TRACE(1,"[%s] 0xd0220c7c=0x%x,0xd0220c94=0x%x,0xd0220c98=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_CNTLX_ADDR),BTDIGITAL_REG(BT_BES_TG_CLKNCNT_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT_ADDR));
            break;
        }
        case 1:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] 0xd0220d08=0x%x,0xd0220d0c=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT1_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT1_ADDR));
            break;
        }
        case 2:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] 0xd0220d10=0x%x,0xd0220d14=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT2_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT2_ADDR));
            break;
        }
        case 3:
        {
            BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR) &= ~(1<<31);
            BT_DRV_TRACE(1,"[%s] 0xd0220d18=0x%x,0xd0220d1c=0x%x\n",__func__,
                         BTDIGITAL_REG(BT_BES_TG_CLKNCNT3_ADDR),BTDIGITAL_REG(BT_BES_TG_FINECNT3_ADDR));
            break;
        }
    }
}

void btdrv_sw_trig_slave_calculate_and_set(uint16_t conhdl, uint32_t Tclk_M, uint16_t Tbit_M_h_ori, uint8_t trig_route)
{
    uint16_t Tbit_M_h;
    uint16_t Tbit_M;
    uint16_t rxbit_1us;
    int16_t bitoff;
    int32_t clkoff;
    int32_t slotoff;
    uint8_t clk_adj_M;
    uint8_t clk_adj_S;
    uint32_t Tclk_S;
    uint32_t Tclk_S_h;

    Tbit_M_h = Tbit_M_ori_flag;
    Tbit_M = btdrv_Tbit_M_get(Tclk_M,Tbit_M_h);
    rxbit_1us = btdrv_rxbit_1us_get(conhdl);
    clkoff = bt_syn_get_clkoffset(conhdl);
    slotoff = btdrv_slotoff_get(conhdl,clkoff);
    bitoff = btdrv_bitoff_get(rxbit_1us,clkoff);
    clk_adj_M = btdrv_clk_adj_M_get(Tbit_M,bitoff);
    clk_adj_S = btdrv_clk_adj_S_get(clk_adj_M,Tbit_M,bitoff);
    Tclk_S = btdrv_Tclk_S_get(Tclk_M,clk_adj_M,clk_adj_S,slotoff);
    Tclk_S_h = btdrv_Tclk_S_h_get(clk_adj_M,clk_adj_S,Tbit_M,bitoff);
    btdrv_sw_trig_tg_clkncnt_set(Tclk_S,trig_route);
    btdrv_sw_trig_tg_finecnt_set(Tclk_S_h,trig_route);
    btdrv_sw_trig_en_set(trig_route);
}

void btdrv_sw_trig_master_set(uint32_t Tclk_M, uint16_t Tbit_M_h_ori, uint8_t trig_route)
{
    uint16_t Tbit_M_h;

    btdrv_sw_trig_tg_clkncnt_set(Tclk_M,trig_route);
    Tbit_M_h = btdrv_Tbit_M_h_get(Tclk_M,Tbit_M_h_ori);
    btdrv_sw_trig_tg_finecnt_set(Tbit_M_h,trig_route);
    btdrv_sw_trig_en_set(trig_route);
}

#endif

void bt_syn_cancel_tg_ticks(uint8_t trig_route)
{
#ifdef __SW_TRIG__
    btdrv_sw_trig_disable_set(trig_route);
#endif
}

static void btdrv_syn_set_tg_ticks(uint32_t num, uint8_t mode, uint16_t conhdl, uint8_t trig_route)
{
    if (mode == BT_TRIG_MASTER_ROLE)
    {
#ifdef __SW_TRIG__
        BT_DRV_TRACE(1,"[%s] __SW_TRIG__ conhdl=0x%x num=%d trig_route=%d\n",__func__,conhdl,num,trig_route);
        btdrv_sw_trig_master_set(num, Tbit_M_ori_flag, trig_route);
#else
        BT_DRV_TRACE(1,"master 0xd0220c84:%x,0xd0220c7c:%x\n",*(volatile uint32_t *)(0xd0220c84),*(volatile uint32_t *)(0xd0220c7c));
#endif
    }
    else
    {
#ifdef __SW_TRIG__
        //uint16_t conhdl = btdrv_sync_sw_trig_get_conhdl();
        BT_DRV_TRACE(1,"[%s] __SW_TRIG__ conhdl=0x%x num=%d trig_route=%d\n",__func__,conhdl,num,trig_route);
        btdrv_sw_trig_slave_calculate_and_set(conhdl, num, Tbit_M_ori_flag, trig_route);
#else
        BTDIGITAL_REG(0xd0220c84) = (BTDIGITAL_REG(0xd0220c84) & 0xf0000000) | (num & 0x0fffffff);
        BTDIGITAL_REG(0xd0220c7c) = (BTDIGITAL_REG(0xd0220c7c) & 0xffffe0ff) | (0x12<<8);//bit[12:8] trip_delay=18
        BTDIGITAL_REG(0xd0220c7c) |= (1<<15);//rxbit sel en
        BTDIGITAL_REG(0xd0220c7c) = (BTDIGITAL_REG(0xd0220c7c) & 0xfffffffe) | (0x1);
        BTDIGITAL_REG(0xd0220c08) |= (1<<7);
        BT_DRV_TRACE(1,"slave 0xd0220c84:0x%x,0xd0220c7c:0x%x,0xd0220c08:0x%x\n",BTDIGITAL_REG(0xd0220c84),BTDIGITAL_REG(0xd0220c7c),BTDIGITAL_REG(0xd0220c08));
#endif
    }
}

uint32_t btdrv_get_syn_trigger_codec_en(void)
{
    return BTDIGITAL_REG(0xd0220c7c);
}

uint32_t btdrv_get_trigger_ticks(void)
{
    return BTDIGITAL_REG(0xd0220c7c);
}

// Can be used by master or slave
// Ref: Master bt clk
uint32_t bt_syn_get_curr_ticks(uint16_t conhdl)
{
    int32_t curr,offset;

    curr = btdrv_syn_get_curr_ticks();
    if(conhdl>=0x80)
        offset = bt_drv_reg_op_get_clkoffset(conhdl-0x80);
    else
        offset = 0;

    BT_DRV_TRACE(4,"[%s] curr(%d) + offset(%d) = %d", __func__, curr, offset,curr + offset);
    BT_DRV_TRACE(1,"conhdl:%x\n",conhdl);

    return (curr + offset) & 0x0fffffff;
}


void btdrv_play_trig_mode_set(uint8_t mode)
{
    ///0xc7c bit[14:13] 00:hw trig, 01:sw trig, 1x:self trig
    BTDIGITAL_REG(0xd0220c7c) = (BTDIGITAL_REG(0xd0220c7c) & 0xFFFF9FFF) | (mode << 13);
    BT_DRV_TRACE(1,"1501 btdrv_play_trig_mode_set:%d\n",mode);
}


void bt_syn_set_tg_ticks(uint32_t val,uint16_t conhdl, uint8_t mode, uint8_t trig_route, bool no_link_trig)
{
    int32_t offset;
    if(conhdl>=0x80)
        offset = bt_drv_reg_op_get_clkoffset(conhdl-0x80);
    else
        offset = 0;

    //if ((mode == BT_TRIG_MASTER_ROLE) && (offset !=0))
    //    BT_DRV_TRACE(0,"ERROR OFFSET !!");

    if(conhdl==0x80)
    {
        BTDIGITAL_REG(0xd0220c7c)=(BTDIGITAL_REG(0xd0220c7c)&0xfff0ffff)|(0x1<<16);
    }
    else if(conhdl==0x81)
    {
        BTDIGITAL_REG(0xd0220c7c)=(BTDIGITAL_REG(0xd0220c7c)&0xfff0ffff)|(0x2<<16);
    }
    else if(conhdl==0x82)
    {
        BTDIGITAL_REG(0xd0220c7c)=(BTDIGITAL_REG(0xd0220c7c)&0xfff0ffff)|(0x3<<16);
    }

#ifdef BT_SYNC_IRQ
    if(mode == BT_TRIG_MASTER_ROLE)
    {
        BTDIGITAL_REG(0xd0220d58) &= ~(1<<28);
    }
#endif

    if ((mode == BT_TRIG_MASTER_ROLE) && (offset !=0))
        BT_DRV_TRACE(0,"ERROR OFFSET !!");

#if !defined(__SW_TRIG__)
    val = val>>1;
    val = val<<1;
    val += 1;
#endif

    bt_syn_cancel_tg_ticks(trig_route);
    BT_DRV_TRACE(5,"bt_syn_set_tg_ticks val:%d offset:%d num:%d mode:%d conhdl:%02x", val, offset, val - offset, mode, conhdl);
    btdrv_syn_set_tg_ticks(val, mode, conhdl, trig_route);
    bt_syn_trig_checker(conhdl);
}
void btdrv_enable_playback_triggler(uint8_t triggle_mode)
{
    if(triggle_mode == ACL_TRIGGLE_MODE)
    {
        BTDIGITAL_REG(0xd0220c7c) &= ~(1<<4|1<<3);
        BTDIGITAL_REG(0xd0220c7c) |= (1<<3);
    }
    else if(triggle_mode == SCO_TRIGGLE_MODE)
    {
        BTDIGITAL_REG(0xd0220c7c) &= ~(1<<4|1<<3);
        BTDIGITAL_REG(0xd0220c7c) |= (1<<4);
    }
    BT_DRV_TRACE(5,"[%s] 0xd0220c7c=%x\n",__func__,*(volatile uint32_t *)(0xd0220c7c));
}

extern "C"  void btdrv_disable_playback_triggler(void)
{
    //clear ACL and SOC  trigger
    BTDIGITAL_REG(0xd0220c7c) &= ~(1<<4|1<<3);
    BT_DRV_TRACE(2,"[%s] 0xd0220c7c=%x\n",__func__,*(volatile uint32_t *)(0xd0220c7c));
}

int32_t bt_syn_get_offset_ticks(uint16_t conhdl)
{
    int32_t offset;
    uint8_t idx = btdrv_conhdl_to_linkid(conhdl);

    if (btdrv_is_link_index_valid(idx))
        offset = bt_drv_reg_op_get_clkoffset(idx);
    else
        offset = 0;
    return offset;
}

void bt_syn_trig_checker(uint16_t conhdl)
{
}


#ifdef __SELF_TRIG__
void btdrv_self_trig_gen_set(uint8_t en)
{
    BTDIGITAL_REG(0xd0220ce0) |= 0x1;
}

void btdrv_trig_playtime_stamp_en(uint8_t en)
{
    BTDIGITAL_REG(0xd0220c7c) |= 0x1;
}
#endif

#ifdef PCM_FAST_MODE
void btdrv_open_pcm_fast_mode_enable(void)
{
    btdrv_reg_op_open_pcm_fast_mode_enable();
}
void btdrv_open_pcm_fast_mode_disable(void)
{
    btdrv_reg_op_open_pcm_fast_mode_disable();
}
#endif

void bt_sync_irq_en_setting(void)
{
    BTDIGITAL_REG(0xd0220d5c) |= (1<<15);//toggle cnt en
    BTDIGITAL_REG(0xd0220d28) |= (1<<29);//btc irq en
    //BTDIGITAL_REG(0xd0220d28) |= (1<<30);//bth irq en
    BTDIGITAL_REG(0xd0220c4c) |= (1<<31);//irq msk
    BTDIGITAL_REG(0xd0220d70) |= (1<<15);//sync mode set 1: flip mode
    BTDIGITAL_REG_SET_FIELD(0xd0220d5c,0xffff,16,0x270);
}


//[31:24]
#define FA_TXPWR_UP (0x29)
//[23:16]
#define FA_RXPWR_UP (0x33)
//[14:8]
#define TX_PWR_DOWN (0x07)
//[7:0]
#define TX_PWR_UP       (0x3c)

//0xD0350230
#define NEW_CORR_SYNC_OUTPUT_POS   15

//0xD0350230
#define NEW_CORR_SEL_POS   1

//0xD0220C04
#define TX_GIAN_DR_POS  21
#define RX_GIAN_DR_POS   22
#define FIX_RX_GIAN_IDX  1

//D0220C10
//[26:24]
#define FA_TX_GAIN_IDX 7
//[23:21]
#define FA_RX_GAIN_IDX  0

//D0330038
#define BT_SYS_48M_SEL_POS 7
#define BT_SYS_48M_ENABLE_2M_POS 19

void fpga_1501_digital_init(void)
{
    BT_DRV_TRACE(0,"FPGA: 1501 digital init");

    #ifdef __SW_TRIG__
    btdrv_play_trig_mode_set(1);
    #endif
    #ifdef __SELF_TRIG__
    btdrv_play_trig_mode_set(2);
    #endif
    //ecc enable
    btdrv_ecc_basic_config();
}

void fpga_init(void)
{
    fpga_1501_digital_init();

#ifdef BT_SYNC_IRQ
    bt_sync_irq_en_setting();
#endif
}
