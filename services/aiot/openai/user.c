#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "openai_api/api.h"
#include "chat_completions.h"
#include "completions.h"
#include "openai_debug.h"
#include "openai_key.h"
#include "tts_player.h"

#ifndef PROXY_IP
#define PROXY_IP "192.168.3.231"
#endif

#ifndef PROXY_PORT
#define PROXY_PORT 808
#endif

int send_str_to_openAI(char* in, int inlen, char* out, int outlen, int* outused) {
    CHECK_RET_RETURN(!in, -1, "!in");
    CHECK_RET_RETURN(!out, -1, "!out");
    CHECK_RET_RETURN(!outused, -1, "!outused");
    CHECK_RET_RETURN(inlen <= 0, -1, "inlen error");
    CHECK_RET_RETURN(outlen <= 0, -1, "outlen error");

    request_chat_completions_t content;
    api_defalut_userdata("chat_completions", &content);
    CHECK_RET_RETURN(inlen > sizeof(content.content) - 1, -1, "input too long");
    strncpy(content.content, in, sizeof(content.content) - 1);

    response_chat_completions_t info;
    api_request("chat_completions", &content, &info, NULL);
    strncpy(out, info.choices[0].message.content, outlen - 1);
    *outused = strnlen(info.choices[0].message.content, 2048);

    return 0;
}

#ifndef XF_CHATGPT_TEST
int test_openai(int argc, char* argv[]) {
    openai_key_init();
    return 0;
}

int set_tts_type(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc < 2, -1, "input tts_player type");
    int input = atoi(argv[1]);
    tts_player_set_type(input);
    return 0;
}

int set_tts_speed(int argc, char* argv[]) {
    CHECK_RET_RETURN(argc < 2, -1, "input tts_player speed");
    int input = atoi(argv[1]);
    tts_player_set_speed(input);
    return 0;
}
#else
static char out_buf[1024] = {0};
char *openai_inquire(char* buf) {
    int inlen = strlen(buf);
    int used = 0;
    memset(out_buf, 0, 1024);
    printf("================ request =================\n");
    prt_ls("request", buf, strnlen(buf, 1024));
    printf("==========================================\n");
    api_set_proxy(PROXY_IP, PROXY_PORT);
    send_str_to_openAI(buf, inlen, out_buf, sizeof(out_buf), &used);
    printf("================ response =================\n");
    prt_ls("response", out_buf, strnlen(out_buf, 1024));
    printf("===========================================\n");

    return out_buf;
}
#endif
