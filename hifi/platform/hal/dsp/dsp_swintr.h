/*
 * dsp_swintr.h
 *
 *  Created on: 2021.04.09
 *      Author: DELL
 */
#pragma once

#ifdef __cplusplus
extern "C" {
#endif
//
typedef enum dsp_swintr_e{
	DSP_SWINTR_0=0,
	DSP_SWINTR_1,
}dsp_swintr_e;
//
void dsp_swintr_register(dsp_swintr_e irq,void(*cb)(void*priv),void*priv);
void dsp_swintr_unregister(dsp_swintr_e irq);
void dsp_swintr_trigger(dsp_swintr_e irq);
void dsp_swintr_clear(dsp_swintr_e irq);
//
#ifdef __cplusplus
}
#endif
