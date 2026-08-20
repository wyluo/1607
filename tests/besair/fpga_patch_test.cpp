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
#include "hal_trace.h"
#include "string.h"
#include "bt_patch_1501.h"
#include "bt_drv.h"
#include "hal_intersys.h"
#include "bt_drv_interface.h"

extern void btdrv_write_memory(uint8_t wr_type,uint32_t address,const uint8_t *value,uint8_t length);
extern void btdrv_hci_send_patch_init_cmd(void);

///enable m4 patch func
#define BTDRV_PATCH_EN_REG                  0xe0002000

//set m4 patch remap adress
#define BTDRV_PATCH_REMAP_REG               0xe0002004

//instruction patch compare src address
#define BTDRV_PATCH_INS_COMP_ADDR_START     0xe0002008

#define BTDRV_PATCH_INS_REMAP_ADDR_START    0xc0000100

//address map
#define BTDRV_PATCH_ROM_ADDRESS_OFFSET      (0xa0000000 - 0x0)                 //0x00000000 --> 0xa0000000
#define BTDRV_PATCH_RAM_ADDRESS_OFFSET      (0xc0000000 - 0xa0200000)           //0xc0000000 --> 0xa0200000

//instruction requirement
#define BTDRV_PATCH_ARM_ADDR(a)          (a & 0xFFFFFFFE)
#define BTDRV_PATCH_THUMB_INS(a)        ((a & 0xFFFFFFFE) | 0x1)


/*
 * clone of controller patch.h
 */
#define PATCH_NUM  (56)

typedef struct
{
    uint32_t  text_start;
    uint32_t  bss_start;
    uint32_t  bss_end;
} patch_info_t;


typedef struct
{
    uint32_t  active;
    uint32_t  source_addr;
    uint32_t  patch_addr;
} patch_entry_t;

/*
 * Generate B instrcution:jump from ROM origin func to RAM patch func
 */
uint32_t func_b_jump_ins(uint32_t old_func, uint32_t new_func)
{
    union
    {
        uint32_t d32;
        uint16_t d16[2];
    } ins;
    uint32_t immd;
    uint8_t j1, j2, s;

    ins.d32 = 0x9000F000;
    immd = (new_func & ~1) - ((old_func + 4) & ~1);
    s = immd >> 31;
    j1 = s ^ !((immd >> 23) & 1);
    j2 = s ^ !((immd >> 22) & 1);
    ins.d16[0] |= (s << 10) | ((immd >> 12) & 0x3FF);
    ins.d16[1] |= (j1 << 13) | (j2 << 11) | ((immd >> 1) & 0x7FF);

    return ins.d32;

}

/*
 * Enable patch
 */
void btdrv_function_patch_en(uint8_t en)
{
    uint32_t value[2];

    //set patch enable
    value[0] = 0x2f02 | en;
    //set patch remap address  to 0xc0000100
    value[1] = 0x20000100;
    btdrv_write_memory(32,BTDRV_PATCH_EN_REG,(uint8_t *)&value,8);
    btdrv_delay(200);
}

/*
 * patch entry set
 */
void btdrv_function_patch_init(void)
{
    patch_info_t *patch_info_ptr = (patch_info_t *)bt_patch_data;
    patch_entry_t *patch_table = (patch_entry_t *)((uint32_t *)bt_patch_data + (sizeof(patch_info_t) / sizeof(uint32_t)));
    patch_entry_t *patch_entry_ptr;
    uint32_t *patch_data_ptr = (uint32_t *)bt_patch_data + (sizeof(patch_info_t) / sizeof(uint32_t)) + (sizeof(patch_entry_t) / sizeof(uint32_t)) * PATCH_NUM;
    uint32_t patch_data_size = sizeof(bt_patch_data) - sizeof(patch_info_t) - sizeof(patch_entry_t) * PATCH_NUM;
    uint32_t i = 0;
    uint32_t rom_addr;
    uint32_t jmp_ins;

    TRACE(1,"\n [%s enter]",__func__);

    //copy patch data to patch ram
    TRACE(2,"patch ram start addr=0x%x,size=0x%x",patch_info_ptr->text_start,patch_data_size);
    btdrv_memory_copy((uint32_t *)patch_info_ptr->text_start,(uint32_t *)patch_data_ptr,patch_data_size);

    //zero bss of patch ram
    for (i = 0; patch_info_ptr->bss_start + i <  patch_info_ptr->bss_end; i+= 4)
    {
        *(uint32_t *)(patch_info_ptr->bss_start + i) = 0;
    }

    //set patch entry
    for (i = 0; i < PATCH_NUM; i++)
    {
        patch_entry_ptr = (patch_table + i);

        if (patch_entry_ptr->active == 1)
        {
            rom_addr = BTDRV_PATCH_THUMB_INS(patch_entry_ptr->source_addr) - BTDRV_PATCH_ROM_ADDRESS_OFFSET;
            btdrv_write_memory(32,(BTDRV_PATCH_INS_COMP_ADDR_START + i*4),(uint8_t *)&rom_addr,4);
            jmp_ins = func_b_jump_ins(BTDRV_PATCH_ARM_ADDR(patch_entry_ptr->source_addr),BTDRV_PATCH_ARM_ADDR(patch_entry_ptr->patch_addr) - BTDRV_PATCH_RAM_ADDRESS_OFFSET);
            btdrv_write_memory(32,(BTDRV_PATCH_INS_REMAP_ADDR_START + i*4),(uint8_t *)&jmp_ins,4);

            TRACE(3,"patch idx=%x actived,rom origin addr(t)=0x%x,rom mapping addr(r)=0x%x, \n",i,rom_addr,BTDRV_PATCH_ARM_ADDR(patch_entry_ptr->source_addr));
            TRACE(3,"patch origin addr(r)=%x,patch mapping addr(r)=0x%x,jmp ins=0x%x \n",BTDRV_PATCH_ARM_ADDR(patch_entry_ptr->patch_addr),BTDRV_PATCH_ARM_ADDR(patch_entry_ptr->patch_addr) - BTDRV_PATCH_RAM_ADDRESS_OFFSET,jmp_ins);
        }
    }

    //enable patch hw
    btdrv_function_patch_en(1);

    btdrv_hci_send_patch_init_cmd();

    TRACE(1,"\n [%s exit]",__func__);
}






