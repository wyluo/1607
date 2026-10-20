#include "defs.h"
#include "debug.h"

int test_init(int argc, char *argv[])
{
	struct shttpd_ctx *ctx;
    ctx = shttpd_open(argc, argv);
    CHECK_RET_RETURN(!ctx, -1, "shttpd_open");

	dprt("shttpd %s started on port(s) %s, serving %s", VERSION, ctx->options[OPT_PORTS], ctx->options[OPT_ROOT]);

	shttpd_close(ctx);
	return (EXIT_SUCCESS);
}



