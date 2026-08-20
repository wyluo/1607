/***************************************************************************
 *
 * Copyright 2015-2023 BES.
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

#include "bsp_test.h"
#include "aiot_generic.h"

extern void i2s_loop_dac_i2s_test(uint8_t channel);

void bes_bsp_test(void)
{
    printf("%s enter\r\n", __func__);

#ifdef GPIO_PERIPH_TEST
    gpio_test();
#endif

#ifdef SPI_PERIPH_TEST
#ifdef W25Q_HW_TEST
    w25q_test();
#else
    spi_test();
#endif
#endif

#ifdef UART_PERIPH_TEST
    uart_test();
#endif

#ifdef TIMER_PERIPH_TEST
    hwtimer_test();
#endif

#ifdef DMA_PERIPH_TEST
    dma_test();
#endif

#ifdef PWM_PERIPH_TEST
#ifdef PWM_BEEP_TEST
    pwm_beep_test();
#else
    pwm_test();
#endif
#endif

#ifdef I2C_PERIPH_TEST
#ifdef DHT10_HW_TEST
    aht10_test();
#else
    i2c_test();
#endif
#endif

#ifdef WATCHDOG_PERIPH_TEST
    watchdog_test();
#endif

#ifdef I2S_PERIPH_TEST
    i2s_loop_dac_i2s_test(2);
#endif

#ifdef ADCKEY_TEST
#endif

#ifdef IR_TEST
#endif

    printf("%s leave\r\n", __func__);
}

APP_FEATURE_INIT(bes_bsp_test);