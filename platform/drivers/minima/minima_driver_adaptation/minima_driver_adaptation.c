#include "minima_avs.h"
#include "hal_sysfreq.h"
#include "cmsis.h"
#include "minima_avs.h"
#include "DmIP_driver.h"
#include "initClockTop.h"
//#include "hal_trace.h"

/* DVFS is included to get the prototypes for the functions and
 * disable/enable interrupt macro
 * */
#include "minima_dvfs_interface.h"
// Adaptation funcs FOR AVS

#ifndef AVS_VOLTAGE_STEP
#define AVS_VOLTAGE_STEP (3)
#endif

#ifndef AVS_VOLTAGE_STEP_FACTOR
#define AVS_VOLTAGE_STEP_FACTOR (1)
#endif

int DvfsVoltageSetting(uint32_t voltageToSet)
{
    int retVal;
    MINIMA_DISABLE_INTERRUPTS();
    retVal = minimaAvsSetSWVoltage(voltageToSet);
    MINIMA_ENABLE_INTERRUPTS();
    return (retVal);
}

uint32_t DvfsVoltageGet()
{
    return (minimaAvsGetVoltageOutputToLdo());
}

int DvfsVoltageSetLowLimit(uint32_t voltageToSet)
{
    int retVal;
    MINIMA_DISABLE_INTERRUPTS();
    retVal = minimaAvsSetMinVoltage(voltageToSet);
    MINIMA_ENABLE_INTERRUPTS();
    return(retVal);
}

uint32_t DvfsVoltageGetLowLimit()
{
    return(minimaAvsGetMinVoltage());
}

void DmipSetHWAvsDecrementEnable(int on)
{
    if(1 == on)
    {
        minimaAvsSetHwAvsEnableDec(AVS_ENABLE);
    }
    else
    {
        minimaAvsSetHwAvsEnableDec(AVS_DISABLE);
    }
}

int DmipGetHWAvsDecrementState()
{
    MinimaAvsEnable_t enableState = minimaAvsGetHwAvsEnableDec();
    return(AVS_DISABLE == enableState ? 0 : 1);
}

int DvfsSetVoltageControlMode(MinimaDvfsLdoControlMode_t newMode)
{
    int retVal;
    MINIMA_DISABLE_INTERRUPTS();
    if(ldoSWControl == newMode)
    {
        retVal = minimaAvsSetVoltageMode(SW_MODE);
    }
    else
    {
        retVal = minimaAvsSetVoltageMode(HW_MODE);
    }
    MINIMA_ENABLE_INTERRUPTS();
    return(retVal);
}

MinimaDvfsLdoControlMode_t DvfsGetVoltageControlMode()
{
    return(SW_MODE == minimaAvsGetVoltageMode() ? ldoSWControl : ldoHWControl);
}

int DvfsDisableAVS()
{
    return (minimaAvsSetHwAvsEnable(AVS_DISABLE));
}

int DvfsEnableAVS()
{
    return (minimaAvsSetHwAvsEnable(AVS_ENABLE));
}

int DvfsVoltageControl(MinimaDvfsAdjDirection_t direction)
{
    int success = -1;
    if(DVFS_ADJ_UP == direction)
    {
        uint32_t currentVoltage = minimaAvsGetSWVoltage();
        uint32_t newVoltage = currentVoltage + (AVS_VOLTAGE_STEP * AVS_VOLTAGE_STEP_FACTOR);
        success =  DvfsVoltageSetting(newVoltage);
    }
    else if(DVFS_ADJ_DOWN == direction)
    {
        uint32_t currentVoltage = minimaAvsGetSWVoltage();
        uint32_t newVoltage = currentVoltage - AVS_VOLTAGE_STEP;
        success =  DvfsVoltageSetting(newVoltage);
    }
    return (success);
}

// Adaptation funcs setting frequency
int DvfsFreqSetting(uint32_t freqToSet)
{
    int result = 0;
#if defined(MINIMA_TEST)
    enum HAL_SYSFREQ_USER_T user = HAL_SYSFREQ_USER_APP_1;
    enum HAL_CMU_FREQ_T freq;

    if(32 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_32K;
    }
    else if(7000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_6P5M;
    }
    else if(13000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_13M;
    }
    else if(26000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_26M;
    }
    else if(52000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_52M;
    }
    else if(78000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_78M;
    }
    else if(104000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_104M;
    }
    else if(208000 >= freqToSet)
    {
        freq = HAL_CMU_FREQ_208M;
    }
    else
    {
        result = -1;
    }
    if(0 == result)
    {
        result =  hal_sysfreq_req(user, freq);
    }
#endif
    return result;
}

void initAvs(void)
{
    static bool initDone = false;
    if(false == initDone)
    {
        initDone = true;
        minimaAvsInit((uintptr_t)SENS_AVS_BASE);
        minimaAvsSetExtraIncr(0);
        /* in AVS this is an EXTRA step -> in DVFS this is a factor
         * -> factor = 1 means same step as extraInc 0
         * -> minus one
         * */
        minimaAvsSetExtraDecr(0);
        minimaAvsSetMaxVoltage(DVFS_VOLTAGE_LIMIT_HIGH);
        minimaAvsSetVoltageMode(SW_MODE);
        minimaAvsSetHwAvsEnable(AVS_ENABLE);
        minimaAvsSetVoltageMode(HW_MODE);
    }
}

static void initDvfsBasic(void)
{
    static bool initDone = false;
    if(false == initDone)
    {
        initDone = true;
        minimaDvfsInit((uintptr_t)SENS_TEP_BASE );
        DmIP_init((uintptr_t)SENS_TEP_BASE);

        DmIP_Enable_TE_Irq();
        DmIP_Enable_Idle_Irq();

        NVIC_SetPriority(TEP_IRQn, IRQ_PRIORITY_HIGHPLUSPLUS);
        NVIC_ClearPendingIRQ(TEP_IRQn);
        minimaDvfsEnableDirectHWVoltageAdjustment();
        NVIC_EnableIRQ(TEP_IRQn);
        minimaDvfsEnable();
    }
}

void initDvfs(void)
{
    initDvfsBasic();
    minimaDvfsSetDutyCycleExtenderWidthInRegEndPoint(DEFAULT_IR);
    minimaDvfsSetDutyCycleExtenderWidthRegRegEndPoint(DEFAULT_RR);
    minimaDvfsSetActiveOP(0);

    DmIP_reset_TE_irq_count();
    DmIP_reset_CRIT_irq_count();
    DmIP_reset_IDLE_irq_count();

    DmIP_set_state(true);
}

uint32_t getCurrentOp(void)
{
    return ( (uint32_t) minimaDvfsGetActiveOP());
}

int setCurrentOp(uint32_t op)
{
    return((int) minimaDvfsSetActiveOP( (MinimaDvfsOPId_t) op ));
}

void clearIrqCounts(void)
{
    DmIP_reset_TE_irq_count();
    DmIP_reset_CRIT_irq_count();
    DmIP_reset_IDLE_irq_count();
}

int releaseOp(uint32_t op)
{
    return( (int) minimaDvfsReleaseOP( (MinimaDvfsOPId_t) op ));
}
