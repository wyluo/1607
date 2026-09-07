/*    hw watchdog test    */

#include "hal_wdt.h"

void hw_watchdog_test_stop(void)
{
    hal_wdt_stop(HAL_WDT_ID_0);
}

void hw_watchdog_test_ping(void)
{
    hal_wdt_ping(HAL_WDT_ID_0);
}

void hw_watchdog_start(int seconds)
{
    hal_wdt_set_timeout(HAL_WDT_ID_0, seconds);
    hal_wdt_start(HAL_WDT_ID_0);
}

void hw_watchdog_test(void)
{
    hw_watchdog_test_stop();
    hw_watchdog_start(10);
}

