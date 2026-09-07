/*
 * test_codec.c
 *
 *  Created on: 2021��2��1��
 *      Author: DELL
 */

/*    i2s test    */
#include "hal_trace.h"
#include <stdbool.h>
#include <string.h>


const int16_t test_sin [] = {
//#include "1k_2ch_48k_16bit.txt"
//#include "1k_2ch_48k_24bit.txt"
#include "1k_8ch_48k_16bit.txt"
};

typedef struct {
    uint16_t *buf;
    uint32_t len;
    uint32_t cuur_buf_pos;
}codec_test_pcmpatten_t;

codec_test_pcmpatten_t pcmpatten = {(uint16_t *)test_sin, sizeof(test_sin), 0};

static int generate_pcmpatten(codec_test_pcmpatten_t *pcmpatten, uint8_t *buf, uint32_t len)
{
    uint32_t remain_size = len;
    uint32_t curr_size = 0;

    if (remain_size > pcmpatten->len)
    {
        do{
            if (pcmpatten->cuur_buf_pos)
            {
                curr_size = pcmpatten->len-pcmpatten->cuur_buf_pos;
                memcpy(buf,&(pcmpatten->buf[pcmpatten->cuur_buf_pos/2]), curr_size);
                remain_size -= curr_size;
                pcmpatten->cuur_buf_pos = 0;
            }
            else if (remain_size>pcmpatten->len)
            {
                memcpy(buf+curr_size, pcmpatten->buf, pcmpatten->len);
                curr_size += pcmpatten->len;
                remain_size -= pcmpatten->len;
            }
            else
            {
                memcpy(buf+curr_size,pcmpatten->buf, remain_size);
                pcmpatten->cuur_buf_pos = remain_size;
                remain_size = 0;
            }
        }while(remain_size);
    }
    else
    {
        if ((pcmpatten->len - pcmpatten->cuur_buf_pos) >= len)
        {
            memcpy(buf, &(pcmpatten->buf[pcmpatten->cuur_buf_pos/2]),len);
            pcmpatten->cuur_buf_pos += len;
        }
        else
        {
            curr_size = pcmpatten->len-pcmpatten->cuur_buf_pos;
            memcpy(buf, &(pcmpatten->buf[pcmpatten->cuur_buf_pos/2]),curr_size);
            pcmpatten->cuur_buf_pos = len - curr_size;
            memcpy(buf+curr_size, pcmpatten->buf, pcmpatten->cuur_buf_pos);
        }
    }

    return 0;
}

int codec_test_output_pcmpatten(uint8_t *buf, uint32_t len)
{
    generate_pcmpatten(&pcmpatten, buf, len);
    return 0;
}
