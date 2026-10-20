#include <stdio.h>
#include <string.h>
#include "multipart_parser.h"

static int read_header_name(multipart_parser* p, const char *at, unsigned int length)
{
    printf("read_header_name: \n");
    printf("%.*s: \n", length, at);
     return 0;
}

static int read_header_value(multipart_parser* p, const char *at, unsigned int length)
{
    printf("read_header_value: \n");
    printf("%.*s\n", length, at);
    return 0;
}

static int read_body_value(multipart_parser* p, const char *at, unsigned int length)
{
    int* body_len = (int*)multipart_parser_get_data(p);
    if(body_len){*body_len = *body_len + length;}
    printf("%.*s\n", length, at);
    return 0;
}

char *multipart_form_data = 
"--xyz\r\n"
"Content-Disposition: form-data; name=\"val\"\r\n"
"\r\n"
"abcdef\r\n"
"--xyz\r\n"
"Content-Disposition: form-data; name=\"foo\"; filename=\"a.txt\"\r\n"
"Content-Type: text/plain\r\n"
"\r\n"
"hello world\r\nsf"
"\r\n"
"--xyz--\r\n";

// const char *multipart_form_data = 
// "------WebKitFormBoundaryyaO32BHHZiGmyn92\r\n"
// "Content-Disposition: form-data; name=\"file\"; filename=\"11.txt\"\r\n"
// "Content-Type: text/plain\r\n"
// "\r\n"
// "hello,world!\r\n"
// "------WebKitFormBoundaryyaO32BHHZiGmyn92--\r\n";

int test_multipart_parser(int argc, char *argv[])
{
    multipart_parser_settings callbacks;

    memset(&callbacks, 0, sizeof(multipart_parser_settings));

    callbacks.on_header_field = read_header_name;
    callbacks.on_header_value = read_header_value;
    callbacks.on_part_data    = read_body_value;

    // char *boundary = "------WebKitFormBoundaryyaO32BHHZiGmyn92";
    char *boundary = "--xyz";
    char *body = multipart_form_data;
    int length = strlen(multipart_form_data)/2;
    char *body2 = multipart_form_data + strlen(multipart_form_data)/2;
    int length2 = strlen(multipart_form_data)/2 + 1;

    multipart_parser* parser = multipart_parser_init(boundary, &callbacks);
    int body_len = 0;
    multipart_parser_set_data(parser, (void*)&body_len);
    multipart_parser_execute(parser, body, length);
    multipart_parser_execute(parser, body2, length2);
    multipart_parser_free(parser);
    printf("body_len %d\n", body_len);
    parser = NULL;

    //1bit
    body_len = 0;
    parser = multipart_parser_init(boundary, &callbacks);
    multipart_parser_set_data(parser, (void*)&body_len);
    for(int i = 0; i < strlen(multipart_form_data); i++) {
        multipart_parser_execute(parser, &multipart_form_data[i], 1);
    }
    printf("body_len %d\n", body_len);
    multipart_parser_free(parser);

    return 0;
}
