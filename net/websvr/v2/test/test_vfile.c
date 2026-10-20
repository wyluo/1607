#include "defs.h"
#include "vfile.h"
#include "vfile_map.h"

#include "bin_51miz_S308975_0DDAD5BA_mp3.h"

bin_arr(bin_51miz_S308975_0DDAD5BA_mp3);

vfile_t vfile_websvr_test_map[] = {
    vfile_map_item(bin_51miz_S308975_0DDAD5BA_mp3),
    {NULL, 0, NULL}};


int test_vfile(int argc, char* argv[]) {
    vfile_map_insert_map(vfile_websvr_test_map);
    int ret = vfile_map_is_in_maps(vfile_websvr_test_map);
    if(ret != 1){ printf("vfile_map_insert_map fail\n");ret = -1; }
    return ret;
}

