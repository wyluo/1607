#ifndef _SHTTPD_STRING_H_
#define _SHTTPD_STRING_H_

void _shttpd_strlcpy(register char *, register const char *, size_t);
int	_shttpd_strncasecmp(register const char *, register const char *, size_t);
char *_shttpd_strndup(const char *ptr, size_t len);
char *_shttpd_strdup(const char *str);
int	_shttpd_snprintf(char *buf, size_t len, const char *fmt, ...);
int	_shttpd_match_extension(const char *path, const char *ext_list);

#endif // _SHTTPD_STRING_H_