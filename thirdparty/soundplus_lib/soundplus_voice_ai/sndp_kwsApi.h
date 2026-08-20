#ifndef _SNDP_SpxEnh_H_
#define _SNDP_SpxEnh_H_

#ifdef __cplusplus
extern "C" {
#endif
/***************************************************************
    FunctionName:   soundplus_kws_init
    Purpose:        soundplus algorithm init
    Parameter:      

    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_kws_init();

/***************************************************************
    FunctionName:   soundplus_kws_deinit
    Purpose:        soundplus algorithm deinit
    Parameter:      
                    void
    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_kws_deinit(void);

/***************************************************************
    FunctionName:   soundplus_deal_Aec
    Purpose:        soundplus algorithm Tx AEC process
    Parameter:
                    out : mic pcm data out.
                    in : mic pcm data in.
                    ref : ref pcm data.
                    numsamples : pcm numsamples, must be 240
                    
    Return:         return 0 if sucess,else return other
****************************************************************/
int soundplus_kws_deal_Aec(short* out, short* in, short* ref, int numsamples);

int soundplus_kws_recognition(short* in, int numsamples);

#ifdef __cplusplus
}
#endif

#endif // _SNDP_SpxEnh_H_
