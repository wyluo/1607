#ifndef _OPT_H_
#define _OPT_H_

#include "common.h"

enum {
	OPT_ROOT, OPT_INDEX_FILES, OPT_PORTS, OPT_DIR_LIST,
	OPT_CGI_EXTENSIONS, OPT_CGI_INTERPRETER, OPT_CGI_ENVIRONMENT,
	OPT_SSI_EXTENSIONS, OPT_AUTH_REALM, OPT_AUTH_GPASSWD,
	OPT_AUTH_PUT, OPT_ACCESS_LOG, OPT_ERROR_LOG, OPT_MIME_TYPES,
	OPT_SSL_CERTIFICATE, OPT_ALIASES, OPT_ACL, OPT_INETD, OPT_UID,
	OPT_CFG_URI, OPT_PROTECT, OPT_SERVICE, OPT_HIDE, OPT_THREADS,
	NUM_OPTIONS
};

 struct opt {
	int	index;		/* Index in shttpd_ctx		*/
	const char *name;		/* Option name in config file	*/
	const char *description;	/* Description			*/
	const char *default_value;	/* Default option value		*/
	int (*setter)(void* ctx, const char *);
};


const struct opt * opt_find(const char *opt_name);
int opt_set(const char *opt, const char *val, void* userdata);
int opt_get_index(const char* opt);
int opt_is_true(const char *str);

extern const struct opt known_options[];

#endif // _OPT_H_
