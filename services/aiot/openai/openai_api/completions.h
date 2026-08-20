#ifndef _completions_H_
#define _completions_H_

#include <stdint.h>

typedef struct {
    char text[2048];
    int index;
} response_completions_choices_t;

typedef struct {
    response_completions_choices_t choices[1];
} response_completions_t;

// 用于生成发送数据
typedef struct {
    char prompt[256];
    int max_tokens;
    char model[32];
} request_completions_t;

void completions_show(response_completions_t* info);

#endif  // _completions_H_