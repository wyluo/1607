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
#include "cmsis.h"
#include "bt_drv_reg_op.h"
#include "bt_drv_internal.h"
#include "bt_drv_interface.h"
#include "bt_drv.h"
#include "hal_sysfreq.h"
#include "hal_chipid.h"
#include "hal_trace.h"
#include "hal_iomux.h"
#include <string.h>
#include "CrashCatcher.h"
#include "bt_drv_fpga_internal.h"

uint8_t  sleep_param[] =
{
#ifdef __TWS__
   0,
#else
   1,    // sleep_en;
#endif
   1,    // exwakeup_en;
   0xc8,0,    //  lpo_calib_interval;   lpo calibration interval
   0xa,0,0,0,    // lpo_calib_time;  lpo count lpc times
};

uint8_t bt_drv_reg_op_force_get_lc_state(uint16_t conhdl)
{
    return 0;
}

int bt_drv_reg_op_currentfreeaclbuf_get(void)
{
    return 0;
}

uint8_t bt_drv_reg_op_get_controller_tx_free_buffer(void)
{
    return 0;
}

uint8_t bt_drv_reg_op_get_controller_ble_tx_free_buffer(void)
{
    return 0;
}

void bt_drv_reg_op_lsto_hack(uint16_t hciHandle, uint16_t lsto)
{
}

uint8_t bt_drv_reg_opmsbc_find_tx_sync(uint8_t *buff)
{
    return 0;
}

void bt_drv_reg_op_bt_info_checker(void)
{
}

void bt_drv_reg_op_ibrt_env_reset(void)
{
}

struct ke_timer
{
    /// next ke timer
    struct ke_timer *next;
    /// message identifier
    uint16_t     id;
    /// task identifier
    uint16_t    task;
    /// time value
    uint32_t    time;
};

struct co_list_hdr
{
    /// Pointer to next co_list_hdr
    struct co_list_hdr *next;
};

/// structure of a list
struct co_list_con
{
    /// pointer to first element of the list
    struct co_list_hdr *first;
    /// pointer to the last element
    struct co_list_hdr *last;

    /// number of element in the list
    uint32_t cnt;
    /// max number of element in the list
    uint32_t maxcnt;
    /// min number of element in the list
    uint32_t mincnt;
};

struct mblock_free
{
    /// Next free block pointer
    struct mblock_free* next;
    /// Previous free block pointer
    struct mblock_free* previous;
    /// Size of the current free block (including delimiter)
    uint16_t free_size;
    /// Used to check if memory block has been corrupted or not
    uint16_t corrupt_check;
};
bool bt_drv_reg_op_get_dbg_state(void)
{
    return 0;
}

void bt_drv_reg_op_controller_state_checker(void)
{
}

void bt_drv_reg_op_crash_dump(void)
{
}


#define __REBOOT_PAIRING_MODE_ADJUST_GAIN__

void bt_drv_reg_op_set_swagc_mode(uint8_t mode)
{
}

void bt_drv_reg_op_force_retrans(bool enable)
{
    return;

    BT_DRV_REG_OP_ENTER();

    if (enable)
    {
        BTDIGITAL_REG_SET_FIELD(0xd0220468,3,23,3);
    }
    else
    {
        BTDIGITAL_REG_SET_FIELD(0xd0220468,3,23,0);
    }
    BT_DRV_REG_OP_EXIT();
}

struct rx_monitor
{
    int8_t rssi;
    uint8_t rxgain;
};

bool bt_drv_reg_op_read_rssi_in_dbm(uint16_t connHandle,rx_agc_t* rx_val)
{
    return false;
}

void bt_drv_reg_op_save_fast_ack_sync_bit(void)
{
    /*
     *  save ibrt master's fast ack sync bit
     * 1. snoop connected(ibrt master)
     * 2. or tws switch complete(new ibrt master)
     */

}

void bt_drv_reg_op_ibrt_retx_att_nb_set(uint8_t retx_nb)
{
}

void bt_drv_reg_op_acl_tx_type_set(uint16_t hciHandle, uint8_t slot_sel)
{
}

void bt_drv_reg_op_acl_tx_type_trace(uint16_t hciHandle)
{
}

uint16_t bt_drv_reg_op_bitoff_getf(int elt_idx)
{
#if 0
    uint16_t localVal = BTDIGITAL_BT_EM(EM_BT_BITOFF_ADDR + elt_idx * BT_EM_SIZE);
    ASSERT_ERR((localVal & ~((uint16_t)0x000003FF)) == 0);
    return (localVal >> 0);
#elif defined(__FPGA_BT_1500__)
        uint32_t evt_ptr = 0;
        uint32_t acl_par_ptr = 0;
        uint16_t bitoff_val = 0;

        evt_ptr = *(uint32_t *)(0xc0000170+elt_idx*4);//ld_acl_env
        if(evt_ptr)
        {
            acl_par_ptr = evt_ptr;
            bitoff_val = *(uint16_t *)(acl_par_ptr+182);//acl_par->bitoff
            BT_DRV_TRACE(1,"[%s] acl_par: acl_par_ptr=0x%x, bitoff_val=%d",__func__,acl_par_ptr,bitoff_val);
        }
        return bitoff_val;
#else
    return 0;
#endif
}

void em_bt_bitoff_setf(int elt_idx, uint16_t bitoff)
{
#if 0

    ASSERT_ERR((((uint16_t)bitoff << 0) & ~((uint16_t)0x000003FF)) == 0);
    BTDIGITAL_EM_BT_WR(EM_BT_BITOFF_ADDR + elt_idx * BT_EM_SIZE, (uint16_t)bitoff << 0);
#endif
}

void em_bt_clkoff0_setf(int elt_idx, uint16_t clkoff0)
{
#if 0
    ASSERT_ERR((((uint16_t)clkoff0 << 0) & ~((uint16_t)0x0000FFFF)) == 0);
    BTDIGITAL_EM_BT_WR(EM_BT_CLKOFF0_ADDR + elt_idx * BT_EM_SIZE, (uint16_t)clkoff0 << 0);
#endif
}

uint16_t em_bt_clkoff0_getf(int elt_idx)
{
    //return 0;
#if 1
    uint16_t localVal = BTDIGITAL_BT_EM(EM_BT_CLKOFF0_ADDR + elt_idx * BT_EM_SIZE);
    ASSERT_ERR((localVal & ~((uint16_t)0x0000FFFF)) == 0);
    return (localVal >> 0);
#endif
}
void em_bt_clkoff1_setf(int elt_idx, uint16_t clkoff1)
{
#if 0

    ASSERT_ERR((((uint16_t)clkoff1 << 0) & ~((uint16_t)0x000007FF)) == 0);
    BTDIGITAL_EM_BT_WR(EM_BT_CLKOFF1_ADDR + elt_idx * BT_EM_SIZE, (uint16_t)clkoff1 << 0);
#endif
}

uint16_t em_bt_clkoff1_getf(int elt_idx)
{
    //return 0;
#if 1

    uint16_t localVal = BTDIGITAL_BT_EM(EM_BT_CLKOFF1_ADDR + elt_idx * BT_EM_SIZE);
#ifdef __FPGA_BT_1500__
    ASSERT_ERR((localVal & ~((uint16_t)0x00000FFF)) == 0);
#else
    ASSERT_ERR((localVal & ~((uint16_t)0x000007FF)) == 0);
#endif
    return (localVal >> 0);
#endif

}

void em_bt_wincntl_pack(int elt_idx, uint8_t rxwide, uint16_t rxwinsz)
{
#if 0
    ASSERT_ERR((((uint16_t)rxwide << 15) & ~((uint16_t)0x00008000)) == 0);
    ASSERT_ERR((((uint16_t)rxwinsz << 0) & ~((uint16_t)0x00000FFF)) == 0);
    BTDIGITAL_EM_BT_WR(EM_BT_WINCNTL_ADDR + elt_idx * BT_EM_SIZE,  ((uint16_t)rxwide << 15) | ((uint16_t)rxwinsz << 0));
#endif
}

void bt_drv_reg_op_cs_monitor(void)
{
}

uint8_t  bt_drv_reg_op_get_role(uint8_t linkid)
{
    return 0xff;
}
extern "C" void bt_drv_reg_op_data_tx_flow(uint8_t linkid, uint8_t on_off)
{
}
void bt_drv_reg_op_set_tpoll(uint8_t linkid,uint16_t poll_interval)
{
}

void bt_drv_reg_op_set_music_link(uint8_t link_id)
{
}

uint32_t bt_drv_reg_op_get_reconnecting_flag()
{
    return 0;
}

void bt_drv_reg_op_set_reconnecting_flag()
{
}

void bt_drv_reg_op_clear_reconnecting_flag()
{
}
void bt_drv_reg_op_music_link_config(uint16_t active_link,uint8_t active_role,uint16_t inactive_link,uint8_t inactive_role)
{
}

void bt_drv_reg_op_pcm_set(uint8_t en)
{
    return;
}

uint8_t bt_drv_reg_op_pcm_get()
{
    return 0;
}

bool bt_drv_reg_op_check_bt_controller_state(void)
{
    return 1;
}

void bt_drv_reg_op_piconet_clk_offset_get(uint16_t connHandle, int32_t *clock_offset, uint16_t *bit_offset)
{
    uint8_t index = 0;
    uint32_t clock_offset_raw = 0;

    BT_DRV_REG_OP_ENTER();
    if(hal_get_chip_metal_id()>=HAL_CHIP_METAL_ID_0)
    {
        if (connHandle)
        {
            index = btdrv_conhdl_to_linkid(connHandle);
            *bit_offset = bt_drv_reg_op_bitoff_getf(index);
            clock_offset_raw = (em_bt_clkoff1_getf(index) << 16) | em_bt_clkoff0_getf(index);
            *clock_offset = clock_offset_raw;
            #ifdef __FPGA_BT_1500__
            *clock_offset = (*clock_offset << 4) >> 4;
            #else
            *clock_offset = (*clock_offset << 5) >> 5;
            #endif
        }
        else
        {
            *bit_offset = 0;
            *clock_offset = 0;
        }
    }
    BT_DRV_REG_OP_EXIT();

}

void bt_drv_reg_op_sw_seq_filter(uint16_t existConnHandle)
{
}

void bt_drv_reg_op_sco_txfifo_reset(uint16_t codec_id)
{
}

void bt_drv_reg_op_dma_tc_clkcnt_get(uint32_t *btclk, uint16_t *btcnt)
{
#ifdef __FPGA_BT_1500__
    BT_DRV_REG_OP_ENTER();
    *btclk = *((volatile uint32_t*)0xd0220e00);
    *btcnt = (*((volatile uint32_t*)0xd0220e08) & 0x3ff);
    BT_DRV_REG_OP_EXIT();
#else
    BT_DRV_REG_OP_ENTER();
    *btclk = *((volatile uint32_t*)0xd02201fc);
    *btcnt = *((volatile uint32_t*)0xd02201f8);
    BT_DRV_REG_OP_EXIT();
#endif
}

#if defined(IBRT)
void em_bt_bt_ext1_tx_silence_setf(int elt_idx, uint8_t txsilence)
{
#if 0
    ASSERT_ERR((((uint16_t)txsilence << 15) & ~((uint16_t)0x00008000)) == 0);
    BTDIGITAL_EM_BT_WR(EM_BT_BT_EXT1_ADDR + elt_idx * BT_EM_SIZE,
                       (BTDIGITAL_BT_EM(EM_BT_BT_EXT1_ADDR + elt_idx * BT_EM_SIZE) & ~((uint16_t)0x00008000)) | ((uint16_t)txsilence << 15));
#endif
}

void bt_drv_reg_op_acl_tx_silence(uint16_t connHandle, uint8_t on)
{
    return;
    uint8_t idx = btdrv_conhdl_to_linkid(connHandle);
    BT_DRV_TRACE(2,"BT_REG_OP:BT ACL tx silence idx=%d,on=%d\n",idx,on);

    if (btdrv_is_link_index_valid(idx))
    {
        if(TX_SILENCE_ON == on)
        {
            em_bt_bt_ext1_tx_silence_setf(idx, TX_SILENCE_ON);
        }
        else if(TX_SILENCE_OFF == on)
        {
            em_bt_bt_ext1_tx_silence_setf(idx, TX_SILENCE_OFF);
        }
    }
}


/*****************************************************************************
 Prototype    : btdrv_set_tws_acl_poll_interval
 Description  : in ibrt mode, set tws acl poll interval
 Input        : uint16_t poll_interval
 Output       : None
 Return Value :
 Calls        :
 Called By    :

 History        :
 Date         : 2019/4/19
 Author       : bestechnic
 Modification : Created function

*****************************************************************************/
void btdrv_reg_op_set_private_tws_poll_interval(uint16_t poll_interval, uint16_t poll_interval_in_sco)
{
}

void btdrv_reg_op_set_tws_link_duration(uint8_t slot_num)
{
}

void btdrv_reg_op_enable_private_tws_schedule(bool enable)
{
    return;
}

void bt_drv_reg_op_decrease_tx_pwr_when_reconnect(bool enable)
{
}

int8_t  bt_drv_reg_op_rssi_correction(int8_t rssi)
{
    return 0;
}

void bt_drv_reg_op_lm_nb_sync_hacker(uint8_t sco_status)
{
}

#define BT_FASTACK_ADDR   0xD0220468
#define BT_SCO_TRIGGER_BYPASS_ADDR   0xD022046C
void bt_drv_reg_op_fastack_status_checker(uint16_t conhdl)
{
}

void bt_drv_reg_op_clear_ibrt_snoop_status(void)
{
}
#endif

void bt_drv_reg_op_write_private_public_key(uint8_t* private_key,uint8_t* public_key)
{

}

void bt_drv_reg_op_for_test_mode_disable(void)
{
}

uint16_t bt_drv_reg_op_get_ibrt_sco_hdl(uint16_t acl_hdl)
{
    // FIXME
    return acl_hdl|0x100;
}

void bt_drv_reg_op_get_ibrt_address(uint8_t *addr)
{
}


void bt_drv_reg_op_set_tws_link_id(uint8_t link_id)
{
}

void bt_drv_reg_op_hack_max_slot(uint8_t link_id,uint8_t slot)
{
}

void bt_drv_reg_op_fa_set(uint8_t en)
{
#if 0
    if(hal_get_chip_metal_id()>=HAL_CHIP_METAL_ID_2)
    {
        if(en)
        {
            *(uint32_t *)0xd0220468 |=0x00400000;
            BT_DRV_TRACE(1,"%s", __func__);
        }
        else
        {
            *(uint32_t *)0xd0220468 &= ~0x00400000;
        }
    }
#endif
}

//////return true means controller had received a data packet
bool bt_drv_reg_op_check_seq_pending_status(void)
{
    return 0;
}


///if the flag is not clear when disconnect happened  call this function
void bt_drv_reg_op_clear_seq_pending_status(void)
{
}

void bt_drv_reg_op_set_link_policy(uint8_t linkid, uint8_t policy)
{
}

uint8_t bt_drv_reg_op_lmp_sco_hdl_get(uint16_t sco_handle)
{
    return 0;
}

bool bt_drv_reg_op_lmp_sco_hdl_set(uint16_t sco_handle, uint8_t lmp_hdl)
{
    return false;
}

//pealse use btdrv_is_link_index_valid() check link index whether valid
uint8_t btdrv_conhdl_to_linkid(uint16_t connect_hdl)
{
    //invalid hci handle,such as link disconnected
    if(connect_hdl < HCI_HANDLE_MIN || connect_hdl > HCI_HANDLE_MAX)
    {
        TRACE(0, "ERROR Connect Handle=0x%x",connect_hdl);
        return HCI_LINK_INDEX_INVALID;
    }
	else
	{
    	return (connect_hdl - HCI_HANDLE_MIN);
	}
}

void bt_drv_reg_op_force_sco_retrans(bool enable)
{
}

uint8_t bt_drv_reg_op_get_sync_id_op(uint8_t op, uint8_t sync_id)
{
    return  0xff;
}

void bt_drv_reg_op_force_set_sniff_att(uint16_t conhdle)
{
}

void bt_drv_reg_op_afh_follow_en(bool enable, uint8_t be_followed_link_id, uint8_t follow_link_id)
{
}

void bt_drv_reg_op_force_set_lc_state(uint16_t conhdl, uint8_t state)
{
}

void bt_drv_reg_op_set_ibrt_auto_accept_sco(bool en)
{
    BT_DRV_TRACE(1,"%s REG_OP: not support", __func__);
}

void bt_drv_reg_op_set_ibrt_second_sco_decision(uint8_t value)
{
}

uint8_t bt_drv_reg_op_get_esco_nego_airmode(uint8_t sco_link_id)
{
    BT_DRV_TRACE(1,"%s REG_OP: not support", __func__);
    return 0xff;
}

void bt_drv_reg_op_update_dbg_state(void)
{
}
uint32_t bt_drv_reg_op_get_host_ref_clk(void)
{
    return 0;
}
uint8_t bt_drv_reg_op_bt_sync_swagc_en_get(void)
{
    return 0;
}
void bt_drv_reg_op_hci_vender_ibrt_ll_monitor(uint8_t* ptr, uint16_t* p_sum_err,uint16_t* p_rx_total)
{
    const char *monitor_str[35] =
    {
        "TX DM1",
        "TX DH1",
        "TX DM3",
        "TX DH3",
        "TX DM5",
        "TX DH5",
        "TX 2DH1",
        "TX 3DH1",
        "TX 2DH3",
        "TX 3DH3",
        "TX 2DH5",
        "TX 3DH5",

        "RX DM1",
        "RX DH1",
        "RX DM3",
        "RX DH3",
        "RX DM5",
        "RX DH5",
        "RX 2DH1",
        "RX 3DH1",
        "RX 2DH3",
        "RX 3DH3",
        "RX 2DH5",
        "RX 3DH5",
        "hec error",
        "crc error",
        "fec error",
        "gard error",
        "ecc count",

        "radio_count",
        "sleep_duration_count",
        "radio_tx_succss_count",
        "radio_tx_count",
        "softbit_success_count",
        "softbit_count",
    };

    uint8_t *p = ( uint8_t * )ptr;
    uint32_t sum_err = 0;
    uint32_t rx_data_sum = 0;
    uint32_t val;

    BT_DRV_TRACE(0,"ibrt_ui_log:ll_monitor");

    for (uint8_t i = 0; i < 35; i++)
    {
        val = co_read32p(p);
        if (val)
        {
            if(i>= 12 && i<=23)
            {
                rx_data_sum += val;
            }

            if((i > 23) && (i < 29))
            {
                sum_err += val;
            }
            BT_DRV_TRACE(2,"%s %d", monitor_str[i], val);
        }
        p+=4;
    }
    *p_sum_err = sum_err;
    *p_rx_total = rx_data_sum;
}

#if defined(PCM_FAST_MODE) && defined(PCM_PRIVATE_DATA_FLAG)
void bt_drv_reg_op_set_pcm_flag()
{
   BTDIGITAL_REG_SET_FIELD(0xd022046c, 1, 3, 1);
}
#endif

void bt_drv_reg_op_key_gen_after_reset(bool enable)
{
}

uint32_t bt_drv_lp_clk_get()
{
    return 0xFFFFFFFF;
}

int bt_drv_reg_op_acl_chnmap(uint16_t hciHandle, uint8_t *chnmap, uint8_t chnmap_len)
{
    return -1;
}

