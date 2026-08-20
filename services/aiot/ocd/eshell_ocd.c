#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif
#ifdef __CHIP_OCD__
#include "ocd_wp.h"

static const char * const watchpoint_rw_strings[] = {
    "read",
    "write",
    "access",
    "other"
};
#endif

#ifdef __CHIP_OCD__
volatile uint32_t  g_dwt_test = 0;
static void debug_dwt_test(int argc, char *argv[])
{
    if (argc >= 1) {
        if (strcmp(argv[1], "add") == 0) {
            eshell_putstring("add watch point test\n");
            ocd_add_watch_point((uint32_t)&g_dwt_test, DWT_WRITE);
        } else if(strcmp(argv[1], "rm") == 0) {
            eshell_putstring("add watch_off\n");
            ocd_remove_watch_point((uint32_t)&g_dwt_test, DWT_WRITE);
        } else if(strcmp(argv[1], "trig") == 0) {
            eshell_putstring("add debug_watch trig\n");
            /* trigger watchpoint, system will crash */
            g_dwt_test = 1;
        } else if (strcmp(argv[1], "show") == 0) {
            eshell_putstring("add debug_watch show\n");
            ocd_watchpoint_show();
        } else {
            eshell_putstring("dwt cmd not support\n");
            eshell_putstring("AT+WATCHPOINT test:\n");
            eshell_putstring("AT+WATCHPOINT=add : watch one global int\n");
            eshell_putstring("AT+WATCHPOINT=rm : remove one watchpoint\n");
            eshell_putstring("AT+WATCHPOINT=trig: trigger watchpoint,system will crash\n");
            eshell_putstring("AT+WATCHPOINT=show: show watchpoint\n");
        }
    } else {
            eshell_putstring("dwt cmd not support\n");
            eshell_putstring("AT+WATCHPOINT test:\n");
            eshell_putstring("AT+WATCHPOINT=add : watch one global int\n");
            eshell_putstring("AT+WATCHPOINT=rm : remove one watchpoint\n");
            eshell_putstring("AT+WATCHPOINT=trig: trigger watchpoint,system will crash\n");
            eshell_putstring("AT+WATCHPOINT=show: show watchpoint\n");
        }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "watchtest", "watch point test", debug_dwt_test);

static void at_watch_func(int argc, char *argv[])
{
    volatile uint32_t *addr = NULL;
    char *type = NULL;
    enum watchpoint_rw rw = DWT_MODE_OTHER;
    char *watch_func = NULL;

    watch_func = argv[1];
    eshell_putstring("argv[1]=%s\n", watch_func);
    if (argc >= 3) {
        addr = (volatile uint32_t *)strtoul(argv[2], NULL, 16);
    }
    if (argc == 4) {
        type = argv[3];
        if (strcmp(type, "read") == 0) {         /* read watchpoint */
            rw = DWT_READ;
        } else if (strcmp(type, "write") == 0) {  /* write watchpoint */
            rw = DWT_WRITE;
        } else if (strcmp(type, "access") == 0) {  /* access watchpoint */
            rw = DWT_ACCESS;
        } else {
            eshell_putstring("watch point invalid defalut write\n");
            rw = DWT_WRITE;
        }
    } else {
        eshell_putstring("watch point defalut write\n");
        rw = DWT_WRITE;
    }
    if (argc >= 2) {
        eshell_putstring("%s watch addr 0x%x  type %s\n", watch_func, (uint32_t)addr, watchpoint_rw_strings[rw]);
    }
    if (addr && strcmp(watch_func, "add") == 0) {
        ocd_add_watch_point((uint32_t)addr, rw);
    } else if (addr && strcmp(watch_func, "remove") == 0) {
        ocd_remove_watch_point((uint32_t)addr, rw);
    } else if (strcmp(watch_func, "show") == 0) {
        ocd_watchpoint_show();
    } else {
        eshell_putstring("ERROR watch point opeart, for example:\n");
        eshell_putstring("AT+WATCH=add, 0x00000000, write\n");
        eshell_putstring("AT+WATCH=remove, 0x00000000\n");
        eshell_putstring("AT+WATCH=show\n");
    }
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "watch", "add watch point", at_watch_func);

#endif