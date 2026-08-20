

#ifndef SSC_H
#define SSC_H

#ifdef __cplusplus
extern "C" {
#endif

int binaural_encoder_init(void *st, int channels);
int binaural_encode(void *st,const short *pcm,int frame_size,unsigned char *data,short bitrate_mode);

#ifdef __cplusplus
}
#endif

#endif 
