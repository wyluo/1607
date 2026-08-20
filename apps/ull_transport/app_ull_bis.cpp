/***************************************************************************
 *
 * Copyright 2015-2026 BES.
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
#ifdef ULL_BIS_SUPPORT
#include "audioflinger.h"
#include "app_utils.h"
#include "app_ull_bis.h"
#include "app_gaf_define.h"
#include "bes_gap_api.h"
#include "bes_me_api.h"
#include "bta_bt_api.h"
#include "bt_drv_interface.h"
#include "bt_drv_reg_op.h"
#include "bes_aob_api.h"
#include "cqueue.h"
#include "co_hci.h"
#include "heap_api.h"
#include "hal_dma.h"
#include "hal_i2s.h"
#include "hal_trace.h"
#include "hal_location.h"

#define GPIO_TEST               (0)
#if GPIO_TEST
#include "hal_gpio.h"
#endif

#define ULL_BIS_DEBUG           (0)

#define FRAME_US                (750)
#define BIT_DEPTH               (AUD_BITS_16)
STATIC_ASSERT(AUD_BITS_16 == 16, "BIT_DEPTH is used directly as bit width in byte-size calculations; this assumes AUD_BITS_16 == 16");

#define MIC_SAMPLE_RATE         (AUD_SAMPRATE_48000)
#define MIC_CHN_NUM             (AUD_CHANNEL_NUM_2)

#define I2S_SAMPLE_RATE         (AUD_SAMPRATE_48000)
#define I2S_CHN_NUM             (MIC_CHN_NUM * 2)

#define I2S_TRIGGER_CH          (0)
#define MIC_TRIGGER_CH          (1)

#define MIC_STREAM_ID           (AUD_STREAM_ID_0)
#define I2S_STREAM_ID           (AUD_STREAM_ID_1)

#define MIC_TUNE_USE_PLL        (1)
#define OUTPUT_USE_DAC          (0)

#define SINK_MIC_TRIGGER_OFFSET (0)

#if (MIC_TUNE_USE_PLL)
#if (OUTPUT_USE_DAC)
#error "MIC_TUNE_USE_PLL and OUTPUT_USE_DAC can not be both 1"
#else
#define I2S_TRIGGER_OFFSET      (0+SINK_MIC_TRIGGER_OFFSET) // mic use pll tuning
#endif
#else
#define I2S_TRIGGER_OFFSET      (0) // mic use audio resample
#endif

#define MIC_ANCHOR_OFFSET_US    (-250)
#define I2S_ANCHOR_OFFSET_US    ((FRAME_US) + (100))

#define COMBINE_DIFF_THRESHOLD  (250)

#define TUNE_STABLE_THRESHOLD   (15)
#define MAX_TOTAL_TUNE_RATIO    (0.003000)

#define MIC_DATA_CACHE_NUM      (10)

#define ULL_BIS_SERVICE_UUID    (0xFF88)
#define ULL_BIS_IRC             (3)
#define ULL_BIS_PHY             (GAP_PHY_BIT_LE_HDT)
#define ULL_BIS_PREFER_RATES    (APP_GAF_PHY_RATES_BIT_LE_HDT_7_5)

// Default PHY base rate number and HDT-E state used by the ull_source_open /
// ull_sink_open commands when the caller omits them. The default base rate is
// HDT_7_5 (rate number 7, i.e. 7.5M) with HDT-E enabled.
#define ULL_BIS_PREFER_RATE_NUM (7)
#define ULL_BIS_HDT_E_DEFAULT   (1)

// BIG burst number: how many ISO intervals one SDU interval spans, i.e.
// iso_intvl_us = sdu_intvl_us * ULL_BIS_ISO_PER_SDU. This is the BN parameter
// of the BIG configuration and must match the controller's BIG setup.
#define ULL_BIS_ISO_PER_SDU     (5)

// Tuning cadence expressed in ISO intervals: run PID tuning once every
// ULL_BIS_TUNE_ISO_INTERVALS ISO intervals. Converted to DMA-callback counts
// via tune_interval_dma_cnt = ULL_BIS_TUNE_ISO_INTERVALS * iso_intvl_us / sdu_intvl_us.
#define ULL_BIS_TUNE_ISO_INTERVALS  (2)

// Default BIG-event span of one ISO quality-report window. Over this many BIG
// events the controller reports the CRC-error count and the actual lost-packet
// count. 0x03E8 = 1000 events. Reporting itself is disabled by default and is
// turned on/off at runtime via ull_bis_set_iso_quality_report().
#define ULL_BIS_ISO_QR_DEFAULT_EVT_CNT  (0x03E8)

typedef struct
{
    uint32_t frame_us;
    uint32_t mic_chn_num;
    uint32_t irc;
    uint32_t hb_en;
    uint32_t pref_rate;         // pref_rate bit mask (app_gaf_hdt_rates_bf base-rate bit)
    uint32_t hdt_e_en;          // HDT-E enable: 0 = base rate, 1 = doubled rate
    uint32_t sdu_intvl_us;
    uint32_t iso_intvl_us;
    uint32_t max_pdu;
    uint32_t frame_len;
    uint32_t tune_interval_dma_cnt;
    uint8_t *frame_cache;
    enum ULL_BIS_ROLE_T role;
    bool opened;
    bool scan_target_found;    // source only: target SINK found, scan stop is expected
    bool sink_established;      // sink only: BIG established (param negotiation done)
    uint8_t sink_adv_handle;    // sink only: adv handle, for stopping adv when needed
    bool iso_qr_enable;       // ISO quality report on/off (sink only), default off
    uint16_t iso_qr_evt_cnt;  // ISO quality report window in BIG events
} ull_bis_env_t;

static ull_bis_env_t ull_bis_env;
static uint8_t *last_iso_buffer = NULL;
static bool consecutive_err_flag = false; // for consecutive iso buffer error
#define ULL_BIS_SDU_INTVL_US    (ull_bis_env.sdu_intvl_us)
#define ULL_BIS_ISO_INTVL_US    (ull_bis_env.iso_intvl_us)
#define ULL_BIS_MAX_PDU         (ull_bis_env.max_pdu)
#define ULL_BIS_FRAME_LEN       (ull_bis_env.frame_len)
#define TUNE_INTERVAL_DMA_CNT   (ull_bis_env.tune_interval_dma_cnt)

#define FRAME_US_CFG            (ull_bis_env.frame_us)
#define MIC_CHN_NUM_CFG         (ull_bis_env.mic_chn_num)
#define MIC_SAMPLE_RATE_CFG     (MIC_SAMPLE_RATE)
#define BIT_DEPTH_CFG           (BIT_DEPTH)
#define ULL_BIS_IRC_CFG         (ull_bis_env.irc)
#define ULL_BIS_PREFER_RATES_CFG (ull_bis_env.pref_rate)
#define ULL_BIS_HDTE_CFG        ((ull_bis_env.hdt_e_en ? APP_ULL_BIS_HDT_E_EN : 0) | (ull_bis_env.hb_en ? APP_ULL_BIS_HB_EN : 0))

enum ULL_BIS_STREAM_TYPE_T {
    MIC_STREAM  = 0,
    I2S_STREAM  = 1,
    STREAM_TYPE_MAX
};

typedef struct
{
    int32_t  diff_time0;
    int32_t  diff_time1;
    int32_t  diff_time2;
    float    Kp;
    float    Ki;
    float    Kd;
    float    result;
    bool     triggered;
    uint32_t dma_time;
    uint32_t dma_cnt;
} ull_bis_pid_t;

static ull_bis_pid_t pid_env[STREAM_TYPE_MAX];

static CQueue mic_data_queue;
static uint32_t mic_data_queue_size = 0;

static void ull_bis_start_connect(bt_bdaddr_t addr);
static int ull_bis_source_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param);

#define ULL_BIS_MAX_32_BIT_DIFF_TIME                (0xFFFFFFFF)

static inline uint64_t ull_bis_clk_32_bit_sub(uint32_t clock_a, uint32_t clock_b)
{
    return (uint64_t)((clock_a - clock_b) & ULL_BIS_MAX_32_BIT_DIFF_TIME);
}

static inline int32_t ull_bis_clk_32_bit_diff(uint32_t clock_a, uint32_t clock_b)
{
    const uint64_t half_range = (uint64_t)((ULL_BIS_MAX_32_BIT_DIFF_TIME + 1) >> 1);
    // Max magnitude that fits in int32_t (INT32_MAX); used to clamp the negative
    // direction so the result never becomes INT32_MIN.
    const uint64_t max_pos = half_range - 1;   // 0x7FFFFFFF
    const uint64_t forward = ull_bis_clk_32_bit_sub(clock_b, clock_a);

    if (forward >= half_range)
    {
        uint64_t back = ull_bis_clk_32_bit_sub(clock_a, clock_b);
        if (back > max_pos)
        {
            back = max_pos;
        }
        return -(int32_t)back;
    }
    return (int32_t)forward;
}

SRAM_TEXT_LOC
static inline uint8_t ull_bis_dma_get_index(uint32_t cnt, uint8_t range)
{
    return (uint8_t)(cnt % range);
}

#define AUDIO_CACHE_2_UNCACHE(addr) \
    ((unsigned char *)((unsigned int)addr & ~(0x04000000)))

#define INVALID_INDEX           0xFF

#if GPIO_TEST
#define DOWN_BUTTON_GPIO            HAL_GPIO_PIN_P2_6

#define MIC_IRQ_GPIO                HAL_GPIO_PIN_P0_0
#define MIC_FLAG_GPIO               HAL_GPIO_PIN_P0_1
#define RX_IRQ_GPIO                 HAL_GPIO_PIN_P0_2
#define RX_FLAG_GPIO                HAL_GPIO_PIN_P1_0
#define MIC_CACHE_FLAG_GPIO         HAL_GPIO_PIN_P1_1
#define COMBINE_GPIO                HAL_GPIO_PIN_P1_2

#define GPIO_PULSE(pin)             do { hal_gpio_pin_set(pin); hal_gpio_pin_clr(pin); } while (0)

// Two distinct markers let the TDM-alignment probe tell the interleaved local
// (sink local MIC) sample slot apart from the remote (BLE source) sample slot.
// After interleaving, buf[0] must carry the local marker and buf[chn] must carry
// the remote marker, which proves the [local chn..][remote chn..] slot layout is
// aligned, not just that the frame head was reached.
#define GPIO_TEST_MARKER           (0x3039)
#define GPIO_TEST_MARKER_REMOTE    (0x3040)

static volatile bool gpio_flag = false;

static void gpio_irq_callback(enum HAL_GPIO_PIN_T pin)
{
    gpio_flag = true;
    TRACE(0, "%s: pin[%d] irq triggered", __func__, pin);
}

static void gpio_test_init(void)
{
    static const enum HAL_GPIO_PIN_T out_pins[] = {
        MIC_IRQ_GPIO, MIC_FLAG_GPIO, RX_IRQ_GPIO,
        RX_FLAG_GPIO, MIC_CACHE_FLAG_GPIO, COMBINE_GPIO,
    };

    struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux[] = {
        {(enum HAL_IOMUX_PIN_T)DOWN_BUTTON_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_PULLUP_ENABLE},
        {(enum HAL_IOMUX_PIN_T)MIC_IRQ_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {(enum HAL_IOMUX_PIN_T)MIC_FLAG_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {(enum HAL_IOMUX_PIN_T)RX_IRQ_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {(enum HAL_IOMUX_PIN_T)RX_FLAG_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {(enum HAL_IOMUX_PIN_T)MIC_CACHE_FLAG_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
        {(enum HAL_IOMUX_PIN_T)COMBINE_GPIO, HAL_IOMUX_FUNC_AS_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL},
    };
    hal_iomux_init(pinmux, ARRAY_SIZE(pinmux));

    struct HAL_GPIO_IRQ_CFG_T gpio_irq_cfg = {1, 1, HAL_GPIO_IRQ_TYPE_EDGE_SENSITIVE, HAL_GPIO_IRQ_POLARITY_LOW_FALLING, gpio_irq_callback};
    hal_gpio_pin_set_dir(DOWN_BUTTON_GPIO,  HAL_GPIO_DIR_IN, 1);
    hal_gpio_setup_irq(DOWN_BUTTON_GPIO, &gpio_irq_cfg);

    for (uint32_t i = 0; i < ARRAY_SIZE(out_pins); i++)
    {
        hal_gpio_pin_set_dir(out_pins[i], HAL_GPIO_DIR_OUT, 1);
        hal_gpio_pin_clr(out_pins[i]);
    }
}
#else
#define GPIO_PULSE(pin)             ((void)0)
#endif

#if ULL_BIS_DEBUG
// Test-only sine-wave signal source. Only compiled in for self-test builds
// (ULL_BIS_DEBUG=1); excluded from production to save Flash. The sinwave
// tables, get_sinwave() and pcm_1ksin_more_data() are used solely to feed a
// known tone into the audio path during bring-up and are never referenced by
// the normal ULL BIS data flow.
// Number of built-in sine tables (sinwave0..sinwave6). Used to size the
// per-table playback cursor array in pcm_1ksin_more_data(); a static assert in
// get_sinwave() keeps it in sync with the actual table count.
#define ULL_BIS_SINWAVE_NUM     (7)
// freq: 100 200 500 1000 2000 3000 4000
static const int16_t sinwave0[] =
{0, 392, 785, 1177, 1570, 1962, 2353, 2745, 3135, 3526, 3915, 4304, 4693, 5080, 5467, 5852, 6237, 6620, 7003, 7384, 7764, 8143, 8520, 8896, 9270, 9643, 10014, 10383, 10751, 11116, 11480, 11842, 12202, 12559, 12915, 13268, 13619, 13968, 14314, 14658, 15000, 15338, 15674, 16008, 16339, 16667, 16992, 17314, 17633, 17949, 18262, 18572, 18879, 19183, 19483, 19780, 20073, 20364, 20650, 20933, 21213, 21489, 21761, 22029, 22294, 22555, 22812, 23065, 23314, 23559, 23800, 24037, 24270, 24499, 24723, 24944, 25160, 25371, 25579, 25782, 25980, 26174, 26364, 26549, 26730, 26906, 27077, 27244, 27406, 27563, 27716, 27864, 28007, 28145, 28279, 28407, 28531, 28650, 28764, 28873, 28977, 29076, 29171, 29260, 29344, 29423, 29497, 29566, 29630, 29689, 29743, 29792, 29835, 29874, 29907, 29935, 29958, 29976, 29989, 29997, 30000, 29997, 29989, 29976, 29958, 29935, 29907, 29874, 29835, 29792, 29743, 29689, 29630, 29566, 29497, 29423, 29344, 29260, 29171, 29076, 28977, 28873, 28764, 28650, 28531, 28407, 28279, 28145, 28007, 27864, 27716, 27563, 27406, 27244, 27077, 26906, 26730, 26549, 26364, 26174, 25980, 25782, 25579, 25371, 25160, 24944, 24723, 24499, 24270, 24037, 23800, 23559, 23314, 23065, 22812, 22555, 22294, 22029, 21761, 21489, 21213, 20933, 20650, 20364, 20073, 19780, 19483, 19183, 18879, 18572, 18262, 17949, 17633, 17314, 16992, 16667, 16339, 16008, 15674, 15338, 15000, 14658, 14314, 13968, 13619, 13268, 12915, 12559, 12202, 11842, 11480, 11116, 10751, 10383, 10014, 9643, 9270, 8896, 8520, 8143, 7764, 7384, 7003, 6620, 6237, 5852, 5467, 5080, 4693, 4304, 3915, 3526, 3135, 2745, 2353, 1962, 1570, 1177, 785, 392, 0, -392, -785, -1177, -1570, -1962, -2353, -2745, -3135, -3526, -3915, -4304, -4693, -5080, -5467, -5852, -6237, -6620, -7003, -7384, -7764, -8143, -8520, -8896, -9270, -9643, -10014, -10383, -10751, -11116, -11480, -11842, -12202, -12559, -12915, -13268, -13619, -13968, -14314, -14658, -15000, -15338, -15674, -16008, -16339, -16667, -16992, -17314, -17633, -17949, -18262, -18572, -18879, -19183, -19483, -19780, -20073, -20364, -20650, -20933, -21213, -21489, -21761, -22029, -22294, -22555, -22812, -23065, -23314, -23559, -23800, -24037, -24270, -24499, -24723, -24944, -25160, -25371, -25579, -25782, -25980, -26174, -26364, -26549, -26730, -26906, -27077, -27244, -27406, -27563, -27716, -27864, -28007, -28145, -28279, -28407, -28531, -28650, -28764, -28873, -28977, -29076, -29171, -29260, -29344, -29423, -29497, -29566, -29630, -29689, -29743, -29792, -29835, -29874, -29907, -29935, -29958, -29976, -29989, -29997, -30000, -29997, -29989, -29976, -29958, -29935, -29907, -29874, -29835, -29792, -29743, -29689, -29630, -29566, -29497, -29423, -29344, -29260, -29171, -29076, -28977, -28873, -28764, -28650, -28531, -28407, -28279, -28145, -28007, -27864, -27716, -27563, -27406, -27244, -27077, -26906, -26730, -26549, -26364, -26174, -25980, -25782, -25579, -25371, -25160, -24944, -24723, -24499, -24270, -24037, -23800, -23559, -23314, -23065, -22812, -22555, -22294, -22029, -21761, -21489, -21213, -20933, -20650, -20364, -20073, -19780, -19483, -19183, -18879, -18572, -18262, -17949, -17633, -17314, -16992, -16667, -16339, -16008, -15674, -15338, -15000, -14658, -14314, -13968, -13619, -13268, -12915, -12559, -12202, -11842, -11480, -11116, -10751, -10383, -10014, -9643, -9270, -8896, -8520, -8143, -7764, -7384, -7003, -6620, -6237, -5852, -5467, -5080, -4693, -4304, -3915, -3526, -3135, -2745, -2353, -1962, -1570, -1177, -785, -392};
static const int16_t sinwave1[] =
{0, 785, 1570, 2353, 3135, 3915, 4693, 5467, 6237, 7003, 7764, 8520, 9270, 10014, 10751, 11480, 12202, 12915, 13619, 14314, 15000, 15674, 16339, 16992, 17633, 18262, 18879, 19483, 20073, 20650, 21213, 21761, 22294, 22812, 23314, 23800, 24270, 24723, 25160, 25579, 25980, 26364, 26730, 27077, 27406, 27716, 28007, 28279, 28531, 28764, 28977, 29171, 29344, 29497, 29630, 29743, 29835, 29907, 29958, 29989, 30000, 29989, 29958, 29907, 29835, 29743, 29630, 29497, 29344, 29171, 28977, 28764, 28531, 28279, 28007, 27716, 27406, 27077, 26730, 26364, 25980, 25579, 25160, 24723, 24270, 23800, 23314, 22812, 22294, 21761, 21213, 20650, 20073, 19483, 18879, 18262, 17633, 16992, 16339, 15674, 15000, 14314, 13619, 12915, 12202, 11480, 10751, 10014, 9270, 8520, 7764, 7003, 6237, 5467, 4693, 3915, 3135, 2353, 1570, 785, 0, -785, -1570, -2353, -3135, -3915, -4693, -5467, -6237, -7003, -7764, -8520, -9270, -10014, -10751, -11480, -12202, -12915, -13619, -14314, -15000, -15674, -16339, -16992, -17633, -18262, -18879, -19483, -20073, -20650, -21213, -21761, -22294, -22812, -23314, -23800, -24270, -24723, -25160, -25579, -25980, -26364, -26730, -27077, -27406, -27716, -28007, -28279, -28531, -28764, -28977, -29171, -29344, -29497, -29630, -29743, -29835, -29907, -29958, -29989, -30000, -29989, -29958, -29907, -29835, -29743, -29630, -29497, -29344, -29171, -28977, -28764, -28531, -28279, -28007, -27716, -27406, -27077, -26730, -26364, -25980, -25579, -25160, -24723, -24270, -23800, -23314, -22812, -22294, -21761, -21213, -20650, -20073, -19483, -18879, -18262, -17633, -16992, -16339, -15674, -15000, -14314, -13619, -12915, -12202, -11480, -10751, -10014, -9270, -8520, -7764, -7003, -6237, -5467, -4693, -3915, -3135, -2353, -1570, -785};
static const int16_t sinwave2[] =
{0, 1962, 3915, 5852, 7764, 9643, 11480, 13268, 15000, 16667, 18262, 19780, 21213, 22555, 23800, 24944, 25980, 26906, 27716, 28407, 28977, 29423, 29743, 29935, 30000, 29935, 29743, 29423, 28977, 28407, 27716, 26906, 25980, 24944, 23800, 22555, 21213, 19780, 18262, 16667, 15000, 13268, 11480, 9643, 7764, 5852, 3915, 1962, 0, -1962, -3915, -5852, -7764, -9643, -11480, -13268, -15000, -16667, -18262, -19780, -21213, -22555, -23800, -24944, -25980, -26906, -27716, -28407, -28977, -29423, -29743, -29935, -30000, -29935, -29743, -29423, -28977, -28407, -27716, -26906, -25980, -24944, -23800, -22555, -21213, -19780, -18262, -16667, -15000, -13268, -11480, -9643, -7764, -5852, -3915, -1962};
static const int16_t sinwave3[] =
{0, 3915, 7764, 11480, 15000, 18262, 21213, 23800, 25980, 27716, 28977, 29743, 30000, 29743, 28977, 27716, 25980, 23800, 21213, 18262, 15000, 11480, 7764, 3915, 0, -3915, -7764, -11480, -15000, -18262, -21213, -23800, -25980, -27716, -28977, -29743, -30000, -29743, -28977, -27716, -25980, -23800, -21213, -18262, -15000, -11480, -7764, -3915};
static const int16_t sinwave4[] =
{0, 7764, 15000, 21213, 25980, 28977, 30000, 28977, 25980, 21213, 15000, 7764, 0, -7764, -15000, -21213, -25980, -28977, -30000, -28977, -25980, -21213, -15000, -7764};
static const int16_t sinwave5[] =
{0, 11480, 21213, 27716, 30000, 27716, 21213, 11480, 0, -11480, -21213, -27716, -30000, -27716, -21213, -11480};
static const int16_t sinwave6[] =
{0, 15000, 25980, 30000, 25980, 15000, 0, -15000, -25980, -30000, -25980, -15000};

static void get_sinwave(uint32_t index, const int16_t **sinwave, uint32_t *sinwave_size)
{
    static const struct { const int16_t *p; uint32_t sz; } tbl[] = {
        {sinwave0, sizeof(sinwave0)},
        {sinwave1, sizeof(sinwave1)},
        {sinwave2, sizeof(sinwave2)},
        {sinwave3, sizeof(sinwave3)},
        {sinwave4, sizeof(sinwave4)},
        {sinwave5, sizeof(sinwave5)},
        {sinwave6, sizeof(sinwave6)},
    };

    // Keep ULL_BIS_SINWAVE_NUM (used to size nextPbufIdx[]) in lockstep with the
    // real number of tables here, so adding/removing a table can never overflow
    // the cursor array in pcm_1ksin_more_data().
    STATIC_ASSERT(ARRAY_SIZE(tbl) == ULL_BIS_SINWAVE_NUM, "sinwave table count mismatch");

    if (index < ARRAY_SIZE(tbl))
    {
        *sinwave = tbl[index].p;
        *sinwave_size = tbl[index].sz;
    }
    else
    {
        *sinwave = NULL;
        *sinwave_size = 0;
    }
}

POSSIBLY_UNUSED uint32_t pcm_1ksin_more_data(uint32_t index, uint8_t *buf, uint32_t len)
{
    static uint32_t nextPbufIdx[ULL_BIS_SINWAVE_NUM] = {0};
    uint32_t remain_size = len;
    uint32_t curr_size = 0;
    const int16_t *sinwave = NULL;
    uint32_t sinwave_size = 0;
    get_sinwave(index, &sinwave, &sinwave_size);
    while (remain_size > 0)
    {
        if (nextPbufIdx[index] > 0)
        {
            curr_size = sinwave_size - nextPbufIdx[index];
            if (remain_size < curr_size)
                curr_size = remain_size;

            memcpy(buf, &sinwave[nextPbufIdx[index] / 2], curr_size);
            remain_size -= curr_size;
            buf += curr_size;
            nextPbufIdx[index] += curr_size;
            if (nextPbufIdx[index] >= sinwave_size)
                nextPbufIdx[index] = 0;
        }
        else if (remain_size >= sinwave_size)
        {
            memcpy(buf, sinwave, sinwave_size);
            buf += sinwave_size;
            remain_size -= sinwave_size;
        }
        else
        {
            memcpy(buf, sinwave, remain_size);
            nextPbufIdx[index] = remain_size;
            remain_size = 0;
        }
    }
    return len;
}
#endif // ULL_BIS_DEBUG

static void ull_bis_pid_init(enum ULL_BIS_STREAM_TYPE_T type)
{
    memset(&pid_env[type], 0, sizeof(ull_bis_pid_t));
    pid_env[type].Kp = 0.000018f;
    pid_env[type].Ki = 0.000005f;
    pid_env[type].Kd = 0.000008f;
}

SRAM_TEXT_LOC
static void ull_bis_pid_adjust(enum ULL_BIS_STREAM_TYPE_T type, int32_t diff_time)
{
    float result_P, result_I, result_D;

    pid_env[type].diff_time0 = diff_time;
    result_P = pid_env[type].Kp * (float)(pid_env[type].diff_time0 - pid_env[type].diff_time1);
    result_I = pid_env[type].Ki * (float)pid_env[type].diff_time0;
    result_D = pid_env[type].Kd * (float)(pid_env[type].diff_time0 - 2 * pid_env[type].diff_time1 + pid_env[type].diff_time2);
    pid_env[type].result += (result_P + result_I + result_D);
    if (pid_env[type].result > MAX_TOTAL_TUNE_RATIO)
    {
        pid_env[type].result = MAX_TOTAL_TUNE_RATIO;
    }
    else if (pid_env[type].result < -MAX_TOTAL_TUNE_RATIO)
    {
        pid_env[type].result = -MAX_TOTAL_TUNE_RATIO;
    }

    pid_env[type].diff_time2 = pid_env[type].diff_time1;
    pid_env[type].diff_time1 = pid_env[type].diff_time0;

    if (type == MIC_STREAM)
    {
#if !(MIC_TUNE_USE_PLL)
        hal_cmu_audio_resample_enable();
#endif
        af_stream_tune(MIC_STREAM_ID, AUD_STREAM_CAPTURE, pid_env[type].result);
    }
    else if (type == I2S_STREAM)
    {
#if !(MIC_TUNE_USE_PLL) && !(OUTPUT_USE_DAC)
        hal_cmu_audio_resample_disable();
#endif

#if !(MIC_TUNE_USE_PLL) || (OUTPUT_USE_DAC)
        af_stream_tune(I2S_STREAM_ID, AUD_STREAM_PLAYBACK, pid_env[type].result);
#endif
    }
}

SRAM_TEXT_LOC
static uint32_t ull_bis_get_dma_time(enum AUD_STREAM_ID_T id, enum AUD_STREAM_T stream)
{
    uint32_t dmaIrqHappeningTimeUs = 0;
    uint32_t btclk;
    uint16_t btcnt;
    uint8_t adma_ch = HAL_DMA_CHAN_NONE;
    adma_ch = af_stream_get_dma_chan(id, stream);
    uint32_t dma_base = af_stream_get_dma_base_addr(id, stream);

    if (adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_dma_tc_clkcnt_get_by_ch_active(&btclk, &btcnt, adma_ch&0xFF, dma_base);
        dmaIrqHappeningTimeUs = btdrv_reg_op_bt_time_to_bts_active(btclk, HALF_SLOT_INV(btcnt));
    }

    return dmaIrqHappeningTimeUs;
}

SRAM_TEXT_LOC
static uint8_t ull_bis_tuning(enum ULL_BIS_STREAM_TYPE_T type, uint32_t dmaIrqHappeningTimeUs, int16_t anchor_offset)
{
    uint8_t buf_num = bes_ble_bis_ull_get_buf_num();
    uint8_t index = ull_bis_dma_get_index(pid_env[type].dma_cnt, buf_num);

    if (dmaIrqHappeningTimeUs != 0 &&
        pid_env[type].dma_cnt%TUNE_INTERVAL_DMA_CNT == 0 && pid_env[type].dma_cnt != 0)
    {
        uint16_t bis_handle = bes_ble_bis_ull_get_handle();
        uint32_t bis_anchor_time = btdrv_reg_op_big_anchor_timestamp_active(bis_handle&0xFF);
        int32_t dma_anchor_diff_time = ull_bis_clk_32_bit_diff(bis_anchor_time, dmaIrqHappeningTimeUs);
        int32_t diff_time = dma_anchor_diff_time - anchor_offset;

        if (anchor_offset > 0 && diff_time < -(int32_t)ULL_BIS_ISO_INTVL_US/2)
        {
            diff_time += ULL_BIS_ISO_INTVL_US;
        }

        if (ABS(diff_time) < TUNE_STABLE_THRESHOLD && (!pid_env[type].triggered) && index==0)
        {
            pid_env[type].triggered = true;
        }

        ull_bis_pid_adjust(type, diff_time);

        if (ABS(diff_time) > 1)
        {
            TRACE(0, "type %d dma %u anchor %u diff %d", type, dmaIrqHappeningTimeUs, bis_anchor_time, diff_time);
        }
    }

    pid_env[type].dma_cnt++;
    pid_env[type].dma_time = dmaIrqHappeningTimeUs;

    return pid_env[type].triggered?index:INVALID_INDEX;
}

static void ull_bis_set_dma_trigger(uint32_t current_time, uint32_t expect_time, uint8_t trigger_route)
{
    uint32_t trigger_time = expect_time - FRAME_US_CFG;
    uint32_t max_iter = 1000;

    while (ull_bis_clk_32_bit_diff(current_time, trigger_time) < 10000 && max_iter-- > 0)
    {
        trigger_time += ULL_BIS_ISO_INTVL_US;
    }

    if (ull_bis_clk_32_bit_diff(current_time, trigger_time) < 10000)
    {
        TRACE(0, "[%s] max_iter exhausted, invalid trigger_time %u current_time %u route %d, skip",
              __func__, trigger_time, current_time, trigger_route);
        return;
    }

    TRACE(0, "current_time %u trigger_time %u trigger route %d", current_time, trigger_time, trigger_route);

    btdrv_enable_playback_triggler(ACL_TRIGGLE_MODE);
    bt_syn_ble_set_tg_ticks(trigger_time, trigger_route);
}

SRAM_TEXT_LOC
static uint32_t source_mic_data_capture_handler(uint8_t *buf, uint32_t len)
{
    GPIO_PULSE(MIC_IRQ_GPIO);

#if ULL_BIS_DEBUG
    uint32_t stime = hal_fast_sys_timer_get();
#endif

    uint32_t dma_time =  ull_bis_get_dma_time(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    uint8_t index = ull_bis_tuning(MIC_STREAM, dma_time, MIC_ANCHOR_OFFSET_US);

    if (index != INVALID_INDEX)
    {
        uint32_t *iso_buf = bes_ble_bis_ull_get_iso_buf_ptr();
        int16_t *write_ptr = (int16_t *)iso_buf[index];

#if ULL_BIS_DEBUG
        TRACE(0, "index %d iso_buf: %x", index, iso_buf[index]);
#endif

        memcpy(write_ptr, buf, len);

#if GPIO_TEST
        if (gpio_flag)
        {
            gpio_flag = false;
            // This frame becomes the SINK's "remote" data after BLE broadcast, so
            // tag it with the remote marker to verify its slot placement at merge.
            *write_ptr = GPIO_TEST_MARKER_REMOTE;
            GPIO_PULSE(MIC_FLAG_GPIO);
        }
#endif

#if ULL_BIS_DEBUG
        DUMP16("%04x ", buf, 12);
#endif
    }

#if ULL_BIS_DEBUG
    uint32_t etime = hal_fast_sys_timer_get();
    uint32_t use_time_in_us = FAST_TICKS_TO_US(etime - stime);
    TRACE(0, "spend time: %d",  use_time_in_us);
#endif

    return len;
}

SRAM_TEXT_LOC
static uint32_t sink_mic_data_capture_handler(uint8_t *buf, uint32_t len)
{
    GPIO_PULSE(MIC_IRQ_GPIO);

#if ULL_BIS_DEBUG
    uint32_t stime = hal_fast_sys_timer_get();
#endif

    uint32_t dma_time =  ull_bis_get_dma_time(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    uint8_t index = ull_bis_tuning(MIC_STREAM, dma_time, MIC_ANCHOR_OFFSET_US - SINK_MIC_TRIGGER_OFFSET);

    if (index != INVALID_INDEX)
    {
        uint16_t dma_time_len = sizeof(pid_env[MIC_STREAM].dma_time);
        while (AvailableOfCQueue(&mic_data_queue) < (int)(dma_time_len + len) &&
               LengthOfCQueue(&mic_data_queue) >= (int)(dma_time_len + len))
        {
            int ret = CQ_ERR;
            ret = DeCQueue(&mic_data_queue, NULL, dma_time_len);
            ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
            ret = DeCQueue(&mic_data_queue, NULL, len);
            ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
        }

#if ULL_BIS_DEBUG
        TRACE(0, "index %d iso_buf: %x", index, iso_buf[index]);
#endif

#if GPIO_TEST
        if (gpio_flag)
        {
            gpio_flag = false;
            *((int16_t*)buf) = GPIO_TEST_MARKER;
            GPIO_PULSE(MIC_FLAG_GPIO);
        }
#endif

#if ULL_BIS_DEBUG
        DUMP16("%04x ", buf, 12);
#endif

        int ret = CQ_ERR;
        ret = EnCQueue(&mic_data_queue, (uint8_t*)&pid_env[MIC_STREAM].dma_time, dma_time_len);
        ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
        ret = EnCQueue(&mic_data_queue, buf, len);
        ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
    }

#if ULL_BIS_DEBUG
    uint32_t etime = hal_fast_sys_timer_get();
    uint32_t use_time_in_us = FAST_TICKS_TO_US(etime - stime);
    TRACE(0, "spend time: %d",  use_time_in_us);
#endif

    return len;
}

static void mic_stream_start(enum ULL_BIS_ROLE_T role)
{
    struct AF_STREAM_CONFIG_T mic_cfg;

    uint8_t *mic_capture_buf = NULL;
    uint32_t mic_capture_data_size = ULL_BIS_FRAME_LEN;

    memset(&mic_cfg, 0, sizeof(mic_cfg));
    uint32_t chan_map = 0;

    for (uint32_t i = 0; i < MIC_CHN_NUM_CFG; i++) {
        // chan_map |= AUD_CHANNEL_MAP_DIGMIC_CH0 << i; // digital mic
        chan_map |= AUD_CHANNEL_MAP_CH0 << i; // analog mic
    }

    mic_cfg.bits = (enum AUD_BITS_T)BIT_DEPTH_CFG;
    mic_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)MIC_CHN_NUM_CFG;
    mic_cfg.channel_map = (AUD_CHANNEL_MAP_T)chan_map;
    mic_cfg.sample_rate = (enum AUD_SAMPRATE_T)MIC_SAMPLE_RATE_CFG;
    mic_cfg.device = AUD_STREAM_USE_INT_CODEC;
    mic_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
    mic_cfg.vol = TGT_VOLUME_LEVEL_7;
    if (role == ULL_BIS_SOURCE)
        mic_cfg.handler = source_mic_data_capture_handler;
    else if (role == ULL_BIS_SINK) {
        mic_cfg.handler = sink_mic_data_capture_handler;
        syspool_get_buff(&last_iso_buffer, ULL_BIS_FRAME_LEN);
        ASSERT(last_iso_buffer, "[%s] fail to get buff", __func__);
    }
    mic_cfg.data_size = mic_capture_data_size*2;
    syspool_get_buff(&mic_capture_buf, mic_cfg.data_size);
    mic_cfg.data_ptr = AUDIO_CACHE_2_UNCACHE(mic_capture_buf);

    TRACE(3,"[%s] mic capture sample_rate: %d, bits = %d", __func__, mic_cfg.sample_rate, mic_cfg.bits);

#if (MIC_TUNE_USE_PLL)
    hal_cmu_audio_resample_disable();
#else
    hal_cmu_audio_resample_enable();
#endif
    af_set_priority(AF_USER_BIS_TRAN_PLAYBACK, osPriorityHigh);
    af_stream_tune(MIC_STREAM_ID, AUD_STREAM_CAPTURE, 0);

    af_stream_open(MIC_STREAM_ID, AUD_STREAM_CAPTURE, &mic_cfg);

    af_stream_dma_tc_irq_enable(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    uint8_t adma_ch = af_stream_get_dma_chan(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    uint32_t dma_base = af_stream_get_dma_base_addr(MIC_STREAM_ID, AUD_STREAM_CAPTURE);

    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
    }
    btdrv_syn_clr_trigger(MIC_TRIGGER_CH);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC, AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC, AUD_STREAM_CAPTURE, AF_CODEC_SYNC_TYPE_BT, true);
    af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC, AUD_STREAM_CAPTURE, MIC_TRIGGER_CH);

    af_stream_start(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
}

SRAM_TEXT_LOC
static uint32_t i2s_data_playback_handler(uint8_t *buf, uint32_t len)
{
    GPIO_PULSE(RX_IRQ_GPIO);

    memset(buf, 0, len);

    uint32_t dma_time =  ull_bis_get_dma_time(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
    uint8_t index = ull_bis_tuning(I2S_STREAM, dma_time, I2S_ANCHOR_OFFSET_US);

    if (index != INVALID_INDEX)
    {
        uint32_t *iso_buf = bes_ble_bis_ull_get_iso_buf_ptr();
        int16_t *read_ptr = (int16_t *)iso_buf[index];

#if ULL_BIS_DEBUG
        TRACE(0, "index %d iso_buf: %x", index, iso_buf[index]);
#endif

        const int16_t *tmp_ptr = read_ptr;
        uint8_t invl = (*(tmp_ptr - 6) >> 13) & 0x01;
        if (invl && last_iso_buffer) { // 0: OK, 1: NOK for this ISO BUFF
            TRACE(0, "[%s] ISO buffer error: invl:0x%02x, consecutive_err_flag:0x%x ", __func__, invl, consecutive_err_flag);
            if (consecutive_err_flag == true) {
                memset(last_iso_buffer, 0, ULL_BIS_FRAME_LEN);
            }
            read_ptr = (int16_t *)last_iso_buffer;
            consecutive_err_flag = true;
        } else {
            ASSERT(last_iso_buffer, "[%s] last_iso_buffer is null", __func__);
            memcpy((int16_t*)last_iso_buffer, read_ptr, ULL_BIS_FRAME_LEN);
            consecutive_err_flag = false;
        }
#if GPIO_TEST
        // read_ptr points at the remote (BLE source) frame; it carries the remote
        // marker when the source tagged this frame.
        if (*read_ptr == GPIO_TEST_MARKER_REMOTE)
        {
            GPIO_PULSE(RX_FLAG_GPIO);
        }
#endif

        uint16_t frame_len = ULL_BIS_FRAME_LEN;
        uint32_t mic_dmatime = 0;
        uint32_t rx_dmatime = pid_env[I2S_STREAM].dma_time;
        uint16_t dma_time_len = sizeof(pid_env[I2S_STREAM].dma_time);

        // Loop guard against unbounded work in this DMA/IRQ handler. Each iteration
        // either consumes one (dma_time + frame) pair from mic_data_queue or breaks.
        // The queue can hold at most mic_data_queue_size / (dma_time_len + frame_len)
        // pairs, so the loop normally drains in a few iterations. If the mic side
        // misbehaves and floods the queue with stale timestamps, this cap keeps the
        // handler bounded instead of doing many DeCQueue calls in one callback.
        uint32_t max_iter = mic_data_queue_size / (dma_time_len + frame_len) + 1;

        for (; max_iter > 0; max_iter--)
        {
            if (CQ_OK != PeekCQueueToBuf(&mic_data_queue, (uint8_t*)&mic_dmatime, dma_time_len))
            {
#if ULL_BIS_DEBUG
                TRACE(0, "read time fail, q_len=%d", LengthOfCQueue(&mic_data_queue));
#endif
                break;
            }
            else
            {
                int32_t dma_diff_time = ull_bis_clk_32_bit_diff(mic_dmatime, rx_dmatime);
                int32_t expect_diff_time = I2S_ANCHOR_OFFSET_US - MIC_ANCHOR_OFFSET_US;
                int32_t diff_time = dma_diff_time - expect_diff_time;

#if ULL_BIS_DEBUG
                TRACE(0, "combine diff_time: %d mic %u i2s %u", diff_time, mic_dmatime, rx_dmatime);
#endif

                if (ABS(diff_time) < COMBINE_DIFF_THRESHOLD)
                {
                    uint8_t *mic_cache = ull_bis_env.frame_cache;
                    int ret = CQ_ERR;
                    ret = DeCQueue(&mic_data_queue, NULL, dma_time_len);
                    ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
                    ret = DeCQueue(&mic_data_queue, mic_cache, frame_len);
                    ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);

                    const int16_t *local = (int16_t *)mic_cache;
                    const int16_t *remote = read_ptr;
                    int16_t *buf_ptr = (int16_t *)buf;

                    const int chn = (int)MIC_CHN_NUM_CFG;
                    int num_frames = frame_len / sizeof(int16_t);
                    int num_frames_per_ch = num_frames / chn;

                    // Interleave one sample slot at a time: [local chn..][remote chn..].
                    // Direct int16 stores with linearly advancing pointers avoid the
                    // per-iteration memcpy call overhead in this DMA/IRQ hot path.
                    for (int i = 0; i < num_frames_per_ch; i++)
                    {
                        for (int c = 0; c < chn; c++)
                        {
                            *buf_ptr++ = *local++;
                        }
                        for (int c = 0; c < chn; c++)
                        {
                            *buf_ptr++ = *remote++;
                        }
                    }

#if GPIO_TEST
                    // Verify the interleaved TDM slot layout is aligned, not just
                    // that a frame head was reached. With the [local chn..][remote
                    // chn..] layout, the first local sample must land in slot 0 and
                    // the first remote sample must land in slot chn. Probe both:
                    //   - MIC_CACHE_FLAG_GPIO pulses when the local slot is aligned.
                    //   - COMBINE_GPIO pulses only when BOTH local and remote slots
                    //     are aligned, i.e. the whole interleave is correct.
                    const int16_t *probe = (const int16_t *)buf;
                    bool local_ok  = (probe[0]   == GPIO_TEST_MARKER);
                    bool remote_ok = (probe[chn] == GPIO_TEST_MARKER_REMOTE);

                    if (local_ok)
                    {
                        GPIO_PULSE(MIC_CACHE_FLAG_GPIO);
                    }

                    if (local_ok && remote_ok)
                    {
                        GPIO_PULSE(COMBINE_GPIO);
                    }

                    // Serial-log judgement so alignment can be read without a scope.
                    // Only log when a marker actually shows up at either expected
                    // slot, i.e. this is a probe-tagged frame, to avoid flooding.
                    //
                    // The judgement has two independent parts:
                    //   1. SPATIAL alignment (slot placement): local must land in
                    //      slot 0 and remote in slot chn -> local/remote MATCH/MISS.
                    //   2. TEMPORAL alignment (same capture instant): the local and
                    //      remote samples interleaved here are paired by timestamp,
                    //      not by marker. The merge only runs when |diff_time| is
                    //      within COMBINE_DIFF_THRESHOLD, so a small diff_time proves
                    //      the two sides come from the same capture instant. Dump the
                    //      raw mic/rx dma_time and diff_time so this can be verified.
                    if (local_ok || remote_ok)
                    {
                        TRACE(0, "[tdm-align] chn=%d local=%s(slot0=%04x) remote=%s(slot%d=%04x) "
                                 "spatial=%s | mic=%u rx=%u diff=%d thr=%d temporal=%s",
                              chn,
                              local_ok ? "MATCH" : "MISS", (uint16_t)probe[0],
                              remote_ok ? "MATCH" : "MISS", chn, (uint16_t)probe[chn],
                              (local_ok && remote_ok) ? "ALIGNED" : "MISALIGNED",
                              mic_dmatime, rx_dmatime, diff_time, COMBINE_DIFF_THRESHOLD,
                              (ABS(diff_time) < COMBINE_DIFF_THRESHOLD) ? "PAIRED" : "SKEWED");
                    }
#endif

#if ULL_BIS_DEBUG
                    DUMP16("%04x ", buf, 24);
#endif

                    break;
                }
                else if (diff_time > 0)
                {
                    int ret = CQ_ERR;
                    ret = DeCQueue(&mic_data_queue, NULL, dma_time_len);
                    ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
                    ret = DeCQueue(&mic_data_queue, NULL, frame_len);
                    ASSERT(ret == CQ_OK, "%s line %d", __func__, __LINE__);
                }
                else if (diff_time < 0)
                {
                    break;
                }
            }
        }

        // Distinguish the iteration-cap exit from the in-body break exits. Every
        // other exit uses break (which leaves max_iter > 0), so reaching the cap
        // means the loop fell through its condition with max_iter == 0, i.e. the
        // mic queue was flooded with stale timestamps and we bailed out early.
        if (max_iter == 0)
        {
            TRACE(0, "[%s] max_iter exhausted, q_len=%d, skip rest", __func__, LengthOfCQueue(&mic_data_queue));
        }
    }

    return len;
}

static void i2s_stream_start(void)
{
    struct AF_STREAM_CONFIG_T i2s_cfg;
    uint8_t channel_num = I2S_CHN_NUM;
    if (I2S_CHN_NUM > AUD_CHANNEL_NUM_2)
    {
        channel_num = AUD_CHANNEL_NUM_8;
    }

    uint8_t *i2s_playback_buf = NULL;
    uint32_t i2s_playback_data_size = (uint32_t)((uint64_t)channel_num * I2S_SAMPLE_RATE *
                                                 BIT_DEPTH_CFG * FRAME_US_CFG / 8 / 1000000);

    memset(&i2s_cfg, 0, sizeof(i2s_cfg));
    uint32_t chan_map = 0;

    for (uint32_t i = 0; i < channel_num; i++) {
        chan_map |= AUD_CHANNEL_MAP_CH0 << i;
    }

    i2s_cfg.bits = (enum AUD_BITS_T)BIT_DEPTH_CFG;
    i2s_cfg.channel_num = (enum AUD_CHANNEL_NUM_T)channel_num;
    i2s_cfg.channel_map = (AUD_CHANNEL_MAP_T)chan_map;
    i2s_cfg.sample_rate = I2S_SAMPLE_RATE;
    /* speaker output test */
#if (OUTPUT_USE_DAC)
    i2s_cfg.device = AUD_STREAM_USE_INT_CODEC2;
    i2s_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
#else
    i2s_cfg.device = AUD_STREAM_USE_TDM0_MASTER;
    i2s_cfg.io_path = AUD_IO_PATH_NULL;
    i2s_cfg.slot_cycles =  i2s_cfg.bits;
    i2s_cfg.fs_cycles = i2s_cfg.bits;
    i2s_cfg.fs_edge = AUD_FS_FIRST_EDGE_POS;
#endif
    i2s_cfg.vol = TGT_VOLUME_LEVEL_7;
    i2s_cfg.handler = i2s_data_playback_handler;
    i2s_cfg.data_size = i2s_playback_data_size*2;
    syspool_get_buff(&i2s_playback_buf, i2s_cfg.data_size);
    i2s_cfg.data_ptr = AUDIO_CACHE_2_UNCACHE(i2s_playback_buf);

    TRACE(3,"[%s] i2s playback sample_rate: %d, bits = %d", __func__, i2s_cfg.sample_rate, i2s_cfg.bits);

#if (OUTPUT_USE_DAC)
    hal_cmu_audio_resample_enable();
#else
    hal_cmu_audio_resample_disable();
#endif

    af_stream_tune(I2S_STREAM_ID, AUD_STREAM_PLAYBACK, 0);
    af_stream_open(I2S_STREAM_ID, AUD_STREAM_PLAYBACK, &i2s_cfg);

    af_stream_dma_tc_irq_enable(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
    uint8_t adma_ch = af_stream_get_dma_chan(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
    uint32_t dma_base = af_stream_get_dma_base_addr(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);

    if(adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_enable_dma_tc(adma_ch&0xFF, dma_base);
    }

    btdrv_syn_clr_trigger(I2S_TRIGGER_CH);
#if (OUTPUT_USE_DAC)
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC2, AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, false);
    af_codec_sync_device_config(AUD_STREAM_USE_INT_CODEC2, AUD_STREAM_PLAYBACK, AF_CODEC_SYNC_TYPE_BT, true);
    af_codec_set_device_bt_sync_source(AUD_STREAM_USE_INT_CODEC2, AUD_STREAM_PLAYBACK, I2S_TRIGGER_CH);
#else
    af_i2s_sync_config(I2S_STREAM_ID,AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, false);
    af_i2s_sync_config(I2S_STREAM_ID,AUD_STREAM_PLAYBACK, AF_I2S_SYNC_TYPE_BT, true);
#endif

    af_stream_start(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
}

static void ull_bis_hci_cmp_handler(uint16_t cmd_opcode, struct hci_cmd_evt_param_t *param)
{
    TRACE(0, "%s op %x status %x", __func__, cmd_opcode, param->event_status);

    // For a host-initiated termination, only tear down the local audio/data
    // path once the controller has acknowledged the BIG termination. This
    // keeps the audio shutdown in step with the controller state and avoids
    // moving stale ISO buffer data while the BIG is still up.
    if (cmd_opcode == HCI_DBG_TERMINATE_LOW_LATENCY_BIG)
    {
        ull_bis_close();
    }
}

static void ull_bis_le_evt_handler(const ble_gap_evt_packet_t *pkt)
{
    if (pkt == NULL)
    {
        return;
    }

    // LE Meta Event: evt_code == 0x3E, data[0] == subcode.
    if (pkt->evt_code == HCI_LE_META_EVT &&
        pkt->length >= 3 &&
        pkt->data[0] == HCI_LE_EV_BIG_SYNC_LOST)
    {
        // data[1] = big_handle, data[2] = reason.
        TRACE(3, "[%s] BIG sync lost big_handle=%u reason=0x%02x, closing",
              __func__, pkt->data[1], pkt->data[2]);
        bes_ble_gap_unregister_user_event_report();
        ull_bis_close();
    }
}

static void ull_bis_start_connect(bt_bdaddr_t addr)
{
    gap_init_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_INIT_FILTER_POLICY_NO_FILTER_NO_DECISIONS;
    params.peer_type = BT_ADDR_TYPE_PUBLIC;
    params.initiating_phys = GAP_PHY_BIT_LE_2M;
    params.peer_addr = addr;

    gap_start_initiating(&params, ull_bis_source_callback);
}

static int ull_bis_source_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
#if ULL_BIS_DEBUG
    TRACE(0, "hdl %x event: %d", connhdl, event);
#endif
    if (event == GAP_INIT_EVENT_SCAN_ADV_REPORT)
    {
        const gap_adv_report_t *adv_report = param.init_adv_report;
        if (adv_report->data_length)
        {
#if ULL_BIS_DEBUG
            TRACE(1, "adv_report->data_length: %d", adv_report->data_length);
            DUMP8("%02x ", adv_report->data, adv_report->data_length);
#endif

            BLE_ADV_DATA_T *particle;
            for (uint32_t offset = 0; offset < adv_report->data_length;)
            {
                particle = (BLE_ADV_DATA_T *)(adv_report->data + offset);

                uint16_t servicesUuid = ULL_BIS_SERVICE_UUID;
                if ((BLE_ADV_TYPE_SERVICE_16_BIT_DATA == particle->type) &&
                        (!memcmp(particle->value, (void *)&servicesUuid, sizeof(servicesUuid))))
                {
                    TRACE(0, "found tareget device!");
                    ull_bis_env.scan_target_found = true;
                    gap_disable_scanning();
                    ull_bis_start_connect(adv_report->peer_addr);
                    break;
                }
                offset += (ADV_PARTICLE_HEADER_LEN + particle->length);
            }
        }
    }
    else if (event == GAP_INIT_EVENT_SCAN_STOPPED)
    {
        // Scan stopped. If the target SINK was found, this stop was triggered
        // by us on purpose (we proceed to connect), so ignore it. Otherwise the
        // scan window (duration_10ms) expired without finding the SINK, i.e. a
        // scan timeout (controller LE Meta Event subevent 0x11). Tear down the
        // ULL BIS source so the user can restart it via the UART command.
        if (!ull_bis_env.scan_target_found)
        {
            TRACE(0, "[%s] scan timeout, no SINK found, closing source. "
                     "Restart with the ull_bis_source UART command.", __func__);
            ull_bis_close();
        }
    }
    else if (event == GAP_CONN_EVENT_OPENED)
    {
        struct hci_dbg_set_low_latency_big_params p_cmd = {0};

        p_cmd.acl_conhdl = connhdl;
        p_cmd.sdu_interval[0] = ULL_BIS_SDU_INTVL_US & 0xFF;
        p_cmd.sdu_interval[1] = (ULL_BIS_SDU_INTVL_US >> 8) & 0xFF;
        p_cmd.sdu_interval[2] = (ULL_BIS_SDU_INTVL_US >> 16) & 0xFF;
        p_cmd.max_pdu = ULL_BIS_MAX_PDU;
        p_cmd.irc = ULL_BIS_IRC_CFG;
        p_cmd.phy = ULL_BIS_PHY;
        p_cmd.pref_rate = ULL_BIS_PREFER_RATES_CFG;
        p_cmd.ull_bis_hdtp_hb_option = ULL_BIS_HDTE_CFG;
        p_cmd.adv_hdl = 0xFF;
        p_cmd.encryption = 0;
        memset(p_cmd.broadcast_code, 0, sizeof(p_cmd.broadcast_code));

        gap_send_raw_hci_cmd(HCI_DBG_SET_LOW_LATENCY_BIG_PARAMS, sizeof(struct hci_dbg_set_low_latency_big_params),
            (uint8_t *)&p_cmd, ull_bis_hci_cmp_handler, NULL);
    }
    else if (event == GAP_CONN_EVENT_CLOSED)
    {
        // ULL BIS by design: the ACL link is only used to negotiate BIG params
        // (sent on OPENED), then intentionally torn down. The audio path is
        // carried by the standalone BIG broadcast, so the ISO data path and the
        // audio stream are set up here on CLOSED. This is NOT a copy/paste typo.
        struct hci_le_setup_iso_data_path p_cmd = {0};
        uint16_t bis_handle = bes_ble_bis_ull_get_handle();
        p_cmd.iso_handle = bis_handle;
        p_cmd.data_path_direction = 0;
        p_cmd.data_path_id = 0;

        gap_send_raw_hci_cmd(HCI_LE_SETUP_ISO_DATA_PATH, sizeof(struct hci_le_setup_iso_data_path),
            (uint8_t *)&p_cmd, ull_bis_hci_cmp_handler, NULL);

        mic_stream_start(ULL_BIS_SOURCE);

        uint32_t bis_anchor_time = btdrv_reg_op_big_anchor_timestamp(bis_handle&0xFF);
        uint32_t current_time = btdrv_reg_op_syn_get_cis_curr_time();
        uint32_t expect_time = bis_anchor_time + MIC_ANCHOR_OFFSET_US;

        ull_bis_set_dma_trigger(current_time, expect_time, MIC_TRIGGER_CH);
    }

    return 0;
}

// Apply the cached ISO quality-report config to the controller. Sink-only:
// over a window of iso_qr_evt_cnt BIG events the controller reports the
// CRC-error count and the actual lost-packet count. When disabled, the window
// is set to 0 so the controller stops reporting.
static void ull_bis_apply_iso_quality_report(void)
{
    uint16_t bis_handle = bes_ble_bis_ull_get_handle();
    uint16_t evt_cnt = ull_bis_env.iso_qr_enable ? ull_bis_env.iso_qr_evt_cnt : 0;

    TRACE(3, "[%s] enable=%d evt_cnt=%u handle=0x%04x", __func__,
          ull_bis_env.iso_qr_enable, evt_cnt, bis_handle);

    bes_bt_me_dbg_set_iso_quality_rep_thr(bis_handle, evt_cnt, 0, 0, 0, 0, 0, 0, 0);
}

static int ull_bis_sink_callback(uintptr_t connhdl, gap_init_event_t event, gap_init_callback_param_t param)
{
#if ULL_BIS_DEBUG
    TRACE(0, "hdl %x event: %d", connhdl, event);
#endif
    if (event == GAP_CONN_EVENT_CLOSED)
    {
        // A 0x08 (Connection Timeout) close means the ACL dropped abnormally
        // before the BIG was established. Tear the sink down and bring it back
        // up so it re-advertises and waits for the source again.
        if (param.conn_closed->error_code == BT_LL_ERR_CON_TIMEOUT)
        {
            TRACE(0, "[%s] sink ACL timeout (0x08), reopen sink", __func__);
            ull_bis_close();
            ull_bis_open(ULL_BIS_SINK, NULL);
            return 0;
        }

        // ULL BIS by design: the ACL link only carries BIG param negotiation and
        // is intentionally torn down afterwards; the audio path runs over the
        // standalone BIG broadcast. Starting the streams here on CLOSED is the
        // intended sink behavior, NOT a copy/paste typo.
        mic_stream_start(ULL_BIS_SINK);
        i2s_stream_start();

        uint16_t bis_handle = bes_ble_bis_ull_get_handle();
        uint32_t bis_anchor_time = btdrv_reg_op_big_anchor_timestamp(bis_handle&0xFF);
        uint32_t current_time = btdrv_reg_op_syn_get_cis_curr_time();
        uint32_t mic_expect_time = bis_anchor_time + MIC_ANCHOR_OFFSET_US;
        uint32_t i2s_expect_time = bis_anchor_time + I2S_ANCHOR_OFFSET_US + I2S_TRIGGER_OFFSET;
#if (MIC_TUNE_USE_PLL)
#if (!OUTPUT_USE_DAC)
        switch (ull_bis_env.mic_chn_num)
        {
        case 1:
            i2s_expect_time += 13; // experexternal value for 1 channel, 750 us pdu
            break;
        case 2:
            i2s_expect_time += 75; // experexternal value for 2 channel, 750 us pdu
            break;
        default:
            break;
        }
#endif
#endif
        ull_bis_set_dma_trigger(current_time, mic_expect_time, MIC_TRIGGER_CH);
        ull_bis_set_dma_trigger(current_time, i2s_expect_time, I2S_TRIGGER_CH);

        ull_bis_apply_iso_quality_report();

        // BIG is up: the sink is now established.
        ull_bis_env.sink_established = true;

        bes_ble_gap_register_user_event_report(ull_bis_le_evt_handler);
    }
    return 0;
}

static void ull_bis_start_adv(void)
{
    uint8_t adv_data[256] = {0};
    uint8_t adv_data_len = 0;

    adv_data[0] = BES_GAPM_ADV_AD_TYPE_FLAGS_INFO_LENGTH;
    adv_data[1] = BES_GAP_AD_TYPE_FLAGS;
    adv_data[2] = BES_GAP_LE_GEN_DISCOVERABLE_FLG_BIT | BES_GAP_BR_EDR_NOT_SUPPORTED_BIT;
    adv_data_len = 3;

    struct ltv_ull_bis_advdata
    {
        uint8_t len;
        uint8_t type;
        uint16_t ull_bis_uuid;
    } ull_bis_advData;

    ull_bis_advData.type = BES_GAP_AD_TYPE_SERVICE_16_BIT_DATA;
    ull_bis_advData.ull_bis_uuid = ULL_BIS_SERVICE_UUID;
    ull_bis_advData.len = sizeof(ull_bis_advData) - sizeof(ull_bis_advData.len);
    memcpy(&adv_data[adv_data_len], &ull_bis_advData, sizeof(ull_bis_advData));
    adv_data_len += sizeof(ull_bis_advData);

    // Local Name
    const char *local_name = bt_get_ble_local_name();
    if (local_name != NULL)
    {
        uint32_t name_len = strlen(local_name);
        uint32_t avail = (sizeof(adv_data) > (uint32_t)adv_data_len + 2) ?
                         (sizeof(adv_data) - (uint32_t)adv_data_len - 2) : 0;
        if (name_len > avail)
        {
            TRACE(3, "[%s] local name truncated %u -> %u", __func__, name_len, avail);
            name_len = avail;
        }
        if (name_len > 0)
        {
            adv_data[adv_data_len] = (uint8_t)(name_len + sizeof(uint8_t));
            adv_data_len++;
            adv_data[adv_data_len] = BES_GAP_AD_TYPE_COMPLETE_NAME;
            adv_data_len++;
            memcpy(&adv_data[adv_data_len], local_name, name_len);
            adv_data_len += name_len;
        }
    }

    gap_adv_param_t adv = {0};
    adv.force_start = true;
    adv.enable_scan_req_notify = false;
    adv.connectable = true;
    adv.scannable = true;
    adv.use_legacy_pdu = true;
    adv.include_tx_power_data = false;
    adv.policy = GAP_ADV_ACCEPT_ALL_CONN_SCAN_REQS;
    adv.continue_advertising = true;
    adv.own_addr_type = BT_ADDR_TYPE_PUBLIC;

    uint8_t adv_handle = gap_create_advertising_set(&adv, (gap_adv_callback_t)ull_bis_sink_callback);
    gap_set_adv_data(adv_handle, adv_data, adv_data_len);
    gap_enable_advertising(adv_handle, 0, 0);

    ull_bis_env.sink_adv_handle = adv_handle;
}

static void ull_bis_start_scan(void)
{
    gap_scan_param_t params = {(bt_addr_type_t)0};

    params.own_addr_type = BT_ADDR_TYPE_PUBLIC;
    params.filter_policy = GAP_SCAN_FILTER_POLICY_EXT_UNFILTERED;
    params.active_scan = false;
    params.filter_duplicated = true;
    params.slow_scan = false;
    params.continue_scanning = false;
    params.has_custom_scan_timing = false;
    params.dont_auto_start = false;
    params.duration_10ms = 10000;

    ull_bis_env.scan_target_found = false;
    gap_start_scanning(&params, (gap_scan_callback_t)ull_bis_source_callback);
}

// Map a base PHY rate number to its app_gaf_hdt_rates_bf pref_rate bit.
//
// pref_rate only ever carries a base-rate bit; whether HDT-E is enabled is an
// independent choice (see the hdt_e config field) and is not derived from the
// rate number here. HDT-E, when on, doubles the effective over-the-air rate,
// but the pref_rate bit stays the same base value.
//   2 -> HDT_2, 3 -> HDT_3, 4 -> HDT_4, 6 -> HDT_6, 7 -> HDT_7_5
// Returns true and fills *pref_rate on a valid base rate number.
static bool ull_bis_rate_num_to_pref(uint32_t rate_num, uint32_t *pref_rate)
{
    switch (rate_num)
    {
        case 2: *pref_rate = APP_GAF_PHY_RATES_BIT_LE_HDT_2;   return true;
        case 3: *pref_rate = APP_GAF_PHY_RATES_BIT_LE_HDT_3;   return true;
        case 4: *pref_rate = APP_GAF_PHY_RATES_BIT_LE_HDT_4;   return true;
        case 6: *pref_rate = APP_GAF_PHY_RATES_BIT_LE_HDT_6;   return true;
        case 7: *pref_rate = APP_GAF_PHY_RATES_BIT_LE_HDT_7_5; return true;
        default: return false;
    }
}

void ull_bis_open(enum ULL_BIS_ROLE_T role, const struct ull_bis_stream_cfg_t *cfg)
{
    if (ull_bis_env.opened)
    {
        TRACE(1, "[%s] already opened, close first", __func__);
        return;
    }

    if (role != ULL_BIS_SOURCE && role != ULL_BIS_SINK)
    {
        TRACE(1, "[%s] invalid role %d, abort", __func__, role);
        return;
    }

    ull_bis_env.frame_us = (cfg && cfg->frame_us) ? cfg->frame_us : FRAME_US;
    ull_bis_env.mic_chn_num = (cfg && cfg->mic_chn_num) ? cfg->mic_chn_num : MIC_CHN_NUM;
    ull_bis_env.irc = (cfg && cfg->irc) ? cfg->irc : ULL_BIS_IRC;
    ull_bis_env.hb_en = cfg ? (cfg->hb_en ? 1 : 0) : 1;

    // Resolve the PHY base rate. A rate of 0 (or an unrecognized number) falls
    // back to the default base rate. HDT-E is an independent flag (defaults on).
    uint32_t rate_num = (cfg && cfg->rate) ? cfg->rate : ULL_BIS_PREFER_RATE_NUM;
    if (!ull_bis_rate_num_to_pref(rate_num, &ull_bis_env.pref_rate))
    {
        TRACE(3, "[%s] invalid rate %u, fallback to default %u",
              __func__, rate_num, (uint32_t)ULL_BIS_PREFER_RATE_NUM);
        rate_num = ULL_BIS_PREFER_RATE_NUM;
        ull_bis_rate_num_to_pref(rate_num, &ull_bis_env.pref_rate);
    }
    ull_bis_env.hdt_e_en = cfg ? (cfg->hdt_e ? 1 : 0) : ULL_BIS_HDT_E_DEFAULT;

    // ISO quality report defaults to disabled; only set the window default if it
    // has never been configured (env is static/zero-initialized). The enable flag
    // and any previously configured window are preserved across open/close so a
    // runtime ull_bis_set_iso_quality_report() before open still takes effect.
    if (ull_bis_env.iso_qr_evt_cnt == 0)
    {
        ull_bis_env.iso_qr_evt_cnt = ULL_BIS_ISO_QR_DEFAULT_EVT_CNT;
    }

    switch (ull_bis_env.mic_chn_num)
    {
        case AUD_CHANNEL_NUM_1:
        case AUD_CHANNEL_NUM_2:
        case AUD_CHANNEL_NUM_3:
        case AUD_CHANNEL_NUM_4:
        case AUD_CHANNEL_NUM_5:
        case AUD_CHANNEL_NUM_6:
        case AUD_CHANNEL_NUM_7:
        case AUD_CHANNEL_NUM_8:
            break;
        default:
            TRACE(1, "[%s] invalid mic_chn_num %u, fallback to default", __func__, ull_bis_env.mic_chn_num);
            ull_bis_env.mic_chn_num = MIC_CHN_NUM;
            break;
    }

    if (ull_bis_env.irc < 1 || ull_bis_env.irc > 7)
    {
        TRACE(1, "[%s] invalid irc %u, fallback to default", __func__, ull_bis_env.irc);
        ull_bis_env.irc = ULL_BIS_IRC;
    }

    ull_bis_env.sdu_intvl_us = ull_bis_env.frame_us;
    ull_bis_env.iso_intvl_us = ull_bis_env.sdu_intvl_us * ULL_BIS_ISO_PER_SDU;
    ull_bis_env.frame_len = (uint32_t)((uint64_t)ull_bis_env.mic_chn_num * MIC_SAMPLE_RATE *
                            BIT_DEPTH * ull_bis_env.frame_us / 8 / 1000000);
    ull_bis_env.max_pdu = ull_bis_env.frame_len;
    ull_bis_env.tune_interval_dma_cnt = ULL_BIS_TUNE_ISO_INTERVALS * ull_bis_env.iso_intvl_us / ull_bis_env.sdu_intvl_us;

    // mic_data_queue stores (dma_time + frame) pairs. The queue must hold at
    // least one full pair; otherwise EnCQueue always truncates and the
    // i2s_data_playback_handler loop guard (mic_data_queue_size / pair_size)
    // would silently degrade to a single iteration. Catch this misconfiguration
    // here instead of failing silently at runtime.
    mic_data_queue_size = MIC_DATA_CACHE_NUM * ull_bis_env.frame_len;
    ASSERT((uint32_t)(sizeof(pid_env[MIC_STREAM].dma_time) + ull_bis_env.frame_len) <= mic_data_queue_size,
           "[%s] frame_len=%u too large: dma_time(%u)+frame_len > mic_data_queue_size(%u)",
           __func__, ull_bis_env.frame_len,
           (uint32_t)sizeof(pid_env[MIC_STREAM].dma_time), mic_data_queue_size);

    TRACE(5, "[%s] frame_us=%u chn=%u irc=%u hb=%u", __func__,
          ull_bis_env.frame_us, ull_bis_env.mic_chn_num,
          ull_bis_env.irc, ull_bis_env.hb_en);
    TRACE(4, "[ull_bis_open] rate=%u pref_rate=0x%x hdt_e=%u frame_len=%u",
          rate_num, ull_bis_env.pref_rate, ull_bis_env.hdt_e_en, ull_bis_env.frame_len);

    app_sysfreq_req(APP_SYSFREQ_USER_ULL_TRANS, APP_SYSFREQ_208M);

    // Reset the linear syspool before any allocation. The syspool is a bump
    // (only-grows) allocator with no per-block free, so every ull_bis_open()
    // would otherwise leak its buffers and eventually exhaust the pool after
    // repeated open/close cycles. syspool_init() resets the whole pool
    // (syspool_used=0), reclaiming all prior ULL BIS allocations at once.
    // This is safe only because ULL BIS owns the syspool while it runs (no
    // other module holds a live syspool buffer at open time); it must stay the
    // very first allocation step so none of the buffers below are invalidated.
    syspool_init();

    ull_bis_env.frame_cache = NULL;
    syspool_get_buff(&ull_bis_env.frame_cache, ull_bis_env.frame_len);
    ASSERT(ull_bis_env.frame_cache != NULL, "[%s] frame_cache alloc failed, len=%u", __func__, ull_bis_env.frame_len);

    uint8_t *mic_buf = NULL;
    syspool_get_buff(&mic_buf, mic_data_queue_size);
    ASSERT(mic_buf != NULL, "[%s] mic_buf alloc failed, size=%u", __func__, mic_data_queue_size);
    memset(mic_buf, 0, mic_data_queue_size);
    InitCQueue(&mic_data_queue, mic_data_queue_size, mic_buf);

#if GPIO_TEST
    gpio_test_init();
#endif

    bta_bt_config_checker_logging(0);
    bta_bt_write_sleep_enable(BTA_BT_SLEEP_ULL_BIS, 0);

    // Clear the whole PID state up front so both roles start from a clean slate.
    // In SOURCE mode the I2S stream is never opened, so pid_env[I2S_STREAM] would
    // otherwise keep whatever was left from a previous SINK session (or rely on
    // BSS zero init). This explicit memset makes the intent clear and mirrors the
    // reset done in ull_bis_close().
    memset(pid_env, 0, sizeof(pid_env));

    ull_bis_pid_init(MIC_STREAM);

    ull_bis_env.role = role;
    ull_bis_env.opened = true;

    ull_bis_env.sink_adv_handle = GAP_INVALID_ADV_HANDLE;
    ull_bis_env.sink_established = false;

    if (role == ULL_BIS_SOURCE)
    {
        ull_bis_start_scan();
    }
    else
    {
        ull_bis_pid_init(I2S_STREAM);
        ull_bis_start_adv();
    }
}

void ull_bis_close(void)
{
    if (!ull_bis_env.opened)
    {
        return;
    }
    last_iso_buffer = NULL; // clear last iso buffer, syspool has the same lifetime as this dialog
    consecutive_err_flag = false;
    bes_ble_gap_register_user_event_report(NULL);
    af_stream_dma_tc_irq_disable(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    uint8_t adma_ch = af_stream_get_dma_chan(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    uint32_t dma_base = af_stream_get_dma_base_addr(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    if (adma_ch != HAL_DMA_CHAN_NONE)
    {
        bt_drv_reg_op_disable_dma_tc(adma_ch & 0xFF, dma_base);
    }

    af_stream_stop(MIC_STREAM_ID, AUD_STREAM_CAPTURE);
    af_stream_close(MIC_STREAM_ID, AUD_STREAM_CAPTURE);

    if (ull_bis_env.role == ULL_BIS_SINK)
    {
        af_stream_dma_tc_irq_disable(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        adma_ch = af_stream_get_dma_chan(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        dma_base = af_stream_get_dma_base_addr(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        if (adma_ch != HAL_DMA_CHAN_NONE)
        {
            bt_drv_reg_op_disable_dma_tc(adma_ch & 0xFF, dma_base);
        }

        af_stream_stop(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_close(I2S_STREAM_ID, AUD_STREAM_PLAYBACK);
    }

    bta_bt_write_sleep_enable(BTA_BT_SLEEP_ULL_BIS, 1);

    app_sysfreq_req(APP_SYSFREQ_USER_ULL_TRANS, APP_SYSFREQ_32K);

    ull_bis_env.opened = false;

    // Reset runtime state so a subsequent ull_bis_open() starts clean.
    // Ownership note: all buffers (frame_cache, mic_buf, mic_capture_buf,
    // i2s_playback_buf) are allocated from the linear syspool bump allocator.
    // syspool_init() in ull_bis_open() resets the whole pool (syspool_used=0
    // and memset to 0), reclaiming every prior allocation at once, so the
    // individual buffers are not (and cannot be) freed here. We only drop the
    // dangling pointers and reset the queue/PID state to avoid stale reuse.
    ull_bis_env.frame_cache = NULL;
    ResetCQueue(&mic_data_queue);
    memset(pid_env, 0, sizeof(pid_env));

    TRACE(0, "[%s] closed", __func__);
}

void ull_bis_set_iso_quality_report(bool enable, uint16_t evt_cnt_thr)
{
    ull_bis_env.iso_qr_enable = enable;
    if (evt_cnt_thr != 0)
    {
        ull_bis_env.iso_qr_evt_cnt = evt_cnt_thr;
    }
    else if (ull_bis_env.iso_qr_evt_cnt == 0)
    {
        ull_bis_env.iso_qr_evt_cnt = ULL_BIS_ISO_QR_DEFAULT_EVT_CNT;
    }

    TRACE(3, "[%s] enable=%d evt_cnt=%u opened=%d", __func__,
          enable, ull_bis_env.iso_qr_evt_cnt, ull_bis_env.opened);

    // If the sink stream is already up, push the new setting to the controller
    // right away; otherwise it is applied when the sink link is next set up.
    if (ull_bis_env.opened && ull_bis_env.role == ULL_BIS_SINK)
    {
        ull_bis_apply_iso_quality_report();
    }
}

void ull_bis_terminate_big(uint8_t reason)
{
    if (!ull_bis_env.opened)
    {
        TRACE(0, "[%s] not opened, skip", __func__);
        return;
    }

    // ULL BIS was never established: the SOURCE never scanned a matching adv,
    // so no BIG exists to terminate. Just stop the still-running BLE scan and
    // close the source.
    if (ull_bis_env.role == ULL_BIS_SOURCE && !ull_bis_env.scan_target_found)
    {
        TRACE(0, "[%s] BIG not established (no adv scanned), stop scan", __func__);
        gap_disable_scanning();
        ull_bis_close();
        return;
    }

    // The SINK side never had its BIG established (no source ever connected),
    // so there is nothing to terminate. Stop the still-running BLE adv and
    // close the sink.
    if (ull_bis_env.role == ULL_BIS_SINK && !ull_bis_env.sink_established)
    {
        TRACE(1, "[%s] BIG not established (sink not connected), stop adv hdl=0x%02x",
              __func__, ull_bis_env.sink_adv_handle);
        if (ull_bis_env.sink_adv_handle != GAP_INVALID_ADV_HANDLE)
        {
            gap_disable_advertising(ull_bis_env.sink_adv_handle, true, GAP_ADV_DISABLE_BY_APP_BLE);
            ull_bis_env.sink_adv_handle = GAP_INVALID_ADV_HANDLE;
        }
        ull_bis_close();
        return;
    }

    struct hci_dbg_terminate_low_latency_big p_cmd = {0};
    p_cmd.bis_handle = bes_ble_bis_ull_get_handle();
    p_cmd.reason = reason;

    TRACE(2, "[%s] bis_handle=0x%04x reason=0x%02x", __func__,
          p_cmd.bis_handle, reason);

    gap_send_raw_hci_cmd(HCI_DBG_TERMINATE_LOW_LATENCY_BIG,
        sizeof(struct hci_dbg_terminate_low_latency_big),
        (uint8_t *)&p_cmd, ull_bis_hci_cmp_handler, NULL);

    // The local audio/data path is torn down in ull_bis_hci_cmp_handler() once
    // the controller acknowledges the BIG termination, so that audio shutdown
    // stays in step with the controller state.
}
#endif
