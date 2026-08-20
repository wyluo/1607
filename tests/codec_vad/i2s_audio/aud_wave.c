#ifdef AUD_WAVE_EN
#include <math.h>
#include "aud_wave.h"

#ifndef PI
#define PI   (3.141592654)
#endif

#define FIVAL(x) ((int)x)
#define FPVAL(x) ((int)((x)*1000)-(int)((int)(x)*1000))

int audio_wave_gen_sin(float *wave_array, uint32_t wave_size, float f, float fs, float a)
{
    float T = 1 / f;
    float Ts = 1 / fs, Td;
    float samp_cnt = fs / f;
    float y = 0, x = 0;
    int i, sig_len = 0, n;

    if (fs <= f * 2) {
        SIG_LOG("SIG_GEN: invalid param: fs(%d) <= f(%d) * 2\n", (int)fs, (int)f);
        return -1;
    }
    samp_cnt = fs * 10.0 / f;
    Td = 2*PI*10.0/samp_cnt;
    n = (int)samp_cnt;
    if (n > wave_size) {
        n = wave_size;
    }

    SIG_LOG("SIG_GEN: freq=%d.%d Hz, sample freq=%d.%d Hz, wave_size=%d\n",
        FIVAL(f),FPVAL(f),FIVAL(fs),FPVAL(fs),wave_size);
    SIG_LOG("SIG_GEN: T=%d.%d, Ts=%d.%d",FIVAL(T),FPVAL(T),FIVAL(Ts),FPVAL(Ts));
    SIG_LOG("SIG_GEN: samp_cnt=%d.%d, Td=%d.%d, a=%d.%d\n",
        FIVAL(samp_cnt),FPVAL(samp_cnt), FIVAL(Td), FPVAL(Td), FIVAL(a),FPVAL(a));

    for (i = 0; i < n; i++) {
        y = (float)sin(x)*a;
//        SIG_LOG("[%4d]: sin(%d.%d)=%d.%d\n",i,FIVAL(x),FPVAL(x),FIVAL(y),FPVAL(y));
        if (wave_array) {
            wave_array[i] = y;
        }
        x += Td;
        sig_len++;
    }
    SIG_LOG("SIG_GEN: sig_len=%d, done\n", sig_len);
    return sig_len;
}
#endif
