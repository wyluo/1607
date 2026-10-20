#include "debug.h"
#include "func_map.h"
#include "defs.h"
#include "sys_utils.h"
#include "func_map_env.h"

#ifdef __cplusplus
#if __cplusplus
extern "C" {
#endif
#endif

MAP_FUNC_ITEM_DEF_START(func_websvr_map_test)
MAP_FUNC_ITEM_DEF(func_map_env_stop, "")
MAP_FUNC_ITEM_DEF(test_websvr_api, "")
MAP_FUNC_ITEM_DEF(test_websvr_wificonfig, "")
MAP_FUNC_ITEM_DEF(test_org, "")
MAP_FUNC_ITEM_DEF(test_webpage, "")
MAP_FUNC_ITEM_DEF(test_websvr_fw_upload, "")
MAP_FUNC_ITEM_DEF(test_multipart_parser, "")
MAP_FUNC_ITEM_DEF(test_post_file_html_form, "")
#ifdef WEBSVR_FILE_SYS_SUPPORT
MAP_FUNC_ITEM_DEF(test_post_file_in_emmc, "")
#endif
#ifdef WEBSVR_VFILE_SUPPORT
MAP_FUNC_ITEM_DEF(test_vfile, "")
#endif
MAP_FUNC_ITEM_DEF_END

void test_websvr_main(int argc, char* argv[]) {
    sys_utils_freq_req(NM_SYS_FREQ_208);
    func_map_env_init();
    map_func_item_t* map = func_websvr_map_test();
    CHECK_RET_RETURN_NULL(!map, "get_map");
    if (argc < 2) {
        show_map_func_help(map);
        return;
    }
    do_func_async_stack(map, argc, argv, 32 * 1024);
}

#ifdef __cplusplus
#if __cplusplus
}
#endif
#endif /* __cplusplus */












