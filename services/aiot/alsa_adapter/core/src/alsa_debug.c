#include "alsa_config.h"
#include "alsa_debug.h"
#include <stdlib.h>
#include <string.h>
#include "hal_trace.h"

#ifdef ALSA_GPIP_DEBUG_EN
#define ALSA_DEBUG_GPIO_A HAL_IOMUX_PIN_P0_0
#define ALSA_DEBUG_GPIO_B HAL_IOMUX_PIN_P0_1
BOOT_DATA_LOC uint8_t alsa_debug_gpio_inited = 0;

void alsa_debug_gpio_init(void)
{
    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_playback_io[] = {
        {ALSA_DEBUG_GPIO_A, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {ALSA_DEBUG_GPIO_B, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };

    if (0 == alsa_debug_gpio_inited)
    {
        hal_iomux_init(&pinmux_playback_io[0], 2);
        hal_gpio_pin_set_dir(ALSA_DEBUG_GPIO_A, HAL_GPIO_DIR_OUT, 0);
        hal_gpio_pin_set_dir(ALSA_DEBUG_GPIO_B, HAL_GPIO_DIR_OUT, 0);
        alsa_debug_gpio_inited = 1;
        TRACE(0, "playback_gpio_init");
    }
}

void alsa_debug_gpio_set(enum HAL_GPIO_PIN_T pin, int val)
{
    if (val)
    {
        hal_gpio_pin_set(pin);
    }
    else
    {
        hal_gpio_pin_clr(pin);
    }
}

void alsa_debug_gpio_A_set(int val)
{
    alsa_debug_gpio_set(ALSA_DEBUG_GPIO_A, val);
}

void alsa_debug_gpio_B_set(int val)
{
    alsa_debug_gpio_set(ALSA_DEBUG_GPIO_B, val);
}

static uint8_t first_write_wait_start = 0;
void alsa_start_time_debug_record_first_write(alsa_handle_t *h)
{
    if (h->first_write == 0)
    {
        h->first_write = 1;
        first_write_wait_start = 1;
        alsa_debug_gpio_B_set(first_write_wait_start);
    }
}

void alsa_start_time_debug_record_codec_start(void)
{
    if (first_write_wait_start)
    {
        first_write_wait_start = 0;
        alsa_debug_gpio_B_set(first_write_wait_start);
    }
}
#endif // ALSA_GPIP_DEBUG_EN

#ifdef ALSA_HW_SINGLE_TONE_DEBUG_EN
#define HW_READ_REG(a) *(volatile uint32_t *)(a)
#define HW_WRITE_REG(a, v) *(volatile uint32_t *)(a) = v
void alsa_hw_single_tone_debug_enable(void)
{
    uint32_t val;
    /* 0x4030022c[10] = 0 */
    val = HW_READ_REG(0x4030022c);
    TRACE(0, "read  0x4030022c  [0x%08x]", val);
    val &= ~(1 << 10);
    TRACE(0, "write 0x4030022c  [0x%08x]", val);
    HW_WRITE_REG(0x4030022c, val);

    /* 0x4030009c[17] = 1 */
    val = HW_READ_REG(0x4030009c);
    TRACE(0, "read  0x4030009c  [0x%08x]", val);
    val |= (1 << 17);
    TRACE(0, "write 0x4030009c  [0x%08x]", val);
    HW_WRITE_REG(0x4030009c, val);
}
#endif // ALSA_HW_SINGLE_TONE_DEBUG_EN

#ifdef ALSA_INJECT_DEBUG_EN
WEAK void alsa_inject_hook(uint8_t count)
{
}
// alsa_inject_hook(6);
#endif // ALSA_INJECT_DEBUG_EN

#ifdef ALSA_SW_SINGLE_TONE_DEBUG_EN
const int16_t single_tone_1k_16bit_48k_1ch[] = {
#include "resource/single_tone_1k_16bit_48k_1ch"
};

const int16_t single_tone_1k_16bit_48k_2ch[] = {
#include "resource/single_tone_1k_16bit_48k_2ch"
};

typedef struct
{
    uint32_t sample_rate;
    uint8_t bits;
    uint8_t ch;

    uint32_t total_length;
    uint8_t *data_start_ptr;
    uint32_t offset;
} alsa_sw_single_tone_debug_t;

void *alsa_single_tone_debug_open(uint32_t sample_rate, uint8_t ch, uint8_t bits)
{
    alsa_sw_single_tone_debug_t *alsa_sw_single_tone_debug = (alsa_sw_single_tone_debug_t *)calloc(1, sizeof(alsa_sw_single_tone_debug_t));
    if (!alsa_sw_single_tone_debug)
    {
        TRACE(0, "%s alsa_sw_single_tone_debug alloc error", __func__);
        return NULL;
    }

    alsa_sw_single_tone_debug->sample_rate = sample_rate;
    alsa_sw_single_tone_debug->ch = ch;
    alsa_sw_single_tone_debug->bits = bits;

    if (0)
    {
    }
    else if (ch == 2 && bits == 16 && sample_rate == 48000)
    {
        alsa_sw_single_tone_debug->data_start_ptr = (uint8_t *)single_tone_1k_16bit_48k_2ch;
        alsa_sw_single_tone_debug->total_length = sizeof(single_tone_1k_16bit_48k_2ch);
    }
    else if (ch == 1 && bits == 16 && sample_rate == 48000)
    {
        alsa_sw_single_tone_debug->data_start_ptr = (uint8_t *)single_tone_1k_16bit_48k_1ch;
        alsa_sw_single_tone_debug->total_length = sizeof(single_tone_1k_16bit_48k_1ch);
    }
    else
    {
        TRACE(0, "%s current not support sample = %d, bits = %d, ch = %d", __func__, sample_rate, bits, ch);
        if (alsa_sw_single_tone_debug)
        {
            free(alsa_sw_single_tone_debug);
        }
        return NULL;
    }

    return (void *)alsa_sw_single_tone_debug;
}

int alsa_sw_single_tone_debug_run(void *handle, uint8_t *buf, uint32_t length)
{
    if (!handle)
        return -1;

    alsa_sw_single_tone_debug_t *alsa_sw_single_tone_debug = (alsa_sw_single_tone_debug_t *)handle;

    uint32_t remain_length = length;
    uint32_t copy_length, tone_remain_length;
    uint32_t buf_offset = 0;

    while (remain_length)
    {
        tone_remain_length = alsa_sw_single_tone_debug->total_length - alsa_sw_single_tone_debug->offset;
        copy_length = tone_remain_length > remain_length ? remain_length : tone_remain_length;
        memcpy(buf + buf_offset, alsa_sw_single_tone_debug->data_start_ptr + alsa_sw_single_tone_debug->offset, copy_length);
        remain_length -= copy_length;
        alsa_sw_single_tone_debug->offset += copy_length;
        buf_offset += copy_length;
        if (alsa_sw_single_tone_debug->offset == alsa_sw_single_tone_debug->total_length)
        {
            alsa_sw_single_tone_debug->offset = 0;
        }
    }

    return 0;
}

int alsa_sw_single_tone_debug_close(void *handle)
{
    if (handle)
    {
        alsa_sw_single_tone_debug_t *alsa_sw_single_tone_debug = (alsa_sw_single_tone_debug_t *)handle;
        free(alsa_sw_single_tone_debug);
        alsa_sw_single_tone_debug = NULL;
    }
    return 0;
}
#endif // ALSA_SW_SINGLE_TONE_DEBUG_EN

#define ALSA_DUMP_ONCE_LENGTH (8 * sizeof(uint32_t))
void alsa_dump_trace(uint8_t *dump_data, uint32_t dump_count, uint8_t dmup_format)
{
    uint32_t remain_len = 0;

    if (dmup_format == 8)
    {
        remain_len = dump_count * sizeof(uint8_t);
    }

    if (dmup_format == 16)
    {
        remain_len = dump_count * sizeof(uint16_t);
    }

    if (dmup_format == 32)
    {
        remain_len = dump_count * sizeof(uint32_t);
    }

    uint8_t *dump_ptr = dump_data;
    uint32_t dump_len = 0;
    uint32_t count = 0;

    while (remain_len)
    {
        dump_len = remain_len > ALSA_DUMP_ONCE_LENGTH ? ALSA_DUMP_ONCE_LENGTH : remain_len;

        if (dmup_format == 8)
        {
            count = dump_len / sizeof(uint8_t);
            DUMP8("%02x ", dump_ptr, count);
        }

        if (dmup_format == 16)
        {
            count = dump_len / sizeof(uint16_t);
            DUMP16("%04x ", dump_ptr, count);
        }

        if (dmup_format == 32)
        {
            count = dump_len / sizeof(uint32_t);
            DUMP32("%08x ", dump_ptr, count);
        }

        remain_len -= dump_len;
        dump_ptr += dump_len;
    }
}

#ifdef ALSA_READABLE_LENGTH_DEBUG
#include "alsa_os.h"

static alsa_os_thread_t test_task = NULL;

static void alsa_internal_buffer_get_readable_legnth_func(void *arg)
{
    alsa_handle_t *h = (alsa_handle_t *)arg;
    uint32_t count = 0;
    uint32_t length = 0;
    while (1)
    {
        TRACE(0, "%d =====>", count++);
        alsa_playback_internal_buffer_get_readable_length_with_dma(h, &length);
        osDelay(10);
    }
}

void alsa_internal_buffer_readable_length_test(alsa_handle_t *h)
{
    if (!test_task)
    {
        alsa_os_thread_t test_task = alsa_os_thread_create(alsa_internal_buffer_get_readable_legnth_func,
                                                           "alsa_test", 8 * 1024, (osPriorityAboveNormal - 1), h);
    }
}
#endif