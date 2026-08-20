#include "api_map.h"

#include <stdio.h>
#include <string.h>

// 根据标识符获取 api_op_t
extern api_op_t chat_completions_op;
extern api_op_t completions_op;
extern api_op_t audio_transcriptions_op;

typedef struct {
    char* name;
    api_op_t* op;
} api_item_t;

static api_item_t item_array[] = {
    {"chat_completions", &chat_completions_op},
    {"completions", &completions_op},
    {"audio_transcriptions", &audio_transcriptions_op},
    {NULL, NULL}};

api_op_t* api_get_op(char* req, int req_len) {
    if (req == NULL) {
        printf("%s|%d,ERR:input null req\n", __FUNCTION__, __LINE__);
        return NULL;
    }
    if (req_len <= 0) {
        printf("%s|%d,ERR:input error req_len\n", __FUNCTION__, __LINE__);
        return NULL;
    }
    int i = 0;
    while (1) {
        api_item_t item = item_array[i];
        if (!item.name) {
            break;
        }
        if ((req_len == strlen(item.name)) && (strncmp(req, item.name, req_len) == 0)) {
            return item.op;
        }
        i++;
    }
    return NULL;
}
