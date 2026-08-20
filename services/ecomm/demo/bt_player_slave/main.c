#include <stdio.h>
#include <stdlib.h>

#include "eplatform_log.h"
#include "comm_slave.h"

int main(void)
{
    eplatform_logd("bt_player_slave...");

    bt_player_slave_open();

    getch();
    return 0;
}
