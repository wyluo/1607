#include "plat_addr_map.h"
#include "hal_bootmode.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_gpadc.h"
#include "hal_iomux.h"
#include "hal_key.h"
#include "hal_sysfreq.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "cmsis.h"
#include "string.h"
#include "hwtimer_list.h"
#include "tgt_hardware.h"

void hello(int f, int times)
{
    int tick = 0;

    do {
        tick++;
        TRACE(2,"helloworld %d, %d", f, tick);
        hal_sys_timer_delay(MS_TO_TICKS(1000));
        if (tick > times) {
            break;
        }
    } while(1);
}

void gpio_wave_output(void)
{
#define TST_PIN (HAL_IOMUX_PIN_P0_5)

    struct HAL_IOMUX_PIN_FUNCTION_MAP pmap = {
        .pin = TST_PIN,
        .function = HAL_IOMUX_FUNC_AS_GPIO,
        .volt = HAL_IOMUX_PIN_VOLTAGE_VIO,
        .pull_sel = HAL_IOMUX_PIN_NOPULL,
    };

    TRACE(1,"%s", __func__);

    hal_iomux_init(&pmap, 1);

    hal_gpio_pin_set_dir(TST_PIN, HAL_GPIO_DIR_OUT, 0);

    while(1) {
        TRACE(2,"%s: PIN[%d]=1", __func__, TST_PIN);
        hal_gpio_pin_set(TST_PIN);
        hal_sys_timer_delay(MS_TO_TICKS(1000));

        TRACE(2,"%s: PIN[%d]=0", __func__, TST_PIN);
        hal_gpio_pin_clr(TST_PIN);
        hal_sys_timer_delay(MS_TO_TICKS(1000));
    }
}
