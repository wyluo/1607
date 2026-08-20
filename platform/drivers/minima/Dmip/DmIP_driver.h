/********************************************************************************
 *   @file   Dmip_driver.h
 *   @brief  Definitions  of DMIP Driver.
 *   @author Risto Anttila
 ********************************************************************************
 * Copyright 2020(c) Minima Processor Inc.
 *
 * All rights reserved.
 *
 *
 *******************************************************************************/
#ifndef DMIP_DRIVER_H_INCLUDED
#define DMIP_DRIVER_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>
#include <stdbool.h>

typedef enum DmipInterruptNotify_t
{
    DMIP_TBE_IRQ = (1 << 0),
    DMIP_TBE_CRIT_IRQ = (1 << 1),
    DMIP_IDLECC_IRQ = (1 << 2)
} DmipInterruptNotify_t;

typedef volatile struct DMIP_CONFIG_BF_S
{
    volatile uint32_t DMIP_ENABLE : 1;              /* [0] DMIP_ENABLE enable counting(default value 1) */
    volatile uint32_t DMIP_TE_CNT_CLR : 1;          /* [1] TE_CNT_CLR (clear timing event count)        */
    volatile uint32_t DMIP_CC_CNT_CLR : 1;          /* [2] CC_CNT_CLR (clear clean cycle count)         */
    volatile uint32_t DMIP_TE_IRQ_CLR : 1;          /* [3] TE_IRQ_CLR (clear TE and TE_CRIT IRQs)       */
    volatile uint32_t DMIP_IDLE_CNT_CLR : 1;        /* [4] IDLE_CNT_CLR (clear idle period counter)     */
    volatile uint32_t DMIP_IDLE_IRQ_CLR : 1;        /* [5] IDLE_IRQ_CLR (clear idle IRQ)                */
    volatile uint32_t DMIP_IDLE_IRQ_MASK : 1;       /* [6] IDLE_IRQ_MASK (mask idle IRQ)                */
    volatile uint32_t DMIP_TE_IRQ_MASK : 1;         /* [7] TE_IRQ_MASK (mask TE and TE_CRIT IRQs)       */
    volatile uint32_t DMIP_IDLE_IRQ_RAW : 1;        /* [8] IDLE_IRQ_RAW (idle IRQ status)               */
    volatile uint32_t DMIP_TE_IRQ_RAW : 1;          /* [9] TE_IRQ_RAW (TE IRQ status)                   */
    volatile uint32_t TE_CRIT_IRQ_RAW : 1;          /* [10] TE_CRIT_IRQ_RAW (TE CRIT IRQ status)        */
    volatile const uint32_t reserved_11_12_13 : 3;  /* [11 -13] reserved                                */
    volatile uint32_t TB_ENABLE : 1;                /* [14] TB_ENABLE                                   */
    volatile uint32_t MW_EXT : 1;                   /* [15] mw_ext_n                                    */
    volatile uint32_t CFG_DCEXT_RR_SEL : 3;         /* [16-18] dcext_rr_sel                             */
    volatile uint32_t CFG_DCEXT_IR_SEL : 3;         /* [19-21] dcext_ir_sel                             */
    volatile const uint32_t reserved_22_31 : 10;    /* [22 -31] reserved                                 */
} DMIP_CONFIG_BF;

typedef union DMIP_CONFIG_U
{
    DMIP_CONFIG_BF bf;
    uint32_t raw;
} DMIP_CONFIG_U;

typedef struct DMIP_REG_S
{
    volatile const uint32_t DMIP_TE_CNT;    /* R  0x00000000 Time borrow event count            */
    volatile uint32_t DMIP_TE_LIMIT;        /* RW 0xFFFFFFFF Time borrow event limit            */
    volatile const uint32_t DMIP_CC_CNT;    /* R  0x00000000 Clean cycle count                  */
    volatile uint32_t DMIP_CC_LIMIT;        /* RW 0xFFFFFFFF Clean cycle lim                    */
    DMIP_CONFIG_U DMIP_CONFIG;              /* RW 0x00000001 DmIP control config                */
    volatile const uint32_t DMIP_IDLE_CNT;  /* R  0x00000000 Idle period count                  */
    volatile uint32_t DMIP_IDLE_LIMIT;      /* RW 0xFFFFFFFF Idle period limit                  */
} DMIP_REG;

#define DMIP_WINDOW_SIZE_MAX ((uint32_t) (0x1<<0 | 0x1<<1 | 0x1<<2 ))

typedef void (*DmipRegisterIrqCallback_t)(DmipInterruptNotify_t irqType);

/*If functions*/
void DmIP_init(uintptr_t baseAddress);

void DmIP_clear_TE_event(void);
void DmIP_clear_idle_event(void);
void DmIP_set_state(const bool enable);
bool DmIP_get_state(void);
uint32_t DmIP_get_ctrl_cfg(void);

void DmIP_set_TE_limit(const uint32_t limitValue);
void DmIP_set_CC_limit(const uint32_t limitValue);
void DmIP_set_IDLE_limit(const uint32_t limitValue);

uint32_t DmIP_get_TE_limit(void);
uint32_t DmIP_get_CC_limit(void);
uint32_t DmIP_get_IDLE_limit(void);

void DmIP_Enable_TE_Irq(void);
void DmIP_Disable_TE_Irq(void);
bool DmIP_Is_TE_Irq_Enabled(void);

bool DmIP_Is_Critical_Irq_Enabled();

void DmIP_Enable_Idle_Irq(void);
void DmIP_Disable_Idle_Irq(void);
bool DmIP_Is_Idle_Irq_Enabled(void);

uint32_t DmIP_get_TE_irq_count(void);
uint32_t DmIP_get_CRIT_irq_count(void);
uint32_t DmIP_get_IDLE_irq_count(void);
uint32_t DmIP_get_vsl_count(void);

void DmIP_reset_TE_irq_count(void);
void DmIP_reset_CRIT_irq_count(void);
void DmIP_reset_IDLE_irq_count(void);
void DmIP_reset_vsl_count(void);

uint32_t DmIP_get_TE_count(void);
uint32_t DmIP_get_CC_count(void);
uint32_t DmIP_get_IDLE_count(void);
uint32_t DmIP_get_combined_irq_count(void);

void DmIP_clear_TE_count(void);
void DmIP_clear_CC_count(void);
void DmIP_clear_IDLE_count(void);

int DmIP_set_time_borrow_enable(bool enable);
bool DmIP_is_time_borrow_enabled(void);

int DmIP_set_monitoring_window_extension_enabled(bool enable);
bool DmIP_is_monitoring_window_extension_enabled(void);

int DmIP_set_duty_cycle_extender_width_in_reg_end_point(
                uint32_t windowSize);
uint32_t DmIP_get_duty_cycle_extender_width_in_reg_end_point(void);

int DmIP_set_duty_cycle_extender_width_reg_reg_end_point(
                uint32_t windowSize);
uint32_t DmIP_get_duty_cycle_extender_width_reg_reg_end_point(void);

void DMIP_EnableAutomaticHWAdjustment();
void DMIP_DisableAutomaticHWAdjustment();

void DmipSetHWAvsDecrementEnable(int on);
int DmipGetHWAvsDecrementEnable();

void minima_TepInt0() __attribute__((interrupt("IRQ")));
void minima_TepInt1() __attribute__((interrupt("IRQ")));
void minima_TepInt2() __attribute__((interrupt("IRQ")));
void minima_tep_interrupt_handler() __attribute__((interrupt("IRQ")));

void DmipSetIrqnotifyCB(DmipRegisterIrqCallback_t pF);

void DmIP_set_config(uint32_t value);
uint32_t DmIP_get_config(void);

#ifdef __cplusplus
}
#endif

#endif // DMIP_DRIVER_H_INCLUDED
