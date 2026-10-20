#ifndef http_gen_H
#define http_gen_H

typedef struct http_gen_s http_gen_t;

http_gen_t *http_gen_init_req(const char *protocol, char* method, const char *url);
http_gen_t *http_gen_init_resp(const char *protocol, int code, const char *message);
void http_gen_destroy(http_gen_t *http_gen);

void http_gen_add_header(http_gen_t *http_gen, const char *name, const char *value);
void http_gen_finish(http_gen_t *http_gen, const char *data, int datalen);

void http_gen_set_disconnect(http_gen_t *http_gen, int disconnect);
int http_gen_get_disconnect(http_gen_t *http_gen);

const char *http_gen_get_data(http_gen_t *http_gen, int *datalen);

void http_gen_show_info(http_gen_t *http_gen);

#endif
