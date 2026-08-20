#include "alsa_config.h"
#include "hal_trace.h"

#ifdef ALSA_MIXER_PROCESS_EN
#include "alsa_mixer_process.h"
#include <stdlib.h>
#include <string.h>
#include "alsa_extra.h"
#include "alsa_instance.h"
#include "alsa_mixer_floatlimiter.h"

static uint8_t alsa_mixer_bits_cfg = 32;
static uint8_t alsa_mixer_channels_cfg = 2;

#ifndef ALSA_MIXER_LIMITER_EN
/**
 * TODO: if enable, will lead to a little noise.
 * **/
// #define ALSA_MIXER_PROCESS_DIV_EN

static int32_t alsa_mixer_sample_process_32bit(int32_t *sample_array)
{
    uint8_t not_zero_sample_count = 0;
    int32_t sample_value = 0;

    for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
    {
        if (sample_array[i] != 0)
        {
            not_zero_sample_count++;
        }
    }

    if (not_zero_sample_count != 0)
    {
        for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
        {
            if (sample_array[i])
            {
#ifdef ALSA_MIXER_PROCESS_DIV_EN
                sample_value += sample_array[i] / not_zero_sample_count;
#else
                sample_value += sample_array[i];
#endif
            }
        }
        return sample_value;
    }
    else
    {
        return 0;
    }
}

static int32_t alsa_mixer_sample_process_24bit(int32_t *sample_array)
{
    uint8_t not_zero_sample_count = 0;
    int32_t sample_value = 0;

    for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
    {
        if (sample_array[i] != 0)
        {
            not_zero_sample_count++;
        }
    }

    if (not_zero_sample_count != 0)
    {
        for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
        {
            if (sample_array[i])
            {
#ifdef ALSA_MIXER_PROCESS_DIV_EN
                sample_value += sample_array[i] / not_zero_sample_count;
#else
                sample_value += sample_array[i];
#endif
            }
        }
        return sample_value;
    }
    else
    {
        return 0;
    }
}

static int16_t alsa_mixer_sample_process_16bit(int16_t *sample_array)
{
    uint8_t not_zero_sample_count = 0;
    int16_t sample_value = 0;

    for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
    {
        if (sample_array[i] != 0)
        {
            not_zero_sample_count++;
        }
    }

    if (not_zero_sample_count != 0)
    {
        for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
        {
            if (sample_array[i])
            {
#ifdef ALSA_MIXER_PROCESS_DIV_EN
                sample_value += sample_array[i] / not_zero_sample_count;
#else
                sample_value += sample_array[i];
#endif
            }
        }
        return sample_value;
    }
    else
    {
        return 0;
    }
}
#endif

#ifdef ALSA_MIXER_LIMITER_EN
static int alsa_mixer_process_16bit_to_32bit(uint8_t **output_ptr, uint32_t *output_length,
                                             uint8_t *input,
                                             uint32_t input_instance_length,
                                             uint8_t input_instance_count)
{
    if (!output_ptr || !output_length || !input || !input_instance_length)
    {
        TRACE(0, "%s arg NULL error", __func__);
        return -1;
    }

    *output_length = input_instance_length * 2;
    uint8_t *output_buffer = (uint8_t *)calloc(*output_length, sizeof(uint8_t));
    if (!output_buffer)
    {
        TRACE(0, "%s output buffer alloc error", __func__);
        return -1;
    }

    int32_t *output_samples = (int32_t *)output_buffer;
    uint32_t sample_count = input_instance_length / sizeof(int16_t);
    uint32_t sample_iter = 0;
    uint32_t ins_iter = 0;
    // TRACE(0, "input:");
    // alsa_dump_trace((uint8_t *)input, 8, 16);
    for (sample_iter = 0; sample_iter < sample_count; sample_iter++)
    {
        for (ins_iter = 0; ins_iter < input_instance_count; ins_iter++)
        {
            output_samples[sample_iter] += *(int16_t *)(input + ins_iter * input_instance_length + sample_iter * sizeof(int16_t));
        }
    }

    *output_ptr = output_buffer;
    // TRACE(0, "output_buffer:");
    // alsa_dump_trace((uint8_t *)output_buffer, 8, 32);
    return 0;
}

static FloatLimiterPtr mixer_float_limiter = NULL;

static int alsa_mixer_process_init_limiter(uint32_t sample_rate, uint8_t channel_num, uint8_t bits)
{
    FLOATLIMITER_ERROR limiter_err;

    if (mixer_float_limiter != NULL)
        return 0;

    mixer_float_limiter = alsa_CreateFloatLimiter(FL_ATTACK_DEFAULT_MS, FL_RELEASE_DEFAULT_MS, FL_THRESHOLD, MAX_CHANEL, MAX_SAMPLERATE, MAX_SAMPLEBIT);

    limiter_err = alsa_SetFloatLimiterNChannels(mixer_float_limiter, channel_num);
    if (limiter_err != FLOATLIMIT_OK)
    {
        alsa_ResetFloatLimiter(mixer_float_limiter);
        mixer_float_limiter = NULL;
        return -1;
    }

    limiter_err = alsa_SetFloatLimiterSampleRate(mixer_float_limiter, sample_rate);
    if (limiter_err != FLOATLIMIT_OK)
    {
        alsa_ResetFloatLimiter(mixer_float_limiter);
        mixer_float_limiter = NULL;
        return -1;
    }

    limiter_err = alsa_SetFloatLimiterSampleBit(mixer_float_limiter, bits);
    if (limiter_err != FLOATLIMIT_OK)
    {
        alsa_ResetFloatLimiter(mixer_float_limiter);
        mixer_float_limiter = NULL;
        return -1;
    }

    return 0;
}

static int alsa_mixer_process_apply_limiter_24bit(uint8_t *buffer, uint32_t length)
{
    if (!mixer_float_limiter)
        return -1;

    uint32_t cnt = length / sizeof(int32_t);
    float gain_coef = 1.0f;
    alsa_ApplyFloatLimiter(mixer_float_limiter, buffer, gain_coef, cnt);
    return 0;
}
#endif

int alsa_mixer_process_config(uint32_t sample_rate, uint8_t channels, uint8_t bits)
{
    static int alsa_mixer_configed = 0;
    if (alsa_mixer_configed == 0)
    {
        alsa_mixer_channels_cfg = channels;
        alsa_mixer_bits_cfg = bits;
        alsa_mixer_configed = 1;
#ifdef ALSA_MIXER_LIMITER_EN
        alsa_mixer_process_init_limiter(sample_rate, channels, 24);
#endif
        return 0;
    }
    else
    {
        TRACE(0, "%s already configed. not support config twice!!", __func__);
        return -1;
    }
}

static int convert_32bit_to_16bit_without_shift(uint8_t *buf, uint32_t *in_out_len)
{
    if (in_out_len == NULL)
    {
        return -1;
    }

    if (buf == NULL)
    {
        *in_out_len = 0;
        return -1;
    }

    uint32_t sample_count = *in_out_len / sizeof(int32_t);
    int32_t *data_32_ptr = (int32_t *)buf;
    int16_t *data_16_ptr = (int16_t *)buf;
    uint32_t offset_32 = 0;
    uint32_t offset_16 = 0;

    while (sample_count)
    {
        data_16_ptr[offset_16] = data_32_ptr[offset_32];
        offset_32++;
        offset_16++;
        sample_count--;
    }
    *in_out_len = offset_16 * sizeof(int16_t);
    return 0;
}

int alsa_mixer_process(uint8_t *output_buf, uint32_t output_len,
                       uint8_t **input_ptr_1_array, uint32_t *input_len_1_array,
                       uint8_t **input_ptr_2_array, uint32_t *input_len_2_array)
{
#ifdef ALSA_MIXER_LIMITER_EN
    // 32bit or 24bit convert to 16bit
    // mixer add
    // mixer limiter
    // output 32bit convert to origin bits

    ASSERT(!(alsa_mixer_bits_cfg == 32), "%s current not support alsa_mixer_bits_cfg %d", __func__, alsa_mixer_bits_cfg);
    ASSERT(!(alsa_mixer_bits_cfg == 24), "%s current not support alsa_mixer_bits_cfg %d", __func__, alsa_mixer_bits_cfg);

    uint8_t *input = NULL;
    uint32_t input_total_size = 0;
    uint32_t input_len;
    uint8_t *output_ptr = NULL;
    uint32_t output_length = 0;

    input = (uint8_t *)calloc(output_len * ALSA_PLAYBACK_INSTANCE_COUNT, sizeof(uint8_t));
    if (!input)
    {
        TRACE(0, "%s input alloc error", __func__);
        goto error_exit;
    }

    for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
    {
        input_len = 0;
        if (input_len_1_array[i])
        {
            // TRACE(0, "%d len1 %d", i, input_len_1_array[0]);
            memcpy(input + input_total_size, input_ptr_1_array[i], input_len_1_array[i]);
            input_total_size += input_len_1_array[i];
            input_len += input_len_1_array[i];
        }
        if (input_len_2_array[i])
        {
            // TRACE(0, "%d len2 %d", i, input_len_2_array[0]);
            memcpy(input + input_total_size, input_ptr_2_array[i], input_len_2_array[i]);
            input_total_size += input_len_2_array[i];
            input_len += input_len_2_array[i];
        }
        if (output_len - input_len)
        {
            // TRACE(0, "%d pad %d", i, output_len - input_len);
            memset(input + input_total_size, 0x0, output_len - input_len);
            input_total_size += output_len - input_len;
            input_len += output_len - input_len;
        }
        // TRACE(0, "%d total %d", i, input_len);
        ASSERT(input_len == output_len, "input_len %d output_len %d", input_len, output_len);
    }
    ASSERT(input_total_size == output_len * ALSA_PLAYBACK_INSTANCE_COUNT, "input_total_size %d total %d", input_total_size, output_len * ALSA_PLAYBACK_INSTANCE_COUNT);

    if (0 != alsa_mixer_process_16bit_to_32bit(&output_ptr, &output_length, input, output_len, ALSA_PLAYBACK_INSTANCE_COUNT))
    {
        TRACE(0, "%s mixer error", __func__);
        goto error_exit;
    }
    alsa_mixer_process_apply_limiter_24bit((uint8_t *)output_ptr, output_length);

    // 32bit => 16bit
    if (output_ptr && output_length)
    {
        convert_32bit_to_16bit_without_shift(output_ptr, &output_length);
        // TRACE(0, "output_ptr-16BIT:");
        // alsa_dump_trace((uint8_t *)output_ptr, 8, 16);
        memcpy(output_buf, output_ptr, output_length);
    }

error_exit:

    if (input)
    {
        free(input);
    }
    if (output_ptr)
    {
        free(output_ptr);
    }

    return 0;
#else
    uint32_t remain_sample_count;
    uint32_t input_len_1_offset[ALSA_PLAYBACK_INSTANCE_COUNT] = {0};
    uint32_t input_len_2_offset[ALSA_PLAYBACK_INSTANCE_COUNT] = {0};
    int32_t *output_ptr_32 = (int32_t *)output_buf;
    int16_t *output_ptr_16 = (int16_t *)output_buf;

    if ((alsa_mixer_bits_cfg == 32 || alsa_mixer_bits_cfg == 24) && alsa_mixer_channels_cfg == 2)
    {
        remain_sample_count = output_len / sizeof(int32_t);
    }
    else if ((alsa_mixer_bits_cfg == 32 || alsa_mixer_bits_cfg == 24) && alsa_mixer_channels_cfg == 1)
    {
        remain_sample_count = output_len / sizeof(int32_t);
    }
    else if (alsa_mixer_bits_cfg == 16 && alsa_mixer_channels_cfg == 2)
    {
        remain_sample_count = output_len / sizeof(int16_t);
    }
    else if (alsa_mixer_bits_cfg == 16 && alsa_mixer_channels_cfg == 1)
    {
        remain_sample_count = output_len / sizeof(int16_t);
    }
    else
    {
        ASSERT(0, "%s current not support alsa_mixer_bits_cfg = %d, alsa_mixer_channels_cfg = %d", __func__, alsa_mixer_bits_cfg, alsa_mixer_channels_cfg);
    }

    while (remain_sample_count)
    {
        if (alsa_mixer_bits_cfg == 32 || alsa_mixer_bits_cfg == 24)
        {
            int32_t sample_ptr[ALSA_PLAYBACK_INSTANCE_COUNT] = {0};

            for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
            {
                if (input_len_1_array[i] && (input_len_1_offset[i] < input_len_1_array[i]))
                {
                    ASSERT(!(input_len_1_array[i] % sizeof(int32_t)), "%s %d input_len_1_array[%d] = %d", __func__, __LINE__, i, input_len_1_array[i]);
                    sample_ptr[i] = (int32_t) * (int32_t *)(input_ptr_1_array[i] + input_len_1_offset[i]);
                    input_len_1_offset[i] += sizeof(int32_t);
                    continue;
                }

                if (input_len_2_array[i] && (input_len_2_offset[i] < input_len_2_array[i]))
                {
                    ASSERT(!(input_len_2_array[i] % sizeof(int32_t)), "%s %d input_len_2_array[%d] = %d", __func__, __LINE__, i, input_len_2_array[i]);
                    sample_ptr[i] = (int32_t) * (int32_t *)(input_ptr_2_array[i] + input_len_2_offset[i]);
                    input_len_2_offset[i] += sizeof(int32_t);
                    continue;
                }
            }
            if (alsa_mixer_bits_cfg == 32)
            {
                *output_ptr_32 = alsa_mixer_sample_process_32bit(sample_ptr);
                output_ptr_32++;
            }
            else
            {
                *output_ptr_32 = alsa_mixer_sample_process_24bit(sample_ptr);
                output_ptr_32++;
            }
        }
        else
        {
            int16_t sample_ptr[ALSA_PLAYBACK_INSTANCE_COUNT] = {0};
            for (int i = 0; i < ALSA_PLAYBACK_INSTANCE_COUNT; i++)
            {
                if (input_len_1_array[i] && (input_len_1_offset[i] < input_len_1_array[i]))
                {
                    ASSERT(!(input_len_1_array[i] % sizeof(int16_t)), "%s %d input_len_1_array[%d] = %d", __func__, __LINE__, i, input_len_1_array[i]);
                    sample_ptr[i] = (int16_t) * (int16_t *)(input_ptr_1_array[i] + input_len_1_offset[i]);
                    input_len_1_offset[i] += sizeof(int16_t);
                    continue;
                }

                if (input_len_2_array[i] && (input_len_2_offset[i] < input_len_2_array[i]))
                {
                    ASSERT(!(input_len_2_array[i] % sizeof(int16_t)), "%s %d input_len_2_array[%d] = %d", __func__, __LINE__, i, input_len_2_array[i]);
                    sample_ptr[i] = (int16_t) * (int16_t *)(input_ptr_2_array[i] + input_len_2_offset[i]);
                    input_len_2_offset[i] += sizeof(int16_t);
                    continue;
                }
            }
            *output_ptr_16 = alsa_mixer_sample_process_16bit(sample_ptr);
            output_ptr_16++;
        }

        remain_sample_count--;
    }

    return 0;
#endif
}

int alsa_mixer_process_reset(void)
{
#ifdef ALSA_MIXER_LIMITER_EN
    alsa_ResetFloatLimiter(mixer_float_limiter);
#endif
    return 0;
}

int alsa_mixer_set_priority(uint8_t instance_id, uint8_t priority)
{
    return alsa_instance_set_mixer_priority(instance_id, priority);
}

bool alsa_mixer_get_fadeout_state(uint8_t instance_id)
{
    return alsa_instance_get_mixer_fadeout_state(instance_id);
}

int alsa_mixer_fadeout_state_reset(uint8_t instance_id)
{
    return alsa_instance_mixer_fadeout_state_reset(instance_id);
}

#endif // ALSA_MIXER_PROCESS_EN