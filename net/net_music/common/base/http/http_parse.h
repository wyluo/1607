#ifndef http_parse_H
#define http_parse_H

typedef struct http_parse_s http_parse_t;


http_parse_t *http_parse_init(int is_req);
void http_parse_destroy(http_parse_t *http_parse);

int http_parse_add_data(http_parse_t *http_parse, const char *data, int datalen);
int http_parse_is_complete(http_parse_t *http_parse);
int http_parse_has_error(http_parse_t *http_parse);

const char *http_parse_get_error_name(http_parse_t *http_parse);
const char *http_parse_get_error_description(http_parse_t *http_parse);
const char *http_parse_get_method(http_parse_t *http_parse);
const char *http_parse_get_url(http_parse_t *http_parse);
const char *http_parse_get_header(http_parse_t *http_parse, const char *name);
const char *http_parse_get_data(http_parse_t *http_parse, int *datalen);
char* http_parse_get_status(http_parse_t *http_parse, int *datalen);
void http_parse_how_info(http_parse_t *http_parse);


#endif
