#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "wifi_tws.h"

#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif

#ifdef __AIOT_WIFI_TWS__
static void test_wifi_tws(int argc, char* argv[])
{
    int enable;
    int status;

    if (argc < 3) {
        eshell_putstring("usage : wifi_tws [enable] [status], for example: wifi_tws 1 1\n");
    }

    enable = atoi(argv[1]);
    status = atoi(argv[2]);

    if (enable) {
        wifi_tws_status_monitor_init();
        wifi_tws_status_set(status);
    } else {
        wifi_tws_status_monitor_deinit();
    }
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "wifi_tws", "wifi tws test", test_wifi_tws);

#endif