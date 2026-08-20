
/*=================================================================================
  - File: Samsung_VT_API.h
  - Copyright(c) Intelligence R&D Group, Mobile Division, Samsung Electronics
  - Author : Young Woo Lee ( ywbme.lee@samsung.com )
  - Created: 2016.4.22
===================================================================================*/

#ifndef __SAMSUNG_VT_API_H_
#define __SAMSUNG_VT_API_H_

#define SVT_FRAME_LEN   160 // frame length for samsung voice trigger 160(10ms)
#define SVT_BUFFER_FRAMES_NUM   63  // 630ms
#define SVT_AUDIO_BUFFER_LEN    (SVT_BUFFER_FRAMES_NUM*SVT_FRAME_LEN)   

#define SVT_BACK_OFFSET_FRAMES_NUM      50 // 270ms // 40 // 400ms
#define SVT_BACKOFF_OFFSET_SAMPLE       (SVT_BACK_OFFSET_FRAMES_NUM*SVT_FRAME_LEN)

#define NOT_RECOGNIZED          0x0   // keyword not detected 
#define KWD_RECOGNIZED          0x1   // keyword detected

enum {OFF_MODE, VOICE_TRIG_MODE, SOUND_DETECT_MODE, VT_ALWAYS_MODE};    // 0 : SVT OFF, 1 : Voice Trigger w/ LPSD , 2 : Sound Detect, 3 : Voice Trigger w/o LPSD
enum {LPSD_OFF, LPSD_ON};   // 0 : LPSD OFF, 1 : LPSD ON
enum {VT_OFF, VT_ON};       // 0 : Voice Trigger OFF, 1 : Voice Trigger ON
enum {SILENCE_STATE, CATCHUP_STATE, NORMAL_STATE};  // svt state -> 0 : silence, 1 : catchup, 2 : normal

typedef struct {

    int net;    // address of the net
    int grammar;    // address of the grammar

    int netfilesize;
    int grammarfilesize;    
    
    int ctrl_SVT_MODE;  // 0 : SVT OFF, 1 : Voice Trigger w/ LPSD , 2 : Sound Detect, 3 : Voice Trigger w/o LPSD
    int ctrl_LPSD;  // 0 : LPSD OFF, 1: LPSD ON
    int ctrl_VT;    // 0 : Voice Trigger OFF, 1 : Voice Trigger ON

    int svt_state;  // 0 : silence, 1 : catchup, 2 : normal
    int kwd_score;
    int sv_score;
    int slide_score;
    int slide_flag;

    int lpsd_pwr;

} SVT_Struct;

typedef struct appStruct_s
{  
    short *audioBufferStart;
    int audioBufferLen;
    int audioPutIndex;
    int lpsd_GetIndex;
    int vt_GetIndex;

    SVT_Struct svt_t;
    
}appStruct_T;

#ifdef __cplusplus
extern "C" {
#endif

int Samsung_VT_version(void);
int Samsung_VT_init(appStruct_T *ap);
int Samsung_VT_run(appStruct_T *ap, short* data);
int Samsung_VT_Reset(appStruct_T *ap);

#ifdef __cplusplus
}
#endif

#endif /*__SAMSUNG_VT_API_H_*/
