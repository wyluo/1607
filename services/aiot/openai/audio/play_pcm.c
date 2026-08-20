#include "openai_debug.h"
#include "posix_porting.h"
#include "sink.h"
#include "vfile.h"
#include "vfile_map.h"

#include "bin_dingdong_16k_ch1_s16le_pcm.h"

bin_arr(bin_dingdong_16k_ch1_s16le_pcm);

static vfile_t vfile_tone_map[] = {
    vfile_map_item(bin_dingdong_16k_ch1_s16le_pcm),
    {NULL, 0, NULL}};

static int map_already_insert = 0;
static int play_pcm_is_running = 0;

int openai_play_pcm(char* file_name) {
    CHECK_RET_RETURN(file_name == NULL, -1, "input null file_name");
    int ret = -1;
    if (map_already_insert == 0) {
        ret = vfile_map_insert_map(vfile_tone_map);
        CHECK_RET_RETURN(ret == -1, -1, "insert map fail");
        map_already_insert = 1;
    }
    play_pcm_is_running = 1;
    sink_volume_set(100);
    sink_play_file(file_name, 16000, 2, 16);
    play_pcm_is_running = 0;
    return 0;
}

static void* openai_play_pcm_async_thread(void* arg) {
    char* file_name = (char*)arg;
    openai_play_pcm(file_name);
    return NULL;
}

int openai_play_pcm_async(char* file_name) {
    CHECK_RET_RETURN(file_name == NULL, -1, "input null file_name");
    while (play_pcm_is_running == 1) {
        osDelay(50);
        if (play_pcm_is_running == 0) {
            break;
        }
    }

    PTHREAD_T pid;
    cpthread_attr_t attr;
    memset(&attr, 0, sizeof(attr));
    attr.name = "openai_play_pcm_thread";
    attr.detached = 1;

    play_pcm_is_running = 0;
    int ret = pthread_create(&pid, &attr, openai_play_pcm_async_thread, file_name);
    CHECK_RET_RETURN(ret < 0, -1, "cpthread_create");
    return 0;
}

#if 0
int test_openai_play_pcm(int argc, char* argv[]) {
    openai_play_pcm("bin_dingdong_16k_ch1_s16le_pcm");
    return 0;
}
#endif