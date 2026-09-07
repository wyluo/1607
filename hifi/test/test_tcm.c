/*
 * test_tcm.c
 *
 *  Created on: 2021Äê4ÔÂ7ÈÕ
 *      Author: DELL
 */
#include "stdio.h"
#include "hal_trace.h"

void readIRAM(int n){
    TRACE(0, "verifyIRAM()\n");
    unsigned*data = (unsigned*)0x00800000;
    int i;
    for(i=0;i<n;i+=4){
        if(!(i&31))TRACE(0, "\n%p#",data);
        TRACE(0, "%08x ",*data++);
    }
    TRACE(0, "\n");
}
void readDRAM(int n){
    TRACE(0, "verifyDRAM()\n");
    unsigned*data = (unsigned*)0x20800000;
    int i;
    for(i=0;i<n;i+=4){
        if(!(i&31))TRACE(0, "\n%p#",data);
        TRACE(0, "%08x ",*data++);
    }
    TRACE(0, "\n");
}
void readSRAM(unsigned start,int n){
    TRACE(0, "verifyDRAM()\n");
    unsigned*data = (unsigned*)start;//0x20220000;
    int i;
    //int n = 1024*128*13;
    for(i=0;i<n;i+=4){
        if(!(i&31))TRACE(0, "\n%p#",data);
        TRACE(0, "%08x ",*data++);
    }
    TRACE(0, "\n");
}

void test_read_tcm(){
    readIRAM(1024*128);
    readIRAM(1024*256);
    readSRAM(0x20220000,1024*(2048-256-128));
}
