/*
 * hifi4.c
 *
 *  Created on: 2021.01.29
 *      Author: DELL
 */

#include <xtensa/hal.h>
#include <xtensa/xtruntime.h>

unsigned measure_cpu_freq_interval(){
    return 0;
}

unsigned get_ticks(){
    return xthal_get_ccount();
}
unsigned get_ms(){
    return xthal_get_ccount();
}
unsigned get_cpu_freq(){
    //todo
    return 1;
}

unsigned ticks_to_ms(unsigned v){
    return v;
}
unsigned ms_to_ticks(unsigned v){
    return v;
}

int intr_lock(){
#if 0
	return int_lock();
#else
    return 0;
#endif
}
void intr_unlock(int v){
#if 0
	int_unlock(v);
#endif
}

int get_thread_id() {
	return 0; //osGetThreadIntId();
}