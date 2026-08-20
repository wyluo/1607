#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "curl/curl.h"
#include "openai_debug.h"

char *url_encode(char *in, int in_len) {
    CHECK_RET_RETURN(in == NULL, NULL, "input null in");
    CHECK_RET_RETURN(in_len < 0, NULL, "input in_len error");

    CURL *c = curl_easy_init();
    CHECK_RET_RETURN(c == NULL, NULL, "curl_easy_init fail");
    // returns a new allocated string or NULL if an error occurred
    char *out = curl_easy_escape(c, in, in_len);
    // prt_ls("out", out, strlen(out));
    curl_easy_cleanup(c);
    return out;
}

#if 0
static char *input_1 =
    "《老人与海》是一部由美国作家海明威于1952年出版的小说。  \n"
    "这个故事讲述了一个年迈的古巴渔民聚集了他勇气，出海迎接代表命运的一只大鱼。\n"
    "在本书中，明威探讨了人与自然的关系，人的意志和运气之间的平衡，以及生命的终极意义。";

static char *output_1 =
    "%E3%80%8A%E8%80%81%E4%BA%BA%E4%B8%8E%E6%B5%B7"
    "%E3%80%8B%E6%98%AF%E4%B8%80%E9%83%A8%E7%94%B1"
    "%E7%BE%8E%E5%9B%BD%E4%BD%9C%E5%AE%B6%E6%B5%B7"
    "%E6%98%8E%E5%A8%81%E4%BA%8E1952%E5%B9%B4%E5%87"
    "%BA%E7%89%88%E7%9A%84%E5%B0%8F%E8%AF%B4%E3%80"
    "%82%20%20%0A%E8%BF%99%E4%B8%AA%E6%95%85%E4%BA"
    "%8B%E8%AE%B2%E8%BF%B0%E4%BA%86%E4%B8%80%E4%B8"
    "%AA%E5%B9%B4%E8%BF%88%E7%9A%84%E5%8F%A4%E5%B7"
    "%B4%E6%B8%94%E6%B0%91%E8%81%9A%E9%9B%86%E4%BA"
    "%86%E4%BB%96%E5%8B%87%E6%B0%94%EF%BC%8C%E5%87"
    "%BA%E6%B5%B7%E8%BF%8E%E6%8E%A5%E4%BB%A3%E8%A1"
    "%A8%E5%91%BD%E8%BF%90%E7%9A%84%E4%B8%80%E5%8F"
    "%AA%E5%A4%A7%E9%B1%BC%E3%80%82%0A%E5%9C%A8%E6"
    "%9C%AC%E4%B9%A6%E4%B8%AD%EF%BC%8C%E6%98%8E%E5"
    "%A8%81%E6%8E%A2%E8%AE%A8%E4%BA%86%E4%BA%BA%E4"
    "%B8%8E%E8%87%AA%E7%84%B6%E7%9A%84%E5%85%B3%E7"
    "%B3%BB%EF%BC%8C%E4%BA%BA%E7%9A%84%E6%84%8F%E5"
    "%BF%97%E5%92%8C%E8%BF%90%E6%B0%94%E4%B9%8B%E9"
    "%97%B4%E7%9A%84%E5%B9%B3%E8%A1%A1%EF%BC%8C%E4"
    "%BB%A5%E5%8F%8A%E7%94%9F%E5%91%BD%E7%9A%84%E7"
    "%BB%88%E6%9E%81%E6%84%8F%E4%B9%89%E3%80%82";

static char *input_2 =
    "《老人与海》  \n \r \n \r 1 2 3 stop now";

static char *output_2 =
    "%E3%80%8A%E8%80%81%E4%BA%BA%E4%B8%8E%E6%B5%B7%E3"
    "%80%8B%20%20%0A%20%0D%20%0A%20%0D%201%202%203%20"
    "stop%20now";

int test_url_encode(int argc, char *argv[]) {
    int ret = -1;
    dprt("argc=%d", argc);
    if (argv[1]) {
        dprt("argv[1]:%s", argv[1]);
    }

    if (argc < 2) {
        char *out = NULL;
        out = url_encode(input_1, strlen(input_1));
        CHECK_RET_RETURN(out == NULL, -1, "url_encode fail");
        // prt_ls("out", out, strlen(out));
        ret = strncmp(out, output_1, strlen(out));
        CHECK_RET_RETURN(ret != 0, -1, "out error");
        if (out) {
            free(out);
            out = NULL;
        }

        out = url_encode(input_2, strlen(input_2));
        CHECK_RET_RETURN(out == NULL, -1, "url_encode fail");
        // prt_ls("out", out, strlen(out));
        ret = strncmp(out, output_2, strlen(out));
        CHECK_RET_RETURN(ret != 0, -1, "out error");
        if (out) {
            free(out);
            out = NULL;
        }
        dprt("test_url_encode success");
    } else {
        char *out = NULL;
        //外部输入需要设置上限
        out = url_encode(argv[1], strnlen(argv[1], 2048));
        CHECK_RET_RETURN(out == NULL, -1, "url_encode fail");
        dprt("url encode");
        prt_ls("", out, strlen(out));
        if (out) {
            free(out);
            out = NULL;
        }
    }
    return 0;
}
#endif