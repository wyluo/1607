#include "wavereader.h"
#include <string.h>

void wavereader_create(struct WaveReader *st, float *waveform, uint32_t size)
{
    memset(st, 0, sizeof(struct WaveReader));

    st->buf = waveform;
    st->head = 0;
    st->size = size;
}

void wavereader_reset(struct WaveReader *st)
{
    st->head = 0;
}

int32_t wavereader_read(struct WaveReader *st, float *data, uint32_t len)
{
    float *buf = (float *)st->buf;

    if (st->size - st->head < len) {
        uint32_t len1 = st->size - st->head;
        //AE_MEMCPY(data, st->buf + st->head, len1);
        for (uint32_t i = 0; i < len1; i++)
            data[i] = buf[st->head + i];
        //AE_MEMCPY(data + len1, st->buf, len - len1);
        for (uint32_t i = 0; i < len - len1; i++)
            data[len1 + i] = buf[i];
        st->head = st->head + len - st->size;
    }
    else {
        //AE_MEMCPY(data, st->buf + st->head, len);
        for (uint32_t i = 0; i < len; i++)
            data[i] = buf[st->head + i];
        st->head = st->head + len;
    }

    return 0;
}

int32_t wavereader_read2(struct WaveReader *st, float *data, uint32_t len, int stride)
{
    float *buf = (float *)st->buf;

    if (st->size - st->head < len) {
        uint32_t len1 = st->size - st->head;
        //AE_MEMCPY(data, st->buf + st->head, len1);
        for (uint32_t i = 0, j = 0; i < len1; i++, j += stride)
            data[j] = buf[st->head + i];
        //AE_MEMCPY(data + len1, st->buf, len - len1);
        for (uint32_t i = 0, j = len1 * stride; i < len - len1; i++, j += stride)
            data[j] = buf[i];
        st->head = st->head + len - st->size;
    } else {
        //AE_MEMCPY(data, st->buf + st->head, len);
        for (uint32_t i = 0, j = 0; i < len; i++, j += stride)
            data[j] = buf[st->head + i];
        st->head = st->head + len;
    }

    return 0;
}