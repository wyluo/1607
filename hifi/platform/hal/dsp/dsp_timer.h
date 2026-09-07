/*
 * dsp_timer.h
 *
 *  Created on: 2021.04.09
 *      Author: DELL
 */
#pragma once
//
#ifdef __cplusplus
extern "C" {
#endif
typedef enum dsp_timer_e{
	DSP_TIMER_0=0,
	DSP_TIMER_1,
	DSP_TIMER_2,
}dsp_timer_e;
//
typedef struct{
	dsp_timer_e irq;
	int interval;
}dsp_timer_t;
//
void dsp_timer_start(dsp_timer_t* timer,void(*cb)(dsp_timer_t*priv));
void dsp_timer_stop(dsp_timer_e irq);
void dsp_timer_clear(dsp_timer_e irq);
void dsp_timer_next(dsp_timer_t* timer);
//
#ifdef __cplusplus
}
#endif
