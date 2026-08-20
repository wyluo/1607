
#include "plat_types.h"
#include "hal_trace.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>

int hal_trace_printf(uint32_t attr, const char *fmt, ...)
{
    va_list ap;
    int ret = 0;

    va_start(ap, fmt);
    vprintf(fmt, ap);
    va_end(ap);
    puts("\n");

    return ret;
}
void NORETURN hal_trace_assert_dump(const char *fmt, ...)
{
    while (1);
}

uint32_t hal_sys_timer_get(void)
{
    return 0;
}

