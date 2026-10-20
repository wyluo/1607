#include "telnetserver.h"
#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#endif

#ifdef UTILS_ESHELL_EN
static void do_telnet_test(int argc, char *argv[])
{
    telnetserver_start();
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "telnet", "test telnet", do_telnet_test);
#endif// UTILS_ESHELL_EN
