#include "defs.h"
#include "func_map_env.h"
#include "debug.h"
#include "log.h"

int test_filelist(int argc, char *argv[])
{
	struct shttpd_ctx	*ctx;
	ctx = shttpd_open(argc, argv);
	CHECK_RET_RETURN(!ctx, -1, "shttpd_open");
	_shttpd_elog(E_LOG, NULL, "shttpd %s started on port(s) %s, serving %s", VERSION, ctx->options[OPT_PORTS], ctx->options[OPT_ROOT]);
	while (func_map_env_is_running()) { shttpd_poll(ctx, 10 * 1000); }
	shttpd_close(ctx);
	return (EXIT_SUCCESS);
}
