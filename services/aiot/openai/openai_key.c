#include "app_key.h"
#include "hal_trace.h"
#include "queue_list.h"
#include "openai_debug.h"
#include "cmsis_os.h"
#include <stdlib.h>
#include "openai_key.h"
#include "easy_thread.h"
#include "openai_audio.h"

static easy_thread_ctx_t* handle_thread = NULL;
osMessageQueueId_t mid_MsgQueue;

typedef struct {
    uint32_t key_code;
    uint8_t key_event;
} key_event_t;

extern int openai_play_pcm(char* file_name);

static void prompt_tone() {
    openai_play_pcm("bin_dingdong_16k_ch1_s16le_pcm");
}

static int app_key_switch_source(uint32_t key_code, uint8_t key_event) {
    if (key_code != APP_KEY_CODE_FN1 && key_code != APP_KEY_CODE_FN2) {
        return 0;
    }

    key_event_t evt;
    evt.key_code = key_code;
    evt.key_event = key_event;
    osMessageQueuePut(mid_MsgQueue, &evt, 0U, 0U);
    return 0;
}

static void key_thread(void* arg1, void *arg2) {
    if (!arg1) { eprt("Err:arg1 == NULL\n"); return; }
    easy_thread_ctx_t* ctx = arg1;

    while(easy_thread_is_running(ctx)) {
        key_event_t evt = {0};
        osStatus_t status = osMessageQueueGet(mid_MsgQueue, &evt, NULL, osWaitForever); 
        if (status != osOK) { osDelay(2); continue; }

        if (evt.key_event == APP_KEY_EVENT_DOWN) {
            if (evt.key_code == APP_KEY_CODE_FN1) { openai_stop(); prompt_tone(); openai_start(); }
            if (evt.key_code == APP_KEY_CODE_FN2) { openai_stop(); prompt_tone(); }
        }
        if (evt.key_event == APP_KEY_EVENT_UP) {
            if (evt.key_code == APP_KEY_CODE_FN1) { prompt_tone(); openai_record_finish(); }
        }
    }
}

void openai_key_release() {
    if (handle_thread) { easy_thread_close(handle_thread); handle_thread = NULL; }
    if (mid_MsgQueue)  { osMessageQueueDelete(mid_MsgQueue); mid_MsgQueue = NULL; }
}

int openai_key_init() {
    openai_key_release();
    hal_key_open(false, app_key_switch_source);
    mid_MsgQueue = osMessageQueueNew(10, sizeof(key_event_t), NULL);

    easy_thread_attr_t attr = easy_thread_get_attr("openai_key_thread", 0, key_thread, NULL);
    handle_thread = easy_thread_open(&attr);
    CHECK_RET_RETURN(!handle_thread, -1, "easy_thread_open");
    easy_thread_start(handle_thread);

    return 0;
}

int test_openai_key(int argc, char* arg[]) {
    openai_key_init();
    return 0;
}
