#ifndef FILTER_H
#define FILTER_H

#include <stdint.h>

typedef struct
{
    uint32_t a_len;
    double *a;
    uint32_t b_len;
    double *b;
    uint32_t z_len;
    double *z;
} FilterState;

void filter_init(FilterState *st, double *a, uint32_t a_len, double *b, uint32_t b_len, double *z, uint32_t z_len);

void filter_process(FilterState *st, double *src, double *dst, uint32_t len);

#endif
