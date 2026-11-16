#ifndef __AE_RAND_H__
#define __AE_RAND_H__

typedef struct
{
    unsigned int seed;
} AeRandState;

#define AE_RAND_MAX (32767)

void ae_srand(AeRandState *st, unsigned int init);

int ae_rand(AeRandState *st);

#endif