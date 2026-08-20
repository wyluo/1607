/***************************************************************************
 *
 * Copyright 2015-2022 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/

#if defined(UTILS_ESHELL_EN) && defined(__SYS_AS_MAIN__)

#include <stdio.h>
#include <stdarg.h>
#include "plat_types.h"
#include "string.h"
#include "stdlib.h"
#include "cmsis_os.h"
#include "cmsis.h"
#include "hal_uart.h"
#include "hal_trace.h"
#include "eshell.h"
#include "app_eshell.h"
#include "pmu.h"
#ifdef GPIO_WAKEUP_ENABLE
#include "hal_iomux.h"
#include "hal_gpio.h"
#endif

static void do_reboot(int argc, char *argv[])
{
    eshell_putstring("Now reboot system...\n");
    osDelay(10);
    pmu_reboot();
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_SYSTEM, "reboot", "reboot system", do_reboot);

static void do_shutdown(int argc, char *argv[])
{
    eshell_putstring("Now shut down system...\r\n");
    osDelay(10);
    pmu_shutdown();
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_SYSTEM, "shutdown", "shutdown system", do_shutdown);

static void do_rx_close(int argc, char *argv[])
{
#ifdef UTILS_ESHELL_EN
    eshell_platform_sleep();
#else
    eshell_putstring("warning eshell no open!");
#endif
}
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_SYSTEM, "rx_close", "do eshell platform sleep", do_rx_close);
#endif //UTILS_ESHELL_EN


#ifdef GPIO_WAKEUP_ENABLE
static void eshTriggergpioirqWakeuptesthandler(enum HAL_GPIO_PIN_T pin)
{
    TRACE(0, "pull up pin:%d", pin);
    eshell_platform_wakeup();
}


static void eshTriggergpioirqwakeupset(bool en)
{
    uint32_t i;
    struct HAL_GPIO_IRQ_CFG_T cfg = {0,};
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pin_wakeup_table[] = {
        {HAL_IOMUX_PIN_P3_5, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
    };

    TRACE(0, "%s pull up en:%d", __func__, en);
    cfg.irq_enable = en;
    if (en) {
        cfg.irq_handler = eshTriggergpioirqWakeuptesthandler;
    } else {
        cfg.irq_handler = NULL;
    }
    cfg.irq_debounce = true;
    cfg.irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING;
    cfg.irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE;
    for (i = 0; i < ARRAY_SIZE(pin_wakeup_table); i++){
            hal_gpio_setup_irq((enum HAL_GPIO_PIN_T)pin_wakeup_table[i].pin, &cfg);
        }
}

void eshTriggerGpioIrqWakeupEnable(int argc, char *argv[])
{
    eshTriggergpioirqwakeupset(true);
}

void eshTriggerGpioIrqWakeupDisable(int argc, char *argv[])
{
    eshTriggergpioirqwakeupset(false);
}

#ifdef UTILS_ESHELL_EN
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_SYSTEM, "gpio_wakeup_enable", "enable gpio wakeup eshell thread function", eshTriggerGpioIrqWakeupEnable);
ESHELL_DEF_COMMAND(ESHELL_CMD_GRP_SYSTEM, "gpio_wakeup_disable", "disable gpio wakeup eshell thread function", eshTriggerGpioIrqWakeupDisable);
#endif


#endif