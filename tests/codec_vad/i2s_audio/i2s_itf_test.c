#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_i2s.h"
#include "hal_aud.h"
#include "hal_cmu.h"
#include "hal_sysfreq.h"
#include "hal_iomux.h"
#include "audioflinger.h"
#include "i2s_itf_test.h"

#define I2S_SR  (AUD_SAMPRATE_16000)
#define I2S_CH  (AUD_CHANNEL_NUM_2)
#define I2S_SS  (4)
#define I2S_FRM (8)

#define I2S_PLAY_BUFF_SIZE (I2S_SR/1000*I2S_CH*I2S_SS*I2S_FRM)

static uint8_t i2s_play_buff[I2S_PLAY_BUFF_SIZE];
static bool started = false;

static uint32_t i2s_play_data_handler(uint8_t *buf, uint32_t len)
{
//    uint32_t time = TICKS_TO_MS(hal_sys_timer_get());

    if (I2S_SS == 4) {
        int32_t *src = (int32_t *)(buf);
        int32_t *src_end = (int32_t *)(buf+len);

        while (src < src_end) {
            src[0] = 0x1234ABCD;
            src[1] = 0x1234ABCD;
            src+=2;
        }
    }
//    TRACE(1, "[%d] I2S_PLAY, buf=%x, len=%d", time, (uint32_t)buf, len);
    return 0;
}

static int i2s_test_stream_start(int id, bool on)
{
    int ret = 0;
    struct AF_STREAM_CONFIG_T stream_cfg;

    TRACE(1, "%s: id=%d, on=%d", __func__, id, on);

    if (on) {
        hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_104M);
        hal_sysfreq_print_user_freq();

        stream_cfg.sample_rate = I2S_SR;
        stream_cfg.channel_num = I2S_CH;
        if (I2S_SS == 4) {
            stream_cfg.bits        = AUD_BITS_32;
            stream_cfg.slot_cycles = AUD_BITS_32;
        } else {
            stream_cfg.bits        = AUD_BITS_16;
            stream_cfg.slot_cycles = AUD_BITS_16;
        }
        stream_cfg.sync_start  = false;
        stream_cfg.channel_map = AUD_CHANNEL_MAP_CH0 | AUD_CHANNEL_MAP_CH1;
        stream_cfg.align       = AUD_DATA_ALIGN_I2S;
        stream_cfg.fs_edge     = AUD_FS_FIRST_EDGE_NEG;
        if (id == 0) {
            stream_cfg.device      = AUD_STREAM_USE_I2S0_MASTER;
        } else if (id == 1) {
            stream_cfg.device      = AUD_STREAM_USE_I2S1_MASTER;
        }
        stream_cfg.vol         = 8;
        stream_cfg.io_path     = AUD_IO_PATH_NULL;
        stream_cfg.handler     = i2s_play_data_handler;
        stream_cfg.data_ptr    = i2s_play_buff;
        stream_cfg.data_size   = sizeof(i2s_play_buff);

        ret = af_stream_open(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "af stream open failed: ret=%d", ret);
        ret = af_stream_start(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af stream start failed: ret=%d", ret);
    } else {
        ret = af_stream_stop(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af stream stop failed: ret=%d", ret);
        ret = af_stream_close(AUD_STREAM_ID_0, AUD_STREAM_PLAYBACK);
        ASSERT(ret == 0, "af stream close failed: ret=%d", ret);
    }
    hal_sysfreq_print_user_freq();
    TRACE(1, "CPU freq=%d", hal_sys_timer_calc_cpu_freq(10,1));
    return ret;
}

void clock_out_pin_init(void)
{
    static const struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_clkout[] = {
        {HAL_IOMUX_PIN_P1_3, HAL_IOMUX_FUNC_CLK_OUT, HAL_IOMUX_PIN_VOLTAGE_MEM, HAL_IOMUX_PIN_NOPULL},
    };

    hal_iomux_init(pinmux_clkout, ARRAY_SIZE(pinmux_clkout));

    hal_cmu_clock_out_enable(HAL_CMU_CLOCK_OUT_MCU_SYS);
}

int i2s_audio_test_stream_start(int id, int tcid, bool on)
{
    int r = 0;

    TRACE(1, "%s: id=%d,tcid=%d,on=%d",__func__, id, tcid, on);

    if (on == started) {
        return 0;
    }
    started = on;
    r = i2s_test_stream_start(id, on);
    clock_out_pin_init();
    return r;
}

