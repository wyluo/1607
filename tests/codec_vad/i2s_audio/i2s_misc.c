#include "i2s_audio.h"
#include "i2s_misc.h"

void audio_tdm_raw_data_dump(const char *s, uint32_t samp_size,
    uint32_t chan_num, uint8_t *buf, uint32_t len,
    uint32_t fpos, uint32_t fnum, bool all_chan, uint32_t mask)
{
    uint32_t i;
    uint32_t samp_num = len/samp_size/chan_num;
    uint32_t frmcnt = 0;

#ifdef AS_TDM_DUMP_CNT
    static uint32_t dumpcnt = 0;
    if (AS_TDM_DUMP_CNT > 0) {
        dumpcnt++;
        if (dumpcnt < AS_TDM_DUMP_CNT) {
            return;
        } else {
            dumpcnt = 0;
        }
    }
#endif

    if (all_chan) {
        if (samp_size == 2) {
            short *ps = (short *)(buf+fpos*(samp_size*chan_num));
            AUDLOG("%s: ps=0x%x, len=%d, fpos=%d, fnum=%d, samp_size=%d, chan_num=%d", s, (uint32_t)ps, len, fpos, fnum, samp_size, chan_num);
            for (i = 0; i < samp_num; i += chan_num) {
                AUDLOG("RAW16[%d][%x]: %d,%d,%d,%d,%d,%d,%d,%d",frmcnt,
                    (uint32_t)ps,
                    ps[0],ps[1],ps[2],ps[3],ps[4],ps[5],ps[6],ps[7]);
                frmcnt++;
                if (frmcnt >= fnum) {
                    break;
                }
                ps += chan_num;
            }
        } else if (samp_size == 4) {
            int *ps = (int *)(buf + fpos*(samp_size*chan_num));
            AUDLOG("%s: ps=0x%x, len=%d, fpos=%d, fnum=%d, samp_size=%d, chan_num=%d", s, (uint32_t)ps, len, fpos, fnum, samp_size, chan_num);
            for (i = 0; i < samp_num; i += chan_num) {
                AUDLOG("RAW32[%d][%x]:%d,%d,%d,%d,%d,%d,%d,%d",frmcnt,
                    (uint32_t)ps,
                    ps[0],ps[1],ps[2],ps[3],ps[4],ps[5],ps[6],ps[7]);
                frmcnt++;
                if (frmcnt >= fnum) {
                    break;
                }
                ps += chan_num;
            }
        }
    } else {
        AUDLOG("%s:buf=%x,len=%d,fpos=%d,fnum=%d,ssize=%d,chnum=%d",
            s, (uint32_t)buf, len, fpos, fnum, samp_size, chan_num);

        if (samp_size == 2) {
            short *ps = (short *)buf;
            if ((mask&0xFF)==1) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("SLOT:[%d][%4d]=%8d",
                    fpos, frmcnt, ps[fpos]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            } else if ((mask&0xFF)==3) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("SLOT:[%d][%4d]=%8d, %8d",
                    fpos, frmcnt, ps[fpos], ps[fpos+1]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            } else if ((mask&0xFF)==7) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("SLOT:[%d][%4d]=%8d, %8d, %8d",
                    fpos, frmcnt, ps[fpos], ps[fpos+1], ps[fpos+2]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            } else if ((mask&0xFF)==0xF) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("SLOT:[%d][%4d]=%8d, %8d, %8d, %8d",
                    fpos, frmcnt, ps[fpos], ps[fpos+1], ps[fpos+2],
                    ps[fpos+3]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            }
        } else if (samp_size == 4) {
            int *ps = (int *)buf;
            if ((mask&0xFF)==1) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("WSLOT:[%d][%4d]=%8d",
                    fpos, frmcnt, ps[fpos]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            } else if ((mask&0xFF)==3) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("WSLOT:[%d][%4d]=%8d, %8d",
                    fpos, frmcnt, ps[fpos], ps[fpos+1]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            } else if ((mask&0xFF)==7) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("WSLOT:[%d][%4d]=%8d, %8d, %8d",
                    fpos, frmcnt, ps[fpos], ps[fpos+1], ps[fpos+2]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            } else if ((mask&0xFF)==0xF) {
                for (i = 0; i < samp_num; i += chan_num, ps += chan_num) {
                    AUDLOG("WSLOT:[%d][%4d]=%8d, %8d, %8d, %8d",
                    fpos, frmcnt, ps[fpos], ps[fpos+1], ps[fpos+2],
                    ps[fpos+3]);
                    frmcnt++;
                    if (frmcnt >= fnum) {
                        break;
                    }
                }
            }
        }
    }
}

void dump_stream_info(struct i2s_aud_stream_info_t *c, bool up)
{
    AUDLOG("%s:", __func__);
    if (up) {
        AUDLOG("====> i2s_send:");
        AUDLOG("\tsamp_rate=%d", c->i2s_send.samp_rate);
        AUDLOG("\tsamp_bits=%d", c->i2s_send.samp_bits);
        AUDLOG("\tsamp_size=%d", c->i2s_send.samp_size);
        AUDLOG("\tchan_num =%d", c->i2s_send.chan_num);
        AUDLOG("\tchan_map =0x%x", c->i2s_send.chan_map);
        AUDLOG("\tfrm_num  =%d", c->i2s_send.frm_num);
        AUDLOG("\tbuf_size =%d", c->i2s_send.buf_size);
        AUDLOG("\tbuf      =0x%x", (uint32_t)(c->i2s_send.buf));
    } else {
        AUDLOG("====> i2s_recv:");
        AUDLOG("\tsamp_rate=%d", c->i2s_recv.samp_rate);
        AUDLOG("\tsamp_bits=%d", c->i2s_recv.samp_bits);
        AUDLOG("\tsamp_size=%d", c->i2s_recv.samp_size);
        AUDLOG("\tchan_num =%d", c->i2s_recv.chan_num);
        AUDLOG("\tchan_map =0x%x", c->i2s_recv.chan_map);
        AUDLOG("\tfrm_num  =%d", c->i2s_recv.frm_num);
        AUDLOG("\tbuf_size =%d", c->i2s_recv.buf_size);
        AUDLOG("\tbuf      =0x%x", (uint32_t)(c->i2s_recv.buf));
    }

    if (up) {
        AUDLOG("====> codec_cap:");
        AUDLOG("\tsamp_rate=%d", c->codec_cap.samp_rate);
        AUDLOG("\tsamp_bits=%d", c->codec_cap.samp_bits);
        AUDLOG("\tsamp_size=%d", c->codec_cap.samp_size);
        AUDLOG("\tchan_num =%d", c->codec_cap.chan_num);
        AUDLOG("\tchan_map =0x%x", c->codec_cap.chan_map);
        AUDLOG("\tfrm_num  =%d", c->codec_cap.frm_num);
        AUDLOG("\tbuf_size =%d", c->codec_cap.buf_size);
        AUDLOG("\tbuf      =0x%x", (uint32_t)(c->codec_cap.buf));
    } else {
        AUDLOG("====> codec_play:");
        AUDLOG("\tsamp_rate=%d", c->codec_play.samp_rate);
        AUDLOG("\tsamp_bits=%d", c->codec_play.samp_bits);
        AUDLOG("\tsamp_size=%d", c->codec_play.samp_size);
        AUDLOG("\tchan_num =%d", c->codec_play.chan_num);
        AUDLOG("\tchan_map =0x%x", c->codec_play.chan_map);
        AUDLOG("\tfrm_num  =%d", c->codec_play.frm_num);
        AUDLOG("\tbuf_size =%d", c->codec_play.buf_size);
        AUDLOG("\tbuf      =0x%x", (uint32_t)(c->codec_play.buf));
    }
}

void tdm_slot_mcopy_32b_4ch_from_adc_32b_4ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num)
{
    while (src <= (src_end - src_chan_num)) {
        if (dst >= dst_end) {
            break;
        }
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = src[3];
        dst += dst_chan_num;
        src += src_chan_num;
    }
}

void tdm_slot_mcopy_32b_4ch_from_adc_24b_4ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num)
{
#define MIC_RAW_DATA(s) ((int32_t)(s)<<8)
    while (src <= (src_end - src_chan_num)) {
        if (dst >= dst_end) {
            break;
        }
        dst[0] = MIC_RAW_DATA(src[0]);
        dst[1] = MIC_RAW_DATA(src[1]);
        dst[2] = MIC_RAW_DATA(src[2]);
        dst[3] = MIC_RAW_DATA(src[3]);
        dst += dst_chan_num;
        src += src_chan_num;
    }
}

void tdm_slot_mcopy_32b_4ch_from_adc_32b_3ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num)
{
    while (src <= (src_end - src_chan_num)) {
        if (dst >= dst_end) {
            break;
        }
        dst[0] = src[0];
        dst[1] = src[1];
        dst[2] = src[2];
        dst[3] = 0;
        dst += dst_chan_num;
        src += src_chan_num;
    }
}

void tdm_slot_mcopy_32b_4ch_from_adc_24b_3ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num)
{
#define MIC_RAW_DATA(s) ((int32_t)(s)<<8)
    while (src <= (src_end - src_chan_num)) {
        if (dst >= dst_end) {
            break;
        }
        dst[0] = MIC_RAW_DATA(src[0]);
        dst[1] = MIC_RAW_DATA(src[1]);
        dst[2] = MIC_RAW_DATA(src[2]);
        dst[3] = 0;
        dst += dst_chan_num;
        src += src_chan_num;
    }
}


void tdm_slot_mcopy_32b_4ch_from_adc_32b_2ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num)
{
#if 0
    static int32_t tdata[] = {
        10000, 30000, 50000, 31000, 11000,
        -10000, -30000, -50000, -31000, -11000
    };
    static int idx = 0;
#endif
    while (src <= (src_end - src_chan_num)) {
        if (dst >= dst_end) {
            break;
        }
#if 1
        dst[0] = src[0];
        dst[1] = src[1];
#else
        dst[0] = tdata[idx];
        dst[1] = 51000;
        idx++;
        if (idx >= ARRAY_SIZE(tdata)) {
            idx = 0;
        }
#endif
        dst[2] = 0;
        dst[3] = 0;
        dst += dst_chan_num;
        src += src_chan_num;
    }
}

void tdm_slot_mcopy_32b_4ch_from_adc_24b_2ch(
    int32_t *dst, int32_t *dst_end, uint32_t dst_chan_num,
    int32_t *src, int32_t *src_end, uint32_t src_chan_num)
{
#define MIC_RAW_DATA(s) ((int32_t)(s)<<8)
    while (src <= (src_end - src_chan_num)) {
        if (dst >= dst_end) {
            break;
        }
        dst[0] = MIC_RAW_DATA(src[0]);
        dst[1] = MIC_RAW_DATA(src[1]);
        dst[2] = 0;
        dst[3] = 0;
        dst += dst_chan_num;
        src += src_chan_num;
    }
}

//I2S{32bits, 4ch} --> DAC{32bits, 2ch}
void audio_memcpy_to_i32_stereo_from_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count)
{
    int *s = (int *)(src + (count-1)*4*4);
    int *d = (int *)(dst + (count-1)*4*2);
    for (; count > 0; count--) {
        *(d+0) = *(s+0);
        *(d+1) = *(s+1);
        d -=2;
        s -=4;
    }
}

//I2S{32bits[31:8], 4ch} --> DAC{24bits, 2ch}
void audio_memcpy_to_l24_i32_stereo_from_h24_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count)
{
    int *s = (int *)(src + (count-1)*4*4);
    int *d = (int *)(dst + (count-1)*4*2);
    for (; count > 0; count--) {
        *(d+0) = *(s+0)>>8;
        *(d+1) = *(s+1)>>8;
        d -=2;
        s -=4;
    }
}

//I2S={32bits[31:8] 4ch} --> DAC={24bits 1ch}
void audio_memcpy_to_l24_i32_mono_from_h24_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count)
{
    int *s = (int *)(src + (count-1)*4*4);
    int *d = (int *)(dst + (count-1)*4);
    for (; count > 0; count--) {
        *d = *s>>8;
        d -= 1;
        s -= 4;
    }
}

//I2S={32bits 4ch} --> DAC={32bits 1ch}
void audio_memcpy_to_i32_mono_from_i32_stereo_4ch(uint8_t *src, uint8_t *dst, int count)
{
    int *s = (int *)(src + (count-1)*4*4);
    int *d = (int *)(dst + (count-1)*4);
    for (; count > 0; count--) {
        *d = *s;
        d -= 1;
        s -= 4;
    }
}

