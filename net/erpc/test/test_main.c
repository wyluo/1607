#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "erpc_debug.h"
#include "func_map.h"
#include "func_map_env.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

MAP_FUNC_ITEM_DEF_START(func_erpc_test)
MAP_FUNC_ITEM_DEF(func_map_env_stop, "")

// MAP_FUNC_ITEM_DEF(test_api_client, "")
// MAP_FUNC_ITEM_DEF(test_api_server, "")
MAP_FUNC_ITEM_DEF(test_api_client_dual, "")
MAP_FUNC_ITEM_DEF(test_api_server_dual, "")
MAP_FUNC_ITEM_DEF(test_transport_cli, "")
MAP_FUNC_ITEM_DEF(test_transport_svr, "")
MAP_FUNC_ITEM_DEF(test_transport_cli, "")
MAP_FUNC_ITEM_DEF(test_erpcd, "")
MAP_FUNC_ITEM_DEF_END

static int test_erpc(int argc, char* argv[]) {
    map_func_item_t* map = func_erpc_test();
    CHECK_RET_RETURN(!map, -1, "func_erpc_test");
    if (argc < 2) {
        show_map_func_help(map);
        return -1;
    }
    func_map_env_init();
    do_func_async_stack(map, argc, argv, 32 * 1024);
    return 0;
}

#ifdef UTILS_ESHELL_EN
#include "eshell.h"
static void do_test_erpc(int argc, char* argv[]) {
    test_erpc(argc, argv);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "test_erpc", "test_erpc", do_test_erpc);
#endif /* end UTILS_ESHELL_EN*/

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */