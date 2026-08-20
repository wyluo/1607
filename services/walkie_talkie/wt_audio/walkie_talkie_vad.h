#ifndef __WALKIE_TALKIE_VAD_H__
#define __WALKIE_TALKIE_VAD_H__

//samplerate : 8000, 16000
//vad_mode : 0 - off, 1 - mode 0, 2 - mode1, 3 - mode2, 4 - mode3
// returns : 1 - (Active Voice), 0 - (Non-active Voice), -1 - (Error)
int wt_vad(short* in_pcm, int samples, int samplerate, unsigned char vad_mode);

int wt_vad_get_mode(void);

#endif