#include "alsa.h"
#include "alsa_wav_player.h"
#include "string.h"
#include <stdlib.h>
#include "cmsis_os.h"
#include "hal_trace.h"

typedef struct wave_header
{
    uint8_t riff[4];     // 4
    uint32_t size;       // 4
    uint8_t waveFlag[4]; // 4
    uint8_t fmt[4];      // 4
    uint32_t fmtLen;     // 4
    uint16_t tag;        // 2
    uint16_t channels;   // 2
    uint32_t sampFreq;   // 4
    uint32_t byteRate;   // 4
    uint16_t blockAlign; // 2
    uint16_t bitSamp;    // 2
    uint8_t dataFlag[4]; // 4
    uint32_t length;     // 4
} wave_header_t;

#define WAVE_FILE_HEADER_SIZE 0x2CU

static int analy_wav_header(uint8_t **in_out_ptr, wave_header_t *out_wav_header_info)
{
    uint8_t *in_ptr = *in_out_ptr;
    TRACE(0, "%c%c%c%c", in_ptr[0], in_ptr[1], in_ptr[2], in_ptr[3]);
    if (memcmp(in_ptr, "RIFF", 4))
    {
        TRACE(0, "file not WAV");
        return -1;
    }
    wave_header_t *waveh = (wave_header_t *)in_ptr;
    if (out_wav_header_info)
    {
        memcpy(out_wav_header_info, waveh, sizeof(wave_header_t));
    }
    // TODO
    in_ptr += WAVE_FILE_HEADER_SIZE;
    *in_out_ptr = in_ptr;
    return 0;
}

static alsa_wav_player_file_opt_t g_alsa_wav_player_file_opt = {0};
static uint8_t _file_opt_register_flag = 0;
void alsa_wav_player_file_opt_register(alsa_wav_player_file_opt_t *opt)
{
    if (opt)
    {
        if (opt->open)
            g_alsa_wav_player_file_opt.open = opt->open;
        else
            return;

        if (opt->close)
            g_alsa_wav_player_file_opt.close = opt->close;
        else
            return;

        if (opt->read)
            g_alsa_wav_player_file_opt.read = opt->read;
        else
            return;

        _file_opt_register_flag = 1;
    }
}

int alsa_wav_play_file(const char *path, uint8_t ultra_sound_flag)
{
    if (!_file_opt_register_flag)
    {
        TRACE(0, "alsa_wav_play_file error: need register file opt first");
        return -1;
    }

    int fd = -1;

    fd = g_alsa_wav_player_file_opt.open(path, 0x002);
    if (fd < 0)
    {
        TRACE(0, "alsa_wav_play_file error: failed to open %s", path);
        return -1;
    }
    TRACE(0, "open [%s] fd = %d", path, fd);

    wave_header_t wave_header;
    uint8_t file_header = 0;
    uint32_t read_len = 1024;
    uint8_t *alsa_wav_player_mem_buf = (uint8_t *)calloc(1024, sizeof(uint8_t));
    if (!alsa_wav_player_mem_buf)
        return -1;
    uint8_t *ptr = alsa_wav_player_mem_buf;
    uint32_t header_offset = 0;
    alsa_handle_t *h = NULL;
    int ret = 0;

    while (1)
    {
        read_len = g_alsa_wav_player_file_opt.read(fd, ptr, 1024);
        if (read_len > 0)
        {
            if (file_header == 0)
            {
                if (0 != analy_wav_header(&ptr, &wave_header))
                {
                    ret = -2;
                    break;
                }

                file_header = 1;
                header_offset = ptr - alsa_wav_player_mem_buf;
                TRACE(0, "wav file [%s]: sample rate %d, channel %d, header_offset = %d", path, wave_header.sampFreq, wave_header.channels, header_offset);
                if (ultra_sound_flag)
                {
#ifdef ALSA_SUPPORT_ULTRASOUND
                    h = alsa_open(ALSA_MODE_OUT | ALSA_MODE_ULTRASONIC, wave_header.sampFreq, wave_header.channels, 0);
#else
                    h = NULL;
                    TRACE(0, "[%s] not support ULTRASONIC", __func__);
#endif
                }
                else
                {
                    h = alsa_open(ALSA_MODE_OUT, wave_header.sampFreq, wave_header.channels, 0);
                }

                if (!h)
                {
                    ret = -3;
                    break;
                }

                read_len -= header_offset;
            }

            alsa_write(h, ptr, read_len);
            ptr = alsa_wav_player_mem_buf;
        }
        else
        {
            TRACE(0, "play file [%s] finish", path);
            if (file_header)
            {
                ret = -4;
                file_header = 0;
            }
            break;
        }
    }

    if (h)
    {
        alsa_stop(h);
        alsa_close(h);
    }
    free(alsa_wav_player_mem_buf);
    g_alsa_wav_player_file_opt.close(fd);
    return ret;
}

int alsa_wav_play_mem(uint8_t *data, uint32_t len)
{
    wave_header_t wave_header;
    uint8_t *ptr = data;
    uint32_t remain_len = len;
    uint32_t write_len = 0;
    uint32_t header_offset = 0;

    if (0 != analy_wav_header(&ptr, &wave_header))
    {
        return -1;
    }
    header_offset = ptr - data;
    TRACE(0, "wav file: sample rate %d, channel %d, header_offset = %d", wave_header.sampFreq, wave_header.channels, header_offset);

    alsa_handle_t *h = alsa_open(ALSA_MODE_OUT, wave_header.sampFreq, wave_header.channels, 0);
    if (!h)
    {
        return -2;
    }

    while (remain_len)
    {
        write_len = remain_len > 1024 ? 1024 : remain_len;
        alsa_write(h, ptr, write_len);
        ptr += write_len;
        remain_len -= write_len;
    }

    alsa_stop(h);
    alsa_close(h);
    return 0;
}

#if 1
// test case for ultra-sound
static uint8_t alsa_ultrasound_test_enable = 0;
static uint8_t sound_20k_path[256] = {0};
static uint8_t music_path[256] = {0};

static void alsa_ultrasound_test_20k_task(const void *arg)
{
    TRACE(0, "path: %s", sound_20k_path);
    while (1)
    {

        if (0 != alsa_wav_play_file((const char *)sound_20k_path, 1))
        {
            osDelay(1000);
        }
        if (0 == alsa_ultrasound_test_enable)
        {
            break;
        }
    }

    osThreadExit();
}
osThreadDef(alsa_ultrasound_test_20k_task, osPriorityNormal, 1, (1024 * 32), "play_20k_task");

static void alsa_ultrasound_test_music_task(void const *arg)
{

    TRACE(0, "path: %s", music_path);
    while (1)
    {
        if (0 != alsa_wav_play_file((const char *)music_path, 0))
        {
            osDelay(1000);
        }
        if (0 == alsa_ultrasound_test_enable)
        {
            break;
        }
    }

    osThreadExit();
}
osThreadDef(alsa_ultrasound_test_music_task, osPriorityNormal, 1, (1024 * 32), "play_music_task");

void alsa_ultra_sound_test(uint8_t en, const char *path_of_20k, const char *path_of_music)
{
    if (en == 1)
    {
        if (!alsa_ultrasound_test_enable)
        {
            alsa_ultrasound_test_enable = 1;
            if (path_of_20k)
            {
                strcpy((char *)sound_20k_path, path_of_20k);
                osThreadCreate(osThread(alsa_ultrasound_test_20k_task), NULL);
            }

            if (path_of_music)
            {
                strcpy((char *)music_path, path_of_music);
                osThreadCreate(osThread(alsa_ultrasound_test_music_task), NULL);
            }
        }
    }
    else
    {
        alsa_ultrasound_test_enable = 0;
    }
}
#else
void alsa_ultra_sound_test(uint8_t en)
{
    TRACE(0, "Not support ultrasound test");
}
#endif