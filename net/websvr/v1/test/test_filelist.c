#include "defs.h"
#include "bwifi_interface.h"
#include "hal_sysfreq.h"
#include "net_system.h"
#include "net_utils.h"
#include "cmsis_os.h"
// #include "env.h"

static int run_flag = 1;

int test_filelist(int argc, char *argv[])
{
    run_flag = 1;
    struct shttpd_ctx	*ctx;
    net_sysfreq_req(NET_SYSFREQ_USER_NET, HAL_CMU_FREQ_208M);
    ctx = shttpd_init(argc, argv);
    CHECK_RET_RETURN(!ctx, -1, "shttpd_init");
    if(argc >= 2) {
        shttpd_set_option(ctx, "root", argv[1]);
        dprt("set root dir %s",argv[1]);
    }
    _shttpd_elog(E_LOG, NULL, "shttpd %s started on port(s) %s, serving %s", VERSION, ctx->options[OPT_PORTS], ctx->options[OPT_ROOT]);

    while (run_flag) {
        shttpd_poll(ctx, 10* 1000);
        osDelay(20);
    }
    shttpd_fini(ctx);
    return (EXIT_SUCCESS);
}

int test_filelist_return(int argc, char *argv[])
{
    run_flag = 0;
    return 0;
}