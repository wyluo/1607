#include <stdio.h>
#include <stdlib.h>

#include "eplatform_log.h"
#include "comm_slave.h"

comm_slave_t comm_slave;
comm_slave_t *g_comm_slave = &comm_slave;

static int comm_slave_event_callback(comm_slave_event_t event, comm_slave_event_param_t *param)
{
    eplatform_logd("comm_slave_callback:event=%d %s, param=%p", event, comm_slave_event_2_str(event), param);

    return 0;
}

int main(void)
{
    eplatform_logd("slave_rx_test_1");

    comm_slave_open(g_comm_slave, comm_slave_event_callback);

    getch();
    return 0;
}
