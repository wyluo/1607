/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#include <stdint.h>

#define DIGITAL_REG(a)                        (*(volatile uint32_t *)(a))

void hal_iomux_set_uart0(void)
{
    DIGITAL_REG(0x50060038) &= ~(0xff << 24);
    DIGITAL_REG(0x50060038) |= (0x11 << 24);
}

void hal_iomux_set_uart1(void)
{
    DIGITAL_REG(0x50060008) &= ~(0xff << 16);
    DIGITAL_REG(0x50060008) |= (0x22 << 16);
}

void hal_iomux_set_i2s_mclk(void)
{

}

void hal_iomux_set_i2s_mclk_in(void)
{
    DIGITAL_REG(0x50060058) &= ~(0xf << 24);
    DIGITAL_REG(0x50060058) |= (3 << 24);
}

void hal_iomux_set_i2s0(void)
{
    DIGITAL_REG(0x50060004) &= ~(0xffff << 16);
    DIGITAL_REG(0x50060004) |= 0x1111 << 16;
}

void hal_iomux_set_i2s1(void)
{
    DIGITAL_REG(0x50060008) &= ~(0xffff << 0);
    DIGITAL_REG(0x50060008) |= (0x1111 << 0);
}

void hal_iomux_set_tdm0(void)
{
    hal_iomux_set_i2s0();
}

void hal_iomux_set_tdm1(void)
{
    hal_iomux_set_i2s1();
}

int hal_iomux_tportopen(void)
{
    return 0;
}

int hal_iomux_tportclr(int port)
{
    return 0;
}

int hal_iomux_tportset(int port)
{
    return 0;
}

