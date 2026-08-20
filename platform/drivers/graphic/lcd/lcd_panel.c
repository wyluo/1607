/***************************************************************************
 *
 * Copyright 2015-2024 BES.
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
/**
 * LCD panel board init/un-init interfaces.
 */

#include <stdio.h>
#include "string.h"
#include "lcdc_fb.h"
#include "lcdc.h"
#include "hal_dsi.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_timer.h"
#include "hal_cmu.h"
#include "hal_trace.h"
#include "hal_lcdc.h"
#include "hal_lcdc_qspi.h"
#include "hal_psc.h"
#include "hal_location.h"
#include "lpcmd.h"

#include "lcd_conf.h"
#include "lcd_cmds.h"

#ifdef CONFIG_LCDC_QSPI
#define lcd_send_cmd_data   hal_lcdc_qspi_send_command_data
#define lcd_send_cmd_list   hal_lcdc_qspi_send_command_list
#define lcd_send_cmd        hal_lcdc_qspi_send_command
#define lcd_read_cmd        hal_lcdc_qspi_read_command
#elif defined(CONFIG_LCDC_DSI)
#ifdef CONFIG_LCDC_USE_DSI1
static enum HAL_DSI_ID_E dsi_id = HAL_DSI_ID_1;
#else
static enum HAL_DSI_ID_E dsi_id = HAL_DSI_ID_0;
#endif
#define lcd_send_cmd_data(...)   hal_dsi_send_cmd_data(dsi_id, ##__VA_ARGS__)
#define lcd_send_cmd_list(...)   hal_dsi_send_cmd_list(dsi_id, ##__VA_ARGS__)
#define lcd_send_cmd(...)        hal_dsi_send_cmd(dsi_id, ##__VA_ARGS__)
#define lcd_read_cmd(...)        hal_dsi_read_cmd(dsi_id, ##__VA_ARGS__)
#else
#error "Must define CONFIG_LCDC_DSI or CONFIG_LCDC_QSPI for graphics driver."
#endif

#define LCD_INFO(...)  TR_INFO( TR_MOD(TEST), "[LCD]"  __VA_ARGS__)

void lcd_set_disp_area(int x, int y, int w, int h)
{
    uint16_t hstart = 14 + x;
    uint16_t hend = hstart + w - 1;
    uint16_t vstart = y;
    uint16_t vend = vstart + h - 1;

#ifdef CONFIG_LCDC_DSI
    hal_dsi_reset(dsi_id, w);
#endif
    lcd_send_cmd_data(0x2a, 4, hstart >> 8, hstart & 0xff, hend >> 8, hend & 0xff);
    lcd_send_cmd_data(0x2b, 4, vstart >> 8, vstart & 0xff, vend >> 8, vend & 0xff);
}

int lcd_get_status(int flag)
{
    lpcmd_node_t cmds[] = { //{ 0xFE, 1, LPCMD_TYPE_WRITE, { 0x00 } },
                              { 0x0A, 1, LPCMD_TYPE_READ, { 0x0 } } };

    lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), flag);
    LCD_INFO("[lcd] panel status register = 0x%x\n", cmds[0].params[0]);
    return cmds[0].params[0];
}

void lcd_enter_idle_mode(void)
{
    lpcmd_node_t cmds[] = { { 0xFF, 1, LPCMD_TYPE_WRITE, { 0x10 } },
                            { 0xFB, 1, LPCMD_TYPE_WRITE, { 0x01 } },
                            { 0x39, 0, LPCMD_TYPE_WRITE, { 0x0 } },
                            { 0x51, 1, LPCMD_TYPE_WRITE, { 128 } }};

    lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
    if (0x9c == lcd_get_status(LPCMDS_BLOCK)) {
        LCD_INFO("[lcd] enter idle mode failed, will retry 1 times.");
        lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
    }
    LCD_INFO("[lcd] lcd enter idle mode, current power = %d\n",
        cmds[3].params[0]);
}

void lcd_exit_idle_mode(void)
{
    lpcmd_node_t cmds[] = { { 0xFF, 1, LPCMD_TYPE_WRITE, { 0x10 } },
                            { 0xFB, 1, LPCMD_TYPE_WRITE, { 0x01 } },
                            { 0x38, 0, LPCMD_TYPE_WRITE, { 0x0 } },
                            { 0x51, 1, LPCMD_TYPE_WRITE, { 128} } };

    lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
    if (0xdc == lcd_get_status(LPCMDS_BLOCK)) {
        LCD_INFO("[lcd] exit idle mode failed, will retry 1 times.");
        lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
    }

    LCD_INFO("[lcd] lcd exit idle mode, current power = %d\n",
        cmds[3].params[0]);
}

void lcd_enter_standby_mode(void)
{
    lpcmd_node_t cmds[] = { //{ 0xFE, 1, LPCMD_TYPE_WRITE, { 0x00 } },
                                    { 0x51, 1, LPCMD_TYPE_WRITE, { 0x0 } },
                                    { 0x28, 0, LPCMD_TYPE_WRITE, { 0x0 } },
                                    { 0x10, 0, LPCMD_TYPE_WRITE, { 0x0 } },
                                  };

    lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds),
                          LPCMDS_NONBLOCK);
    LCD_INFO("[lcd] lcd enter deep standby\n");
    while (0x88 != lcd_get_status(LPCMDS_BLOCK)) {
        LCD_INFO("[lcd] enter deep mode failed, will retry 1 times.");
        lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds),
                              LPCMDS_NONBLOCK);
    }
}

void lcd_exit_standby_mode(void)
{
    lpcmd_node_t cmds[] = { //{ 0xFE, 1, LPCMD_TYPE_WRITE, { 0x00 } },
                                    { 0x51, 1, LPCMD_TYPE_WRITE, { 0xff } },
                                    { 0x11, 0, LPCMD_TYPE_WRITE, { 0x0 } },
                                    { 6, 0, LPCMD_TYPE_DELAY, { 0x0 } },
                                    { 0x29, 0, LPCMD_TYPE_WRITE, { 0x0 } },
                                  };

    lpcmds_clear_buffer();
    lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
    LCD_INFO("[lcd] lcd exit deep standby\n");
    /* direct flush just can do from task for exit deepsleep*/
    lpcmds_flush();

    while (0x9c != lcd_get_status(LPCMDS_BLOCK|LPCMDS_FLUSH)) {
        LCD_INFO("[lcd] exit deep mode failed, will retry 1 times.");
        lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
        lpcmds_flush();
    }
}

void lcd_set_brightness(uint8_t val)
{
    lpcmd_node_t cmds[] = {
        { 0x51, 1, LPCMD_TYPE_WRITE, {val} },
    };
    lpcmds_register_cmds(cmds, ARRAY_SIZE(cmds), LPCMDS_NONBLOCK);
}

static void lcd_power_up(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {LCD_RST_PIN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    LCD_INFO("Set LCD pins ...");

#ifdef LCD_LED_PIN
    pinmux[0].pin = LCD_LED_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_LED_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_LED_PIN);
    LCD_INFO("LED_PIN:%d ",LCD_LED_PIN);
#endif

#ifdef LCD_1V8_PIN
    pinmux[0].pin = LCD_1V8_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_1V8_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_1V8_PIN);
    LCD_INFO("1V8_PIN:%d ",LCD_1V8_PIN);
#endif

#ifdef LCD_2V8_PIN
    pinmux[0].pin = LCD_2V8_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_2V8_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_2V8_PIN);
    LCD_INFO("2V8_PIN:%d ",LCD_2V8_PIN);
#endif

#ifdef LCD_3V3_PIN
    pinmux[0].pin = LCD_3V3_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_3V3_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_3V3_PIN);
    LCD_INFO("3V3_PIN:%d ",LCD_3V3_PIN);
#endif

    pinmux[0].pin = LCD_RST_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_RST_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_RST_PIN);
    LCD_INFO("RST_PIN:%d ",LCD_RST_PIN);
#ifdef LCD_RST_PIN2
    pinmux[0].pin = LCD_RST_PIN2;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_RST_PIN2, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_RST_PIN2);
    LCD_INFO("RST_PIN2:%d ",LCD_RST_PIN2);
#endif
    hal_sys_timer_delay(MS_TO_TICKS(100));
    hal_gpio_pin_clr(LCD_RST_PIN);
#ifdef LCD_RST_PIN2
    hal_gpio_pin_clr(LCD_RST_PIN2);
#endif
    hal_sys_timer_delay(MS_TO_TICKS(20));
    hal_gpio_pin_set(LCD_RST_PIN);
#ifdef LCD_RST_PIN2
    hal_gpio_pin_set(LCD_RST_PIN2);
#endif
    hal_sys_timer_delay(MS_TO_TICKS(100));
    LCD_INFO("Reset panel: %s", LCD_NAME);
}

POSSIBLY_UNUSED
static int lcd_read_id(uint32_t *id)
{
    int ret = 0;
    uint8_t *ids = (uint8_t *)id;
    memset(id, 0, sizeof(uint32_t));
    ret = lcd_read_cmd(0xda, &ids[0], 1);
    if (ret < 0)
        return -1;
    ret = lcd_read_cmd(0xdb, &ids[1], 1);
    if (ret < 0)
        return -1;
    ret = lcd_read_cmd(0xdc, &ids[2], 1);
    if (ret < 0)
        return -1;
    return 0;
}

POSSIBLY_UNUSED
static int lcd_read_status(uint8_t *st)
{
    int ret = 0;
    ret = lcd_read_cmd(0x0a, st, 1);
    if (ret < 0)
        return -1;
    return 0;
}

static void lcd_panel_init(void)
{
    uint32_t id;
    uint8_t st;
    struct lcd_command *cmds = lcd_init_cmds;
    int count = sizeof(lcd_init_cmds) / sizeof(struct lcd_command);

    lcd_read_status(&st);
    lcd_read_id(&id);
    LCD_INFO("LCD [%s]: status %02x, id %06x", LCD_NAME, st, id);

    for (int i = 0; i < count; i++) {
        if (cmds[i].param_cnt > 0)
            lcd_send_cmd_list(cmds[i].cmd, cmds[i].param_cnt, cmds[i].param_data);
        else
            lcd_send_cmd(cmds[i].cmd);
        if (cmds[i].delay_ms > 0)
            hal_sys_timer_delay(MS_TO_TICKS(cmds[i].delay_ms));
    }

    LCD_INFO("LCD [%s] is initialized.", LCD_NAME);
}

#if defined(PROGRAMMER) && defined(CONFIG_LCDC_DSI)
void hal_dsi_send_hscmd(enum HAL_DSI_ID_E id, uint8_t cmd);

static void dsi_programmer_test(void)
{
#define DSI_TST_CMD 0x29
    LCD_INFO("[%s]: \n", __func__);
    lcd_send_cmd(DSI_TST_CMD);
    osDelay(1);
    hal_dsi_send_hscmd(dsi_id, DSI_TST_CMD);
}

#define DSI_PROGRAMMER_TEST_START() dsi_programmer_test();
#define DSI_PROGRAMMER_TEST_STOP() {for(;;);}
#endif

#if defined(CONFIG_CLKP_REPAIR_GPIO) && (CONFIG_CLKP_REPAIR_GPIO != 0xff)
static void dsi_clkp_repair_gpio(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] =
    {
        {CONFIG_CLKP_REPAIR_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(CONFIG_CLKP_REPAIR_GPIO, HAL_GPIO_DIR_OUT, 0);
    hal_dsi_start_hs_clock(dsi_id);
    hal_sys_timer_delay(US_TO_TICKS(1));
    hal_gpio_pin_set_dir(CONFIG_CLKP_REPAIR_GPIO, HAL_GPIO_DIR_IN, 0);
}
#endif

int board_lcd_initialize(void)
{
    LCD_INFO("[%s]: Start", __func__);

#ifdef CONFIG_LCDC_QSPI
    uint8_t cfmt = (CONFIG_LCDC_FB_BPP == 16) ? LCDC_QSPI_RGB565 : LCDC_QSPI_RGB888;
    LCD_INFO("init QSPI interface ...");
    hal_lcdc_qspi_initialize(cfmt, LCDC_QSPI_4LINE);

#elif defined(CONFIG_LCDC_DSI)
#ifdef CONFIG_DSI_VIDEO_MODE
    uint8_t mode = DSI_VIDEO_MODE;
#else
    uint8_t mode = DSI_COMMAND_MODE;
#endif
#ifdef CONFIG_DSI_2LANE_MODE
    uint8_t lane = DSI_LANE_2;
#else
    uint8_t lane = DSI_LANE_1;
#endif
    uint8_t cfmt = (CONFIG_LCDC_FB_BPP == 16) ? DSI_RGB565 : DSI_RGB888;
    LCD_INFO("init DSI interface ...");
    hal_dsi_init(dsi_id, LCD_WIDTH, mode, lane, cfmt);
#if defined(CONFIG_CLKP_REPAIR_GPIO) && (CONFIG_CLKP_REPAIR_GPIO != 0xff)
    dsi_clkp_repair_gpio();
#endif
#endif

#if defined(PROGRAMMER) && defined(CONFIG_LCDC_DSI)
    DSI_PROGRAMMER_TEST_START();
#else /* !PROGRAMMER */
    /* LCD panel power-on and initialize */
    lcd_power_up();
    lcd_panel_init();
#endif

    hal_sys_timer_delay(MS_TO_TICKS(100));

#ifdef CONFIG_LCDC_DSI
    LCD_INFO("start DSI interface");
    hal_dsi_start(dsi_id);
#endif
    LCD_INFO("[%s]: Done", __func__);

#if defined(PROGRAMMER) && defined(CONFIG_LCDC_DSI)
    DSI_PROGRAMMER_TEST_STOP();
#endif
  return OK;
}

void board_lcd_uninitialize(void)
{
  /* display off */
  lcdc_exit_lowpower();
  lcd_enter_standby_mode();
  hal_sys_timer_delay(MS_TO_TICKS(10));
}

