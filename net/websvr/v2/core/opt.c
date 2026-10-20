#include "opt.h"
#include "log.h"
#include "debug.h"
#include <stdio.h>


extern int set_ports(void *_ctx, const char *p);
extern int set_alog(void *_ctx, const char *path);
extern int set_elog(void *_ctx, const char *path);
extern int set_cfg_uri(void *_ctx, const char *uri);
extern int set_workers(void *_ctx, const char *value);

const struct opt known_options[] = {
	{OPT_ROOT, "root", "\tWeb root directory", ".", NULL},
	{OPT_INDEX_FILES, "index_files", "Index files", INDEX_FILES, NULL},
	{OPT_PORTS, "ports", "set_ports", LISTENING_PORTS, set_ports},
	{OPT_DIR_LIST, "dir_list", "Directory listing", "yes", NULL},
	{OPT_CFG_URI, "cfg_uri", "set_cfg_uri", NULL, set_cfg_uri},
	{OPT_PROTECT, "protect", "URI to htpasswd mapping", NULL, NULL},
	{OPT_SSI_EXTENSIONS, "ssi_ext",	"SSI extensions", SSI_EXT, NULL},
	{OPT_ACCESS_LOG, "access_log", "set_alog", NULL, set_alog},
	{OPT_ERROR_LOG, "error_log", "set_elog", NULL, set_elog},
	{OPT_MIME_TYPES, "mime_types", "Additional mime types list", NULL,NULL},
	{OPT_ALIASES, "aliases", "Path=URI mappings", NULL, NULL},
#if !defined(NO_THREADS)
	{OPT_THREADS, "threads", "set_workers", "1", set_workers},
#endif /* !NO_THREADS */
	{-1, NULL, NULL, NULL, NULL}
};

const struct opt * opt_find(const char *opt_name) {
	int	i;
	for (i = 0; known_options[i].name != NULL; i++) {
		if (!strcmp(opt_name, known_options[i].name)) {
			return (known_options + i);
		}
	}
	_shttpd_elog(E_FATAL, NULL, "no such option: [%s]", opt_name);
	/* UNREACHABLE */
	return (NULL);
}

int opt_get_index(const char* opt) {
	const struct opt *o = opt_find(opt);
    CHECK_RET_RETURN(o == NULL,  -1, "opt_find");
    return o->index;
}

int opt_set(const char *opt, const char *val, void* userdata) {
	const struct opt *o = opt_find(opt);
    CHECK_RET_RETURN(o == NULL,  -1, "opt_find");
	/* Call option setter first, so it can use both new and old values */
    int ret = 0;
	if (o->setter != NULL) { ret = o->setter(userdata, val); }
    return ret;
}

int opt_is_true(const char *str) {
	static const char *trues[] = {"1", "yes", "true", "jawohl", NULL};
	const char **p;
	for (p = trues; *p != NULL; p++) {
		if (str && !strcmp(str, *p)) { return (TRUE); }
	}
	return (FALSE);
}