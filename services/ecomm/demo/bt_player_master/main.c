#include <stdio.h>
#include <stdlib.h>

#include "eplatform_log.h"
#include "comm_master.h"

int main(void)
{
    eplatform_logd("bt_player_master...");
    bt_player_master_open();

    bt_player_master_test_start_play_file("file:Dream_It_Possible.mp3");

    getch();
    return 0;
}
