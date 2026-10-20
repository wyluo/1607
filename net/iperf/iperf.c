#include "cmsis_os.h"
#include "cmsis.h"

#include "iperf.h"
#include "iperf_api.h"
#include "units.h"
#include "iperf_locale.h"
#include "net.h"
#include "net_system.h"
#include "hal_timer.h"

static uint8_t hook_ref_cnt = 0;

WEAK void custom_iperf_hook(uint8_t init)
{
    TRACE(0,"The weak iperf hook");
}

static void run_iperf(void *arg)
{
    struct iperf_test *test = (struct iperf_test *)arg;

    if (test == NULL) {
        osThreadExit();
        return;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_NET, NET_HIGHEST_FREQ);
    printf("sys freq calc: %d\n", net_sysfreq_get());

    switch (test->role) {
    case 's':
        for (;;) {
            int rc;
            rc = iperf_run_server(test);
            if (rc < 0) {
                iperf_err("error - %s", iperf_strerror(i_errno));
                if (rc < -1) {
                    iperf_err("exiting");
                    iperf_reset_test(test);
                    break;
                }
            }
            iperf_reset_test(test);
            if (!iperf_get_test_repetition(test))
                break;
            osDelay(1 * 1000);
        }
        break;
    case 'c':
        if (iperf_run_client(test) < 0)
            iperf_err("error - %s", iperf_strerror(i_errno));
        break;
    default:
        usage();
        break;
    }

    net_sysfreq_req(NET_SYSFREQ_USER_NET, HAL_CMU_FREQ_32K);
    printf("sys freq calc: %d\n", net_sysfreq_get());

    if (test->hook_enable) {
        hook_ref_cnt--;
        if (hook_ref_cnt == 0) {
            custom_iperf_hook(0);
            test->hook_enable = 0;
        }
    }

    iperf_free_test(test);

    iperf_printf("iperf exit\r\n");
    osThreadExit();
}

int iperf_main(int argc, char *argv[])
{
    int ret;
    struct iperf_test *test;

    test = iperf_new_test();
    if (!test) {
        iperf_errexit("create new test error - %s", iperf_strerror(i_errno));
    }
    iperf_defaults(test); /* sets defaults */
    ret = iperf_parse_arguments(test, argc, argv);
    if (ret < 0) {
        iperf_err("parameter error - %s", iperf_strerror(i_errno));
        usage_long();
        return -1;
    }
    if (ret == 0)
        return 0;

    iperf_parse_hook_param(test, argc, argv);
    if (test->hook_enable) {
        custom_iperf_hook(1);
        hook_ref_cnt++;
    }

    osThreadDef_t thread_def = {0};
    thread_def.pthread = (os_pthread)run_iperf;
    if (test->role == 's')
        thread_def.attr.name = "iperf_s";
    else
        thread_def.attr.name = "iperf_c";
    thread_def.attr.stack_size = 4096;
    thread_def.attr.priority = IPERF_TASK_PRI;
    if (!osThreadCreate(&thread_def, test)) {
        iperf_err("create iperf thread fail");
        if (test->hook_enable) {
            hook_ref_cnt--;
            if (hook_ref_cnt == 0) {
                custom_iperf_hook(0);
                test->hook_enable = 0;
            }
        }
        return -1;
    }
    return 0;
}
