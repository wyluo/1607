#include "alsa_config.h"
#include "alsa_extra.h"
#include <stdint.h>
#include "hal_aud.h"
#include "tgt_hardware.h"
#include "hal_trace.h"
#include "audioflinger.h"
#include "alsa_os.h"

#ifdef ALSA_ADC_EN
#define ALSA_ADC_ARRAY_NUM 3
static alsa_os_mutex_t alsa_adc_gain_mtx = NULL;
static uint8_t alsa_adc_vol[3] = {TGT_ADC_VOL_LEVEL_1, TGT_ADC_VOL_LEVEL_9, TGT_ADC_VOL_LEVEL_9};
static enum AUD_CHANNEL_MAP_T alsa_adc_array_id[ALSA_ADC_ARRAY_NUM] = {0};
extern const CODEC_ADC_VOL_T codec_adc_vol[TGT_ADC_VOL_LEVEL_QTY];

void alsa_adc_init(void)
{
    if (alsa_adc_gain_mtx == NULL)
    {
        alsa_adc_gain_mtx = alsa_os_mutex_create();
        ASSERT(alsa_adc_gain_mtx, "alsa_adc_gain_mtx create error");
    }
    else
    {
        TRACE(0, "alsa_adc_inited");
        return;
    }

    /* init adc array ids from channel map */
    uint8_t i = 0;
    uint8_t j = 0;
    uint16_t adc_ch_map = (uint16_t)(cfg_audio_input_path_cfg[0].cfg & AUD_CHANNEL_MAP_ALL);
    for (i = 0; i < ALSA_ADC_ARRAY_NUM; i++)
    {
        if ((adc_ch_map) == 0)
            break;

        while (adc_ch_map)
        {
            if (adc_ch_map & 0x01)
            {
                alsa_adc_array_id[i] = AUD_CHANNEL_MAP_CH0 << j++;
                adc_ch_map >>= 1;
                break;
            }
            else
            {
                adc_ch_map >>= 1;
                j++;
            }
        }
    }
    TRACE(0, "alsa adc array id: %x - %x - %x", alsa_adc_array_id[0], alsa_adc_array_id[1], alsa_adc_array_id[2]);
}

static int alsa_adc_gain_lock(void)
{
    return (int)alsa_os_mutex_wait(alsa_adc_gain_mtx, osWaitForever);
}

static int alsa_adc_gain_unlock(void)
{
    return (int)alsa_os_mutex_release(alsa_adc_gain_mtx);
}

uint8_t alsa_adc_vol_get(uint8_t mic_id)
{
    alsa_adc_gain_lock();
    uint8_t vol = alsa_adc_vol[mic_id];
    alsa_adc_gain_unlock();
    return vol;
}

void alsa_adc_vol_set(uint8_t mic_id, uint8_t vol)
{
    if (mic_id >= ALSA_ADC_ARRAY_NUM)
        return;

    af_stream_set_chan_vol(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, alsa_adc_array_id[mic_id], vol);
    alsa_adc_gain_lock();
    alsa_adc_vol[mic_id] = vol;
    alsa_adc_gain_unlock();
}

int alsa_adc_vol_to_db(uint8_t adc_vol)
{
    return codec_adc_vol[adc_vol];
}

static void alsa_adc_vol_dump(void)
{
    alsa_adc_gain_lock();
    for (int i = 0; i < ALSA_ADC_ARRAY_NUM; i++)
    {
        uint8_t adc_vol = alsa_adc_vol[i];
        int db = alsa_adc_vol_to_db(adc_vol);
        TRACE(0, "mic %d vol=%d = %d db", i, adc_vol, db);
    }
    alsa_adc_gain_unlock();
}

#ifdef ALSA_ADC_GAIN_CTRL_WITH_DAC_VOL
typedef enum
{
    DAC_VOL_CASE_0 = 0, /* means dac not open, not in play state */
    DAC_VOL_CASE_1 = 1, /* means dac vol in [1,74] or other range*/
    DAC_VOL_CASE_2 = 2, /* means dac vol in (74,92] or other range*/
    DAC_VOL_CASE_3 = 3, /* means dac vol in (92,100] or other range*/
    DAC_VOL_CASE_4 = 4, /* means aec*/

    DAC_VOL_CASE_MAX,
} dac_vol_type_t;

typedef enum
{
    ADC_CTRL_CFG_0 = 0,
#if 0 // def MULTI_ADC_CTRL_CFG
    ADC_CTRL_CFG_1,
    ADC_CTRL_CFG_2,
    ADC_CTRL_CFG_3,
#endif
    ADC_CTRL_CFG_MAX,
} adc_ctrl_cfg_index_t;

static uint8_t adc_ctrl_dac_vol = 0;

static adc_ctrl_cfg_index_t alsa_adc_gain_get_cfg_index()
{
#if 0 // def MULTI_ADC_CTRL_CFG
    uint8_t ret = 0;
    uint8_t audio_process_cfg_index = tg_odm_id_to_audio_process_id();
    switch (audio_process_cfg_index)
    {
    case 0:
    case 1:
    case 5:
        /* C2H */
        ret = ADC_CTRL_CFG_0;
        break;
    case 2:
        /* C5A01 */
        ret = ADC_CTRL_CFG_1;
        break;
    case 3:
    case 8:
    case 9:
        /* C1H */
        ret = ADC_CTRL_CFG_2;
        break;
    case 4:
    case 6:
    case 7:
        /* C4H */
        ret = ADC_CTRL_CFG_3;
        break;
    default:
        break;
    }
    return ret;
#else
    return ADC_CTRL_CFG_0;
#endif
}

static uint8_t adc_gain_by_cfg_index[ADC_CTRL_CFG_MAX][DAC_VOL_CASE_MAX] = {
    /* C6 {16, 18, 12, 8, 4}*/
    {
        TGT_ADC_VOL_LEVEL_11,
        TGT_ADC_VOL_LEVEL_11,
        TGT_ADC_VOL_LEVEL_9,
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_1,
    },
#if 0
    /* C2H  {16, 16, 10, 6, 0} and others */
    {
        TGT_ADC_VOL_LEVEL_10,
        TGT_ADC_VOL_LEVEL_10,
        TGT_ADC_VOL_LEVEL_7,
        TGT_ADC_VOL_LEVEL_5,
        TGT_ADC_VOL_LEVEL_2,
    },

    /* C6 {16, 18, 12, 8, 4}*/
    {
        TGT_ADC_VOL_LEVEL_9,
        TGT_ADC_VOL_LEVEL_10,
        TGT_ADC_VOL_LEVEL_7,
        TGT_ADC_VOL_LEVEL_5,
        TGT_ADC_VOL_LEVEL_3,
    },

    // def MULTI_ADC_CTRL_CFG
    /* C5A01 {13, 13, 7, 6, -3} */
    {
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_6,
        TGT_ADC_VOL_LEVEL_5,
        TGT_ADC_VOL_LEVEL_1,
    },

    /* C1H {13, 13, 5, 3, -3} */
    {
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_4,
        TGT_ADC_VOL_LEVEL_3,
        TGT_ADC_VOL_LEVEL_1,
    },

    /* C4H {13, 13, 7, 3, -3} */
    {
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_8,
        TGT_ADC_VOL_LEVEL_6,
        TGT_ADC_VOL_LEVEL_3,
        TGT_ADC_VOL_LEVEL_1,
    },
#endif
};

static uint8_t adc_gain_get_by_cfg_index_and_dac_vol_type(dac_vol_type_t adc_gain_type)
{
    adc_ctrl_cfg_index_t index = alsa_adc_gain_get_cfg_index();
    return adc_gain_by_cfg_index[index][adc_gain_type];
}

void alsa_adc_gain_ctrl_set_dac_vol(uint8_t dac_vol)
{
    adc_ctrl_dac_vol = dac_vol;
}

void alsa_adc_gain_ctrl_with_dac_vol(bool dac_on)
{
    uint8_t adc_vol;
    uint8_t dac_vol = adc_ctrl_dac_vol;
    uint8_t last_adc_vol = alsa_adc_vol_get(1);
    uint8_t aec_vol = adc_gain_get_by_cfg_index_and_dac_vol_type(DAC_VOL_CASE_4);
    uint8_t aec_vol_changed = 0;

    if (dac_on == 0)
    {
        adc_vol = adc_gain_get_by_cfg_index_and_dac_vol_type(DAC_VOL_CASE_0);
#if 0 // def MULTI_ADC_CTRL_CFG
        if (ADC_CTRL_CFG_2 == alsa_adc_gain_get_cfg_index())
        {
            aec_vol = TGT_ADC_VOL_LEVEL_2;
            aec_vol_changed = 1;
        }
#endif
    }
    else
    {
        if ((dac_vol >= 0) && (dac_vol <= 64))
        {
            adc_vol = adc_gain_get_by_cfg_index_and_dac_vol_type(DAC_VOL_CASE_1);
        }
        else if ((dac_vol > 64) && (dac_vol <= 91))
        {
            adc_vol = adc_gain_get_by_cfg_index_and_dac_vol_type(DAC_VOL_CASE_2);
        }
        else
        {
            adc_vol = adc_gain_get_by_cfg_index_and_dac_vol_type(DAC_VOL_CASE_3);
        }
    }

    TRACE(0, "dac_on = %d, dac_vol = %d. adc_vol %d, last_adc_vol %d, aec_vol_changed %d, aec_vol %d",
          dac_on, dac_vol, adc_vol, last_adc_vol, aec_vol_changed, aec_vol);

    if (last_adc_vol == adc_vol && !aec_vol_changed)
        return;

    alsa_adc_vol_set(0, aec_vol);
    alsa_adc_vol_set(1, adc_vol);
    alsa_adc_vol_set(2, adc_vol);
    alsa_adc_vol_dump();
}
#endif // ALSA_ADC_GAIN_CTRL_WITH_DAC_VOL

#else
void alsa_adc_vol_set(uint8_t mic_id, uint8_t vol)
{
    if (mic_id > 2)
    {
        TRACE(0, "%s current not support mic_id > 2", __func__);
        return;
    }
    enum AUD_CHANNEL_MAP_T ch_map = 1 << mic_id;
    TRACE(0, "%s mic_id %d, ch_map 0x%0x", __func__, mic_id, ch_map);
    af_stream_set_chan_vol(AUD_STREAM_ID_0, AUD_STREAM_CAPTURE, ch_map, vol);
}
#endif // ALSA_ADC_EN

#if 0
/*
 * as ALi requirement:
 * a) 音量100~93，按12dB模拟增益，6dBFS数字增益;
 * b) 音量92~75，按12dB模拟增益，10dBFS数字增益;
 * c) 音量74~1，按12dB模拟增益，16dBFS数字增益;
 * d) 非播放，按12dB模拟增益，16dBFS数字增益;
 *
 * 超级玛丽项目相对魂斗罗都减少3db增益 3, 7, 13, -3
 *
 * 迈巴赫pro项目相对魂斗罗
 * 100-93音量 AEC回路增益要降3dB mic1 mic2 保持6dBFS
 * 92-75音量 mic ADC 和AEC回路要降3dB 即 7dBFS
 * 74-1音量 mic ADC 和AEC回路要降3dB 即 13dBFS
 * 非播放状态同魂斗罗 13dBFS数字增益 AEC 0dBFS
 *
 * 变形金刚项目相对魂斗罗都减少3db增益。但在92-75音量位置，数字增益按照5db
 *
 * const CODEC_ADC_VOL_T codec_adc_vol[TGT_ADC_VOL_LEVEL_QTY] = {
 * adc_vol   -99,     -3,     0,      3,      5,      6,      7,      10,     13,     14,     16,     18,     20,     22,     24,     26,
 * index     [0]      [1]     [2]     [3]     [4]     [5]     [6]     [7]     [8]     [9]     [10]    [11]    [12]    [13]    [14]    [15]
 * };
 * //defined in tgt_hardware.c in bes2300wp_normalization config
 *
 * as ALi requirement :
 * keep aec analog gain 6db defined in tgt_hardware.h ANALOG_ADC_A_GAIN_DB
 * and dig gain 0db - TGT_ADC_VOL_LEVEL_1
 * mario dig gain -3 db for aec
 * C5A01 aec gain -3db if not in play state, 0db in play state.
 */
#endif
