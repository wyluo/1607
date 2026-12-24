#include "hal_iomux.h"
#include "hal_key.h"
#include "hal_timer.h"
#include "xzx_hook.h"
#include "xzx_key_test.h"

// Click events are sent some time after the key is released: swallow these too after the test
#define SWALLOW_AFTER_STOP_MS   1000

static volatile bool s_running;
static volatile bool s_draining;
static volatile uint8_t s_count;
static uint32_t s_stop_tick;

bool xzx_key_event_hook(uint32_t code, uint8_t event)
{
    if (!(code & HAL_KEY_CODE_PWR)) {
        return false;
    }
    if (s_running) {
        if (event == HAL_KEY_EVENT_DOWN && s_count < 0xFF) {
            s_count++;
        }
        return true;
    }
    if (s_draining) {
        if (hal_sys_timer_get() - s_stop_tick < MS_TO_TICKS(SWALLOW_AFTER_STOP_MS)) {
            return true;
        }
        s_draining = false;
    }
    return false;
}

void xzx_key_test_start(void)
{
    if (!s_running) {
        s_count = 0;
        s_running = true;
    }
}

void xzx_key_test_stop(void)
{
    if (s_running) {
        s_stop_tick = hal_sys_timer_get();
        s_draining = true;
        s_running = false;
    }
}

void xzx_key_test_get(uint8_t out[3])
{
    out[0] = s_running;
    out[1] = hal_pwrkey_pressed();
    out[2] = s_count;
}
