#ifdef SW_VAD_ENABLED
#include <stdbool.h>
#include "walkie_talkie_vad.h"
#include "webrtc_vad.h"
#include "hal_trace.h"

static VadInst* _vadhandle = NULL;
static uint32_t _vad_mode = 0;

static bool wt_vad_init(void)
{
    _vadhandle = NULL;
    _vad_mode = 0;
    int ret = WebRtcVad_Create(&_vadhandle);
    if(ret == -1){
        TRACE(0, "WebRtcVad_Create failed");
        return false;
    }
    ret = WebRtcVad_Init(_vadhandle);
    if(ret == -1){
        TRACE(0, "WebRtcVad_Init failed");
        return false;
    }
    return true;
}

static bool wt_vad_set_mode(uint8_t mode)
{
    if(_vadhandle != NULL) {
        if(mode != 0 && mode!=1 && mode!=2 && mode!=3 && mode!=4) {
            return false;
        } else {
            _vad_mode = mode;
        }
        if(_vad_mode != 0){
            WebRtcVad_set_mode(_vadhandle, _vad_mode-1);
        }
        return true;
    } else {
        return false;
    }
}

int wt_vad_get_mode(void)
{
    return _vad_mode;
}

static int wt_vad_process(int16_t* in_pcm, int samples, int samplerate)
{
    if(in_pcm == NULL || samplerate <= 0)
        return -1;
    if(_vad_mode != 0) {
        int ret = 0;
        int loops = samples*1000/samplerate/20;
        if(loops <= 0)
            return -1;
        int vad_length = samples/loops;
        for(int i = 0; i < loops; i++){
            ret |= WebRtcVad_Process(_vadhandle, samplerate, in_pcm, vad_length);
            in_pcm+=vad_length;
        }
        if (ret == -1) {
            TRACE(0, "WebRtcVad_Process failed");
            return -1;
        } else if(ret == 0){
            return 0;
        } else {
            return 1;
        }
    }
    return 1;
}

int wt_vad(short* in_pcm, int samples, int samplerate, unsigned char vad_mode)
{
    bool ret = 0;
    if(_vadhandle == NULL){
        ret = wt_vad_init();
        if(!ret)
            return -1;
    }
    ret = wt_vad_set_mode(vad_mode);
    if(!ret)
        return -1;
    return wt_vad_process(in_pcm, samples, samplerate);
}
#endif
