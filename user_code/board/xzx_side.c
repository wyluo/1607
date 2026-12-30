#include "cmsis_os.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_trace.h"
#include "xzx_side.h"

#define SIDE_PIN                HAL_IOMUX_PIN_P3_4      // GPIO34
#define SAMPLE_MS               10
#define STABLE_CNT              5
#define SAMPLE_MAX              50

uint8_t xzx_side_get(void)
{
    static uint8_t side;
    static bool done;
    struct HAL_IOMUX_PIN_FUNCTION_MAP cfg = {
        SIDE_PIN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE,
    };
    uint32_t level = 0, last = 2, same = 0, i;

    if (done) {
        return side;
    }

    hal_iomux_init(&cfg, 1);
    hal_gpio_pin_set_dir((enum HAL_GPIO_PIN_T)SIDE_PIN, HAL_GPIO_DIR_IN, 0);
    for (i = 0; i < SAMPLE_MAX && same < STABLE_CNT; i++) {
        osDelay(SAMPLE_MS);
        level = !!hal_gpio_pin_get_val((enum HAL_GPIO_PIN_T)SIDE_PIN);
        same = (level == last) ? same + 1 : 1;
        last = level;
    }
    // Pull-down from now on: no leakage through the 1K on the left, no floating pin on the right
    hal_iomux_set_io_pull_select(SIDE_PIN, HAL_IOMUX_PIN_PULLDOWN_ENABLE);

    side = level ? XZX_SIDE_RIGHT : XZX_SIDE_LEFT;
    done = true;
    TRACE(0, "[XZX_SIDE] GPIO34 level=%d -> %s, samples=%d, same=%d", level,
          (side == XZX_SIDE_LEFT) ? "LEFT" : "RIGHT", i, same);
    if (same < STABLE_CNT) {
        TRACE(0, "[XZX_SIDE] WARNING: GPIO34 not stable, last level used");
    }
#ifdef XZX_FORCE_SIDE
    side = XZX_FORCE_SIDE;
    TRACE(0, "[XZX_SIDE] WARNING: debug build, side forced to %s, GPIO34 ignored",
          (side == XZX_SIDE_LEFT) ? "LEFT" : "RIGHT");
#endif
    return side;
}
