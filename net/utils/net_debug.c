#include <stdarg.h>
#include "net_defs.h"
#include "stdio.h"
#include "net_debug.h"
#include "hal_trace.h"
#include "hexdump.h"

int g_wifi_log_level = KERN_INFO;
int net_set_drv_log_level(int log_level)
{
    if (log_level <= KERN_LOUD) {
        g_wifi_log_level = log_level;
        return 0;
    } else {
        printk(KERN_ERR, "log level out of range \n");
        return -1;
    }
}

void print_hex_dump_bytes(const char *prefix_str, int prefix_type,
                          const void *buf, size_t len)
{
    printk(KERN_INFO, "%s", prefix_str);
    dump_buffer(buf, len);
}

void print_hex_dump_bytes_imm(const char *prefix_str, int prefix_type,
                              const void *buf, size_t len)
{
    TRACE_IMM(0, "%s", prefix_str);
    dump_buffer_imm(buf, len);
}