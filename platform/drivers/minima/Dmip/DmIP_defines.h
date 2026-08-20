/********************************************************************************
*   @file   DmIP_defines.h
*   @brief  HW definitions for DMIP Driver.
*   @author Risto Anttila
********************************************************************************
* Copyright 2019(c) Minima processor.
*
* All rights reserved.
*
*
*******************************************************************************/
#ifndef DMIP_DEFINES_H_INCLUDED
#define DMIP_DEFINES_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/* Define the function to be used when clearing the pending irq in interrupt controller.
 * Replace according to the HW.
 * */
#ifndef NVIC_ClearPendingIRQ
//#define NVIC_ClearPendingIRQ(aa)
#endif
#define CLEAR_PENDING_IRQ_IN_INTERRUPT_CONTROLLER(_irq_id_) NVIC_ClearPendingIRQ(_irq_id_)

#define VSL_USED (1)

#ifdef __cplusplus
}
#endif

#endif // DMIP_DEFINES_H_INCLUDED
