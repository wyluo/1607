/*
* minima_avs.h
*
*  Created on: Nov 13, 2020
*      Author: ranttila
*/
#ifndef _MINIMA_AVS_H_
#define _MINIMA_AVS_H_

#ifdef __cplusplus
extern "C" {
#endif

#include <stdint.h>

typedef enum MinimaAvsVoltageSelect_t
{
    HW_AVS = 0,
    LDO = 1
} MinimaAvsVoltageSelect_t;

typedef enum MinimaAvsVoltageMode_t
{
    SW_MODE = 0,
    HW_MODE = 1
} MinimaAvsVoltageMode_t;

typedef enum MinimaAvsEnable_t
{
    AVS_DISABLE = 0,
    AVS_ENABLE = 1
} MinimaAvsEnable_t;

typedef struct voltageCtrlBf_t
{
    volatile uint32_t voltage_value: 8;         //7:0]sw config voltage
    volatile uint32_t voltage_mode: 1;          //[8]voltage direct control 1:hw mode 0:sw mode
    volatile uint32_t voltage_select: 1;        //[9]hwavs voltage_select 1:from ldo 0:from hwavs
    volatile uint32_t reserved: 6;              //[15:10]Reserved
    volatile uint32_t ldo_ready_wait_cnt : 16;  //[31:16]LDO ready wait counter
} voltageCtrlBf_t;

typedef union voltageCtrl_t
{
    voltageCtrlBf_t bf;
    uint32_t raw;
} voltageCtrl_t;

typedef struct hwAvsCtrlBf_t
{
    volatile uint32_t hwavs_enable: 1;      //[0]hwavs_enable
    volatile uint32_t hwavs_enable_dec: 1;  //[1]hwavs_enable_dec
    volatile uint32_t hwavs_extra_inc: 2;   //[3:2]extra_incr
    volatile uint32_t hwavs_extra_dec: 2;   //[5:4]extra_decr
    volatile uint32_t reserved: 2;
    volatile uint32_t min_voltage: 8;       //[15:8]min voltage
    volatile uint32_t max_voltage: 8;       //[23:16]max voltage
    volatile uint32_t reserved2: 8;
} hwAvsCtrlBf_t;

typedef union hwAvsCtrl_t
{
    hwAvsCtrlBf_t bf;
    uint32_t raw;
} hwAvsCtrl_t;

typedef struct pmu_statusBf_t
{
    volatile uint32_t voltage_value: 8;
    volatile uint32_t reserved: 24;
} pmu_statusBf_t;

typedef union pmu_status_t
{
    pmu_statusBf_t bf;
    uint32_t raw;
} pmu_status_t;

typedef enum MinimaAvsState_t
{
    HWAVS_DISABLED = 0,
    HWAVS_IDLE   = 1,
    HWAVS_RECONFIG  = 2,
    HWAVS_STABILIZE = 3
} MinimaAvsState_t;

typedef struct hwStateBf_t
{
    volatile MinimaAvsState_t avs_state: 2;
    volatile uint32_t reserved: 30;
} hwStateBf_t;

typedef union hwState_t
{
    hwStateBf_t bf;
    volatile uint32_t raw;
} hwState_t;

typedef struct MinimaAVS_t
{
    volatile voltageCtrl_t  voltage_ctrl;
    volatile hwAvsCtrl_t    hw_avs_ctrl;
    volatile pmu_status_t   pmu_status;
    volatile hwState_t      hw_state;
} MinimaAVS_t;

void minimaAvsInit(uintptr_t addressToAvs);

int minimaAvsSetLDOReadyWaitCounter(uint32_t ldoReadyWaitCounter);
uint32_t minimaAvsGetLDOReadyWaitCounter(void);

int minimaAvsSetVoltageMode(MinimaAvsVoltageMode_t voltageMode);
MinimaAvsVoltageMode_t minimaAvsGetVoltageMode(void);

int minimaAvsSetVoltageSelect(MinimaAvsVoltageSelect_t voltageSelect);
MinimaAvsVoltageSelect_t minimaAvsGetVoltageSelect(void);

int minimaAvsSetSWVoltageConfig(uint32_t swConfigVoltage_mV);
uint32_t minimaAvsGetSWVoltageConfig(void);

int minimaAvsSetSWVoltage(uint32_t voltage_mV);
uint32_t minimaAvsGetSWVoltage(void);

int minimaAvsSetMaxVoltageConfig(uint32_t maxConfigVoltage);
uint32_t minimaAvsGetMaxVoltageConfig(void);

int minimaAvsSetMaxVoltage(uint32_t maxVoltage);
uint32_t minimaAvsGetMaxVoltage(void);

int minimaAvsSetMinVoltageConfig(uint32_t minConfigVoltage);
uint32_t minimaAvsGetMinVoltageConfig(void);

int minimaAvsSetMinVoltage(uint32_t minVoltage_mV);
uint32_t minimaAvsGetMinVoltage(void);

int minimaAvsSetExtraDecr(uint32_t eExtraDecr);
uint32_t minimaAvsGetExtraDecr(void);

int minimaAvsSetExtraIncr(uint32_t eExtraIncr);
uint32_t minimaAvsGetExtraIncr(void);

int minimaAvsSetHwAvsEnableDec(MinimaAvsEnable_t hwAvsEnable);
MinimaAvsEnable_t minimaAvsGetHwAvsEnableDec(void);

int minimaAvsSetHwAvsEnable(MinimaAvsEnable_t hwAvsEnable);
MinimaAvsEnable_t minimaAvsGetHwAvsEnable(void);

int minimaAvsSetVoltageOutputToLdoConfig(uint32_t voltageOutputToLdo_config);
uint32_t minimaAvsGetVoltageOutputToLdoConfig(void);

int minimaAvsSetVoltageOutputToLdo(uint32_t voltageOutputToLdo_mV);
uint32_t minimaAvsGetVoltageOutputToLdo(void);

MinimaAvsState_t minimaAvsGetHwState(void);

#ifdef __cplusplus
}
#endif

#endif /* _MINIMA_AVS_H_ */
