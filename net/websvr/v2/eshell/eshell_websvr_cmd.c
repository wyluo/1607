#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "debug.h"
#include "func_map.h"
#include "websvr_api.h"

#define FUNC_MAP_LEVEL (MAP_FUNC_LEVEL_BASE)

static int run(int argc, char* argv[]) {
    return websvr_api_run();
}

static int stop(int argc, char* argv[]) {
    websvr_api_release();
    return 0;
}

static int set_root_dir(int argc, char* argv[]) {
    CHECK_RET_RETURN(!argv[1], -1, "dir == NULL");
    websvr_api_set("set_root_dir", argv[1], NULL);
    return 0;
}

MAP_FUNC_ITEM_DEF_START(func_map_websvr_cmd)
MAP_FUNC_ITEM_DEF_LEVEL(run, "      websvr run", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(stop, "     websvr stop", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(set_root_dir, "     set root dir", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_END

int websvr_cmd(int argc, char* argv[]) {
    map_func_item_t* map = func_map_websvr_cmd();
    CHECK_RET_RETURN(!map, -1, "func_map_websvr_cmd");
    if (argc < 2) {
        show_map_func_help(map);
        return 0;
    }
    int err = do_func_async(map, argc, argv);
    dprt("%s", !err ? "success" : "faild");
    return err;
}

#ifdef UTILS_ESHELL_EN
#include "eshell.h"
static void do_websvr_cmd(int argc, char* argv[]) {
    websvr_cmd(argc, argv);
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "websvr", "websvr cmd", do_websvr_cmd);
#endif /* end UTILS_ESHELL_EN*/