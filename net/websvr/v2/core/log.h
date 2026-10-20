#ifndef _LOG_H_
#define _LOG_H_

#include <stdio.h>
#include "conn.h"

void _shttpd_elog(int flags, struct conn *c, const char *fmt, ...);
void _shttpd_log_access(FILE *fp, const struct conn *c);
int open_log_file(FILE **fpp, const char *path);

#endif // _LOG_H_