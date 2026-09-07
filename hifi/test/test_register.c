/*
 * test_register.c
 *
 *  Created on: 2021Äê4ÔÂ7ÈÕ
 *      Author: DELL
 */
#include <stdio.h>
#include "test.h"

#define printfRegister(v)TRACE(0, #v"=0x%08x\n",DIGITAL_REG(v))
void print_registers(){
    printfRegister(0x5000005c);
    printfRegister(0x400800dc);
    printfRegister(0x400800e0);
    printfRegister(0x40080160);
    printfRegister(0x40080164);
}
