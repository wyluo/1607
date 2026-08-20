/***************************************************************************
 *
 * Copyright 2015-2025 BES.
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
#include "cmsis_os.h"
#include "app_utils.h"
#include "audioflinger.h"
#include "hal_timer.h"
#include "hal_trace.h"
#include "hal_codec.h"
#include "string.h"
#include "tgt_hardware.h"
#include "signal_generator.h"
#include "anc_process.h"
#include "app_anc.h"
#include "stdio.h"
#include "math.h"
// #include "local_pcm.h"
#include "audio_test_defs.h"
#ifdef MC_TUNING_AUDIO_DUMP
#include "audio_dump.h"
#endif
#ifdef AUDIO_TEST_MC_TUNING

#define CHAR_BYTES          (1)
#define SHORT_BYTES         (2)
#define INT_BYTES           (4)

#define SAMPLE_BITS         (16)
#define SAMPLE_BYTES        (2 * ((SAMPLE_BITS + 8) / 16))

#define FRAME_LEN           (256)

#define TX_SAMPLE_RATE      (48000)
#define RX_SAMPLE_RATE      (48000)

#define TX_CHANNEL_NUM_MAX  (2)
#define RX_CHANNEL_NUM_MAX  (2)

#define FRAME_BUF_SIZE   (FRAME_LEN * SAMPLE_BYTES * 2)

#if SAMPLE_BYTES == SHORT_BYTES
typedef short   VOICE_PCM_T;
#elif SAMPLE_BYTES == INT_BYTES
typedef int     VOICE_PCM_T;
#else
#error "Invalid SAMPLE_BYTES!!!"
#endif

#define CODEC_STREAM_ID     AUD_STREAM_ID_3

#define RECORD_SECOND       3
#define MAX_CH 2
#define TOTAL_SAMPLES (TX_SAMPLE_RATE * RECORD_SECOND)

static int32_t frame_count = 0;
static int32_t g_count = 0;
typedef enum {
    FF_FB=0,
    ONLY_MC
}ANC_TUNING_DATA_SELECT;

typedef enum {
    BAND_1_3_OCTAVE = 0,   // 31 frequencies
    BAND_1_6_OCTAVE = 1,   // 61 frequencies
    BAND_1_12_OCTAVE = 2   // 121 frequencies
} FREQ_BAND_TYPE;

static ANC_TUNING_DATA_SELECT current_data_select = FF_FB;

// Stepped tone configuration
#define TONE_DURATION_MS    100
#define TONE_AMPLITUDE      30000
#define TRANSITION_FRAMES   2  // Skip first 2 frames after frequency change (~10ms)
static float g_volume = 1;

// Frequency bands (rounded to nearest integer Hz)
static const int bands_1_3_octave[31] = {
    20, 25, 32, 40, 50, 63, 80, 100, 125, 160, 200, 250,
    315, 400, 500, 630, 800, 1000, 1250, 1600, 2000, 2500, 3150, 4000, 5000, 6300, 8000, 10000, 12500, 16000, 20000
};

static const int bands_1_6_octave[61] = {
    20, 22, 25, 28, 32, 36, 40, 45, 50, 56, 63, 71, 80, 90, 100, 112, 125, 140, 160, 180, 200, 224, 250,
    280, 315, 355, 400, 450, 500, 560, 630, 710, 800, 900, 1000, 1120, 1250, 1400, 1600, 1800, 2000, 2240, 2500,
    2800, 3150, 3550, 4000, 4500, 5000, 5600, 6300, 7100, 8000, 9000, 10000, 11200, 12500, 14000, 16000, 18000, 20000
};

static const int bands_1_12_octave[121] = {
    20, 21, 22, 24, 25, 27, 28, 30, 32, 34, 36, 38, 40, 43, 45, 48, 50, 53, 56, 60, 63, 67, 71,
    75, 80, 85, 90, 95, 100, 106, 112, 118, 125, 132, 140, 150, 160, 170, 180, 190, 200, 212, 224, 236, 250, 265, 280,
    300, 315, 335, 355, 375, 400, 425, 450, 475, 500, 530, 560, 600, 630, 670, 710, 750, 800, 850, 900, 950, 1000, 1060,
    1120, 1180, 1250, 1320, 1400, 1500, 1600, 1700, 1800, 1900, 2000, 2120, 2240, 2360, 2500, 2650, 2800, 3000, 3150,
    3350, 3550, 3750, 4000, 4250, 4500, 4750, 5000, 5300, 5600, 6000, 6300, 6700, 7100, 7500, 8000, 8500, 9000, 9500,
    10000, 10600, 11200, 11800, 12500, 13200, 14000, 15000, 16000, 17000, 18000, 19000, 20000
};

static const int* current_freq_list = NULL;
static int current_freq_list_size = 0;
static FREQ_BAND_TYPE current_freq_band_type = BAND_1_3_OCTAVE;

static float current_tone_phase = 0.0f;
static int current_freq_step = 0;
static int current_freq_hz = 20;
static int tone_frame_counter = 0;
static int frames_per_tone = 0;
static int frames_after_last_freq = 0;
#define MAX_FREQ_POINTS 121  // Maximum size for 1/12 octave band
static float freq_response_amplitude[MAX_CH][MAX_FREQ_POINTS];
static int freq_response_freq[MAX_FREQ_POINTS];
static int capture_stable_frames[MAX_CH];
static float last_amplitude[MAX_CH];
static int freq_response_count = 0;

#define GOERTZEL_BUFFER_SIZE 4800
static VOICE_PCM_T goertzel_buffer[MAX_CH][GOERTZEL_BUFFER_SIZE];
static int goertzel_buffer_count[MAX_CH];
static int last_analyzed_freq[MAX_CH];

extern int generate_tone(int16_t* buf, int num_samples, int freq_hz, int sample_rate, int amplitude, float* phase);

static int calculate_step_frequency(int step) {
    if (current_freq_list == NULL || step < 0) return 20;
    if (step >= current_freq_list_size) return current_freq_list[current_freq_list_size - 1];
    return current_freq_list[step];
}

static int get_next_unique_freq_step(int current_step) {
    if (current_step >= current_freq_list_size - 1) return current_freq_list_size;

    int current_freq = calculate_step_frequency(current_step);
    int next_step = current_step + 1;

    while (next_step < current_freq_list_size) {
        int next_freq = calculate_step_frequency(next_step);
        if (next_freq > current_freq) {
            return next_step;
        }
        next_step++;
    }
    return next_step;
}

static int calculate_goertzel_samples(int freq_hz) {
    if (freq_hz <= 0) return FRAME_LEN;

    int samples_for_2_cycles = (2 * TX_SAMPLE_RATE) / freq_hz;

    if (freq_hz >= 2000) {
        return FRAME_LEN * 2;
    } else if (freq_hz >= 500) {
        return FRAME_LEN * 4;
    } else if (freq_hz >= 100) {
        return FRAME_LEN * 8;
    } else {
        return (samples_for_2_cycles < GOERTZEL_BUFFER_SIZE) ?
               samples_for_2_cycles : GOERTZEL_BUFFER_SIZE;
    }
}

static uint8_t POSSIBLY_UNUSED codec_capture_buf[FRAME_BUF_SIZE * TX_CHANNEL_NUM_MAX];
static uint8_t POSSIBLY_UNUSED codec_playback_buf[FRAME_BUF_SIZE * RX_CHANNEL_NUM_MAX];
static uint32_t tx_channel_num = 0;
static uint32_t rx_channel_num = 0;

#define BUFFER_SIZE 512
#define CHUNK_SIZE 40
static int package_idx = 0;
extern void app_debug_tool_printf(const char *fmt, ...);
void split_int_array(float* array, int array_size) {
    char buffer[BUFFER_SIZE];
    int array_index = 0;
    int package_num = 0;
    while (array_index < array_size) {
        memset(buffer, 0, BUFFER_SIZE);
        int pos;
        if (package_num == 0) {
            package_num++;
            const char* band_name = (current_freq_band_type == BAND_1_3_OCTAVE) ? "1/3" :
                                   (current_freq_band_type == BAND_1_6_OCTAVE) ? "1/6" : "1/12";
            int min_freq = (current_freq_list_size > 0) ? current_freq_list[0] : 20;
            int max_freq = (current_freq_list_size > 0) ? current_freq_list[current_freq_list_size - 1] : 20000;
            pos = snprintf(buffer, BUFFER_SIZE, "%d:[CMD]band:%s;step:%d;min:%d;max:%d;audio_mc_params:[",
                         package_idx, band_name, current_freq_list_size, min_freq, max_freq);
            if (pos < 0 || pos >= BUFFER_SIZE) {
                TRACE(1, "[%s] header truncated, buffer too small", __func__);
                pos = (pos < 0) ? 0 : BUFFER_SIZE - 1;
            }
        } else {
            pos = snprintf(buffer, BUFFER_SIZE, "%d:", package_idx);
            if (pos < 0 || pos >= BUFFER_SIZE) {
                pos = (pos < 0) ? 0 : BUFFER_SIZE - 1;
            }
        }

        int packet_start_index = array_index;
        while (array_index < array_size && pos < BUFFER_SIZE) {
            int ret = snprintf(buffer + pos,
                            BUFFER_SIZE - pos,
                            "%d,",
                            (int32_t)(array[array_index] * 100));

            if (ret < 0) {
                TRACE(0,"[%s], error, ret = %d", __func__, ret);
                break;
            }

            if ((size_t)ret >= BUFFER_SIZE - pos) {
                TRACE(0,"[%s], error, ret = %d, pos = %d", __func__, ret, pos);
                break;
            }

            pos += (size_t)ret;
            array_index++;
        }
        TRACE(0,"array_index:%d, array_size:%d", array_index, array_size);
        TRACE(0,"pos:%d, packet_start_index:%d", pos, packet_start_index);
        if (array_index >= array_size - 1) {
            buffer[pos - 1] = ']';
            buffer[pos] = ';';
            buffer[pos + 1] = '\0';
        } else {
            buffer[pos - 1] = '\0';
        }

        if (package_idx % 5 == 0 && package_idx != 0) {
            osDelay(500);
        }
        app_debug_tool_printf("%s", buffer);
        package_idx++;
    }
}

void store_frequency_values(void)
{
    for (int ch = 0; ch < tx_channel_num; ch++) {
        const char *ch_name;
        if ( current_data_select== ONLY_MC) {
            ch_name = "MC";
        } else {
            ch_name = (ch == 0) ? "FB" : "FF";
        }

        TRACE(0, "===== Channel %d (%s) Frequency Response =====", ch, ch_name);
        TRACE(0, "(Hz)    (Amplitude)    (dB)");
        TRACE(0, "----------------------------------------");

        static float db_values[MAX_FREQ_POINTS];
        for (int i = 0; i < freq_response_count && i < MAX_FREQ_POINTS; i++) {
            float amplitude = freq_response_amplitude[ch][i];
            float db = (amplitude > 1e-20f) ? 20 * log10f(amplitude / TONE_AMPLITUDE) : -100.0f;
            db_values[i] = db;
            TRACE(0, "%d Hz: amplitude=%d, %d dB",
                  freq_response_freq[i], (int)(amplitude*100), (int)(db*100));
        }

        if (freq_response_count > 0) {
            TRACE(0, "Sending Ch%d (%s) amplitude (dB) data:", ch, ch_name);
            split_int_array(db_values, freq_response_count);
        }
    }
}

static int count_timer = 0;

int audio_test_fb_stream_start(bool on, ANC_TUNING_DATA_SELECT data_select, FREQ_BAND_TYPE band_type);
static float amplitude_min[MAX_CH] = {40000, 40000};
static float amplitude_max[MAX_CH] = {-40000, -40000};
static uint32_t codec_capture_callback(uint8_t *buf, uint32_t len)
{
    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / tx_channel_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf[TX_CHANNEL_NUM_MAX];
    int interval_len = len * 2 / tx_channel_num;

    for (int i=0; i<tx_channel_num; i++) {
        pcm_buf[i] = (VOICE_PCM_T *)(buf + i * interval_len);
#ifdef MC_TUNING_AUDIO_DUMP
        audio_dump_add_channel_data(i, pcm_buf[i], frame_len);
#endif
    }
#ifdef MC_TUNING_AUDIO_DUMP
    audio_dump_run();
#endif
    if (count_timer > 200) {
        int delayed_frame_count = count_timer - 200 - TRANSITION_FRAMES;
        if (delayed_frame_count > 0 && frames_per_tone > 0) {
            int tone_count = delayed_frame_count / frames_per_tone;
            int frame_in_tone = delayed_frame_count % frames_per_tone;
            int expected_freq_step = 0;
            for (int i = 0; i < tone_count && expected_freq_step < current_freq_list_size; i++) {
                expected_freq_step = get_next_unique_freq_step(expected_freq_step);
                if (expected_freq_step >= current_freq_list_size) {
                    expected_freq_step = 0;
                    break;
                }
            }

            if (expected_freq_step < current_freq_list_size && expected_freq_step >= 0) {
                // TRACE(0,"frame_in_tone:%d, tone_count:%d",frame_in_tone, tone_count);
                if (frame_in_tone >= TRANSITION_FRAMES) {
                    int expected_freq = calculate_step_frequency(expected_freq_step);
                    for (int ch = 0; ch < tx_channel_num; ch++) {
                        if (expected_freq != last_analyzed_freq[ch]) {
                            goertzel_buffer_count[ch] = 0;
                            last_analyzed_freq[ch] = expected_freq;
                            capture_stable_frames[ch] = 0;
                            amplitude_min[ch] = 40000;
                            amplitude_max[ch] = -40000;
                        }
                        int copy_len = (goertzel_buffer_count[ch] + frame_len <= GOERTZEL_BUFFER_SIZE) ?
                                       frame_len : (GOERTZEL_BUFFER_SIZE - goertzel_buffer_count[ch]);
                        if (copy_len > 0) {
                            memcpy(goertzel_buffer[ch] + goertzel_buffer_count[ch], pcm_buf[ch],
                                   copy_len * sizeof(VOICE_PCM_T));
                            goertzel_buffer_count[ch] += copy_len;
                        }
                        int required_samples = calculate_goertzel_samples(expected_freq);
                        float amplitude = 0;
                        for (int i = 0; i < frame_len; i++){
                            if(pcm_buf[ch][i] > amplitude_max[ch]) {
                                amplitude_max[ch] = pcm_buf[ch][i];
                            }
                            if(pcm_buf[ch][i] < amplitude_min[ch]) {
                                amplitude_min[ch] = pcm_buf[ch][i];
                            }
                        }
                        amplitude = (amplitude_max[ch] - amplitude_min[ch]) / 2;
                        if (goertzel_buffer_count[ch] >= required_samples) {
                            amplitude_min[ch] = 40000;
                            amplitude_max[ch] = -40000;
                            float amplitude_change = fabsf(amplitude - last_amplitude[ch]);
                            float relative_change  = (last_amplitude[ch] > 0.1f) ?
                                                   (amplitude_change / last_amplitude[ch]) : 1.0f;
                            int storage_idx = -1;
                            for (int i = 0; i < freq_response_count && i < MAX_FREQ_POINTS; i++) {
                                if (freq_response_freq[i] == expected_freq) {
                                    storage_idx = i;
                                    break;
                                }
                            }
                            if (expected_freq <= 100 && ch == 0) {
                                TRACE(0, "Ch%d Low freq %d Hz: samples=%d, amp=%d, stable=%s",
                                      ch, expected_freq, required_samples, (int)(amplitude*100),
                                      (relative_change < 0.3f) ? "yes" : "no");
                            }

                            if (storage_idx == -1 && freq_response_count < MAX_FREQ_POINTS) {
                                // New unique frequency, add to array
                                storage_idx = freq_response_count++;
                                freq_response_freq[storage_idx] = expected_freq;
                                freq_response_amplitude[ch][storage_idx] = amplitude;
                                capture_stable_frames[ch] = 1;
                            } else if (storage_idx >= 0) {
                                // Continue averaging for existing frequency (always update, not just for stable)
                                freq_response_amplitude[ch][storage_idx] =
                                    (freq_response_amplitude[ch][storage_idx] * capture_stable_frames[ch] + amplitude) /
                                    (capture_stable_frames[ch] + 1);
                                capture_stable_frames[ch]++;
                            }

                            last_amplitude[ch] = amplitude;
                            goertzel_buffer_count[ch] = 0;
                        }
                    }
                } else {
                    for (int ch = 0; ch < tx_channel_num; ch++) {
                        goertzel_buffer_count[ch] = 0;
                    }
                }
            }
        }
    }
    g_count += 1;
    return len;
}

static uint32_t codec_playback_callback(uint8_t *buf, uint32_t len)
{
    ++count_timer;
    if (count_timer < 200) {
        memset(buf, 0, len);
        return 0;
    }

    int POSSIBLY_UNUSED frame_len = len / sizeof(VOICE_PCM_T) / rx_channel_num;
    VOICE_PCM_T POSSIBLY_UNUSED *pcm_buf[RX_CHANNEL_NUM_MAX];
    int interval_len = len * 2 / rx_channel_num;

    for (int i=0; i<rx_channel_num; i++) {
        pcm_buf[i] = (VOICE_PCM_T *)(buf + i * interval_len);
    }

    if (frames_per_tone == 0) {
        frames_per_tone = (TONE_DURATION_MS * TX_SAMPLE_RATE) / (1000 * frame_len) + 10;
    }
    if (tone_frame_counter >= frames_per_tone) {
        tone_frame_counter = 0;
        int next_step = get_next_unique_freq_step(current_freq_step);

        if (next_step >= current_freq_list_size) {
            // Wait extra frames to let capture finish analyzing last frequency
            if (frames_after_last_freq < 5) {
                frames_after_last_freq++;
                // Keep playing current (last) frequency
            } else {
                current_freq_step = 0;
                frames_after_last_freq = 0;
                audio_test_fb_stream_start(false, FF_FB, current_freq_band_type);
            }
        } else {
            current_freq_step = next_step;
            frames_after_last_freq = 0;
        }
        current_freq_hz = calculate_step_frequency(current_freq_step);
    }
    if ((current_freq_hz > 3000) && (TX_SAMPLE_RATE % current_freq_hz == 0)) {
        signal_generator_set_sweep_frequency(current_freq_hz + 10);
        signal_generator_loop_get_data(pcm_buf[0], frame_len);
    } else {
        signal_generator_set_sweep_frequency(current_freq_hz);
        signal_generator_loop_get_data(pcm_buf[0], frame_len);
    }
    tone_frame_counter++;

    for (int i=1; i<rx_channel_num; i++) {
        memcpy(pcm_buf[i], pcm_buf[0], frame_len * sizeof(VOICE_PCM_T));
    }

    return len;
}

int audio_test_fb_stream_start(bool on, ANC_TUNING_DATA_SELECT data_select, FREQ_BAND_TYPE band_type)
{
    int ret = 0;
    static bool isRun =  false;

    enum APP_SYSFREQ_FREQ_T freq = APP_SYSFREQ_208M;
    struct AF_STREAM_CONFIG_T stream_cfg;

    if (isRun == on) {
        return 0;
    }

    if (on) {
        TRACE(1, "[%s]] ON", __func__);

        af_set_priority(AF_USER_TEST, osPriorityHigh);

        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, freq);

        current_data_select = data_select;
        current_freq_band_type = band_type;

        // Initialize frequency list based on band type
        switch (band_type) {
            case BAND_1_3_OCTAVE:
                current_freq_list = bands_1_3_octave;
                current_freq_list_size = 31;
                break;
            case BAND_1_6_OCTAVE:
                current_freq_list = bands_1_6_octave;
                current_freq_list_size = 61;
                break;
            case BAND_1_12_OCTAVE:
                current_freq_list = bands_1_12_octave;
                current_freq_list_size = 121;
                break;
            default:
                current_freq_list = bands_1_3_octave;
                current_freq_list_size = 31;
                break;
        }

        uint32_t mic_ch_map = 0;
        if (data_select) {
            mic_ch_map = ANC_FB_MIC_CH_L;
        } else {
            mic_ch_map = ANC_FB_MIC_CH_L|ANC_FF_MIC_CH_L;
        }

        tx_channel_num = hal_codec_get_input_map_chan_num(mic_ch_map);

        ASSERT(tx_channel_num <= TX_CHANNEL_NUM_MAX, "[%s] tx_channel_num(%d) > TX_CHANNEL_NUM_MAX", __func__, tx_channel_num);

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = tx_channel_num;
        stream_cfg.channel_map = (enum AUD_CHANNEL_MAP_T)(mic_ch_map);
        stream_cfg.data_size = FRAME_BUF_SIZE * tx_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)TX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = 12;
        stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC;
        stream_cfg.io_path = AUD_INPUT_PATH_MAINMIC;
        stream_cfg.handler = codec_capture_callback;
        stream_cfg.data_ptr = codec_capture_buf;

        TRACE(3, "[%s] Capture: sample rate: %d, data size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        ret = af_stream_open(CODEC_STREAM_ID, AUD_STREAM_CAPTURE, &stream_cfg);
        ASSERT(ret == 0, "codec capture failed: %d", ret);

        rx_channel_num = RX_CHANNEL_NUM_MAX;

        memset(&stream_cfg, 0, sizeof(stream_cfg));
        stream_cfg.channel_num = rx_channel_num;
        stream_cfg.data_size = FRAME_BUF_SIZE * rx_channel_num;
        stream_cfg.sample_rate = (enum AUD_SAMPRATE_T)RX_SAMPLE_RATE;
        stream_cfg.bits = (enum AUD_BITS_T)SAMPLE_BITS;
        stream_cfg.vol = TGT_VOLUME_LEVEL_MAX;
        stream_cfg.chan_sep_buf = true;
        stream_cfg.device = AUD_STREAM_USE_INT_CODEC2;
        stream_cfg.io_path = AUD_OUTPUT_PATH_SPEAKER;
        stream_cfg.handler = codec_playback_callback;
        stream_cfg.data_ptr = codec_playback_buf;

        TRACE(3, "[%s] Playback: sample rate: %d, data size: %d, channel num: %d", __func__, stream_cfg.sample_rate, stream_cfg.data_size, stream_cfg.channel_num);
        ret = af_stream_open(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK, &stream_cfg);
        ASSERT(ret == 0, "codec playback failed: %d", ret);
        current_freq_step = 0;
        current_freq_hz = calculate_step_frequency(0);
        current_tone_phase = 0.0f;
        tone_frame_counter = 0;
        frames_per_tone = 0;
        frames_after_last_freq = 0;
        freq_response_count = 0;
        memset(freq_response_freq, 0, sizeof(freq_response_freq));

        for (int ch = 0; ch < MAX_CH; ch++) {
            capture_stable_frames[ch] = 0;
            last_amplitude[ch] = 0.0f;
            goertzel_buffer_count[ch] = 0;
            last_analyzed_freq[ch] = 0;
            memset(freq_response_amplitude[ch], 0, sizeof(freq_response_amplitude[ch]));
            amplitude_min[ch] = 40000;
            amplitude_max[ch] = -40000;
        }
        int unique_freq_count = 1;
        int test_step = 0;
        while (test_step < current_freq_list_size - 1) {
            test_step = get_next_unique_freq_step(test_step);
            if (test_step >= current_freq_list_size) break;
            unique_freq_count++;
        }

        const char* band_name = (band_type == BAND_1_3_OCTAVE) ? "1/3 octave" :
                               (band_type == BAND_1_6_OCTAVE) ? "1/6 octave" : "1/12 octave";
        int min_freq = current_freq_list[0];
        int max_freq = current_freq_list[current_freq_list_size - 1];
        TRACE(0, "Stepped tone mode (%s): %d unique frequencies from %d Hz to %d Hz (out of %d steps)",
              band_name, unique_freq_count, min_freq, max_freq, current_freq_list_size);
        if (g_volume <= 0.0f) {
            g_volume = -60.0f;
        } else if (g_volume >= 1.0f) {
            g_volume = 0.0f;
        } else {
            g_volume = 40.0f * log10f(g_volume);
        }
        signal_generator_init(SG_TYPE_TONE_SWEEP, TX_SAMPLE_RATE, SAMPLE_BITS, 1, g_volume);
#ifdef MC_TUNING_AUDIO_DUMP
        audio_dump_init(FRAME_LEN, sizeof(VOICE_PCM_T), tx_channel_num);
#endif
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
        if (!data_select) {
            osDelay(5);
        }
        af_stream_start(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        g_count = 0;
        package_idx = 0;
    } else {
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_stop(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
#ifdef MC_TUNING_AUDIO_DUMP
        audio_dump_deinit();
#endif
        TRACE(0, "Stepped tone analysis complete. Collected %d frequency points", freq_response_count);
        store_frequency_values();
        g_count = 0;
        count_timer = 0;
        frame_count = 0;
        signal_generator_deinit();
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_PLAYBACK);
        af_stream_close(CODEC_STREAM_ID, AUD_STREAM_CAPTURE);
        app_sysfreq_req(APP_SYSFREQ_USER_APP_0, APP_SYSFREQ_32K);
        af_set_priority(AF_USER_TEST, osPriorityAboveNormal);
        TRACE(1, "[%s] OFF", __func__);
    }

    isRun=on;
    return 0;
}
static app_anc_mode_t anc_mode = APP_ANC_MODE_OFF;

int32_t audio_test_fb_stream(bool initial, float volume, FREQ_BAND_TYPE band_type)
{
    TRACE(0, "[%s]", __func__);
    g_volume = volume;
    anc_mode = app_anc_get_curr_mode();
    if (initial) {
        app_anc_switch(0);
        osDelay(1000);
        audio_test_fb_stream_start(true, FF_FB, band_type);
    } else {
        app_anc_switch(1);
        osDelay(1000);
        anc_adc_data_select(ANC_ADC_ONLY_MC);
        audio_test_fb_stream_start(true, ONLY_MC, band_type);
    }
    return 0;
}
#endif
