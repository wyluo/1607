
/*=================================================================================
  - File: main.c
  - Copyright(c) Intelligence R&D Group, Mobile Division, Samsung Electronics
  - Author : Young Woo Lee ( ywbme.lee@samsung.com )
  - Created: 2016.4.22
===================================================================================*/

#include <stdio.h>
#include "Samsung_VT_API.h"


#define SVT_MODE    VT_ALWAYS_MODE  // OFF_MODE, VOICE_TRIG_MODE, SOUND_DETECT_MODE, VT_ALWAYS_MODE

appStruct_T appStruct;
short audioBuffer[SVT_AUDIO_BUFFER_LEN];

int main(int argc, char *argv[])
{
    int i;
    int result;
    int ver_info;
    int frame_cnt=0;
    char *input_file=NULL;
    char *ModelFile=NULL;

    FILE *fin=NULL;
    unsigned char *net = (unsigned char *) 0x10435200;    // net.raw
    //unsigned char *grammar = (unsigned char *) 0x1043cab0;    // grammar.raw
    unsigned char *grammar = (unsigned char *) 0x1043cac0;    // grammar.raw


    short data[SVT_FRAME_LEN];
    appStruct_T *ap = &appStruct;
    SVT_Struct *svt_t = &ap->svt_t;

    //input_file = "D:\\DSP\\Wakeup_test_audio\\wakeup_check_set\\20190401_105756_SM-G960N_F_F.pcm";
    input_file = "D:\\DSP\\Wakeup_test_audio\\test_pcm\\babble_background_10s.pcm";
    ModelFile = "D:\\DSP\\Wakeup_test_model\\hibixby_merge_ko_kr.bin";

    //load net_file
    if ((fin=fopen(ModelFile,"rb"))==NULL) { printf("\nError: unable to open Model file\n"); exit(1); }
    fread(&svt_t->netfilesize, 1, sizeof(int), fin);
    //net = (char*)malloc(svt_t->netfilesize);
    fread(net, 1, svt_t->netfilesize, fin);
    fread(&svt_t->grammarfilesize, 1, sizeof(int), fin);
    //grammar = (char*)malloc(svt_t->grammarfilesize);
    fread(grammar, 1, svt_t->grammarfilesize, fin);
    fclose(fin);

    svt_t->net = (int)net;
    svt_t->grammar = (int)grammar;

    // Samsung VT Configure
    ap->audioBufferStart = audioBuffer;
    ap->audioBufferLen = SVT_AUDIO_BUFFER_LEN;
    svt_t->ctrl_SVT_MODE = SVT_MODE;

    //load in_file
    if((fin=fopen(input_file,"rb"))==NULL)
    {
        printf("cannot open pcm file %s!\n", input_file);
        return -1;
    }

    ver_info = Samsung_VT_version();
    printf("Samsung Voice Trigger - Version = %d.%d.%d\n", ver_info/100, (ver_info%100)/10, ver_info%10);

    if (Samsung_VT_init(ap))
    {
        printf("Samsung_VT_init returned error 0x%lx\n", result);
        return -1;
    }


    while(1)
    {
        frame_cnt++;
        if(fread((char*)data,2, SVT_FRAME_LEN, fin) != SVT_FRAME_LEN) break;
        result = Samsung_VT_run(ap, data);

        if(ap->svt_t.slide_flag)
            printf("%f\n", ((float)svt_t->slide_score)/(1<<19));
            //printf("%d\n", (svt_t->slide_score));
            //printf("frame = %d, %f\n", frame_cnt, ((float)svt_t->slide_score)/(1<<19));
            //printf("frame = %d, lpsd_pwr = %d, svt_state = %d, slice_score = %f\n", frame_cnt, svt_t->lpsd_pwr, svt_t->svt_state, ((float)svt_t->slide_score)/(1<<19));
        //printf("frame = %d, lpsd_pwr = %d, svt_state = %d, lpsd_GetIndex = %d, vt_GetIndex = %d\n", frame_cnt, svt_t->lpsd_pwr, ap->svt_t.svt_state, ap->lpsd_GetIndex, ap->vt_GetIndex);
        if(result==KWD_RECOGNIZED)
        {
            //printf("Voice Detected - Score : %d, frame count = %d\n", svt_t->kwd_score, frame_cnt);
        }
    }

    fclose(fin);

    return 0;
}
