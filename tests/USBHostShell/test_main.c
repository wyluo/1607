/*
Copyright (c) 2010 Peter Barrett

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in
all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
THE SOFTWARE.
*/

#include "trace.h"
#include "USBHost.h"
#include "Utils.h"
#include "hal_timer.h"
#include "hal_cmu.h"
#include "hal_dma.h"
#include "hal_iomux.h"
#include "pmu.h"
#include "audioflinger.h"
#include "analog.h"
#include "hwtimer_list.h"
#include "fs/fs.h"
//#define TEST_READ
//#define TEST_WRITE
//#define TEST_COPY
//#define TEST_WAVE_PLAY

int MassStorage_ReadCapacity(int device, u32* blockCount, u32* blockSize);
int MassStorage_Read(int device, u32 blockAddr, u32 blockCount, u8* dst, u32 blockSize);
int MassStorage_Write(int device, u32 blockAddr, u32 blockCount, u8* dst, u32 blockSize);
int SCSIInit(int device);


//Serial pc(USBTX, USBRX);
void DumpFS(int depth, int count)
{
    DIR *d = opendir("/data/massstorage");
    if (!d)
    {
        myprintf(0, "USB file system borked");
        return;
    }

    myprintf(0, "Dumping root dir");
    struct dirent *p;
    while ((p = readdir(d)))
    {
        int len = sizeof( struct dirent);
        myprintf(2, "%s %d\n", p->d_name, len);
    }
    closedir(d);
}

#if defined(TEST_READ) || defined(TEST_WRITE) || defined(TEST_COPY)

unsigned char file_buf[4096];
unsigned int total_copy_size;

int test_file_copy(void)
{
    int ret = 0;
    size_t rcnt, wcnt;
    int tmperr;
    uint32_t stime, etime;
    uint32_t file_size;

    rcnt = 0;
    wcnt = 0;
    file_size = 0;

    const char *rfile = "/data/massstorage/file_org";
    const char *wfile = "/data/massstorage/file_copy";

    FILE *rfp = NULL;
    FILE *wfp = NULL;

    rfp = fopen(rfile, "rb");
    if (rfp == NULL) {
        myprintf(0, "Failed to open file: %s", rfile);
        ret = 1;
        goto _exit;
    }
    wfp = fopen(wfile, "wb");
    if (wfp == NULL) {
        myprintf(0, "Failed to open file: %s", wfile);
        ret = 2;
        goto _exit;
    }

#ifdef TEST_READ
    // Test read
    myprintf(0, "Start to read file ...");

    stime = hal_sys_timer_get();
    total_copy_size = 0;

    while ((rcnt = fread(file_buf, 1, sizeof(file_buf), rfp)) > 0) {
        total_copy_size += rcnt;
        if ((total_copy_size & ((1 << 20) - 1)) == 0) {
            myprintf(0, "Read 0x%x bytes", total_copy_size);
        }
    }
    tmperr = errno;
    if (ret == 0) {
        if (feof(rfp) == 0) {
            myprintf(0, "Failed to read file: %d", tmperr);
            ret = 1;
        }
    }
    etime = hal_sys_timer_get();
    myprintf(0, "Elapsed time: %08d s", TICKS_TO_MS(etime - stime) / 1000);
    myprintf(0, "Read rate: 0x%x byte/s for 0x%x bytes", (total_copy_size/TICKS_TO_MS(etime - stime))*1000, total_copy_size);

    if (ret) {
        goto _exit;
    }
#endif

#ifdef TEST_WRITE
    // Test write
    myprintf(0, "Start to write file ...");

    file_size = 4000000;
    stime = hal_sys_timer_get();
    total_copy_size = 0;
    rcnt = sizeof(file_buf);

    while (total_copy_size < file_size) {
        wcnt = fwrite(file_buf, 1, rcnt, wfp);
        if (wcnt != rcnt) {
            myprintf(0, "Failed to write %d bytes of data at offset %d: %d", rcnt, total_copy_size, errno);
            ret = 1;
            break;
        }
        total_copy_size += rcnt;
    }
    tmperr = errno;
    if (ret) {
        myprintf(0, "Failed to write file: %d", tmperr);
    }
    etime = hal_sys_timer_get();
    myprintf(0, "Elapsed time: %08d s", TICKS_TO_MS(etime - stime) / 1000);
    myprintf(0, "Write rate: 0x%x byte/s for 0x%x bytes", (total_copy_size / TICKS_TO_MS(etime - stime))*1000, total_copy_size);

    if (ret) {
        goto _exit;
    }
#endif

#ifdef TEST_COPY
    if(rfp)
    {
        fclose(rfp);
        rfp = NULL;
    }
    rfp = fopen(rfile, "rb");
    if (rfp == NULL) {
        myprintf(0, "Failed to open file: %s", rfile);
        ret = 1;
        goto _exit;
    }
    // Test copy
    myprintf(0, "Start to copy file ...");

    stime = hal_sys_timer_get();
    total_copy_size = 0;

    while ((rcnt = fread(file_buf, 1, sizeof(file_buf), rfp)) > 0) {
        wcnt = fwrite(file_buf, 1, rcnt, wfp);
        if (wcnt != rcnt) {
            myprintf(0, "Failed to write %d bytes of data at offset %d: %d", rcnt, total_copy_size, errno);
            ret = 1;
            break;
        }
        total_copy_size += rcnt;
        if ((total_copy_size & ((1 << 20) - 1)) == 0) {
            myprintf(0, "Copied %u bytes", total_copy_size);
        }
    }
    tmperr = errno;
    if (ret == 0) {
        if (feof(rfp) == 0) {
            myprintf(0, "Failed to read file: %d", tmperr);
            ret = 1;
        }
    }
    etime = hal_sys_timer_get();
    myprintf(0, "Elapsed time: %08d s", TICKS_TO_MS(etime - stime) / 1000);
    myprintf(0, "Copy rate: 0x%x byte/s for %u bytes", (total_copy_size / TICKS_TO_MS(etime - stime))*1000, total_copy_size);
#endif

_exit:
    if (rfp) {
        fclose(rfp);
    }
    if (wfp) {
        fclose(wfp);
    }

    return ret;
}
#endif

#ifdef TEST_WAVE_PLAY
extern uint32_t file_audio_more_data(uint8_t *buf, uint32_t len);
extern uint32_t play_wav_file(char *file_path);
extern "C" {
extern void _playback_thread(void const *argument);
extern void _capture_thread(void const *argument);
}

#ifdef AUDIO_TEST
#include "audio_test_pattern.h"
uint32_t cnt1 = 0;
uint32_t cnt2 = 0;
uint32_t cnt3 = 0;
volatile uint32_t audio_irq_cnt=0;

uint32_t pcm_1ksin_more_data(uint8_t *buf, uint32_t len)
{
    static uint32_t nextPbufIdx = 0;
    uint32_t remain_size = len;
    uint32_t curr_size = 0;

    audio_irq_cnt++;
    //    TRACE(2,"[pcm_1ksin_more_data] len=%d nextBuf:%d\n", len, nextPbufIdx);
    if (remain_size > sizeof(sinwave))
    {
        do{
            if (nextPbufIdx)
            {
                curr_size = sizeof(sinwave)-nextPbufIdx;
                memcpy(buf,&sinwave[nextPbufIdx/2], curr_size);
                remain_size -= curr_size;
                nextPbufIdx = 0;
            }
            else if (remain_size>sizeof(sinwave))
            {
                memcpy(buf+curr_size,sinwave,sizeof(sinwave));
                curr_size += sizeof(sinwave);
                remain_size -= sizeof(sinwave);
            }
            else
            {
                memcpy(buf+curr_size,sinwave,remain_size);
                nextPbufIdx = remain_size;
                remain_size = 0;
            }
        }while(remain_size);
        cnt1++;
    }
    else
    {
        if ((sizeof(sinwave) - nextPbufIdx) >= len)
        {
            memcpy(buf, &sinwave[nextPbufIdx/2],len);
            nextPbufIdx += len;

            cnt2++;
        }
        else
        {
            curr_size = sizeof(sinwave)-nextPbufIdx;
            memcpy(buf, &sinwave[nextPbufIdx/2],curr_size);
            nextPbufIdx = len - curr_size;
            memcpy(buf+curr_size,sinwave, nextPbufIdx);

            cnt3++;
        }
    }

    return 0;
}
#endif

int test_wave_play(void)
{
    struct AF_STREAM_CONFIG_T stream_cfg;
    char wave[] = "/data/massstorage/Eagles48k.wav";

    memset(&stream_cfg, 0, sizeof(stream_cfg));

    play_wav_file(wave);

    stream_cfg.bits = AUD_BITS_16;
    stream_cfg.channel_num = AUD_CHANNEL_NUM_2;
    stream_cfg.sample_rate = AUD_SAMPRATE_48000;
#ifdef AUDIO_TEST
    stream_cfg.playback_handler = pcm_1ksin_more_data;
#else
    stream_cfg.playback_handler = file_audio_more_data;
#endif

    af_stream_open(AUD_STREAM_PLAYBACK, &stream_cfg);
    af_stream_start(AUD_STREAM_PLAYBACK);

    return 0;
}
#endif

static uint32_t fs = 0;

int OnDiskInsert(int device)
{
    int ret = 0;

    myprintf(0, "%s: %d", __FUNCTION__, device);

    if (fs) {
        myprintf(0, "%s: fs already exists", __FUNCTION__);
    } else {
        ret = mount("/dev/massstorage0", "/data/massstorage", "fatfs", 0, "autoformat");
        ASSERT(ret == 0, "Failed to allocate memory for USBFileSystem");
        fs = 1;
    }
    DumpFS(0,0);

#if defined(TEST_READ) || defined(TEST_WRITE) || defined(TEST_COPY)
    ret = test_file_copy();
#endif

#ifdef TEST_WAVE_PLAY
    ret = test_wave_play();
#endif

    return ret;
}

int onDiskRemove(int device)
{
    myprintf(0, "%s: %d", __FUNCTION__, device);

    if (fs == 0) {
        myprintf(0, "%s: Error: no fs exists", __FUNCTION__);
        return 1;
    }
    umount("/data/massstorage");
    fs = 0;
    myprintf(0, "%s: fs removed OK", __FUNCTION__);

    return 0;
}

/*
    Simple test shell to exercise mouse,keyboard,mass storage and hubs.
    Add 2 15k pulldown resistors between D+/D- and ground, attach a usb socket and have at it.
*/
int main(void)
{
    int ret;

    hal_audma_open();
    hal_gpdma_open();
#if (DEBUG_PORT == 2)
    hal_iomux_set_analog_i2c();
    hal_iomux_set_uart1();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART1);
#else
    hal_iomux_set_uart0();
    hal_trace_open(HAL_TRACE_TRANSPORT_UART0);
#endif
    hwtimer_init();
    ret = hal_analogif_open();
    if (ret)
		TRACE(0,"hal_analogif_open failed \n");

    ret = pmu_open();
    ASSERT(ret == 0, "Failed to open pmu");

    myprintf(0, "USBShell:Now get a bunch of usb things and plug them in...");

    USBInit();

    uint32_t start = hal_sys_timer_get();
    uint32_t cur;

    for (;;) {
        cur = hal_sys_timer_get();
        if (cur - start > MS_TO_TICKS(2000)) {
            start = cur;
            myprintf(0, "In main loop");
        }
        USBLoop();
#ifdef TEST_WAVE_PLAY
        _playback_thread(NULL);
        _capture_thread(NULL);
#endif
    }
}
