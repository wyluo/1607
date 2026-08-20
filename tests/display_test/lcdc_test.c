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

#if defined(DISPLAY_TEST_LIB)

#include "stdio.h"
#include "stdlib.h"
#include "string.h"
#include "cmsis.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_timer.h"
#include "hal_gpio.h"
#include "hal_iomux.h"
#include "hal_cache.h"
#include "hal_location.h"
#include "hal_cmu.h"
#include "hal_psc.h"
#include "reg_lcdc.h"
#include "hal_lcdc.h"
#ifdef DISPLAY_TEST_DSI
#include "hal_dsi.h"
#endif
#ifdef DISPLAY_TEST_QSPI
#include "hal_lcdc_qspi.h"
#endif

#include "display_test.h"

#ifdef TEST_LCD_NR320X320
#define DISPLAY_NR320x320 /* resolution 320x320 for test, on RM69330 */
#define DISPLAY_RM69330
#elif defined(TEST_LCD_NR240X320)
#define DISPLAY_NR240x320 /* resolution 240x320 for test, on RM69330 */
#define DISPLAY_RM69330
#else
#define DISPLAY_RM69330
//#define DISPLAY_RM69090
//#define DISPLAY_ILI9881C
//#define DISPLAY_GC9503NP
//#define DISPLAY_HX8394F
#endif

#ifdef DISPLAY_TEST_QSPI
#define CONFIG_LCDC_QSPI
#else
#define CONFIG_LCDC_DSI
#define CONFIG_LCDC_USE_DSI0
//#define CONFIG_LCDC_USE_DSI1
//#define CONFIG_LCDC_DUAL_DSI
//#define CONFIG_DSI_VIDEO_MODE
//#define CONFIG_DSI_2LANE_MODE
//#define CONFIG_DSI_4LANE_MODE
#endif

#include "lcd_conf.h"
#include "lcd_cmds.h"

//#define CONFIG_LCD_RGB565

#define LCDC_WIDTH      ((LCD_WIDTH + 15) / 16 * 16)
#define LCDC_HEIGHT     LCD_HEIGHT

#define LCDC_CONST_ALPHA      0x00    /* Transparency by alpha value */
#define LCDC_PIXEL_ALPHA      0x01    /* Transparency by pixel alpha value */

#ifdef CONFIG_LCD_RGB565
#define LCDC_FORMAT     FB_FMT_RGB16_565
#define LCDC_STRIDE     (LCDC_WIDTH * 2)
#else
#define LCDC_FORMAT     FB_FMT_RGB32
#define LCDC_STRIDE     (LCDC_WIDTH * 4)
#endif
#define LCDC_SIZE       (LCDC_STRIDE*LCDC_HEIGHT)

#define LCDC_DEFAULT_BRIGHTNESS         240

#define BOARD_LCDC_HFP                  LCD_HFP
#define BOARD_LCDC_HBP                  LCD_HBP
#define BOARD_LCDC_VFP                  LCD_VFP
#define BOARD_LCDC_VBP                  LCD_VBP
#define BOARD_LCDC_HSYNC                LCD_HSYNC
#define BOARD_LCDC_VSYNC                LCD_VSYNC
#define LCDC_TWCR_TOTALH      (BOARD_LCDC_VSYNC + \
                                    BOARD_LCDC_VBP + \
                                    LCDC_HEIGHT + BOARD_LCDC_VFP - 1)
#define LCDC_TWCR_TOTALW      (BOARD_LCDC_HSYNC + \
                                    BOARD_LCDC_HBP + \
                                    LCDC_WIDTH + BOARD_LCDC_HFP - 1)

#define LCDC_MAX_LAYERS        4

static int layer_id[LCDC_MAX_LAYERS] = {
    LCDC_LAYER_LFORE,
    LCDC_LAYER_LBACK,
    LCDC_LAYER_LTVG,
    LCDC_LAYER_LDEC,
};
static void *layer_buf[LCDC_MAX_LAYERS] = {
    NULL,
    NULL,
    NULL,
    NULL,
};

static uint32_t frame_count = 0; /* frame counter */

#ifdef RTOS
/* semaphore for framedone irq */
static osSemaphoreId_t framedone_irq_sem = NULL;
#else
static bool framedone_irq_get = false;
#endif

/* TE irq */
static int te_gpio_pin = -1;
#ifdef RTOS
static osSemaphoreId_t te_irq_sem = NULL;
#else
static bool te_irq_get = false;
#endif
static uint32_t te_irq_time = 0;
static uint32_t frame_start_time = 0;

#ifdef CONFIG_LCDC_DSI
#ifdef CONFIG_LCDC_USE_DSI1
static enum HAL_DSI_ID_E dsi_id = HAL_DSI_ID_1;
#else
static enum HAL_DSI_ID_E dsi_id = HAL_DSI_ID_0;
#endif
#endif

/******************************** LCD Init ****************************************/

#ifdef CONFIG_LCDC_QSPI
#define lcd_send_cmd_data   hal_lcdc_qspi_send_command_data
#define lcd_send_cmd_list   hal_lcdc_qspi_send_command_list
#define lcd_send_cmd        hal_lcdc_qspi_send_command
#define lcd_read_cmd_data   hal_lcdc_qspi_read_command
#endif

#ifdef CONFIG_LCDC_DSI
#define lcd_send_cmd_data(...)      hal_dsi_send_cmd_data(dsi_id, ##__VA_ARGS__)
#define lcd_send_cmd_list(...)      hal_dsi_send_cmd_list(dsi_id, ##__VA_ARGS__)
#define lcd_send_cmd(...)           hal_dsi_send_cmd(dsi_id, ##__VA_ARGS__)
#define lcd_read_cmd_data(...)      hal_dsi_read_cmd(dsi_id, ##__VA_ARGS__)
#endif

POSSIBLY_UNUSED
static int lcd_read_id(uint32_t *id)
{
    int ret = 0;
    uint8_t *ids = (uint8_t *)id;
    memset(id, 0, sizeof(uint32_t));
    ret = lcd_read_cmd_data(0xda, &ids[0], 1);
    if (ret < 0)
        return -1;
    ret = lcd_read_cmd_data(0xdb, &ids[1], 1);
    if (ret < 0)
        return -1;
    ret = lcd_read_cmd_data(0xdc, &ids[2], 1);
    if (ret < 0)
        return -1;
    return 0;
}

POSSIBLY_UNUSED
static int lcd_read_status(uint8_t *st)
{
    int ret = 0;
    ret = lcd_read_cmd_data(0x0a, st, 1);
    if (ret < 0)
        return -1;
    return 0;
}

static int lcd_panel_init(void)
{
    uint8_t lcd_status = 0;
    uint32_t lcd_id = 0;
    struct lcd_command *cmds = lcd_init_cmds;
    int count = sizeof(lcd_init_cmds) / sizeof(struct lcd_command);

    if (lcd_read_status(&lcd_status) < 0) {
        DISP_LOG("Failed to read LCD power status.");
        return -1;
    }
    DISP_LOG("LCD power status: %02x", lcd_status);

    if (lcd_read_id(&lcd_id) < 0) {
        DISP_LOG("Failed to read LCD id.");
        return -1;
    }
    DISP_LOG("LCD id: 0x%06x", lcd_id);

    for (int i = 0; i < count; i++) {
        if (cmds[i].param_cnt > 0)
            lcd_send_cmd_list(cmds[i].cmd, cmds[i].param_cnt, cmds[i].param_data);
        else
            lcd_send_cmd(cmds[i].cmd);
        if (cmds[i].delay_ms > 0)
            hal_sys_timer_delay(MS_TO_TICKS(cmds[i].delay_ms));
    }

    DISP_LOG("LCD [%s] is initialized.", LCD_NAME);
    return 0;
}


static int lcd_init(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {(enum HAL_IOMUX_PIN_T)LCD_RST_PIN, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
#ifdef SIMU
    return 0;
#endif

#ifdef LCD_LED_PIN
    pinmux[0].pin = LCD_LED_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_LED_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_LED_PIN);
#endif
#ifdef LCD_1V8_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)LCD_1V8_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_1V8_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_1V8_PIN);
#endif
#ifdef LCD_2V8_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)LCD_2V8_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_2V8_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_2V8_PIN);
#endif
#ifdef LCD_3V3_PIN
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)LCD_3V3_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_3V3_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_3V3_PIN);
#endif
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)LCD_RST_PIN;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_RST_PIN, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_RST_PIN);
#ifdef LCD_RST_PIN2
    pinmux[0].pin = (enum HAL_IOMUX_PIN_T)LCD_RST_PIN2;
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));
    hal_gpio_pin_set_dir(LCD_RST_PIN2, HAL_GPIO_DIR_OUT, 0);
    hal_gpio_pin_set(LCD_RST_PIN2);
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

    return lcd_panel_init();
}

static void lcd_power_off(void)
{
     hal_gpio_pin_clr(LCD_RST_PIN);
     hal_sys_timer_delay(MS_TO_TICKS(100));
}

#define LCD_SLEEP_IN    0x10
#define LCD_SLEEP_OUT   0x11
#define LCD_DISPLAY_OFF 0x28
#define LCD_DISPLAY_ON  0x29

POSSIBLY_UNUSED
static void lcd_sleep_in(void)
{
    lcd_send_cmd(LCD_SLEEP_IN);
    hal_sys_timer_delay_us(10000);
}

POSSIBLY_UNUSED
static void lcd_sleep_out(void)
{
    lcd_send_cmd(LCD_SLEEP_OUT);
    hal_sys_timer_delay_us(10000);
}

POSSIBLY_UNUSED
static void lcd_display_on(void)
{
    lcd_send_cmd(LCD_DISPLAY_ON);
    hal_sys_timer_delay_us(10000);
}

static void lcd_display_off(void)
{
    lcd_send_cmd(LCD_DISPLAY_OFF);
    hal_sys_timer_delay_us(10000);
}

static uint8_t new_brightness = LCDC_DEFAULT_BRIGHTNESS;
static uint8_t now_brightness = LCDC_DEFAULT_BRIGHTNESS;

static void lcd_set_brightness(uint8_t brightness)
{
    lcd_send_cmd_data(0x51, 0x1, brightness, 0x0, 0x0, 0x0);
    hal_sys_timer_delay_us(10);
}

static void lcd_update_brightness(void)
{
    if (new_brightness == now_brightness)
        return;
    now_brightness = new_brightness;
    lcd_set_brightness(now_brightness);
}

/*********************************** LCDC control **************************************/

#define LAYER_DMA_IRQ0      (1 << 31)
#define LAYER_DMA_IRQ1      (1 << 30)
#define LAYER_GRA_IRQ0      (1 << 27)
#define LAYER_GRA_IRQ1      (1 << 26)
#define LAYER_TVG_IRQ0      (1 << 11)
#define LAYER_TVG_IRQ1      (1 << 10)
#define LAYER_IRQS          (LAYER_DMA_IRQ0 | LAYER_DMA_IRQ1 | LAYER_GRA_IRQ0 | LAYER_GRA_IRQ1 | LAYER_TVG_IRQ0 | LAYER_TVG_IRQ1)

static void lcdc_isr(void)
{
    uint32_t used_us;
    uint32_t irqstat = hal_lcdc_get_irqstat();
#ifdef CONFIG_LCDC_DSI
    uint32_t dsistat = hal_dsi_get_irqstate(dsi_id);
    uint32_t dsiflags = hal_dsi_get_unov_flags(dsi_id);
    DISP_DBG("lcdc irq 0x%08x, dsi irq 0x%08x, dsi flags 0x%08x", irqstat, dsistat, dsiflags);
#else
    DISP_LOG("lcdc irq %08x", irqstat);
    hal_lcdc_qspi_cs_sel(false);
#endif
    if (hal_lcdc_irq_is_framedone(irqstat)) {
        hal_lcdc_framedone_irqstat_clr();
        if (irqstat & LAYER_IRQS) {
            used_us = FAST_TICKS_TO_US(hal_fast_sys_timer_get()-frame_start_time);
            DISP_DBG("frame %u, start -> framedone irq, %uus",
                        frame_count, used_us);
#ifdef RTOS
            osSemaphoreRelease(framedone_irq_sem);
#else
            framedone_irq_get = true;
#endif
        }
    }
}

static int lcdc_wait_framedone_irq(void)
{
    DISP_DBG("wait for framedone irq...");
#ifdef RTOS
    if (framedone_irq_sem)
        return osSemaphoreAcquire(framedone_irq_sem, 500);
#else
    uint32_t start = hal_sys_timer_get();
    while (!framedone_irq_get && TICKS_TO_MS(hal_sys_timer_get()-start) < 500)
        hal_sys_timer_delay_us(100);
    framedone_irq_get = false;
    if (TICKS_TO_MS(hal_sys_timer_get()-start) >= 500)
        return -1;
#endif
    return 0;
}

static void lcdc_irq_init(void)
{
    int irq = hal_lcdc_irqn();
    hal_lcdc_irq_disable();

#ifdef RTOS
    if (!framedone_irq_sem)
        framedone_irq_sem = osSemaphoreNew(1, 0, NULL);
#endif

    NVIC_SetVector((IRQn_Type)irq, (uint32_t) lcdc_isr);
    NVIC_SetPriority((IRQn_Type)irq, IRQ_PRIORITY_NORMAL);
    NVIC_ClearPendingIRQ((IRQn_Type)irq);
    NVIC_EnableIRQ((IRQn_Type)irq);
}

static void lcdc_irq_free(void)
{
    int irq = hal_lcdc_irqn();
    hal_lcdc_irq_disable();

    NVIC_ClearPendingIRQ((IRQn_Type)irq);
    NVIC_DisableIRQ((IRQn_Type)irq);
}

static void te_gpio_irq(enum HAL_GPIO_PIN_T pin)
{
    //DISP_DBG("TE gpio irq");
    te_irq_time = hal_fast_sys_timer_get();
#ifdef RTOS
    if (te_irq_sem)
        osSemaphoreRelease(te_irq_sem);
#else
    te_irq_get = true;
#endif
}

static int lcdc_wait_te_irq(void)
{
    DISP_DBG("wait for TE irq...");
#ifdef SIMU
    return 0;
#endif

#ifdef RTOS
    if (FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - te_irq_time) <= 5)
        return 0;

    if (te_irq_sem) {
        if (osSemaphoreGetCount(te_irq_sem) == 1)
            osSemaphoreAcquire(te_irq_sem, osWaitForever);
        return osSemaphoreAcquire(te_irq_sem, 100);
    }
#else
    if (FAST_TICKS_TO_MS(hal_fast_sys_timer_get() - te_irq_time) <= 5) {
        te_irq_get = false;
        return 0;
    }

    uint32_t start = hal_sys_timer_get();
    while (!te_irq_get && TICKS_TO_MS(hal_sys_timer_get()-start) < 100)
        hal_sys_timer_delay_us(10);
    te_irq_get = false;
    if (TICKS_TO_MS(hal_sys_timer_get()-start) >= 100)
        return -1;
#endif
    return 0;
}

static void lcdc_te_irq_init(void)
{
    static const struct HAL_GPIO_IRQ_CFG_T gpiocfg = {
        .irq_enable = true,
        .irq_debounce = false,
        .irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING,
        .irq_handler = te_gpio_irq,
        .irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE,
    };

#ifdef RTOS
    if (!te_irq_sem)
        te_irq_sem = osSemaphoreNew(1, 0, NULL);
#endif

    te_gpio_pin = (enum HAL_GPIO_PIN_T)hal_iomux_get_dsi_te_pin();

    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] =
    {
        {(enum HAL_IOMUX_PIN_T)te_gpio_pin, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));

    hal_gpio_pin_set_dir(te_gpio_pin, HAL_GPIO_DIR_IN, 0);
    hal_gpio_setup_irq(te_gpio_pin, &gpiocfg);
}

static void lcdc_te_irq_free(void)
{
    static const struct HAL_GPIO_IRQ_CFG_T gpiocfg = {
        .irq_enable = false,
        .irq_debounce = false,
        .irq_polarity = HAL_GPIO_IRQ_POLARITY_HIGH_RISING,
        .irq_handler = NULL,
        .irq_type = HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE,
    };

    hal_gpio_setup_irq(te_gpio_pin, &gpiocfg);
}

static void lcdc_hal_init(void)
{
    hal_lcdc_disp_pn_reset();

#ifdef CONFIG_LCDC_DSI
    hal_lcdc_stby_vsync_set(0x240, 1, 5);
    hal_lcdc_porch_vsync_set(32, 32, 10);
    hal_lcdc_pix_vsync_set(30, 31);

    /* Configure LCDC_BFPCR */
    hal_lcdc_bgl_hporch_set(BOARD_LCDC_HBP, BOARD_LCDC_HFP);
    hal_lcdc_bgl_vporch_set(BOARD_LCDC_VBP, BOARD_LCDC_VFP);

    /* Configure LCDC_TWCR */
    hal_lcdc_bgl_vhtotal_set(LCDC_TWCR_TOTALW, LCDC_TWCR_TOTALH);
#endif /* CONFIG_LCDC_DSI */

    /* Layer SPU */
#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_lsize(LCDC_LAYER_SPU, LCD_WIDTH-1, LCD_HEIGHT-1);
#else
    hal_lcdc_lsize(LCDC_LAYER_SPU, LCD_WIDTH, LCD_HEIGHT);
#endif
    hal_lcdc_lcolor(LCDC_LAYER_SPU, 0);
    hal_lcdcl_enable(LCDC_LAYER_SPU, true);

    /* Initialize all lcdc layers */
    for (int i = 0; i < LCDC_MAX_LAYERS; i++) {
        hal_lcdc_lsize(layer_id[i], LCD_WIDTH, LCD_HEIGHT);
        hal_lcdc_lpitch(layer_id[i], LCDC_STRIDE);
        hal_lcdc_lzoom_set(layer_id[i], LCDC_WIDTH, LCDC_HEIGHT);
#ifdef CONFIG_LCDC_QSPI
        hal_lcdc_sponscreen_set(layer_id[i], 0, 0);
#else
        hal_lcdc_sponscreen_set(layer_id[i], 1, 1);
#endif
        if (layer_id[i] == LCDC_LAYER_LDEC) {
            hal_lcdc_dec_set_color_format(LCDC_DEC_ARGB);
        } else {
            hal_lcdc_lpfc_fmt(layer_id[i], LCDC_FORMAT);
            hal_lcdc_lpfc_ltransp(layer_id[i], LCDC_CONST_ALPHA, 0);
            if (layer_id[i] == LCDC_LAYER_LFORE)
                hal_lcdc_select_top(layer_id[i]);
        }
        hal_lcdcl_enable(layer_id[i], false);
    }

    /* Layer Writeback */
    hal_lcdc_lsize(LCDC_LAYER_LWB, LCDC_WIDTH, LCDC_HEIGHT);
    hal_lcdc_lpitch(LCDC_LAYER_LWB, LCDC_STRIDE);
    hal_lcdc_lpfc_fmt(LCDC_LAYER_LWB, LCDC_FORMAT);
    hal_lcdcl_enable(LCDC_LAYER_LWB, false);

    hal_lcdc_smpn_enable();
#ifdef CONFIG_LCD_RGB565
    hal_lcdc_smpn_mode_set(5);
#else
    hal_lcdc_smpn_mode_set(3);
#endif

#ifdef CONFIG_LCDC_DSI
    hal_lcdc_disp_mem_enable(true);
#endif

    hal_lcdc_panelpath_dmatrans_trigger_enable(LCDC_LAYER_LFORE, true);

    hal_lcdc_set_sync_line_pixs(5);
    hal_lcdc_set_sync_lines(0);

    hal_lcdc_smpn_vsync_delaymode_set(1);

    hal_lcdc_disp_extra_delay(0);
    hal_lcdc_sl_dmaburst_length_set(0x0f);
    hal_lcdc_ol_dmaburst_length_set(8);

    /* Configure dither */
    hal_lcdc_dither_s4x8(true);
    hal_lcdc_dither(false, 1, 0, 0, 0);

#ifdef CONFIG_LCDC_DSI
#ifdef CONFIG_LCD_RGB565
    hal_lcdc_disp_color_fmt(DSI_RGB565);
#else
    hal_lcdc_disp_color_fmt(DSI_RGB888);
#endif
    /* Configure dsi byte order as rgb */
    hal_lcdc_disp_dsi_data_swap(DSI_BD_RGB);
#endif /* CONFIG_LCDC_DSI */

#if defined(CHIP_BEST1600) || defined(CHIP_BEST1700)
    /* Configure enable axi bus arbiter fast mode */
    hal_lcdc_axifastmode_enable(true);
#endif

    hal_lcdc_disp_avsync_trigger_disable(true);
    hal_lcdc_disp_svsync_trigger_disable(true);

}

void lcdc_test_layer_init(uint8_t layerno, void *buf)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    if (!buf)
        return;

    hal_lcdcl_enable(layer_id[layerno], false);

    memset(buf, 0, LCDC_SIZE);
    hal_lcdc_lstartaddr(layer_id[layerno], ADDR_CPU_TO_DEV((uint32_t)buf));

    layer_buf[layerno] = buf;

    hal_lcdcl_enable(layer_id[layerno], true);

    DISP_LOG("layer %d enabled.", layerno);
}

void lcdc_test_init(void)
{
#ifdef CONFIG_LCDC_QSPI
#ifdef CONFIG_LCD_RGB565
    hal_lcdc_qspi_initialize(LCDC_QSPI_RGB565, LCDC_QSPI_4LINE);
#else
    hal_lcdc_qspi_initialize(LCDC_QSPI_RGB888, LCDC_QSPI_4LINE);
#endif
#endif

#ifdef CONFIG_LCDC_DSI
#ifdef CONFIG_LCD_RGB565
    hal_dsi_init(dsi_id, LCD_WIDTH, DSI_COMMAND_MODE, DSI_LANE_1, DSI_RGB565);
#else
    hal_dsi_init(dsi_id, LCD_WIDTH, DSI_COMMAND_MODE, DSI_LANE_1, DSI_RGB888);
#endif
#endif

    /* Initialize LCD panel */
    if (lcd_init() != 0) {
        /* Try again */
#ifdef CONFIG_LCDC_DSI
        hal_dsi_reset(dsi_id, LCD_WIDTH);
        hal_sys_timer_delay(MS_TO_TICKS(100));
#endif
        if (lcd_init() != 0)
            ASSERT(0, "LCD init failed!");
    }

    lcdc_hal_init();

    lcdc_irq_init();
    lcdc_te_irq_init();

    hal_sys_timer_delay(MS_TO_TICKS(100));
    DISP_LOG("lcdc [%dx%d] initialized.", LCDC_WIDTH, LCDC_HEIGHT);
}

void lcdc_test_start(void)
{
    lcdc_test_wakeup();
    hal_lcdc_gen_frame_enable(true);
    hal_lcdc_framedone_irq_enable(true);
    lcdc_test_sleep();

    frame_count = 0;
    DISP_LOG("ready for frame data xfer.");
}

void lcdc_test_stop(void)
{
    lcdc_test_wakeup();
    hal_lcdc_framedone_irq_enable(false);
    hal_lcdc_gen_frame_enable(false);
    lcdc_test_sleep();

    DISP_LOG("stop frame data xfer");
}

void lcdc_test_set_brightness(uint8_t brightness)
{
    new_brightness = brightness;
}

void lcdc_test_display_on(void)
{
    lcdc_test_wakeup();
    lcd_send_cmd(LCD_DISPLAY_ON);
#ifdef RTOS
    osDelay(1);
#else
    hal_sys_timer_delay(MS_TO_TICKS(1));
#endif
    lcdc_test_sleep();
}

void lcdc_test_display_off(void)
{
    lcdc_test_wakeup();
    lcd_send_cmd(LCD_DISPLAY_OFF);
#ifdef RTOS
    osDelay(1);
#else
    hal_sys_timer_delay(MS_TO_TICKS(1));
#endif
    lcdc_test_sleep();
}

void lcdc_test_exit(void)
{
    lcdc_test_wakeup();
    lcd_display_off();
    lcd_power_off();

    lcdc_test_sleep();

    lcdc_irq_free();

    lcdc_te_irq_free();

#ifdef CONFIG_LCDC_DSI
    hal_dsi_exit(dsi_id);
#endif
#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_qspi_exit();
    hal_cmu_lcdc_clock_disable();
#endif
}

void lcdc_test_restart(void)
{
#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_qspi_exit();
    hal_cmu_lcdc_clock_disable();
    hal_sys_timer_delay(MS_TO_TICKS(1));
#ifdef CONFIG_LCD_RGB565
    hal_lcdc_qspi_initialize(LCDC_QSPI_RGB565, LCDC_QSPI_4LINE);
#else
    hal_lcdc_qspi_initialize(LCDC_QSPI_RGB888, LCDC_QSPI_4LINE);
#endif
#endif

#ifdef CONFIG_LCDC_DSI
    hal_dsi_exit(dsi_id);
    hal_sys_timer_delay(MS_TO_TICKS(1));
#ifdef CONFIG_LCD_RGB565
    hal_dsi_init(dsi_id, LCD_WIDTH, DSI_COMMAND_MODE, DSI_LANE_1, DSI_RGB565);
#else
    hal_dsi_init(dsi_id, LCD_WIDTH, DSI_COMMAND_MODE, DSI_LANE_1, DSI_RGB888);
#endif
#endif

    lcdc_hal_init();

    for (int i = 0; i < LCDC_MAX_LAYERS; i++) {
        if (layer_buf[i]) {
            hal_lcdc_lstartaddr(layer_id[i], ADDR_CPU_TO_DEV((uint32_t)layer_buf[i]));
            hal_lcdcl_enable(layer_id[i], true);
        }
    }

    hal_lcdc_gen_frame_enable(true);
    hal_lcdc_framedone_irq_enable(true);
    lcdc_test_sleep();

#ifdef CONFIG_LCDC_DSI
    DISP_LOG("Re-init LCDC and DSI.");
#endif
#ifdef CONFIG_LCDC_QSPI
    DISP_LOG("Re-init LCDC and QSPI.");
#endif
}

void lcdc_test_sleep(void)
{
#ifdef CONFIG_LCDC_DSI
    hal_dsi_enter_ulps_mode(dsi_id);
    hal_dsi_sleep(dsi_id);
#endif
#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_qspi_sleep();
#endif
    hal_lcdc_sleep();
}

void lcdc_test_wakeup(void)
{
    hal_lcdc_wakeup();
#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_qspi_wakeup();
#endif
#ifdef CONFIG_LCDC_DSI
    hal_dsi_wakeup(dsi_id);
    hal_dsi_exit_ulps_mode(dsi_id);
#endif
}

void lcdc_test_buffer_set(uint8_t layerno, void *buf)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    layer_buf[layerno] = buf;
}

void *lcdc_test_buffer_get(uint8_t layerno)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return NULL;

    return layer_buf[layerno];
}

void lcdc_test_layer_enable(uint8_t layerno)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    hal_lcdcl_enable(layer_id[layerno], true);
}

void lcdc_test_layer_disable(uint8_t layerno)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    hal_lcdcl_enable(layer_id[layerno], false);
}

void lcdc_test_pitch_set(uint8_t layerno, int pitch)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    hal_lcdc_lsize(layer_id[layerno], LCD_WIDTH, LCD_HEIGHT);
    hal_lcdc_lpitch(layer_id[layerno], pitch);
    hal_lcdc_lzoom_set(layer_id[layerno], LCDC_WIDTH, LCDC_HEIGHT);
}

void lcdc_test_const_transp_set(uint8_t layerno, int transp)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    hal_lcdc_lpfc_ltransp(layer_id[layerno], LCDC_CONST_ALPHA, transp);
}

void lcdc_test_pixel_transp_set(uint8_t layerno)
{
    if (layerno >= LCDC_MAX_LAYERS)
        return;

    hal_lcdc_lpfc_ltransp(layer_id[layerno], LCDC_PIXEL_ALPHA, 0);
}

int lcdc_test_frame_xfer(void)
{
    uint32_t start = hal_fast_sys_timer_get();

    DISP_LOG("frame %u xfer start", frame_count);

    lcdc_test_wakeup();

    for (int i = 0; i < LCDC_MAX_LAYERS; i++) {
        if (layer_buf[i])
            hal_lcdc_lstartaddr(layer_id[i], ADDR_CPU_TO_DEV((uint32_t)layer_buf[i]));
    }

    if (lcdc_wait_te_irq())
        goto exit;

#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_qspi_gen_start();
#endif
#ifdef CONFIG_LCDC_DSI
    hal_dsi_start_hs_clock(dsi_id);
    hal_lcdc_gen_start();
#endif

    frame_start_time = hal_fast_sys_timer_get();
    DISP_DBG("got TE irq, used %ums",
                FAST_TICKS_TO_MS(frame_start_time - start));
    return 0;

exit:
    DISP_LOG("TE irq wait timeout!");
    return -1;
}

int lcdc_test_compress_frame_xfer(void *buf, int compress_mode)
{
    uint32_t start = hal_fast_sys_timer_get();

    if (!buf)
        return -1;

    DISP_LOG("compress frame %u xfer start", frame_count);

    lcdc_test_wakeup();

    /* Disable all layers */
    for (int i = 0; i < LCDC_MAX_LAYERS; i++)
        hal_lcdcl_enable(layer_id[i], false);

    if (compress_mode == LCDC_DEC_HV_SAMPLE) {
        hal_lcdc_dec_set_tile_mode(LCDC_DEC_TILED);
        hal_lcdc_dec_set_compress_mode(LCDC_DEC_HV_SAMPLE);
    } else if (compress_mode == LCDC_DEC_H_SAMPLE) {
        hal_lcdc_dec_set_tile_mode(LCDC_DEC_LINEAR);
        hal_lcdc_dec_set_compress_mode(LCDC_DEC_H_SAMPLE);
    } else {
        hal_lcdc_dec_set_tile_mode(LCDC_DEC_LINEAR);
        hal_lcdc_dec_set_compress_mode(LCDC_DEC_NON_SAMPLE);
    }

    /* Enable decnano layer */
    hal_lcdc_lstartaddr(LCDC_LAYER_LDEC, ADDR_CPU_TO_DEV((uint32_t)buf));
    hal_lcdcl_enable(LCDC_LAYER_LDEC, true);

    if (lcdc_wait_te_irq())
        goto exit;

#ifdef CONFIG_LCDC_QSPI
    hal_lcdc_qspi_gen_start();
#else
    hal_lcdc_gen_start();
#endif

    frame_start_time = hal_fast_sys_timer_get();
    DISP_DBG("got TE irq, used %ums",
                FAST_TICKS_TO_MS(frame_start_time - start));
    return 0;

exit:
    DISP_LOG("TE irq wait timeout!");
    return -1;
}

int lcdc_test_frame_wait_done(void)
{
    if (lcdc_wait_framedone_irq()) {
        DISP_LOG("Framedone irq wait timeout!");
        return -1;
    }

    lcd_update_brightness();
    lcdc_test_sleep();
    DISP_LOG("frame %u xfer done, used %uus", frame_count,
                FAST_TICKS_TO_US(hal_fast_sys_timer_get()-frame_start_time));
    frame_count++;
    return 0;
}

int lcdc_test_frame_writeback(void *dstbuf)
{
    DISP_LOG("Write back frame %d to %p", frame_count, dstbuf);

    lcdc_test_wakeup();

    for (int i = 0; i < LCDC_MAX_LAYERS; i++) {
        if (layer_buf[i])
            hal_lcdc_lstartaddr(layer_id[i], ADDR_CPU_TO_DEV((uint32_t)layer_buf[i]));
    }

    hal_cache_sync_invalidate_all(HAL_CACHE_ID_D_CACHE);

    hal_lcdcl_enable(LCDC_LAYER_LWB, true);
    hal_lcdc_wdma_toggle_frame();
    hal_lcdc_lstartaddr(LCDC_LAYER_LWB, ADDR_CPU_TO_DEV((uint32_t)dstbuf));
    hal_lcdc_start_wb();

    frame_start_time = hal_fast_sys_timer_get();
    return 0;
}

int lcdc_test_writeback_wait_done(void)
{
    if (lcdc_wait_framedone_irq()) {
        DISP_LOG("Framedone irq wait timeout!");
        return -1;
    }

    hal_lcdcl_enable(LCDC_LAYER_LWB, false);
    lcdc_test_sleep();
    DISP_LOG("frame %u writeback done, used %uus", frame_count,
                FAST_TICKS_TO_US(hal_fast_sys_timer_get()-frame_start_time));
    frame_count++;
    return 0;
}

uint32_t lcdc_test_frame_count(void)
{
    return frame_count;
}

uint32_t lcdc_test_get_width(void)
{
    return LCDC_WIDTH;
}

uint32_t lcdc_test_get_height(void)
{
    return LCDC_HEIGHT;
}

uint32_t lcdc_test_get_stride(void)
{
    return LCDC_STRIDE;
}

uint32_t lcdc_test_get_size(void)
{
    return LCDC_SIZE;
}

uint32_t lcdc_test_get_bpp(void)
{
#ifdef CONFIG_LCD_RGB565
    return 16;
#else
    return 32;
#endif
}


#endif
