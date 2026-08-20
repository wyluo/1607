#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#include "media_log.h"
#include "hal_sysfreq.h"
#ifdef UTILS_ESHELL_EN
#include "eshell.h"

extern int amr_wb_audio_test();
static void do_media_source_test(int argc, char *argv[])
{
    int type = 0;
    if(argc < 2) {
        return;
    }
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_260M);
    type = atoi(argv[1]);
    switch(type) {
        case 1:
        {
            DBG_LOG_I("Test audio[amrwb]");
            amr_wb_audio_test();
        }
        break;

        case 2:
        {

        }
        break;

        default:
        DBG_LOG_W("Do nothing.");
        DBG_LOG_I("Usage: media [1]/[2]");
        break;
    }

}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_NET, "media", "media source test", do_media_source_test);
#endif