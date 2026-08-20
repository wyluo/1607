      
#ifndef MIHC_DECODER_GET_MTU_INFO_H
#define MIHC_DECODER_GET_MTU_INFO_H

#include <stdint.h>
#include <stdbool.h>

typedef struct {
    int32_t  frame_num;   // 包中待解码的子帧数量，目前最大为4
    int32_t  seque_num;   // 包序号
    int32_t  *sub_len;    // 包中每个子帧的长度
    bool ok;              // if ok != 1, means get_len_total != mtu_len
} MIHC_MTU_INFO;

/* 解包函数 */
/* mtu_packet:    待解包数                              */
/* mtu_len:       待解包长度                            */
/* mihc_mtu_info: 解出的信息                            */
/* dec_ver:       大版本，1或2。1表示老版本，2表示mihc2.0  */
void mihc_dec_get_mtu_info(uint8_t mtu_packet[], int32_t mtu_len, MIHC_MTU_INFO *mihc_mtu_info, int dec_ver); 

#endif
