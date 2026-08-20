#include <stdio.h>
#include <stdlib.h>

#include "eplatform_log.h"
#include "comm_master.h"

comm_master_t comm_master;
comm_master_t *g_comm_master = &comm_master;

static int comm_master_event_callback(comm_master_event_t event, comm_master_event_param_t *param)
{
    eplatform_logd("comm_master_callback:event=%d %s, param=%p", event, comm_master_event_2_str(event), param);

    return 0;
}

int main(void)
{
    eplatform_logd("master_tx_test_1");

    comm_master_open(g_comm_master, comm_master_event_callback);

    while (1) {
        comm_master_send_test_cmd(g_comm_master);
        comm_master_send_test_stream(g_comm_master);
    }

    getch();
    return 0;
}
