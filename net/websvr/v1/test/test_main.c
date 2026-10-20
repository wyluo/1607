#include "debug.h"
#include "func_map.h"
#include "defs.h"
#include "hal_sysfreq.h"
#include "net_system.h"


#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

MAP_FUNC_ITEM_DEF_START(func_websvr_map_test)
// MAP_FUNC_ITEM_DEF(test_websvr_monitor, "")
MAP_FUNC_ITEM_DEF(test_org, "")
MAP_FUNC_ITEM_DEF(test_filelist, "")
MAP_FUNC_ITEM_DEF(test_init, "")
MAP_FUNC_ITEM_DEF(test_tcpserver, "")
MAP_FUNC_ITEM_DEF(test_filelist_return, "")
MAP_FUNC_ITEM_DEF(test_websvr_api, "")
MAP_FUNC_ITEM_DEF(test_websvr, "")
#ifdef NET_WEBSVR_FS_SUPPORT
MAP_FUNC_ITEM_DEF(test_dir, "")
MAP_FUNC_ITEM_DEF(test_readfile, "")
MAP_FUNC_ITEM_DEF(test_writefile, "")
MAP_FUNC_ITEM_DEF(test_stat, "")
MAP_FUNC_ITEM_DEF(test_mkdir, "")
#endif
#ifdef NET_WEBSVR_VFILE_SUPPORT
MAP_FUNC_ITEM_DEF(test_vfile, "")
#endif
MAP_FUNC_ITEM_DEF(test_websvr_fw_upload, "")
MAP_FUNC_ITEM_DEF(test_post_file, "")
MAP_FUNC_ITEM_DEF_END

void test_websvr_main(int argc, char* argv[]) {
    net_sysfreq_req(NET_SYSFREQ_USER_NET, HAL_CMU_FREQ_208M);
    map_func_item_t* map = func_websvr_map_test();
    CHECK_RET_RETURN_NULL(!map, "get_map");
    if (argc < 2) {
        show_map_func_help(map);
        return;
    }
    do_func_async(map, argc, argv);
}

#ifdef UTILS_ESHELL_EN
#include "eshell.h"
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "websvr", "websvr", test_websvr_main);
#endif /* end UTILS_ESHELL_EN*/


#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */






