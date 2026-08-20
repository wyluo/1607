#include "lcdc.h"
#include "hal_lcdc.h"
#include "hal_dsi.h"
#include "hal_cache.h"
#include "hal_trace.h"
#include "hal_lcdc.h"
#include "plat_addr_map.h"
#include "cmsis_os2.h"
#include "hal_location.h"

#include "arm_2d_cfg.h"

#define DISPLAY_BUFSIZE (DISPLAY_HEIGHT*DISPLAY_STRIDE)

#ifdef CONFIG_FB_STATIC_BUFFER
#define FB_LOC __attribute__((section(".framebuffer")))
#else
#define FB_LOC PSRAM_BSS_LOC
#endif

static void disp0_flush_done(int error);

static FB_LOC uint8_t disp_buffer0[DISPLAY_BUFSIZE] ALIGNED(64);

static osSemaphoreId_t disp0_draw_sem = NULL;

extern int board_lcd_initialize(void);

void Disp0_Init(void)
{
    if (!disp0_draw_sem)
        disp0_draw_sem = osSemaphoreNew(1, 1, NULL);

    /* Initialize LCD & LCDC/DSI */
    board_lcd_initialize();
    lcdc_initialize(disp_buffer0, CONFIG_LCDC_FB_SIZE);
    //hal_lcdc_disp_dsi_data_swap(DSI_BD_BGR);
    lcdc_irq_callback_register(disp0_flush_done);

    memset(disp_buffer0, 0, DISPLAY_BUFSIZE);
}

int32_t Disp0_DrawBitmap(int16_t x,
                        int16_t y,
                        int16_t width,
                        int16_t height,
                        const uint8_t *bitmap)
{
    int src_stride = width * DISPLAY_BPP;
    const uint8_t *src = bitmap;
    uint8_t *dst = disp_buffer0;

    if (disp0_draw_sem)
        osSemaphoreAcquire(disp0_draw_sem, 100);

    TRACE(0, "Disp0_DrawBitmap: area [%d, %d, %d, %d], bitmap %p -> fb %p",
            x, y, width, height, bitmap, disp_buffer0);

    dst += y * DISPLAY_STRIDE + x * DISPLAY_BPP;

    for (int_fast16_t i = 0; i < height; i++) {
        memcpy(dst, src, src_stride);
        src += src_stride;
        dst += DISPLAY_STRIDE;
    }

    return lcdc_update_area(NULL, (const uint32_t *)disp_buffer0);
}

/* When LCDC frame transfer done, release semaphore */
static void disp0_flush_done(int error)
{
    if (disp0_draw_sem)
        osSemaphoreRelease(disp0_draw_sem);
}

