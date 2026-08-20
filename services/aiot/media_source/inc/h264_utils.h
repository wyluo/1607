#ifndef __H264_UTILS_H__
#define __H264_UTILS_H__

#ifdef __cplusplus
extern "C" {
#endif

enum {
    UNKNOWN_FRAME   = -1,
    P_FRAME         = 0x41,
    I_FRAME         = 0x65,
    SPS_FRAME       = 0x67,
    PPS_FRAME       = 0x68,
};

/*
 Find pps frame position.
 Return: -1:not found, other found.
*/

int find_pps_frame(unsigned char *data, int size);

/*
 Find sps frame position.
 Return: -1:not found, other found.
*/
int find_sps_frame(unsigned char *data, int size);

/*
 Find I frame position.
 Return: -1:not found, other found.
*/
int find_I_frame(unsigned char *data, int size);

/*
 Check frame type.
 Return: -1: unknown.
*/
int getFrameType(unsigned char *frame, int size);

/*
 Todo.
*/
int h264GetFrameRate(unsigned char* sps, unsigned size);

#ifdef __cplusplus
}
#endif

#endif /* __H264_UTILS_H__ */
