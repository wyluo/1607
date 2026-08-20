#ifndef __SOUNDPLUS_ADAPTER_H__
#define __SOUNDPLUS_ADAPTER_H__
#include "stdint.h"

#ifdef __cplusplus
extern "C" {
#endif
/***************************************************************
    FunctionName:   soundplus_auth
    Purpose:        soundplus algorithm authorize
    Parameter:
                    Key:
                    Key_len:
    Return:         return 1 if auth sucessed,else return error code
****************************************************************/
int soundplus_auth(uint8_t* key, int Key_len);
/***************************************************************
    FunctionName:   soundplus_auth_status
    Purpose:        get soundplus algorithm license state
    Parameter:
                    
    Return:         return 1 if auth sucessed,else return error code
****************************************************************/
int soundplus_auth_status();

/***************************************************************
    FunctionName:   soundplus_deal_Aec
    Purpose:        soundplus algorithm Tx AEC process
    Parameter:
                    out : mic pcm data out.
                    in : mic pcm data in.
                    ref : ref pcm data.
                    buf_len : mic pcm numsamples,
                          set 240*mic_num when BTIF_HF_SCO_CODEC_MSBC,
                          set 120*mic_num when BTIF_HF_SCO_CODEC_CVSD
                    ref_len : ref pcm numsamples,
                          set 240 when BTIF_HF_SCO_CODEC_MSBC,
                          set 120 when BTIF_HF_SCO_CODEC_CVSD
                    AncFlag : 0 - anc off
                              1 - anc on
                              2 - talk through
    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_deal_Aec(float* out, short* in, short* ref, int buf_len, int ref_len);
/***************************************************************
    FunctionName:   soundplus_deal_Tx
    Purpose:        soundplus algorithm Tx ENC process
    Parameter:      
                    out : mic pcm data out.
                    in : mic pcm data in.
                    fb : fb mic pcm data in.
                    numsamples : must be 240
                    AncFlag : 0 - anc off
                              1 - anc on
                              2 - talk through
    Return:         return winddetect_prob
****************************************************************/
float soundplus_deal_Tx(short* out, float* in, float* fb, int numsamples, int AncFlag);

/***************************************************************
    FunctionName:   soundplus_deal_Rx
    Purpose:        soundplus algorithm Rx process
    Parameter:      
                    buf : bt Rx pcm data.
                    len : Rx pcm data numsamples,
                          set 240 when BTIF_HF_SCO_CODEC_MSBC,
                          set 120 when BTIF_HF_SCO_CODEC_CVSD
                    AncFlag : 0: anc off; 1:anc on
    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_deal_Rx(short *inX, int len, int AncFlag);

/***************************************************************
    FunctionName:   soundplus_init
    Purpose:        soundplus algorithm init
    Parameter:      
                    NrwFlag : narrowband flag. 
                              set 1 when BTIF_HF_SCO_CODEC_CVSD, 
                              set 0 when BTIF_HF_SCO_CODEC_MSBC
    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_init(int NrwFlag);

/***************************************************************
    FunctionName:   soundplus_deinit
    Purpose:        soundplus algorithm deinit
    Parameter:      
                    void
    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_deinit(void);

/***************************************************************
    FunctionName:   soundplus_deal_BF
    Purpose:        Do beamforming
    Parameter:      
                    buf : interleaved pcm data (in/out)
                    len : numsamples(240) * numchannels(2)
    Return:         return 0
****************************************************************/
int soundplus_deal_BF(short *buf, int len);


/***************************************************************
    FunctionName:   soundplus_bf_init
    Purpose:        Allocate memory to BF and initialize BF Module
    Parameter:      
                    NrwFlag :
    Return:         return 0 if success else -1.
****************************************************************/
int soundplus_bf_init(int NrwFlag);


/***************************************************************
    FunctionName:   soundplus_bf_deinit
    Purpose:        Free memory allocated to BF Module
    Parameter:
    Return:         return 0
****************************************************************/
int soundplus_bf_deinit(void);


#if 1// defined(SNDP_TX_3MIC_TESTWIND)
int soundplus_windmodule_init(void);

void soundplus_WindModule_deInit(void);

float soundplus_deal_windmodule_Tx(short* buf, int buf_len);
#endif //defined(SNDP_TX_3MIC_TESTWIND)


#ifdef __cplusplus
}
#endif

#endif
