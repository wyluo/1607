/********************************************************************************
 *   @file   voltage_step_lauch.h
 *   @brief  Voltage step launch function.
 *   @author Risto Anttila
 ********************************************************************************
 * Copyright 2019(c) Minima Processor Inc.
 *
 * All rights reserved.
 *
 *
 *******************************************************************************/
#ifndef VOLTAGE_STEP_LAUNCH_H
#define VOLTAGE_STEP_LAUNCH_H

#ifdef __cplusplus
extern "C" {
#endif

#include "DmIP_defines.h"

#ifdef VSL_USED
    void VoltageStepLaunch();
#else
    #define VoltageStepLaunch()
#endif

#ifdef __cplusplus
}
#endif

#endif // #ifndef VOLTAGE_STEP_LAUNCH_H
