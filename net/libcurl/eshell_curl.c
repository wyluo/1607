/*
 * Copyright (c) 2021 Bestechnic (Shanghai) Co., Ltd. All rights reserved.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "eshell.h"
#include "curl/curl.h"
#include <string.h>
#include "hal_trace.h"
#include "cmsis_os.h"
#include "cmsis_os2.h"

#ifndef CURL_HTTP_THREAD_STACK
#define CURL_HTTP_THREAD_STACK  0x400
#endif

#ifndef CURL_POST_THREAD_STACK
#define CURL_POST_THREAD_STACK  0xF00
#endif

#ifndef HTTP_CURL_URL_LIMIT
#define HTTP_CURL_URL_LIMIT  0x80
#endif
#define HTTP_POST_URL        "http://waphx.com/bbs/book_re.aspx"

static size_t receive_hread_data(void *buffer, size_t size, size_t nitems, void *outstream)
{

    TRACE(0, "%s", (char *)buffer);
    char *content_type = NULL;
    char *key = strtok(buffer, ":");
    if (!strncmp(key,"Content-Type",sizeof("Content-Type")))
    {
        content_type = strtok(NULL,":");
        TRACE(0, "%s",content_type);
    }
    return nitems;
}

static size_t receive_write_textdata(void *buffer, size_t size, size_t nitems, void *outstream)
{
    TRACE(0, "%s", (char *)buffer);
    return nitems;
}

static int curl_post(void)
{
    CURLcode return_code = curl_global_init(CURL_GLOBAL_ALL);
    if (return_code != CURLE_OK)
    {
        TRACE(0,"curl_global_init() failed: %s\n",curl_easy_strerror(return_code));
        return -1;
    }
    /* get a curl handle */
    CURL *easy_handle = curl_easy_init();
    if (NULL == easy_handle)
    {
        curl_global_cleanup();
        return -1;
    }
    /* First set the URL that is about to receive our POST. This URL can
       just as well be a https:// URL if that is what should receive the
       data. */
    curl_easy_setopt(easy_handle, CURLOPT_URL, HTTP_POST_URL);
    /* Now specify the POST data */
    curl_easy_setopt(easy_handle, CURLOPT_POSTFIELDS, "action=class&id=65315&siteid=1000&classid=935&page=1&lpage=1&ot=&go=83891");
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Connection: close");
    curl_easy_setopt(easy_handle,CURLOPT_HTTPHEADER,headers);
    curl_easy_setopt(easy_handle,CURLOPT_FORBID_REUSE,1L);
    curl_easy_setopt(easy_handle, CURLOPT_FOLLOWLOCATION, 1L);                       /* open redirect url option*/
    curl_easy_setopt(easy_handle, CURLOPT_HEADERFUNCTION, receive_hread_data);
    curl_easy_setopt(easy_handle, CURLOPT_WRITEFUNCTION, receive_write_textdata);
    char * stream = NULL;
    curl_easy_setopt(easy_handle, CURLOPT_WRITEDATA, stream);
    /* Perform the request, res will get the return code */
    return_code = curl_easy_perform(easy_handle);
    if (NULL != headers)
    {
        curl_slist_free_all(headers);
    }

    /* Check for errors */
    if (return_code != CURLE_OK)
    {
        TRACE(0, "curl_easy_perform() failed: %s\n",curl_easy_strerror(return_code));
    }
    curl_easy_cleanup(easy_handle);
    curl_global_cleanup();
    TRACE(0, "%s done",__func__);
    return 0;
}

static int debug_trace(CURL *handle, curl_infotype type,char *data, size_t size,void *userp)
{
    const char *text = NULL;
    (void)handle; /* prevent compiler warning */
    (void)userp;

    switch (type) {
        case CURLINFO_HEADER_OUT:
            text = "=> Send header";
            break;
        case CURLINFO_DATA_OUT:
            text = "=> Send data";
            break;
        case CURLINFO_SSL_DATA_OUT:
            text = "=> Send SSL data";
            break;
        case CURLINFO_HEADER_IN:
            text = "<= Recv header";
            break;
        case CURLINFO_DATA_IN:
            text = "<= Recv data";
            break;
        case CURLINFO_SSL_DATA_IN:
            text = "<= Recv SSL data";
            break;
        default:
            break;
    }

    if ( type == CURLINFO_DATA_IN || type == CURLINFO_SSL_DATA_IN || type == CURLINFO_SSL_DATA_OUT || type == CURLINFO_DATA_OUT )
    {
        return 0;
    }

    TRACE(0, "%s %s",(text == NULL ? "text is NULL! " : text),(data == NULL ? "data is NULL! " : data));
    return 0;
}

static int curl_http(char *url)
{
    /* get request media url */
    CURLcode return_code = curl_global_init(CURL_GLOBAL_ALL);
    if (CURLE_OK != return_code)
    {
        TRACE(0, "curl_global_init() failed: %s ", curl_easy_strerror(return_code));
        return -1;
    }

    CURL *easy_handle = curl_easy_init();
    if (NULL == easy_handle)
    {
        curl_global_cleanup();
        return -1;
    }
    char *outstream = NULL;

    curl_easy_setopt(easy_handle, CURLOPT_URL, url);
    curl_easy_setopt(easy_handle, CURLOPT_HTTPGET, 1L);
    struct curl_slist *headers = NULL;
    headers = curl_slist_append(headers, "Connection: close");
    curl_easy_setopt(easy_handle, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(easy_handle, CURLOPT_FORBID_REUSE, 1L);
    curl_easy_setopt(easy_handle, CURLOPT_RANGE, "0-");
    curl_easy_setopt(easy_handle, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(easy_handle, CURLOPT_VERBOSE, 1L);
    curl_easy_setopt(easy_handle, CURLOPT_DEBUGFUNCTION, debug_trace);
    curl_easy_setopt(easy_handle, CURLOPT_HEADERFUNCTION, receive_hread_data);
    curl_easy_setopt(easy_handle, CURLOPT_WRITEFUNCTION, receive_write_textdata);
    curl_easy_setopt(easy_handle, CURLOPT_WRITEDATA, outstream);
    return_code = curl_easy_perform(easy_handle);
    if (NULL != headers)
    {
        curl_slist_free_all(headers);
    }
    if (CURLE_OK != return_code)
    {
        TRACE(0, "curl_easy_perform() failed: %s ", curl_easy_strerror(return_code));
    }
    curl_easy_cleanup(easy_handle);
    curl_global_cleanup();

    return 0;
}

osThreadId curl_http_tid;
static void http_thread(const void *arg)
{
    TRACE(0, "http_thread:%s", (char *)arg);
    if (arg == NULL)
    {
        osThreadExit();
        return;
    }

    curl_http((char *)arg);
    osThreadExit();
}

osThreadDef(http_thread, osPriorityNormal, 1, CURL_HTTP_THREAD_STACK, "http_thread");

static void do_curl_http(int argc, char *argv[])
{
    if (argc < 2)
    {
        eshell_putstring("ERROR_ARG\r\n");
        return;
    }

    static char url[HTTP_CURL_URL_LIMIT] = {0};
    memset(url, 0, HTTP_CURL_URL_LIMIT);
    memcpy(url, argv[1], strlen(argv[1]));
    eshell_putstring("curl url: %s\r\n", url);
    curl_http_tid = osThreadCreate(osThread(http_thread), url);
}

osThreadId curl_post_tid;
static void post_thread(const void *arg)
{
    eshell_putstring("%s\r\n",__func__);
    curl_post();
    // osThreadExit();
}

osThreadDef(post_thread, osPriorityNormal, 1, CURL_POST_THREAD_STACK, "post_thread");

static void do_curl_post(int argc, char *argv[])
{
    curl_post_tid = osThreadCreate(osThread(post_thread), NULL);
}

ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "curl_http", "curl_http url [options...] <url>", do_curl_http);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "curl_post", "curl_post", do_curl_post);
