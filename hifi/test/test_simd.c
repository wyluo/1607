/*
 * test_simd.c
 *
 *  Created on: 2021
 *      Author: DELL
 */
#include <hifi2/basic_op_xtensa.h>
#include "hal_trace.h"

///Compiler:  -g  -O3  -Os  -save-temps  -LNO:simd

static const short synth_8band_tbl_16[16*4] __attribute__((aligned(8))) = {
    0x16A0, 0xE95F, 0xE95F, 0x16A0,    // 0x16A0, 0xE95F, 0xE95F, 0x16A0,
    0x11C7, 0xE09D, 0x063E, 0x1A9B,    // 0xE564, 0xF9C1, 0x1F62, 0xEE38,
    0x0C3E, 0xE26F, 0x1D90, 0xF3C1,    // 0xF3C1, 0x1D90, 0xE26F, 0x0C3E,
    0x063E, 0xEE38, 0x1A9B, 0xE09D,    // 0x1F62, 0xE564, 0x11C7, 0xF9C1,
    0x0000, 0x0000, 0x0000, 0x0000,    // 0x0000, 0x0000, 0x0000, 0x0000,
    0xF9C1, 0x11C7, 0xE564, 0x1F62,    // 0xE09D, 0x1A9B, 0xEE38, 0x063E,
    0xF3C1, 0x1D90, 0xE26F, 0x0C3E,    // 0x0C3E, 0xE26F, 0x1D90, 0xF3C1,
    0xEE38, 0x1F62, 0xF9C1, 0xE564,    // 0x1A9B, 0x063E, 0xE09D, 0x11C7,
    0xE95F, 0x16A0, 0x16A0, 0xE95F,    // 0xE95F, 0x16A0, 0x16A0, 0xE95F,
    0xE564, 0x063E, 0x1F62, 0x11C7,    // 0xEE38, 0xE09D, 0xF9C1, 0x1A9B,
    0xE26F, 0xF3C1, 0x0C3E, 0x1D90,    // 0x1D90, 0x0C3E, 0xF3C1, 0xE26F,
    0xE09D, 0xE564, 0xEE38, 0xF9C1,    // 0x063E, 0x11C7, 0x1A9B, 0x1F62,
    0xE000, 0xE000, 0xE000, 0xE000,    // 0xE000, 0xE000, 0xE000, 0xE000,
    0xE09D, 0xE564, 0xEE38, 0xF9C1,    // 0x063E, 0x11C7, 0x1A9B, 0x1F62,
    0xE26F, 0xF3C1, 0x0C3E, 0x1D90,    // 0x1D90, 0x0C3E, 0xF3C1, 0xE26F,
    0xE564, 0x063E, 0x1F62, 0x11C7,    // 0xEE38, 0xE09D, 0xF9C1, 0x1A9B
};

static int64_t sbc_8band_synth_filter_sub0_0(int*__restrict aas,int*__restrict bbs) {
#pragma aligned (aas,8)
#pragma aligned (bbs,8)
//#pragma aligned (V0,8)
    int i;
    ae_int32x2* aa = (ae_int32x2*)aas;
    ae_int32x2 a0 = *aa++;
    ae_int32x2 a1 = *aa++;
    ae_int32x2* bb = (ae_int32x2*)bbs;
    ae_int32x2 b0 = *bb++;
    ae_int32x2 b1 = *bb++;
    //
    ae_int16x4* __restrict tbls = (ae_int16x4*)synth_8band_tbl_16;
    //ae_int32x2* __restrict VV = (ae_int32x2*)V0;
    ae_int16x4 c0 = *tbls++;
    ae_int16x4 c1 = *tbls++;
    //
    ae_int64 as = 0;
    ae_int64 bs = 0;
    for(i=0;i<16;i+=2){
        AE_MULAAAAQ32X16(as, a0, b0, c0);
        AE_MULAAAAQ32X16(bs, a1, b1, c1);
        //c0 = *tbls++;
        //c1 = *tbls++;
        a0 = *aa++;
        a1 = *aa++;
        b0 = *bb++;
        b1 = *bb++;
    }
    return (int64_t)(as+bs);
}

///Compiler:  -g  -O3  -Os  -save-temps  -LNO:simd
int test_simd(void*buff){
    int input0[16] __attribute__((aligned(8)));
    int input1[16] __attribute__((aligned(8)));
    int64_t sum = 0;
    while(1){
        int i=0;
        ae_int32x2* i0 = (ae_int32x2*)input0;
        ae_int32x2* i1 = (ae_int32x2*)input1;
        for(i=0;i<8;i++){
            i0[i]=AE_TRUNCA32X2F64S(sum, 0x56780000|i, 1);
            i1[i]=AE_TRUNCA32X2F64S(0x12340000|i, sum, 1);
        }
        sum+=sbc_8band_synth_filter_sub0_0(input0,input1);
        if(sum==0){
            break;
        }
        TRACE(0, "[%d]test_simd()%lld,%p,%p,%p\n",__LINE__,sum,&test_simd,input0,input1);
    }
    return (int)sum;
}

