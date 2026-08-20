#include "http.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "cert.h"
#include "openai_debug.h"

#define DOWNLOAD_SIZE_MAX (2 * 1024 * 1024)

struct MemoryStruct {
    char *memory;     // 空间大小等于 filesize + 2
    size_t size;      // 下次添加数据的位置
    size_t reserved;  // filesize + 1
    CURL *c;
};

typedef struct {
    struct MemoryStruct mem;
    int use_cb;
    http_ondata_t cb;
    void *cb_param;
} curl_write_function_param_t;

static char root_ca[] =
    OPENAI_CA_CRT_RSA_SHA256_PEM
    "";

static size_t http_request_data_callback(void *contents, size_t size, size_t nmemb, void *userp) {
    if (!contents) {
        return 0;
    }

    size_t realsize = size * nmemb;

    curl_write_function_param_t *curl_write_function_param = (curl_write_function_param_t *)userp;
    if (curl_write_function_param->use_cb && curl_write_function_param->cb) {
        curl_write_function_param->cb(contents, realsize, curl_write_function_param->cb_param);
        return realsize;
    }

    struct MemoryStruct *mem = &curl_write_function_param->mem;

    if (mem->reserved == 0) {
        CURLcode res;
        double filesize = 0.0;

        res = curl_easy_getinfo(mem->c, CURLINFO_CONTENT_LENGTH_DOWNLOAD, &filesize);
        if ((CURLE_OK == res) && (filesize > (double)0.0)) {
            if (filesize >= DOWNLOAD_SIZE_MAX) {
                printf("not enough memory for %f\n", filesize);
                return 0;
            }

            mem->memory = realloc(mem->memory, (int)filesize + 2);
            if (mem->memory == NULL) {
                printf("not enough memory (realloc returned NULL)\n");
                return 0;
            }
            mem->reserved = (int)filesize + 1;
        }
    }

    if ((mem->size + realsize + 1) > mem->reserved) {
        if ((mem->size + realsize + 1) >= DOWNLOAD_SIZE_MAX) {
            printf("not enough memory for %d\n", (mem->size + realsize + 1));
            return 0;
        }

        mem->memory = realloc(mem->memory, mem->size + realsize + 1);
        mem->reserved = mem->size + realsize + 1;
        if (mem->memory == NULL) {
            printf("not enough memory (realloc returned NULL)\n");
            return 0;
        }
    }

    memcpy(&(mem->memory[mem->size]), contents, realsize);
    mem->size += realsize;
    mem->memory[mem->size] = 0;

    return realsize;
}

static int progress_callback(void *clientp,
                             curl_off_t dltotal, curl_off_t dlnow,
                             curl_off_t ultotal, curl_off_t ulnow) {
    CHECK_RET_RETURN(clientp == NULL, -1, "input null clientp");

    int *ptr_is_running = (int *)clientp;
    if (*ptr_is_running == 1) {
        return 0;
    } else {
        dprt("be asked to exit");
        return -1;
    }
}

static long _http_request(http_request_t *request,
                          uint8_t **out, int *size,
                          http_ondata_t cb, void *cb_param,
                          int *ptr_is_running) {
    CHECK_RET_RETURN(ptr_is_running && *ptr_is_running != 1, -1, "input ptr_is_running error");
    int is_https = 0;
    long http_code = 0;

    if (strncmp(request->url, "https", strlen("https")) == 0) {
        is_https = 1;
    }

    CURL *c = curl_easy_init();
    CHECK_RET_RETURN(!c, -1, "curl_easy_init");

    request->url[strcspn(request->url, "\r")] = '\0';

    curl_write_function_param_t curl_write_function_param;
    memset(&curl_write_function_param, 0, sizeof(curl_write_function_param));
    if (cb) {
        curl_write_function_param.cb = cb;
        curl_write_function_param.cb_param = cb_param;
        curl_write_function_param.use_cb = 1;
    } else {
        *out = NULL;
        *size = 0;
    }

    if (!curl_write_function_param.use_cb) {
        curl_write_function_param.mem.memory = (char *)malloc(1);
        CHECK_RET_RETURN(!curl_write_function_param.mem.memory, -1, "malloc");

        curl_write_function_param.mem.memory[0] = '\0';
        curl_write_function_param.mem.size = 0;
        curl_write_function_param.mem.reserved = 0;
        curl_write_function_param.mem.c = c;
    }

    // 打印详细信息
    // curl_easy_setopt(c, CURLOPT_VERBOSE, 1);

    curl_easy_setopt(c, CURLOPT_FORBID_REUSE, 1);
    curl_easy_setopt(c, CURLOPT_URL, request->url);
    curl_easy_setopt(c, CURLOPT_WRITEFUNCTION, http_request_data_callback);
    curl_easy_setopt(c, CURLOPT_WRITEDATA, (void *)&curl_write_function_param);
    curl_easy_setopt(c, CURLOPT_TIMEOUT, 120);
    curl_easy_setopt(c, CURLOPT_CONNECTTIMEOUT, 120);
    curl_easy_setopt(c, CURLOPT_ACCEPT_ENCODING, "");
    if (request->headers) {
        curl_easy_setopt(c, CURLOPT_HTTPHEADER, request->headers);
    }
    if (is_https) {
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYPEER, 0);
        curl_easy_setopt(c, CURLOPT_SSL_VERIFYHOST, 0);
        curl_easy_setopt(c, CURLOPT_BES_CERTDATA, root_ca);             /* CA string not Root CA File modify by BES */
        curl_easy_setopt(c, CURLOPT_BES_CERTDATASIZE, sizeof(root_ca)); /* CA string length add by BES */
    }
    if (request->is_post) {
        curl_easy_setopt(c, CURLOPT_POST, 1);
        if (request->postdata) {
            curl_easy_setopt(c, CURLOPT_POSTFIELDS, request->postdata);
            curl_easy_setopt(c, CURLOPT_POSTFIELDSIZE, request->postdata_len);
        }
    }
    if (request->mime) {
        curl_easy_setopt(c, CURLOPT_MIMEPOST, request->mime);
    }
    if (request->enable_proxy) {
        char proxy_url[64] = {0};
        sprintf(proxy_url, "%s:%d", request->proxy_addr, request->porxy_port);
        curl_easy_setopt(c, CURLOPT_PROXY, proxy_url);
        curl_easy_setopt(c, CURLOPT_PROXYTYPE, CURLPROXY_HTTP);
        curl_easy_setopt(c, CURLOPT_HTTPPROXYTUNNEL, 1L);
    }
    if (ptr_is_running) {
        curl_easy_setopt(c, CURLOPT_NOPROGRESS, 0L);
        curl_easy_setopt(c, CURLOPT_XFERINFODATA, ptr_is_running);
        curl_easy_setopt(c, CURLOPT_XFERINFOFUNCTION, progress_callback);
    }

    CURLcode res = curl_easy_perform(c);
    curl_easy_getinfo(c, CURLINFO_RESPONSE_CODE, &http_code);
    if (res == CURLE_OK) {
        if (!curl_write_function_param.use_cb) {
            *out = (uint8_t *)curl_write_function_param.mem.memory;
            *size = curl_write_function_param.mem.size;
        }
    } else if (res == CURLE_ABORTED_BY_CALLBACK) {
        if (!curl_write_function_param.use_cb) {
            *out = (uint8_t *)curl_write_function_param.mem.memory;
            *size = curl_write_function_param.mem.size;
        }
    } else {
        http_code = -res;
        printf("curl_easy_perform() failed: %s http %lu\n", curl_easy_strerror(res), http_code);
        if (curl_write_function_param.mem.memory) {
            free(curl_write_function_param.mem.memory);
            curl_write_function_param.mem.memory = NULL;
        }
    }
    curl_easy_cleanup(c);
    return http_code;
}

long http_request(http_request_t *request, uint8_t **out, int *size, int *ptr_is_running) {
    return _http_request(request, out, size, NULL, NULL, ptr_is_running);
}

long http_request_cb(http_request_t *request, http_ondata_t cb, void *cb_param, int *ptr_is_running) {
    return _http_request(request, NULL, 0, cb, cb_param, ptr_is_running);
}
