#include "plat_types.h"
#include "cmsis.h"

extern uint32_t __etext[];
extern uint32_t __rom_text0_end [];
extern uint32_t __data_start__[];
extern uint32_t __data_end__[];
extern uint32_t __StackTop[];
extern uint32_t __StackLimit[];
extern uint32_t __bss_start__[];
extern uint32_t __bss_end__[];

extern void _start(void);

void boot_init_data_sections(void)
{
    uint32_t *dst, *src;

    for (dst = __data_start__, src = __rom_text0_end; dst < __data_end__;
            dst++, src++) {
        *dst = *src;
    }

    for (dst = __bss_start__; dst < __bss_end__; dst++) {
        *dst = 0;
    }
    __DSB();
    __ISB();
}

NAKED void Reset_Handler(void)
{
    /* when using semihosting, the library will issue a command to
     * get the value of stack,now the qemu will return 0x80000
     * so remove the main stack setting;
     */
    /* __set_MSP((uint32_t)__StackTop); */
    __set_MSPLIM((uint32_t)0x40000);
    __set_CONTROL(0);

    SystemInit();
    boot_init_data_sections();

    _start();
}

