/*
 * test_bss.c
 *
 *  Created on: 2021Äê4ÔÂ12ÈÕ
 *      Author: DELL
 */
#include "test.h"
#include <stdio.h>
//
int _bss0[32] __attribute__((section(".bss")));

void test_bss(){
    int i;
    int n = sizeof(_bss0)/sizeof(*_bss0);
    for(i=0;i<n;i++){
        TRACE(0, "0x%08x ",_bss0[i]);
        if((i&3)==3){
            TRACE(0, "\n");
        }
    }
    ///
    int base = 0x12340000;
    for(i=0;i<n;i++){
        _bss0[i]=base+i;
    }
    //
    for(i=0;i<n;i++){
        TRACE(0, "0x%08x ",_bss0[i]);
        if((i&3)==3){
            TRACE(0, "\n");
        }
    }
}
