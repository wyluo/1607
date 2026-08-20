#ifndef _chat_completions_H_
#define _chat_completions_H_

#include <stdint.h>

typedef struct {
    char role[16];
    char content[2048];
} response_chat_completions_choices_message_t;

typedef struct {
    response_chat_completions_choices_message_t message;
    char finish_reason[16];
    int index;
} response_chat_completions_choices_t;

typedef struct {
    int prompt_tokens;
    int completion_tokens;
    int total_tokens;
} response_chat_completions_usage_t;

typedef struct {
    char id[64];
    char object[32];
    int created;
    char model[32];
    response_chat_completions_usage_t usage;
    int choices_count;
    response_chat_completions_choices_t choices[1];
} response_chat_completions_t;

// 用于生成发送数据
typedef struct {
    char model[32];
    char role[32];
    char content[256];
} request_chat_completions_t;

void chat_completion_show(response_chat_completions_t* info);

#endif  // _chat_completions_H_
