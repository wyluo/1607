/*
 * minima_menu.c
 *
 *  Created on: Sep 18, 2018
 *      Author: ranttila
 */
#include <stdint.h>
#include <stdio.h>
//#include <unistd.h>
#include "minima_avs.h"
#include "hal_trace.h"
#include "hal_timer.h"
/* included here to get the MINIMA_DISABLE_INTERRUPTS() and MINIMA_ENABLE_INTERRUPTS()
 * macros into use her
 * */
#include "minima_dvfs_interface.h"

#define MINIMA_AVS_CHECK() do{if(NULL == pMinimaAVS) {return (-1);}} while(0)
#define MAX_LDO_COUNTER ((1U << 15) - 1)
#define MAX_CONFIG_VOLTAGE ((1U << 8) - 1)
#define HW_STATE_MAX ((1U<<2)-1)
#define MAX_VOLTAGE_CONFIG_VALUE (255)
#define VOLTAGE_STEP (3)
#define MIN_SW_VOLTAGE (300)
#define MAX_SW_VOLTAGE (MIN_SW_VOLTAGE + (255 * VOLTAGE_STEP))

#define ROUND_UP(number, round )( 0 == (number%round) ? number : (number - (number % round) + round))

static MinimaAVS_t  *pMinimaAVS = NULL;

void minimaAvsInit(uintptr_t addressToAvs)
{
    pMinimaAVS = (MinimaAVS_t *)addressToAvs;
}

static uint32_t convertVoltageToConfig(uint32_t voltage)
{
    /* convert voltage to config value */
    uint32_t tempVal = voltage - MIN_SW_VOLTAGE;
    /* round voltage up to nearest step size */
    tempVal = ROUND_UP(tempVal, VOLTAGE_STEP);
    /* get config value: VOLTAGE_STEP mV steps*/
    tempVal = tempVal / VOLTAGE_STEP;
    return (tempVal);
}
static uint32_t convertConfigToVoltage(uint32_t configVal)
{
    /* scale to config to voltage*/
    uint32_t tempVal = (configVal * VOLTAGE_STEP) + MIN_SW_VOLTAGE;
    return (tempVal);
}

int minimaAvsSetLDOReadyWaitCounter(uint32_t ldoReadyWaitCounter)
{
    MINIMA_AVS_CHECK();
    voltageCtrl_t voltageCtrl;
    if(MAX_LDO_COUNTER < ldoReadyWaitCounter)
    {
        return (-1);
    }
    MINIMA_DISABLE_INTERRUPTS();
    voltageCtrl.raw = pMinimaAVS->voltage_ctrl.raw;
    voltageCtrl.bf.ldo_ready_wait_cnt = ldoReadyWaitCounter;
    pMinimaAVS->voltage_ctrl.raw = voltageCtrl.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

uint32_t minimaAvsGetLDOReadyWaitCounter(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->voltage_ctrl.bf.ldo_ready_wait_cnt);
}

int minimaAvsSetVoltageSelect(MinimaAvsVoltageSelect_t voltageSelect)
{
    MINIMA_AVS_CHECK();
    voltageCtrl_t voltageCtrl;
    MINIMA_DISABLE_INTERRUPTS();
    voltageCtrl.raw = pMinimaAVS->voltage_ctrl.raw;
    voltageCtrl.bf.voltage_select = voltageSelect;
    pMinimaAVS->voltage_ctrl.raw = voltageCtrl.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

MinimaAvsVoltageSelect_t minimaAvsGetVoltageSelect(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->voltage_ctrl.bf.voltage_select);
}

int minimaAvsSetVoltageMode(MinimaAvsVoltageMode_t voltageMode)
{
    MinimaAvsEnable_t prevEnable;
    MinimaAvsEnable_t prevDecEnable;
    voltageCtrl_t voltageCtrl;
    MINIMA_AVS_CHECK();
    MINIMA_DISABLE_INTERRUPTS();
    prevDecEnable = minimaAvsGetHwAvsEnableDec();
    prevEnable = minimaAvsGetHwAvsEnable();
    minimaAvsSetHwAvsEnable(AVS_DISABLE);
    voltageCtrl.raw = pMinimaAVS->voltage_ctrl.raw;
    voltageCtrl.bf.voltage_mode = voltageMode;
    pMinimaAVS->voltage_ctrl.raw = voltageCtrl.raw;
    (void) pMinimaAVS->voltage_ctrl.raw;
    minimaAvsSetHwAvsEnable(prevEnable);
    minimaAvsSetHwAvsEnableDec(prevDecEnable);
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

MinimaAvsVoltageMode_t minimaAvsGetVoltageMode(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->voltage_ctrl.bf.voltage_mode);
}

int minimaAvsSetSWVoltageConfig(uint32_t swConfigVoltage)
{
    int retVal = 0;
    MINIMA_AVS_CHECK();
    if(MAX_VOLTAGE_CONFIG_VALUE >= swConfigVoltage)
    {
        MinimaAvsVoltageMode_t prevMode;
        MinimaAvsEnable_t prevEnable;
        MinimaAvsEnable_t prevDecEnable;
        voltageCtrl_t voltageCtrl;
        MINIMA_DISABLE_INTERRUPTS();
        prevMode =  minimaAvsGetVoltageMode();
        prevDecEnable = minimaAvsGetHwAvsEnableDec();
        prevEnable = minimaAvsGetHwAvsEnable();
        minimaAvsSetVoltageMode(SW_MODE);
        minimaAvsSetHwAvsEnable(AVS_DISABLE);
        voltageCtrl.raw = pMinimaAVS->voltage_ctrl.raw;
        voltageCtrl.bf.voltage_value = swConfigVoltage;
        pMinimaAVS->voltage_ctrl.raw = voltageCtrl.raw;
        (void) pMinimaAVS->voltage_ctrl.raw;
        minimaAvsSetHwAvsEnable(prevEnable);
        minimaAvsSetHwAvsEnableDec(prevDecEnable);
        minimaAvsSetVoltageMode(prevMode);
        MINIMA_ENABLE_INTERRUPTS();
    }
    else
    {
        retVal = -1;
    }
    return (retVal);
}

uint32_t minimaAvsGetSWVoltageConfig(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->voltage_ctrl.bf.voltage_value);
}

int minimaAvsSetSWVoltage(uint32_t voltage_mV)
{
    int retVal = 0;
    MINIMA_DISABLE_INTERRUPTS();
    if(MIN_SW_VOLTAGE <= voltage_mV && MAX_SW_VOLTAGE >= voltage_mV)
    {
        uint32_t tempVal = convertVoltageToConfig(voltage_mV);
        retVal = minimaAvsSetSWVoltageConfig(tempVal);
    }
    else
    {
        retVal = -1;
    }
    MINIMA_ENABLE_INTERRUPTS();
    return (retVal);
}

uint32_t minimaAvsGetSWVoltage(void)
{
    uint32_t retVal = minimaAvsGetSWVoltageConfig();
    if(-1 != retVal)
    {
        retVal = convertConfigToVoltage(retVal);
    }
    return (retVal);
}

int minimaAvsSetMaxVoltageConfig(uint32_t eMaxConfigVoltage_mV)
{
    int retVal = 0;
    MINIMA_AVS_CHECK();
    if(MAX_VOLTAGE_CONFIG_VALUE >= eMaxConfigVoltage_mV)
    {
        MinimaAvsVoltageMode_t prevMode;
        MinimaAvsEnable_t prevEnable;
        MinimaAvsEnable_t prevDecEnable;
        hwAvsCtrl_t hw_avs_ctrl;
        MINIMA_DISABLE_INTERRUPTS();
        prevMode =  minimaAvsGetVoltageMode();
        prevDecEnable = minimaAvsGetHwAvsEnableDec();
        prevEnable = minimaAvsGetHwAvsEnable();
        minimaAvsSetVoltageMode(SW_MODE);
        minimaAvsSetHwAvsEnable(AVS_DISABLE);
        hw_avs_ctrl.raw =   pMinimaAVS->hw_avs_ctrl.raw;
        hw_avs_ctrl.bf.max_voltage = eMaxConfigVoltage_mV;
        pMinimaAVS->hw_avs_ctrl.raw =  hw_avs_ctrl.raw;
        (void)pMinimaAVS->hw_avs_ctrl.raw;
        minimaAvsSetHwAvsEnable(prevEnable);
        minimaAvsSetHwAvsEnableDec(prevDecEnable);
        minimaAvsSetVoltageMode(prevMode);
        MINIMA_ENABLE_INTERRUPTS();
    }
    else
    {
        retVal = -1;
    }
    return (retVal);
}

uint32_t minimaAvsGetMaxVoltageConfig(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->hw_avs_ctrl.bf.max_voltage);
}

int minimaAvsSetMaxVoltage(uint32_t maxVoltage_mV)
{
    int retVal = 0;
    MINIMA_AVS_CHECK();
    if(MIN_SW_VOLTAGE <= maxVoltage_mV && MAX_SW_VOLTAGE >= maxVoltage_mV)
    {
        uint32_t tempVal = convertVoltageToConfig(maxVoltage_mV);
        retVal = minimaAvsSetMaxVoltageConfig(tempVal);
    }
    else
    {
        retVal = -1;
    }
    return (retVal);
}

uint32_t minimaAvsGetMaxVoltage(void)
{
    uint32_t retVal = minimaAvsGetMaxVoltageConfig();
    if(-1 != retVal)
    {
        retVal = convertConfigToVoltage(retVal);
    }
    return (retVal);
}

int minimaAvsSetMinVoltageConfig(uint32_t minConfigVoltage)
{
    int retVal = 0;
    MINIMA_AVS_CHECK();
    if(MAX_VOLTAGE_CONFIG_VALUE >= minConfigVoltage)
    {
        MinimaAvsVoltageMode_t prevMode;
        MinimaAvsEnable_t prevEnable;
        MinimaAvsEnable_t prevDecEnable;
        hwAvsCtrl_t hw_avs_ctrl;
        MINIMA_DISABLE_INTERRUPTS();
        prevMode =  minimaAvsGetVoltageMode();
        prevDecEnable = minimaAvsGetHwAvsEnableDec();
        prevEnable = minimaAvsGetHwAvsEnable();
        minimaAvsSetVoltageMode(SW_MODE);
        minimaAvsSetHwAvsEnable(AVS_DISABLE);
        hw_avs_ctrl.raw =   pMinimaAVS->hw_avs_ctrl.raw;
        hw_avs_ctrl.bf.min_voltage = minConfigVoltage;
        pMinimaAVS->hw_avs_ctrl.raw =  hw_avs_ctrl.raw;
        (void)pMinimaAVS->hw_avs_ctrl.raw;
        minimaAvsSetHwAvsEnable(prevEnable);
        minimaAvsSetHwAvsEnableDec(prevDecEnable);
        minimaAvsSetVoltageMode(prevMode);
        MINIMA_ENABLE_INTERRUPTS();
    }
    else
    {
        retVal = -1;
    }
    return (retVal);
}

uint32_t minimaAvsGetMinVoltageConfig(void)
{
    return(pMinimaAVS->hw_avs_ctrl.bf.min_voltage);
}

int minimaAvsSetMinVoltage(uint32_t minVoltage_mV)
{
    int retVal = 0;
    MINIMA_AVS_CHECK();
    if(MIN_SW_VOLTAGE <= minVoltage_mV && MAX_SW_VOLTAGE >= minVoltage_mV)
    {
        uint32_t tempVal = convertVoltageToConfig(minVoltage_mV);
        retVal = minimaAvsSetMinVoltageConfig(tempVal);
    }
    else
    {
        retVal = -1;
    }
    return (retVal);
}

uint32_t minimaAvsGetMinVoltage(void)
{
    uint32_t retVal = minimaAvsGetMinVoltageConfig();
    if(-1 != retVal)
    {
        retVal = convertConfigToVoltage(retVal);
    }
    return (retVal);
}

int minimaAvsSetExtraDecr(uint32_t extraDec)
{
    MINIMA_AVS_CHECK();
    hwAvsCtrl_t hw_avs_ctrl;
    MINIMA_DISABLE_INTERRUPTS();
    hw_avs_ctrl.raw =  pMinimaAVS->hw_avs_ctrl.raw;
    hw_avs_ctrl.bf.hwavs_extra_dec = (uint32_t) extraDec;
    pMinimaAVS->hw_avs_ctrl.raw = hw_avs_ctrl.raw;
    (void)pMinimaAVS->hw_avs_ctrl.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

uint32_t minimaAvsGetExtraDecr(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->hw_avs_ctrl.bf.hwavs_extra_dec);
}

int minimaAvsSetExtraIncr(uint32_t extraIncr)
{
    MINIMA_AVS_CHECK();
    hwAvsCtrl_t hw_avs_ctrl;
    MINIMA_DISABLE_INTERRUPTS();
    hw_avs_ctrl.raw =  pMinimaAVS->hw_avs_ctrl.raw;
    hw_avs_ctrl.bf.hwavs_extra_inc = (uint32_t) extraIncr;
    pMinimaAVS->hw_avs_ctrl.raw = hw_avs_ctrl.raw;
    (void)pMinimaAVS->hw_avs_ctrl.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

uint32_t minimaAvsGetExtraIncr(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->hw_avs_ctrl.bf.hwavs_extra_inc);
}

int minimaAvsSetHwAvsEnableDec(MinimaAvsEnable_t hwAvsEnableDec)
{
    hwAvsCtrl_t hw_avs_ctrl;
    MINIMA_AVS_CHECK();
    MINIMA_DISABLE_INTERRUPTS();
    hw_avs_ctrl.raw =  pMinimaAVS->hw_avs_ctrl.raw;
    hw_avs_ctrl.bf.hwavs_enable_dec = (uint32_t) hwAvsEnableDec;
    pMinimaAVS->hw_avs_ctrl.raw = hw_avs_ctrl.raw;
    (void)pMinimaAVS->hw_avs_ctrl.raw;
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

MinimaAvsEnable_t minimaAvsGetHwAvsEnableDec(void)
{
    MINIMA_AVS_CHECK();
    return((MinimaAvsEnable_t) pMinimaAVS->hw_avs_ctrl.bf.hwavs_enable_dec);
}

int minimaAvsSetHwAvsEnable(MinimaAvsEnable_t hwAvsEnable)
{
    uint32_t    loopCount = 0;
    hwAvsCtrl_t hw_avs_ctrl;
    MINIMA_AVS_CHECK();
    MINIMA_DISABLE_INTERRUPTS();
    if(AVS_DISABLE == hwAvsEnable)
    {
        minimaAvsSetHwAvsEnableDec(AVS_DISABLE);
    }
    hw_avs_ctrl.raw =  pMinimaAVS->hw_avs_ctrl.raw;
    hw_avs_ctrl.bf.hwavs_enable = (uint32_t) hwAvsEnable;
    if(AVS_DISABLE == hwAvsEnable)
    {
        while(HWAVS_STABILIZE  == minimaAvsGetHwState())
        {
            loopCount++;
            if(1000 < loopCount)
            {
                my_printf("%s %d %d voltage_ctrl %#x hw_avs_ctrl %#x pmu_status %#x hw_state %#x", __func__, __LINE__, (uint32_t)minimaAvsGetHwState(), pMinimaAVS->voltage_ctrl.raw,  pMinimaAVS->hw_avs_ctrl.raw,  pMinimaAVS->pmu_status.raw, pMinimaAVS->hw_state.raw);
            }
        }
    }
    pMinimaAVS->hw_avs_ctrl.raw = hw_avs_ctrl.raw;
    (void)pMinimaAVS->hw_avs_ctrl.raw;
    if(AVS_DISABLE == hwAvsEnable)
    {
        while(HWAVS_DISABLED  != minimaAvsGetHwState())
        {
            loopCount++;
            if(1000 < loopCount)
            {
                my_printf("%s %d %d voltage_ctrl %#x hw_avs_ctrl %#x pmu_status %#x hw_state %#x", __func__, __LINE__, (uint32_t)minimaAvsGetHwState(), pMinimaAVS->voltage_ctrl.raw,  pMinimaAVS->hw_avs_ctrl.raw,  pMinimaAVS->pmu_status.raw, pMinimaAVS->hw_state.raw);
            }
        }
    }
    else
    {
        while(HWAVS_DISABLED  == minimaAvsGetHwState())
        {
            loopCount++;
            if(1000 < loopCount)
            {
                my_printf("%s %d %d voltage_ctrl %#x hw_avs_ctrl %#x pmu_status %#x hw_state %#x", __func__, __LINE__, (uint32_t)minimaAvsGetHwState(), pMinimaAVS->voltage_ctrl.raw,  pMinimaAVS->hw_avs_ctrl.raw,  pMinimaAVS->pmu_status.raw, pMinimaAVS->hw_state.raw);
            }
        }
    }
    MINIMA_ENABLE_INTERRUPTS();
    return(0);
}

MinimaAvsEnable_t minimaAvsGetHwAvsEnable(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->hw_avs_ctrl.bf.hwavs_enable);
}

uint32_t minimaAvsGetVoltageOutputToLdoConfig(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->pmu_status.bf.voltage_value);
}

uint32_t minimaAvsGetVoltageOutputToLdo(void)
{
    uint32_t retVal = minimaAvsGetVoltageOutputToLdoConfig();
    if(-1 != retVal)
    {
        retVal = convertConfigToVoltage(retVal);
    }
    return (retVal);
}

MinimaAvsState_t minimaAvsGetHwState(void)
{
    MINIMA_AVS_CHECK();
    return(pMinimaAVS->hw_state.bf.avs_state);
}
