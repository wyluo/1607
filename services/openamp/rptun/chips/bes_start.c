#include "../rptun_internel.h"
#include <rptun/rptun.h>
#include "hal_timer.h"
#include "cmsis_os.h"
#include "system_subsys.h"

POSSIBLY_UNUSED static void rptun_ping_cp(void)
{
    while (1) {
        struct rptun_ping_s ping;
        ping.times = 10;
        ping.len = 100;
        ping.ack = 1;
        ping.sleep = 10;
        hal_sys_timer_delay(MS_TO_TICKS(1000));
        rptun_ping_start("cp", &ping);
    }
}

void rptun_board_init(void)
{
    /* rpmsg_demo_start_slave(0, NULL); */
    /* rptun_boot("cp"); */
    /* rptun_ping_cp(); */
}
