/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <nuttx/config.h>
#include "cmsis_os.h"
#include "cmsis.h"
#include "plat_addr_map.h"
#include "hal_cmu.h"
#include "hal_aud.h"
//#include "cp_accel.h"
#include "cmsis.h"
#include "cmsis_os.h"
#include "hal_cmu.h"
#include "hal_location.h"
#include "hal_mcu2cp.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "mpu.h"
#include "stdarg.h"
#include "system_cp.h"
#include "hal_cache.h"
#include "hal_memsc.h"
#include "debug.h"
#include CHIP_SPECIFIC_HDR(reg_cmu)

typedef unsigned int (*NUTTX_SMP_IRQ_EVT_HDLR)(uint8_t cpuid, uint32_t event);

static NUTTX_SMP_IRQ_EVT_HDLR SRAM_BSS_LOC irq_evt_hdlr;
uint32_t g_recv_cpu_cmd_index[2]={0};
uint32_t g_send_cpu_cmd_index[2]={0};
uint32_t g_recv_int_cmd_index[2]={0};
uint32_t g_send_int_cmd_index[2]={0};

static SRAM_TEXT_LOC unsigned int irq_msg_arrived(const unsigned char *data, unsigned int len)
{
    g_recv_cpu_cmd_index[get_cpu_id()] = (uint32_t)data;
    if (irq_evt_hdlr) {
        irq_evt_hdlr(get_cpu_id(), (uint32_t)data);
    }

    return len;
}

uint8_t nuttx_smp_cpuid()
{
    return get_cpu_id();
}
void up_irqinitialize_cp(void);
extern uint32_t* NVIC_GetVectorTab(void);
void SystemInit_cp(void);
void nuttx_smp_boot_init(int8_t cpuid)
{

#ifdef CHIP_A7_DSP
    return;
#else
    if (cpuid == 1)
    {
        #if 1
        //NVIC_InitVectors_cp();
        SCB->VTOR = NVIC_GetVectorTab();
        // Enable icache
        hal_cachecp_enable(HAL_CACHE_ID_I_CACHE);
#if defined(PSRAM_ENABLE)
        hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);
        hal_cachecp_disable(HAL_CACHE_ID_D_CACHE);
        // Enable write back
        hal_cachecp_writeback_disable(HAL_CACHE_ID_D_CACHE);
#else
        // Enable dcache        
        hal_cachecp_enable(HAL_CACHE_ID_D_CACHE);
        // Enable write back
        hal_cachecp_writeback_enable(HAL_CACHE_ID_D_CACHE);
#endif
        SystemInit_cp();
        //ARM_MPU_Disable();
        //memcpy(NVIC_GetCpVectorTab()+1,NVIC_GetVectorTab()+1,(NVIC_NUM_VECTORS-1)*4);
        #else
        system_cp_init(false);
        ARM_MPU_Disable();
        memcpy(NVIC_GetCpVectorTab(),NVIC_GetVectorTab(),(NVIC_NUM_VECTORS)*4);
        #endif
        hal_mcu2cp_open_cp(HAL_MCU2CP_ID_0, irq_msg_arrived, NULL, true);
        //hal_mcu2cp_open_cp(HAL_MCU2CP_ID_1, NULL, NULL, false);
        hal_mcu2cp_start_recv_cp(HAL_MCU2CP_ID_0);
    }
    else
        ASSERT(0,"nuttx_smp_boot_init cpuid=%d",cpuid);
#endif
}

void nuttx_smp_enable(uint32_t sp, uint32_t cp_main, uint32_t irq_hdlr)
{
    irq_evt_hdlr = (NUTTX_SMP_IRQ_EVT_HDLR)irq_hdlr;
#if defined(PSRAM_ENABLE)
    hal_cache_invalidate_all(HAL_CACHE_ID_D_CACHE);
    hal_cache_disable(HAL_CACHE_ID_D_CACHE);
    // Enable write buffer
    hal_cache_writeback_disable(HAL_CACHE_ID_D_CACHE);
#endif
    hal_cmu_cp_enable(sp,cp_main);
    hal_mcu2cp_open_mcu(HAL_MCU2CP_ID_0, irq_msg_arrived, NULL, true);
    //hal_mcu2cp_open_mcu(HAL_MCU2CP_ID_1, NULL, NULL, false);
    hal_mcu2cp_start_recv_mcu(HAL_MCU2CP_ID_0);
}

int SRAM_TEXT_LOC nuttx_smp_event_mcu2cp(uint32_t event)
{
    uint8_t my_id = get_cpu_id();
    g_send_cpu_cmd_index[my_id]++;
    int ret = hal_mcu2cp_send_mcu(HAL_MCU2CP_ID_0, (unsigned char *)g_send_cpu_cmd_index[my_id], 0);
}

int SRAM_TEXT_LOC nuttx_smp_event_cp2mcu(uint32_t event)
{
    uint8_t my_id = get_cpu_id();
    g_send_cpu_cmd_index[my_id]++;
    int ret = hal_mcu2cp_send_cp(HAL_MCU2CP_ID_0, (unsigned char *)g_send_cpu_cmd_index[my_id], 0);
}

void nuttx_smp_irq_ack()
{
    uint8_t my_id = get_cpu_id();
    if (my_id == 0)
        hal_mcu2cp_irq_ack_cp(HAL_MCU2CP_ID_0);
    else
        hal_mcu2cp_irq_ack_mcu(HAL_MCU2CP_ID_0);
}

bool nuttx_smp_is_event_pending()
{
    uint8_t my_id = get_cpu_id();
    uint8_t peer_id = (my_id+1) > 1? 0:1; 
    if (g_send_cpu_cmd_index[my_id] == g_recv_cpu_cmd_index[peer_id])
        return false;
    else
    {
        serr("cpu=%d,send %d, recv %d\n", my_id,g_send_cpu_cmd_index[my_id],g_recv_cpu_cmd_index[peer_id]);
        return true;
    }
}

#define HAL_MEMSC_ID_SPINLOCK  HAL_MEMSC_ID_1

#define HAL_MEMSC_ID_COMMLOCK  HAL_MEMSC_ID_2

/*return:
true: lock sucess
false: lock fail
*/
bool nuttx_smp_lock()
{
    return hal_memsc_lock(HAL_MEMSC_ID_SPINLOCK);
}

void nuttx_smp_unlock()
{
    hal_memsc_unlock(HAL_MEMSC_ID_SPINLOCK);
}

BOOT_BSS_LOC bool smp_started;
extern bool carsh_occurs[2];

BOOT_TEXT_SRAM_LOC uint32_t int_lock_smp_com()
{
    uint32_t count = 0;
    uint32_t flags;
#ifdef CONFIG_IRQCOUNT
    if (get_cpu_id() == 0)
        flags = (uint32_t)enter_critical_section();
    else
        flags = (uint32_t)up_irq_save();
#else
    flags = (uint32_t)enter_critical_section();
#endif
#if defined(CONFIG_SMP)
    while (hal_memsc_lock(HAL_MEMSC_ID_COMMLOCK) == 0)
    {
    /*
        if (count++ > 10000)
        {
            hal_trace_flush_buffer();
            count = 0;
        }
    */
    };
#endif
    return flags;
}

BOOT_TEXT_SRAM_LOC void int_unlock_smp_com(uint32_t flags)
{
#if defined(CONFIG_SMP)
    hal_memsc_unlock(HAL_MEMSC_ID_COMMLOCK);
#endif
#ifdef CONFIG_IRQCOUNT
    if (get_cpu_id() == 0)
        leave_critical_section((irqstate_t)flags);
    else
        up_irq_restore((irqstate_t)flags);
#else
    leave_critical_section((irqstate_t)flags);
#endif

}

BOOT_TEXT_SRAM_LOC uint32_t int_lock(void)
{
#if defined(CONFIG_SMP)
    if (smp_started && !carsh_occurs[get_cpu_id()])
    {
        return (uint32_t)enter_critical_section();
    }
    else
#endif
        return enter_critical_section();
}

BOOT_TEXT_SRAM_LOC void int_unlock(uint32_t pri)
{
#if defined(CONFIG_SMP)
    if (smp_started && !carsh_occurs[get_cpu_id()])
    {
        leave_critical_section((irqstate_t)pri);
    }
    else
#endif
        leave_critical_section((irqstate_t)pri);
}
#if defined(CONFIG_SMP)
#include <nuttx/spinlock.h>
#include <pthread.h>

BOOT_BSS_LOC volatile bool protection_finish = false;
volatile spinlock_t g_cpu_protection[2];

static void *bes_stub_thread(pthread_addr_t pvarg)
{
    irqstate_t flags = up_irq_save();
    uint8_t cpu = (uint8_t)pvarg;
    spin_unlock(&g_cpu_protection[cpu]);
    while(1)
    {
        if (protection_finish)
            break;
    }
    up_irq_restore(flags);
}

void nuttx_smp_start_protection()
{
    struct sched_param sparam;
    pthread_attr_t tattr;
    pthread_t thread;
    uint8_t peer_cpu = 1- get_cpu_id();
    cpu_set_t cpu_set = 1 << peer_cpu;
    sched_lock();
    serr("peer_cpu= %d\n", peer_cpu);
    protection_finish = false;
    pthread_attr_init(&tattr);
    sparam.sched_priority = sched_get_priority_max(SCHED_FIFO)-1;
    pthread_attr_setschedparam(&tattr, &sparam);
    pthread_attr_setstacksize(&tattr, 2048);
    tattr.affinity = cpu_set;
    spin_lock(&g_cpu_protection[peer_cpu]);
    int ret = pthread_create(&thread, &tattr, bes_stub_thread,(pthread_addr_t)peer_cpu);
    if (ret != OK)
    {
        serr("ERROR: pthread_create failed: %d\n", ret);
        spin_unlock(&g_cpu_protection[peer_cpu]);
    }
    spin_lock(&g_cpu_protection[peer_cpu]);
    spin_unlock(&g_cpu_protection[peer_cpu]);
    serr("end peer_cpu= %d\n", peer_cpu);
    sched_unlock();
}

void nuttx_smp_end_protection()
{
    protection_finish = true;
}
#endif

