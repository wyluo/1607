#ifndef _HTTP_H_
#define _HTTP_H_

#include "common.h"

enum {METHOD_GET, METHOD_POST, METHOD_PUT, METHOD_DELETE, METHOD_HEAD};
enum {HDR_DATE, HDR_INT, HDR_STRING};	/* HTTP header types		*/

struct http_header {
	int		len;		/* Header name length		*/
	int		type;		/* Header type			*/
	int		offset;		/* Value placeholder		*/
	const char	*name;		/* Header name			*/
};

typedef struct {
	const char	*extension;
	int		ext_len;
	const char	*mime_type;
} builtin_mime_types_t;

int url_decode(const char *src, int src_len, char *dst, int dst_len);
int get_headers_len(const char *buf, int buflen);
void remove_double_dots(char *s);
time_t date_to_epoch(const char *s);
void parse_headers(const char *s, int len, struct headers *parsed);
void get_mime_type(char* opt_mime_type, const char *uri, int len, struct vec *vec);
const char *is_alias(char* alias, const char *uri, struct vec *a_uri, struct vec *a_path);

extern const struct http_header http_headers[];
extern const struct vec _shttpd_known_http_methods[];
extern const builtin_mime_types_t builtin_mime_types[];

#endif // _HTTP_H_