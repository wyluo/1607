/*
 * porting.h
 *
 *  Created on: 2021Äê3ÔÂ17ÈÕ
 *      Author: DELL
 */

#ifndef __PORTING_H__
#define __PORTING_H__

#ifndef EXTERNC
#ifndef __cplusplus
#define EXTERNC
#else
#define EXTERNC extern "C"
#endif
#endif

EXTERNC unsigned get_ticks();
EXTERNC unsigned ticks_to_ms(unsigned v);
EXTERNC unsigned ms_to_ticks(unsigned v);
EXTERNC unsigned get_ms();
EXTERNC unsigned get_cpu_freq();
EXTERNC int int_lock();
EXTERNC void int_unlock(int v);

#endif /*__PORTING_H__  */
