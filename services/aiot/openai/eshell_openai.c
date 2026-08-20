#ifdef UTILS_ESHELL_EN
#include "eshell.h"
#include "func_map.h"
#include "openai_debug.h"

#define FUNC_MAP_LEVEL (MAP_FUNC_LEVEL_BASE + 1)

MAP_FUNC_ITEM_DEF_START(func_map_openai)
MAP_FUNC_ITEM_DEF_LEVEL(test_openai, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(test_openai_audio, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(test_openai_key, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(test_tts_src, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(test_tts_player, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(set_tts_type, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_LEVEL(set_tts_speed, "", FUNC_MAP_LEVEL)
MAP_FUNC_ITEM_DEF_END

void test_openai_main(int argc, char* argv[]) {
    map_func_item_t* map = func_map_openai();
    CHECK_RET_RETURN_NULL(!map, "func_map_openai");
    if (argc < 2) {
        show_map_func_help(map);
        return;
    }
    do_func_async(func_map_openai(), argc, argv);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "openai", "test_openai_main", test_openai_main);
#endif /* end UTILS_ESHELL_EN*/
