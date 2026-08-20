
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "hal_trace.h"

#include "xplay_platform.h"
#include "xplay_flash.h"

void app_xplay_init(void)
{
    xplay_platform_init();
}
