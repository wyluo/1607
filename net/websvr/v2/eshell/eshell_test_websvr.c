#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "debug.h"

extern int test_websvr_main(int argc, char* argv[]);

#ifdef UTILS_ESHELL_EN
#include "eshell.h"
static void do_test_websvr(int argc, char* argv[]) {
    test_websvr_main(argc, argv);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "test_websvr", "test websvr", do_test_websvr);
#endif /* end UTILS_ESHELL_EN*/
