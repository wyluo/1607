#ifndef NOSTD
#if defined (TX_IQ_CAL)
#include <math.h>
#include <stdio.h>

#include "hal_dma.h"
#include "hal_timer.h"
#include "hal_trace.h"

#include "string.h"
#include "besbt_string.h"
#include "bt_drv.h"
#ifdef RTOS
#include "cmsis_os.h"
#endif
#include "hal_btdump.h"
#include "iqcorrect.h"
#include "bt_drv_internal.h"
#include "bt_drv_1605_internal.h"
#include "bt_1605_reg_map.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)

#define MEM_1_BYBT_FOR_RXMEMDUMP   (EM_BASE_ADDR + 0x8000)
#define WBTXSRCLEN 1280  // 1024 -> 1280
#define N_TXIQ 4

#define BESMDM_INT_TX_IQCOMP_2402   (BESMDM_INT_TX_IQCOMP_BASE + 0x8)

#define DC_CALI_DEBUG 0
#define IQ_CALI_DEBUG 0
// #define RX_MEM_DUMP

// #define RX_DC_CAL

static const uint32_t tx2rand[WBTXSRCLEN] ={
    #include "lfm20m8x.txt"
};

static const uint32_t tx2rand_4ds_phase0[256] =
{
    #include "lfm20m2x.txt"
};

const static uint32_t txtone128[128] = {
    0x00000500, 0x003f04fe, 0x007d04fa, 0x00bc04f2, 0x00fa04e7, 0x013704da, 0x017404c9, 0x01af04b5, 0x01ea049f, 0x02230485,
    0x025b0469, 0x0292044a, 0x02c70428, 0x02fa0404, 0x032c03dd, 0x035c03b4, 0x03890389, 0x03b4035c, 0x03dd032c, 0x040402fa,
    0x042802c7, 0x044a0292, 0x0469025b, 0x04850223, 0x049f01ea, 0x04b501af, 0x04c90174, 0x04da0137, 0x04e700fa, 0x04f200bc,
    0x04fa007d, 0x04fe003f, 0x05000000, 0x04fe1fc1, 0x04fa1f83, 0x04f21f44, 0x04e71f06, 0x04da1ec9, 0x04c91e8c, 0x04b51e51,
    0x049f1e16, 0x04851ddd, 0x04691da5, 0x044a1d6e, 0x04281d39, 0x04041d06, 0x03dd1cd4, 0x03b41ca4, 0x03891c77, 0x035c1c4c,
    0x032c1c23, 0x02fa1bfc, 0x02c71bd8, 0x02921bb6, 0x025b1b97, 0x02231b7b, 0x01ea1b61, 0x01af1b4b, 0x01741b37, 0x01371b26,
    0x00fa1b19, 0x00bc1b0e, 0x007d1b06, 0x003f1b02, 0x00001b00, 0x1fc11b02, 0x1f831b06, 0x1f441b0e, 0x1f061b19, 0x1ec91b26,
    0x1e8c1b37, 0x1e511b4b, 0x1e161b61, 0x1ddd1b7b, 0x1da51b97, 0x1d6e1bb6, 0x1d391bd8, 0x1d061bfc, 0x1cd41c23, 0x1ca41c4c,
    0x1c771c77, 0x1c4c1ca4, 0x1c231cd4, 0x1bfc1d06, 0x1bd81d39, 0x1bb61d6e, 0x1b971da5, 0x1b7b1ddd, 0x1b611e16, 0x1b4b1e51,
    0x1b371e8c, 0x1b261ec9, 0x1b191f06, 0x1b0e1f44, 0x1b061f83, 0x1b021fc1, 0x1b000000, 0x1b02003f, 0x1b06007d, 0x1b0e00bc,
    0x1b1900fa, 0x1b260137, 0x1b370174, 0x1b4b01af, 0x1b6101ea, 0x1b7b0223, 0x1b97025b, 0x1bb60292, 0x1bd802c7, 0x1bfc02fa,
    0x1c23032c, 0x1c4c035c, 0x1c770389, 0x1ca403b4, 0x1cd403dd, 0x1d060404, 0x1d390428, 0x1d6e044a, 0x1da50469, 0x1ddd0485,
    0x1e16049f, 0x1e5104b5, 0x1e8c04c9, 0x1ec904da, 0x1f0604e7, 0x1f4404f2, 0x1f8304fa, 0x1fc104fe
};

static void mat_mul(float *mat1_in, float *mat2_in, float *mat_out, int m, int n ,int k)
{
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < k; j++) {
            mat_out[i * k + j] = 0;
        }
    }
    for (int i = 0; i < m; i++) {
        for (int j = 0; j < k; j++) {
            for (int t = 0; t < n; t++) {
                mat_out[i * k + j] += mat1_in[i * n +t ] * mat2_in[t * k + j];//m*k = m*n * n*k
            }
        }
    }
}

static void inv2(float *A, float *B) // Inverse of second order matrix
{
    float dDiv;
    dDiv = A[0] * A[3] - A[1] * A[2];
    if (!dDiv)
        return;
    B[0] =  A[3] / dDiv;
    B[3] =  A[0] / dDiv;
    B[1] = -A[1] / dDiv;
    B[2] = -A[2] / dDiv;
    return;
}

static int invN(float A[][N_TXIQ], float B[][N_TXIQ], int n) //Inverse of Nth order matrix
{
    int i, j, k;
    double max, temp;
    double t[N_TXIQ][N_TXIQ];                //temp matrix
    //put A[n][n] to t[n][n]
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            t[i][j] = A[i][j];
        }
    }
    //init B to identity matrix
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            B[i][j] = (i == j) ? (double)1 : 0;
        }
    }
    for (i = 0; i < n; i++) {//find the principal element
        max = t[i][i];
        k = i;
        for (j = i + 1; j < n; j++) {
            if (fabs(t[j][i]) > fabs(max)) {
                max = t[j][i];
                k = j;
            }
        }

        //if the row of the primary element is not the i-th row, exchange the rows
        if (k != i) {
            for (j = 0; j < n; j++) {
                temp = t[i][j];
                t[i][j] = t[k][j];
                t[k][j] = temp;
                //B Adjoint exchange
                temp = B[i][j];
                B[i][j] = B[k][j];
                B[k][j] = (float)temp;
            }
        }
        if (t[i][i] == 0) {
            //printf("There is no inverse A!");
            return 0;
        }
        temp = t[i][i];
        for (j = 0; j < n; j++) {
            t[i][j] = t[i][j] / temp;
            B[i][j] = B[i][j] / ((float)temp);
        }
        for (j = 0; j < n; j++) {//row 0->n
            if (j != i) {
                temp = t[j][i];
                for (k = 0; k < n; k++) {
                    t[j][k] = t[j][k] - t[i][k] * temp;
                    B[j][k] = B[j][k] - B[i][k] * ((float)temp);
                }
            }
        }
    }
    return 1;
}

#ifdef RX_MEM_DUMP

static uint32_t dump_mem_dig_reg_back[][2] =
{
    {CFG_BT_TEST_TXRX_REG1, 0},
    {CFG_BT_TEST_TXRX_REG0, 0},
    {CFG_BT_TEST_TX_START_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {CFG_BT_TEST_RX_START_ADDR, 0},
    {CFG_BT_TEST_RX_END_ADDR, 0},
    {BESMDM_RX_IQ_SWAP_ADDR, 0},
    {BT_BES_TESTMODE_ADDR, 0},
    {CFG_BT_TEST_TXRX_REG3, 0},
};

static void dump_mem_pre(void)
{
    uint16_t tbl_size;
    uint16_t i;

    tbl_size = sizeof(dump_mem_dig_reg_back) / sizeof(dump_mem_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++) {
        dump_mem_dig_reg_back[i][1] = BTDIGITAL_REG(dump_mem_dig_reg_back[i][0]);
    }
}

static void dump_mem_post(void)
{
    uint16_t tbl_size;
    uint16_t i;

    tbl_size = sizeof(dump_mem_dig_reg_back) / sizeof(dump_mem_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++){
        BTDIGITAL_REG_WR(dump_mem_dig_reg_back[i][0], dump_mem_dig_reg_back[i][1]);
    }
}

static void dump_to_mem(uint32_t len)
{
    uint16_t val_u16;
    uint32_t val_u32;
    uint32_t* rxdes = (uint32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    uint16_t rx_timeout = 0;

    memset(rxdes, 0, 4 * len);

    dump_mem_pre();

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 20);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    // cfg_mem1_sel_mode is rx mode; mem1 bit[23:21]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);//
    val_u32 &= ~(0x7 << 21);
    val_u32 |=  (0x2 << 21);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);
    //cfg_rx_data_sel, dump rx_rc data
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 4);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    //cfg_rx_mode = 0, no need rx sync
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 1);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    //down sample factor, 000 no down sample
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 7);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    //cfg_rx_dump_end_enable, dump to end addr then rx end
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 22);
    val_u32 |=  (0x1 << 22);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //mem1 start addr: cfg_rx_start_addr, dump data start addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_START_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  (0x2000 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_START_ADDR, val_u32);

    //mem1 end addr: cfg_rx_end_addr, dump data end addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_END_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  ((0x2000 + len - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_END_ADDR, val_u32);

    //trigger
    //rf_interface bit[12:0] = 0, set IF = 0
    btdrv_read_rf_reg(0x4a, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x4a, val_u16);

    //set rc IF = 0
    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0xffff << 16);
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);

    //txon = 1, rxon = 1
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000);//digital txrxon

    //btdrv_delay(1);
    btdrv_delay_us(100);
    //cfg_dump_mem_enable
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 16);
    val_u32 |=  (0x1 << 16);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 |=  (0x1 << 0);
    val_u32 |=  (0x1 << 23);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //wait rx finish
    val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
    while(((val_u32 >> 3) & 0x1) != 0x1) {  //check rx done
        val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
        rx_timeout++;
        if (rx_timeout > 10000) {
            BT_DRV_TRACE(1, "%s L%d error: rx timeout.", __FUNCTION__, __LINE__);
            break;
        }
    }

    dump_mem_post();
    const uint32_t* rxdes0 = (const uint32_t*)rxdes;
    btdrv_delay(1);
    for (int m = 0; m < (len / 256); m++) {
        for (int i = 0; i < 16; i++) {
            DUMP32("%08x ", rxdes0, 16);
            rxdes0 += 16;
            btdrv_delay(10);
        }
        btdrv_delay(1);
    }
}
#endif

static uint32_t dpdloop_mem_dig_reg_back[][2] =
{
    {CFG_BT_TEST_TXRX_REG1, 0},
    {CFG_BT_TEST_TXRX_REG0, 0},
    {CFG_BT_TEST_TX_START_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {CFG_BT_TEST_RX_START_ADDR, 0},
    {CFG_BT_TEST_RX_END_ADDR, 0},
    {BESMDM_RX_IQ_SWAP_ADDR, 0},
    {BT_BES_TESTMODE_ADDR, 0},
};

static void dpdloop_mem_pre(void)
{
    uint16_t tbl_size;
    uint16_t i;

    tbl_size = sizeof(dpdloop_mem_dig_reg_back) / sizeof(dpdloop_mem_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++) {
        dpdloop_mem_dig_reg_back[i][1] = BTDIGITAL_REG(dpdloop_mem_dig_reg_back[i][0]);
    }
}

static void dpdloop_mem_post(void)
{
    uint16_t tbl_size;
    uint16_t i;

    tbl_size = sizeof(dpdloop_mem_dig_reg_back) / sizeof(dpdloop_mem_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++){
        BTDIGITAL_REG_WR(dpdloop_mem_dig_reg_back[i][0], dpdloop_mem_dig_reg_back[i][1]);
    }
}

static uint32_t* bt_mem0tx_dpdloop_mem1rxdump(const uint32_t *p_txmemsrc, uint32_t n_txmemlen, uint32_t n_rxdumplen,
                                             uint8_t b_ifprintdump,uint32_t n_printlen, uint8_t b_ifcalc_dc)
{
    uint16_t val_u16;
    uint32_t val_u32;
    uint32_t* txdes = (uint32_t*)EM_BASE_ADDR;
    uint32_t* rxdes = (uint32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    uint16_t rx_timeout = 0;

    uint32_t len = n_txmemlen;
    uint32_t rxlen = n_rxdumplen;

    dpdloop_mem_pre();

    memcpy(txdes, p_txmemsrc, 4 * len);
    memset(rxdes, 0, 4 * rxlen);

    //cfg_tx_mem_sel£ºmem0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_mem_sel£ºmem1
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 20);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_tx_sel
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 11);
    val_u32 |=  (0x1 << 11);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //dump data delete
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

    // cfg_mem0_sel_mode is tx mode; mem0 bit[20:18]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 18);
    val_u32 |=  (0x1 << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    // cfg_mem1_sel_mode is rx mode; mem1 bit[23:21]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 21);
    val_u32 |=  (0x2 << 21);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    //tx_loop_num = 0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0xffff << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    //mem0 start address
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TX_START_ADDR);
    val_u32 &= ~(0x3fff << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TX_START_ADDR, val_u32);

    //mem0 end address: 0-511
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TX_END_ADDR);
    val_u32 &= ~(0x3fff << 0);
    val_u32 |=  ((len - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TX_END_ADDR, val_u32);

    //cfg_rx_data_sel, dump rx_rc data
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 4);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_mode = 0, no need rx sync
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 1);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //down sample factor, 000 no down sample
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x7 << 7);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_dump_end_enable, dump to end addr then rx end
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 22);
    val_u32 |=  (0x1 << 22);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //mem1 start addr: cfg_rx_start_addr, dump data start addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_START_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  (0x2000 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_START_ADDR, val_u32);

    //mem1 end addr: cfg_rx_end_addr, dump data end addr [16:0]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_RX_END_ADDR);
    val_u32 &= ~(0x1ffff << 0);
    val_u32 |=  ((0x2000 + rxlen - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_END_ADDR, val_u32);

    //trigger
    //rf_interface bit[12:0] = 0, set IF = 0
    btdrv_read_rf_reg(0x4a, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x4a, val_u16);

    //set rc IF = 0
    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0xffff << 16);
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);

    //txon = 1, rxon = 1
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000);

    btdrv_delay_us(100);

    //cfg_dump_mem_enable
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 16);
    val_u32 |=  (0x1 << 16);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    if (b_ifcalc_dc) {
        val_u32 &= ~(0x1 << 22); // dump_end_req_en
    }
    val_u32 |= (0x1 << 0);
    val_u32 |= (0x1 << 23);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    btdrv_delay_us(100);
    if (b_ifcalc_dc) {
        val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG3);
        val_u32 |= (0x1 << 0);  // dc calc start
        BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, val_u32);
        btdrv_delay(5);
        val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG3);
        val_u32 |= (0x1 << 3); // compensation dc enable
        BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, val_u32);
    }

    //wait rx finish
    val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
    while(((val_u32 >> 3) & 0x1) != 0x1) {
        val_u32 = BTDIGITAL_REG(BT_TEST_TXRX_STATUS0);
        rx_timeout++;
        if (rx_timeout > 10000) {
            BT_DRV_TRACE(1, "%s L%d error: rx timeout.", __FUNCTION__, __LINE__);
            break;
        }
    }
    // [debug] tx tone and test buf i2v
    //  tx/rx stop
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 0); // bit0 0x0 rx disable
    val_u32 &= ~(0x1 << 23);  //bit23 0x0 tx disable
    if(b_ifcalc_dc) {
        val_u32 |= (0x1 << 22); // dump_end_req_en, recover
    }
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    dpdloop_mem_post();
    if (1 == b_ifprintdump) {
        const uint32_t* rxdes0 = (const uint32_t*)rxdes;
        btdrv_delay(1);
        for (int m = 0; m < (n_printlen / 256); m++) {
            for (int i = 0; i < 16; i++) {
                DUMP32("%08x ", rxdes0, 16);
                rxdes0 += 16;
            }
            btdrv_delay(1);
        }
    }

    return rxdes;
}

static void bt_rf_calc_dc(const uint32_t *p_txmemsrc, uint32_t n_txmemlen,
                        float* rx_dc_re, float* rx_dc_im, float* rx_re_sigma, float* rx_im_sigma, int dump_flag)
{
    int sum_re, sum_im;
    uint32_t sum_re_sqr, sum_im_sqr;
    uint16_t val_u16;
    uint32_t val_u32;
    uint32_t rx_timeout = 0;
    int targetlen;
    int curlen;
    int sum_sqr_quant;

    uint32_t Store_u32_Regs[5];
    Store_u32_Regs[0] = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    Store_u32_Regs[1] = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    Store_u32_Regs[2] = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG6);
    Store_u32_Regs[3] = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    Store_u32_Regs[4] = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);

    uint32_t* txdes = (uint32_t*)EM_BASE_ADDR;
    uint32_t len = n_txmemlen;
    memcpy(txdes, p_txmemsrc, 4 * len);

    //cfg_tx_mem_sel£ºmem0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_tx_sel
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 11);
    val_u32 |=  (0x1 << 11);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_tx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 23);
    val_u32 |=  (0x1 << 23);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //tx_loop_num = 0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0xffff << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    //mem0 start address
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TX_START_ADDR);
    val_u32 &= ~(0x3fff << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TX_START_ADDR, val_u32);

    //mem0 end address: 0-511
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TX_END_ADDR);
    val_u32 &= ~(0x3fff << 0);
    val_u32 |=  ((len - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TX_END_ADDR, val_u32);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 1); // rx direct dump mode
    val_u32 |=  (0x1 << 3); // rx softreset 1
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    val_u32 |=  (0x400 << 18); // delete first 1024 samples before dump
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

#ifdef RX_MEM_DUMP
    dump_to_mem(1024);
#endif

    //rf_interface bit[12:0] = 0, set IF = 0
    btdrv_read_rf_reg(0x4a, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x4a, val_u16);

    //set rc IF = 0
    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0xffff << 16);
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0xA0000); // dr tx on

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG6);
    val_u32 |= (0x1 << 0);  // dc cal accelerator enable
    val_u32 &= ~(0x1fff << 1);
    val_u32 |= (0xfff << 1); // acc length fff-> 4096
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG6, val_u32);//DC cali length
    targetlen = ((val_u32 >> 1) & 0x1fff);

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    val_u32 |= (0x1 << 31);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);

    //cfg_rx_en
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 0);
    val_u32 |=  (0x1 << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    while(1) {
        curlen = BTDIGITAL_REG(STAT_ACC_CNT_TX_DC_ACC); // current length
        curlen = curlen & 0x1fff;
        if(curlen == targetlen) {
            break;
        }
        rx_timeout++;
        if (rx_timeout > 10000) {
            BT_DRV_TRACE(1, "%s L%d error: rx timeout.", __FUNCTION__, __LINE__);
            break;
        }
    }

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    val_u32 &= ~(0x1 << 17);
    val_u32 &= ~(0x1 << 19); // dr tx off
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);

    sum_re = BTDIGITAL_REG(STAT_ACC_I_TX_DC_ACCL);
    sum_im = BTDIGITAL_REG(STAT_ACC_Q_TX_DC_ACCL);
    sum_re_sqr = BTDIGITAL_REG(STAT_ACC_I_SQUARE_TX_DC_ACCL);
    sum_im_sqr = BTDIGITAL_REG(STAT_ACC_Q_SQUARE_TX_DC_ACCL);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG6);
    val_u32 &= ~(0x1 << 0); // dc_accl_disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG6, val_u32);

    *rx_dc_re = sum_re * 1.0 / curlen / 4096.0;  // ADC data Q1.12
    *rx_dc_im = sum_im * 1.0 / curlen / 4096.0;
    sum_sqr_quant = (val_u32 >> 14) & 0x3;
    float sf_sqr;
    switch (sum_sqr_quant) {
        case 0:
            sf_sqr = 1.0 / (1 << 24);   // sqr Q8.24
            break;
        case 1:
            sf_sqr = 1.0 / (1 << 22);   // sqr Q10.22
            break;
        case 2:
            sf_sqr = 1.0 / (1 << 20);   // sqr Q12.20
            break;
        default:
            sf_sqr = 1.0 /(1 << 18);    // sqr Q14.18
            break;
    }

    float f_sum_re_sqr = sum_re_sqr * 1.0 / curlen * sf_sqr;
    float f_sum_im_sqr = sum_im_sqr * 1.0 / curlen * sf_sqr;

    *rx_re_sigma = f_sum_re_sqr - (*rx_dc_re) * (*rx_dc_re);
    *rx_im_sigma = f_sum_im_sqr - (*rx_dc_im) * (*rx_dc_im);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x01 << 0); // rx disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    // restore regs
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, Store_u32_Regs[0]);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, Store_u32_Regs[1]);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG6, Store_u32_Regs[2]);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, Store_u32_Regs[3]);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, Store_u32_Regs[4]);

    return;
}

static float xcorr_acc(int16_t quad_phase) {
    uint32_t val_u32;
    uint32_t* txdes = (uint32_t*)EM_BASE_ADDR;
    int32_t golden_data_addr = EM_BASE_ADDR;
    int32_t dump_data_addr = MEM_1_BYBT_FOR_RXMEMDUMP + 0x550;
    int32_t acc_i = 0;
    int32_t acc_q = 0;
    int32_t golden_data, dump_data;
    int32_t golden_re, golden_im;
    uint32_t ugolden_re, ugolden_im;

    int32_t dump_re, dump_im;
    uint32_t udump_re, udump_im;

    uint32_t *xcorr_result_des = (uint32_t*)bt_drv_malloc(128*sizeof(uint32_t));
    float ret_phi = 0;
    float cur_pwr;
    float max_pwr = 0.0;
    int xcorr_re, xcorr_im;
    int maxpos = -1;

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
    val_u32 &= ~(0x7 << 18); // handover mem0 ctrl to mcu
    val_u32 &= ~(0x7 << 21); // handover mem1 ctrl to mcu
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG0, val_u32);

    memcpy(txdes, tx2rand_4ds_phase0, 4*256);

    for (int cnt = 0; cnt <= 63; cnt++) {
        //xcorr
        acc_i = 0;
        acc_q = 0;
        for (int kk = 0; kk <= 255; kk++) {
            golden_data = BTDIGITAL_REG(golden_data_addr + kk * 4);
            ugolden_re = golden_data & 0xffff;
            golden_re = (ugolden_re > 4095) ? (int)(ugolden_re - 8192) : (int)ugolden_re;
            ugolden_im = (golden_data >> 16) & 0xffff;
            golden_im = (ugolden_im > 4095) ? (int)(ugolden_im - 8192) : (int)ugolden_im;
            dump_data = BTDIGITAL_REG(dump_data_addr + (kk + cnt) * 4);
            udump_re = dump_data & 0xffff;
            dump_re = (udump_re > 32767) ? (int)(udump_re - 65536) : (int)udump_re;
            udump_im = (dump_data >> 16) & 0xffff;
            dump_im = (udump_im > 32767) ? (int)(udump_im - 65536) : (int)udump_im;
            acc_i = acc_i + golden_re * dump_re + golden_im * dump_im;
            acc_q = acc_q + golden_re * dump_im - golden_im * dump_re;
        }
        acc_i = acc_i / 512;
        acc_q = acc_q / 512;
        xcorr_result_des[2*cnt] = acc_i;
        xcorr_result_des[2*cnt+1] = acc_q;
    }

    for (int ii = 0; ii < 63; ii++) {
        xcorr_re = xcorr_result_des[2*ii];
        xcorr_im = xcorr_result_des[2*ii+1];
        cur_pwr = 1.0 * xcorr_re*xcorr_re + 1.0 * xcorr_im * xcorr_im;
#if IQ_CALI_DEBUG
        btdrv_delay(1);
        BT_DRV_TRACE(1, "xcorr_re_im=%x %x", xcorr_re, xcorr_im);
#endif
        if (max_pwr < cur_pwr) {
            max_pwr = cur_pwr;
            maxpos = ii;
        }
    }
    if (sqrt(max_pwr) > ((double)1e5)) {
        xcorr_re = xcorr_result_des[maxpos * 2];
        xcorr_im = xcorr_result_des[maxpos * 2 + 1];
        ret_phi  = -((float)atan2(xcorr_im, xcorr_re));
    }

    return ret_phi;
}

static float bt_rf_process_rand_hwacc(uint8_t ifprint)
{
    //uint32_t val_u32;
    uint32_t len = WBTXSRCLEN;
    float ret_phi;

    bt_mem0tx_dpdloop_mem1rxdump(
        tx2rand, // *p_txmemsrc,
        len,       // n_txmemlen,
        len,      // n_rxdumplen,
        ifprint,         // b_ifprintdump,
        1280,       // n_printlen
        0);

    btdrv_delay_us(1);

    ret_phi = xcorr_acc(0);
    return ret_phi;
}

void bt_rf_process_tone_hwacc_txmem(float Z[])
{
    //int16_t* rxdes = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    bt_mem0tx_dpdloop_mem1rxdump(
        txtone128, // *p_txmemsrc,
        128,       // n_txmemlen,
        8192,      // n_rxdumplen,
        0,         // b_ifprintdump,
        2048,       // n_printlen
        0);

    int16_t* ptr0 = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    int32_t* ptr_sum = (int32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    ptr0 += 1024;
    ptr_sum += (8192-64); // block acc sum at end of MEM1
    memset(ptr_sum, 0, 64*4);
    int16_t* ptr;
    //
    // blockacc by sw, bc hw don't support at bt side
    //
    for(int ii=0; ii<56; ii++) {
        ptr = ptr0 + 64*ii;
        for(int jj=0; jj<32; jj++) {
            ptr_sum[2*jj] += ptr[2*jj];
            ptr_sum[2*jj+1] += ptr[2*jj+1];
        }
    }
    int32_t re, im;
    float re_c, im_c;
    float z0 = 0.0;
    float z1 = 0.0;
    float z2 = 0.0;
    float sum_re = 0.0;
    float sum_im = 0.0;

    int nPtsPerCycle = 32;
    int32_t *p_BlkAccResult = ptr_sum;

    for (int ii = 0; ii < nPtsPerCycle; ii++) {
        re = p_BlkAccResult[2*ii];
        im = p_BlkAccResult[2*ii+1];
        sum_re += 1.0 * re;
        sum_im += 1.0 * im;
    }
    sum_re = sum_re*1.0/nPtsPerCycle;  // calc residual dc
    sum_im = sum_im*1.0/nPtsPerCycle;

    for (int ii = 0; ii < nPtsPerCycle; ii++) {
        re = p_BlkAccResult[2*ii];
        im = p_BlkAccResult[2*ii+1];
        re_c = 1.0*re - sum_re;
        im_c = 1.0*im - sum_im;
        z0 += re_c * re_c;
        z1 += re_c * im_c;
        z2 += im_c * im_c;
        #if IQ_CALI_DEBUG
        TRACE(1, "**blockaccre:%x", re);
        TRACE(1, "**blockaccim:%x", im);
        btdrv_delay(1);
        #endif
    }
    float sf = 1.0 / 1024 / 1024;
    Z[0] = z0 * sf;
    Z[1] = -z1 * sf;
    Z[2] = Z[1];
    Z[3] = z2 * sf;
}

#if RX_DC_CAL
static void process_tone_calcdconly(void)
{
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG3, 0x00100006); // 1st reset prev dc calc results by reset bit[0]=0

    bt_mem0tx_dpdloop_mem1rxdump(
        txtone128, // *p_txmemsrc,
        128,       // n_txmemlen,
        8192,      // n_rxdumplen,
        0,         // b_ifprintdump,
        1024,       // n_printlen
        1
    );
    btdrv_delay(2);
    uint32_t val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 23); // tx en
    val_u32 &= ~(0x1 << 22); // dump end req en
    val_u32 &= ~(0x1 << 16); // dump mem en
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);
    btdrv_delay(2);
}
#endif

static void SetTxIQ4Polar(uint16_t amp_compen, uint16_t phase_compen)
{
    uint32_t val_u32;
    val_u32 = BTDIGITAL_REG(BESMDM_TX_DFE_MODE_ADDR);
    val_u32 &= ~(0x7 << 27);
    val_u32 |=  (0x3 << 27);
    BTDIGITAL_REG_WR(BESMDM_TX_DFE_MODE_ADDR, val_u32);

    val_u32 = BTDIGITAL_REG(BESMDM_IQIMB2_ADDR);
    val_u32 &= ~(0x1 << 29);
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);

    BTDIGITAL_REG_WR(BESMDM_INT_TX_IQCOMP_2402, amp_compen+(phase_compen<<16));

    val_u32 = BTDIGITAL_REG(BESMDM_IQIMB2_ADDR);
    val_u32 |= (0x1 << 29);
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    val_u32 &= ~(0xf << 16);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);

    btdrv_delay_us(50);

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    val_u32 |= (0xa << 16);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, val_u32);
}

static int16_t iq_comp_val[2] = {0, 0};
static int16_t dc_comp_val[2] = {0, 0};
static float iq_cali_phi[2] = {0, 0};

void iq_cali_by_phaseshift(float Z_1[], float Z_2[], float phi1, float phi2)
{
    uint32_t IQ_cali_pre = BTDIGITAL_REG(BESMDM_INT_TX_IQCOMP_2402);
    uint16_t ugain_pre = IQ_cali_pre & 0x3fff;
    uint16_t uphase_pre = (IQ_cali_pre >> 16) & 0x3fff;
    int comp_gain_pre = (int)ugain_pre;
    int comp_phase_pre = (int)uphase_pre;
    comp_gain_pre = (comp_gain_pre < 8192) ? comp_gain_pre : comp_gain_pre - 16384;
    comp_phase_pre = (comp_phase_pre < 8192) ? comp_phase_pre : comp_phase_pre - 16384;
    float c_eq1, c_eq2, c_eq3, c_eq4;
    float v_eps[4] = {0, 0, 0, 0};
    float epsilon_t, theta_t;
    // float epsilon_r, theta_r;
    float iq_comp[4] = {0, 0, 0, 0};
    // uint16_t comp;
    int16_t comp_gain ,comp_phase;
    int total_comp_gain, total_comp_phase;
    c_eq1 = (Z_1[0] - Z_1[3]) / (Z_1[0] + Z_1[3]);
    c_eq2 = (2 * Z_1[1]) / (Z_1[0] + Z_1[3]);
    c_eq3 = (Z_2[0] - Z_2[3]) / (Z_2[0] + Z_2[3]);
    c_eq4 = (2 * Z_2[1]) / (Z_2[0] + Z_2[3]);
    float Mat[][4] = {{(float)cos(2 * phi1), 1,  (float)sin(2  * phi1) ,  0},
                      {(float)sin(2 * phi1), 0, -((float)cos(2 * phi1)), -1},
                      {(float)cos(2 * phi2), 1,  (float)sin(2  * phi2) ,  0},
                      {(float)sin(2 * phi2), 0, -((float)cos(2 * phi2)), -1}};
    float r[4] = {c_eq1, c_eq2, c_eq3, c_eq4};
    invN(Mat,Mat,N_TXIQ);

    for (int i = 0; i < N_TXIQ; i++) {  //N_TXIQ is the matrix order
        v_eps[i] = 0.0;
        for (int j = 0; j < N_TXIQ; j++) {
            v_eps[i] += Mat[i][j] * r[j];
        }
    }
    epsilon_t = v_eps[0];
    theta_t = v_eps[2];
    float numQ_tx[4] = { (1 + epsilon_t / 2)*((float)cos(theta_t / 2)), -((float)sin(theta_t/2)),
                        -((float)sin(theta_t/2)), (1-epsilon_t/2)*((float)cos(theta_t/2)) };
    inv2(numQ_tx, iq_comp);
    comp_gain = (int16_t)round((iq_comp[0] - 1) * 2048 * 4);
    comp_phase = -((int16_t)round((iq_comp[1]) * 2048 * 4));
    iq_comp_val[0] = comp_gain + comp_gain_pre;
    iq_comp_val[1] = comp_phase + comp_phase_pre;

    int tmp_comp_gain = comp_gain;
    int tmp_comp_phase = comp_phase;

    total_comp_gain = tmp_comp_gain + comp_gain_pre;
    total_comp_phase = tmp_comp_phase + comp_phase_pre;
    // TRACE(1, "[TxIQ] comp_gain = %d, comp_ph=%d", tmp_comp_gain, tmp_comp_phase);
    total_comp_gain = (total_comp_gain < 0) ? (total_comp_gain + 16384) : total_comp_gain;
    total_comp_phase = (total_comp_phase < 0) ? (total_comp_phase + 16384) : total_comp_phase;

    uint16_t uphase = (uint16_t)total_comp_phase;
    uint16_t ugain = (uint16_t)total_comp_gain;
    SetTxIQ4Polar(ugain, uphase);
}

void bt_dc_cali(void)
{
    float rx_dc_re = 0, rx_dc_im = 0, sigma_re_dc = 0, sigma_im_dc = 0;
    float rx_dc_re_delta = 0, rx_dc_im_delta = 0;
    float rx_dc_re_default = 0, rx_dc_im_default = 0;
    short reg_dc_re = 0, reg_dc_im = 0;
    unsigned short u_reg_dc_re = 0, u_reg_dc_im = 0;
    short rad_sf = 2;
    int radius = 140*rad_sf;

    float diag_v0 = 0.002321995464853*4; //R=140*4, this value need /65536 further
    float diag_v1 = 7.281777777778422e+02; //R=140*4, this value need /65536 further

    float vec_y[6] = {0, 0, 0, 0, 0, 0};

    int opt_txdc_i = 0;
    int opt_txdc_q = 0;
    int temp_opt_txdc_i = 0;
    int temp_opt_txdc_q = 0;
    uint16_t val_u16 = 0;
    uint32_t val_u32 = 0;

    uint32_t Store_u32_Regs[3];
    uint32_t tmpbuff[4];
    uint16_t Store_u16_Regs[2];

    // store regs to local array
    Store_u32_Regs[0] = BTDIGITAL_REG(BESMDM_AM_PM_DELAY_TIME_ADDR);
    Store_u32_Regs[1] = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);
    btdrv_read_rf_reg(0x1076, &Store_u16_Regs[0]);
    btdrv_read_rf_reg(0x1077, &Store_u16_Regs[1]);
    btdrv_write_rf_reg(0x1076, 0x0E0F);
    btdrv_write_rf_reg(0x1077, 0xDAAF);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000);

    btdrv_read_rf_reg(0x1076, &val_u16);
    val_u16 &= ~(0x7 << 10); // dr dpd sw select, close rf tx loop
    val_u16 |=  (0x0 << 10);
    btdrv_write_rf_reg(0x1076, val_u16);
    btdrv_read_rf_reg(0x10, &val_u16);
    val_u16 &= ~(0x1 << 11); // dr txmixer off
    val_u16 |=  (0x1 << 10);
    btdrv_write_rf_reg(0x10, val_u16);
#if DC_CALI_DEBUG
    BT_DRV_TRACE(1, "%s L%d Close txmixer", __FUNCTION__, __LINE__);
#endif
    rx_dc_re_default = 0.0;
    rx_dc_im_default = 0.0;

    val_u32 = BTDIGITAL_REG(BESMDM_AM_PM_DELAY_TIME_ADDR); // polar mag, default 0.7, too great for txdc calib0
    val_u32 &= ~(0x7fff << 10);
    BTDIGITAL_REG_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, val_u32);
    tmpbuff[0] = 0;
    tmpbuff[1] = tmpbuff[0];
    tmpbuff[2] = tmpbuff[0];
    tmpbuff[3] = tmpbuff[0];

    BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP_ADDR, 0x0);

    for(int ii = 0; ii < 16; ii ++){
        bt_rf_calc_dc(tmpbuff, 4, &rx_dc_re, &rx_dc_im, &sigma_re_dc, &sigma_im_dc, 0);
        btdrv_delay_us(10);
#if DC_CALI_DEBUG
        BT_DRV_TRACE(1, "txdc_info  %d %d %d %d", (int)round(rx_dc_re*1000000), (int)round(rx_dc_im*1000000), (int)round(sigma_re_dc*1000000), (int)round(sigma_im_dc*1000000));
#endif
        rx_dc_re_default += rx_dc_re;
        rx_dc_im_default += rx_dc_im;
    }
    rx_dc_re_default /= 16.0;
    rx_dc_im_default /= 16.0;

    btdrv_read_rf_reg(0x1076, &val_u16);
    val_u16 &= ~(0x7 << 10); // dr dpd loop
    val_u16 |=  (0x4 << 10);
    btdrv_write_rf_reg(0x1076, val_u16);
    btdrv_read_rf_reg(0x10, &val_u16);
    val_u16 &= ~(0x1 << 11);
    val_u16 &= ~(0x1 << 10);
    btdrv_write_rf_reg(0x10, val_u16);

    btdrv_delay_us(100);

    for(int t0 = 0; t0 < 360; t0 += 4) {
        reg_dc_re = (short)floor(radius * cos(t0 * 3.1415926 / 180.0) + (double)0.5);//128.0
        reg_dc_im = (short)floor(radius * sin(t0 * 3.1415926 / 180.0) + (double)0.5);
        u_reg_dc_re = (reg_dc_re >= 0) ? reg_dc_re : (reg_dc_re + 16384);
        u_reg_dc_im = (reg_dc_im >= 0) ? reg_dc_im : (reg_dc_im + 16384);

        val_u32 = BTDIGITAL_REG(BESMDM_REG_TX_DCCOMP_ADDR);
        val_u32 &= ~(0xfffffff << 0);
        val_u32 |= (u_reg_dc_re + u_reg_dc_im*16384);
        BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP_ADDR, val_u32);

        tmpbuff[0] = 0;//u_reg_dc_re + u_reg_dc_im*65536;
        tmpbuff[1] = tmpbuff[0];
        tmpbuff[2] = tmpbuff[0];
        tmpbuff[3] = tmpbuff[0];

        btdrv_delay_us(10);
        bt_rf_calc_dc(tmpbuff, 4, &rx_dc_re, &rx_dc_im, &sigma_re_dc, &sigma_im_dc, 0);

        rx_dc_re_delta = rx_dc_re - rx_dc_re_default;
        rx_dc_im_delta = rx_dc_im - rx_dc_im_default;
#if DC_CALI_DEBUG
        float pwr;
        pwr = rx_dc_re_delta*rx_dc_re_delta + rx_dc_im_delta*rx_dc_im_delta;
        BT_DRV_TRACE(1, "pwr_vs_theta: %d %d %d %d %d %d", t0 / 4, (int)pwr, (int)round(rx_dc_re*1000000), (int)round(rx_dc_im*1000000), reg_dc_re, reg_dc_im);
#endif
        vec_y[0] += (float)reg_dc_re*rx_dc_re_delta + (float)reg_dc_im*rx_dc_im_delta;
        vec_y[1] += -(float)reg_dc_im*rx_dc_re_delta + (float)reg_dc_re*rx_dc_im_delta;
        vec_y[2] += (float)reg_dc_re*rx_dc_re_delta - (float)reg_dc_im*rx_dc_im_delta;
        vec_y[3] += (float)reg_dc_im*rx_dc_re_delta + (float)reg_dc_re*rx_dc_im_delta;
        vec_y[4] += (rx_dc_re_delta);
        vec_y[5] += (rx_dc_im_delta);
    }

    vec_y[0] = vec_y[0]*diag_v0/65536;
    vec_y[1] = vec_y[1]*diag_v0/65536;
    vec_y[2] = vec_y[2]*diag_v0/65536;
    vec_y[3] = vec_y[3]*diag_v0/65536;
    vec_y[4] = vec_y[4]*diag_v1/65536;
    vec_y[5] = vec_y[5]*diag_v1/65536;

    float mat_B[4] = { 0 };  // 2x2
    float inv_mat_B[4] = { 0 };  // 2x2
    float opt_txdc[2];
    float vec_k[2] = { -vec_y[4], -vec_y[5] };
    mat_B[0] = vec_y[0] + vec_y[2];
    mat_B[1] = vec_y[3] - vec_y[1];
    mat_B[2] = vec_y[3] + vec_y[1];
    mat_B[3] = vec_y[0] - vec_y[2];

    inv2(mat_B, inv_mat_B);
    mat_mul(inv_mat_B, vec_k, opt_txdc, 2, 2, 1);
#if DC_CALI_DEBUG
    TRACE(1, "%s L%d opt_txdc <%d, %d> ",__FUNCTION__, __LINE__, (int)floor(opt_txdc[0] + 0.5), (int)floor(opt_txdc[1] + 0.5));
#endif
    temp_opt_txdc_i += (int)floor(opt_txdc[0] + 0.5);
    temp_opt_txdc_q += (int)floor(opt_txdc[1] + 0.5);
    opt_txdc_i = temp_opt_txdc_i;
    opt_txdc_q = temp_opt_txdc_q;

    opt_txdc_i = (opt_txdc_i < 0) ? (opt_txdc_i + 16384) : opt_txdc_i;
    opt_txdc_q = (opt_txdc_q < 0) ? (opt_txdc_q + 16384) : opt_txdc_q;

    uint16_t val_opt_i = (uint16_t)opt_txdc_i;
    uint16_t val_opt_q = (uint16_t)opt_txdc_q;

    dc_comp_val[0] = temp_opt_txdc_i;
    dc_comp_val[1] = temp_opt_txdc_q;

    val_u32 = BTDIGITAL_REG(BESMDM_REG_TX_DCCOMP_ADDR);
    val_u32 &= ~(0xfffffff << 0);
    val_u32 |= ((val_opt_i & 0x3fff) << 0);
    val_u32 |= ((val_opt_q & 0x3fff) << 14);
    BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP_ADDR, val_u32);

    // restore regs
    BTDIGITAL_REG_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, Store_u32_Regs[0]);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, Store_u32_Regs[1]);
    btdrv_write_rf_reg(0x1076, Store_u16_Regs[0]);
    btdrv_write_rf_reg(0x1077, Store_u16_Regs[1]);
}

static uint32_t hw_iq_dig_reg_back[][2] =
{
    {BESMDM_REG_TX_DCCOMP_ADDR, 0},
    {CFG_BT_TEST_TXRX_REG8, 0},
    {CFG_BT_TEST_TXRX_REG3, 0},
    {CFG_BT_TEST_TXRX_REG1, 0},
    {CFG_BT_TEST_TXRX_REG0, 0},
    {CFG_BT_TEST_TX_START_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {CFG_BT_TEST_RX_START_ADDR, 0},
    {CFG_BT_TEST_RX_END_ADDR, 0},
    {BESMDM_RX_IQ_SWAP_ADDR, 0},
    {BT_BES_TESTMODE_ADDR, 0},
    {BT_TEST_TXRX_STATUS0, 0},
    {STAT_ACC_CNT_TX_DC_ACC, 0},
    {BESMDM_TX_DFE_MODE_ADDR, 0},
};

static void hw_iq_pre(void)
{
    uint16_t tbl_size;
    uint16_t i;
    tbl_size = sizeof(hw_iq_dig_reg_back) / sizeof(hw_iq_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++){
        hw_iq_dig_reg_back[i][1] = BTDIGITAL_REG(hw_iq_dig_reg_back[i][0]);
    }
}

static void hw_iq_post(void)
{
    uint16_t tbl_size;
    uint16_t i;
    tbl_size = sizeof(hw_iq_dig_reg_back) / sizeof(hw_iq_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++){
        BTDIGITAL_REG_WR(hw_iq_dig_reg_back[i][0], hw_iq_dig_reg_back[i][1]);
    }
}

void bt_iq_cali(int iqcomp_rst)
{
    uint16_t Store_u16_Regs[8];
    uint16_t val_u16;
    uint32_t val_u32;
    float Z0[4];
    float Z1[4];
    float phi0;
    float phi1;
    phi0 = iq_cali_phi[0];
    phi1 = iq_cali_phi[1];

    if(iqcomp_rst == 1)
    {
    val_u32 = BTDIGITAL_REG(BESMDM_IQIMB2_ADDR);
    val_u32 &= ~(0x1 << 29);
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);

    BTDIGITAL_REG_WR(BESMDM_INT_TX_IQCOMP_2402, 0x0);
    val_u32 = BTDIGITAL_REG(BESMDM_IQIMB2_ADDR);
    val_u32 |=  (0x1 << 29);
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);//reset iq comp
    }
    hw_iq_pre();
    BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP_ADDR, 0x0);

    btdrv_read_rf_reg(0x18a, &val_u16);
    Store_u16_Regs[1] = val_u16;
    val_u16 &= ~(0x7 << 7);
    val_u16 |=  (0x2 << 7);
    btdrv_write_rf_reg(0x18a, val_u16);


#ifdef RX_DC_CAL
    process_tone_calcdconly();
#endif
    if(iqcomp_rst == 1){
        phi0 = bt_rf_process_rand_hwacc(0);//only execute at 1st time
        iq_cali_phi[0] = phi0;
    }
    bt_rf_process_tone_hwacc_txmem(Z0);

    // phase shift for 1605
    btdrv_read_rf_reg(0x18a, &val_u16);
    val_u16 &= ~(0x7 << 7);
    val_u16 |=  (0x6 << 7);
    btdrv_write_rf_reg(0x18a, val_u16);

    if(iqcomp_rst == 1){
        phi1 = bt_rf_process_rand_hwacc(0);
        iq_cali_phi[1] = phi1;
    }
    bt_rf_process_tone_hwacc_txmem(Z1);
    iq_cali_by_phaseshift(Z0, Z1, phi0, phi1);

    btdrv_write_rf_reg(0x18a, Store_u16_Regs[1]);
    hw_iq_post();
}

void dc_iq_reg_fullband(void)
{
    uint32_t val_u32 = 0;
    uint32_t addr_comp_iq = BESMDM_INT_TX_IQCOMP_BASE;
    uint32_t comp_iq_u32 = 0;

    // set dc calib val
    int16_t val_opt_i;
    int16_t val_opt_q;
    val_opt_i = (dc_comp_val[0] < 0) ? (dc_comp_val[0] + 16384) : dc_comp_val[0];
    val_opt_q = (dc_comp_val[1] < 0) ? (dc_comp_val[1] + 16384) : dc_comp_val[1];
    val_u32 |= (((uint16_t)val_opt_i & 0x3fff) << 0);
    val_u32 |= (((uint16_t)val_opt_q & 0x3fff) << 14);
    BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP_ADDR, val_u32);
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);
    BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP2_H_ADDR, val_u32);

    // set iq calib val
    val_u32 = BTDIGITAL_REG(BESMDM_IQIMB2_ADDR);
    val_u32 &= ~(0x1 << 29);
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);//reset iq comp
    comp_iq_u32 = BTDIGITAL_REG(BESMDM_INT_TX_IQCOMP_2402);
    for (int i = 0; i < 128; i++){
        BTDIGITAL_REG_WR(addr_comp_iq + 4 * i, comp_iq_u32);
    }
    val_u32 = BTDIGITAL_REG(BESMDM_IQIMB2_ADDR);
    val_u32 &= ~(0x7 << 28);
    val_u32 |= 0x1 << 29;
    BTDIGITAL_REG_WR(BESMDM_IQIMB2_ADDR, val_u32);//reset iq comp
}

static uint32_t dpd_dig_reg_back[][2] =
{
    {BESMDM_RX_IQ_SWAP_ADDR, 0},
    {BESMDM_RX_ADC_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {BESMDM_IQIMB2_ADDR, 0},
    {BESMDM_AM_PM_DELAY_TIME_ADDR, 0},
    {BESMDM_TX_DFE_MODE_ADDR, 0},
};

static uint16_t dpd_reg_back[][2] =
{
    {0x000F, 0},
    {0x0011, 0},
    {0x0028, 0},
    {0x002B, 0},
    {0x002C, 0},
    {0x004A, 0},
    {0x0091, 0},
    {0x0097, 0},
    {0x0099, 0},
    {0x009C, 0},
    {0x009E, 0},
    {0x009F, 0},
    {0x00A3, 0},
    {0x00A5, 0},
    {0x00A6, 0},
    {0x00A7, 0},
    {0x00BF, 0},
    {0x00C1, 0},
    {0x00C2, 0},
    {0x00C3, 0},
    {0x011F, 0},
    {0x0120, 0},
    {0x0121, 0},
    {0x0122, 0},
    {0x0145, 0},
    {0x0160, 0},
    {0x018A, 0},
    {0x027D, 0},
    {0x1007, 0},
    {0x1005, 0},
    {0x1038, 0},
    {0x1039, 0},
    {0x103A, 0},
    {0x106E, 0},
    {0x1070, 0},
    {0x1076, 0},
    {0x1077, 0},
    {0x1078, 0},
    {0x1238, 0},
    {0x125C, 0},
    {0x1008, 0},
};

static void dpdloop_pre(void)
{
    uint16_t tbl_size;
    uint16_t i;
    tbl_size = sizeof(dpd_reg_back) / sizeof(dpd_reg_back[0]);
    for (i = 0; i < tbl_size; i++) {
        btdrv_read_rf_reg(dpd_reg_back[i][0], &dpd_reg_back[i][1]);
    }
    tbl_size = sizeof(dpd_dig_reg_back) / sizeof(dpd_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++) {
        dpd_dig_reg_back[i][1] = BTDIGITAL_REG(dpd_dig_reg_back[i][0]);
    }
}

static void dpdloop_post(void)
{
    uint16_t tbl_size;
    uint16_t i;
    tbl_size = sizeof(dpd_reg_back) / sizeof(dpd_reg_back[0]);
    for (i = 0; i < tbl_size; i++){
        btdrv_write_rf_reg(dpd_reg_back[i][0], dpd_reg_back[i][1]);
    }
    tbl_size = sizeof(dpd_dig_reg_back) / sizeof(dpd_dig_reg_back[0]);
    for (i = 0; i < tbl_size; i++){
        BTDIGITAL_REG_WR(dpd_dig_reg_back[i][0], dpd_dig_reg_back[i][1]);
    }
}

static void dpdloop_rf_set(void)
{
    uint32_t val_u32;
    //dpd config
    //adc ini RF
    btdrv_write_rf_reg(0x000F, 0x0430);
    btdrv_write_rf_reg(0x0011, 0x0110);
    btdrv_write_rf_reg(0x0028, 0x2E40);
    btdrv_write_rf_reg(0x002B, 0xA180);
    btdrv_write_rf_reg(0x002C, 0x1A07);
    btdrv_write_rf_reg(0x0091, 0xB2C4);
    btdrv_write_rf_reg(0x0097, 0x0061);
    btdrv_write_rf_reg(0x0099, 0x1260);
    btdrv_write_rf_reg(0x009C, 0x24C9);
    btdrv_write_rf_reg(0x009E, 0x9691);
    btdrv_write_rf_reg(0x009F, 0xC901);
    btdrv_write_rf_reg(0x00A3, 0x0388);
    btdrv_write_rf_reg(0x00A5, 0x0008);
    btdrv_write_rf_reg(0x00A6, 0x0388);
    btdrv_write_rf_reg(0x00BF, 0x0034);
    btdrv_write_rf_reg(0x00C1, 0x3B00);
    btdrv_write_rf_reg(0x00C2, 0x0250);
    btdrv_write_rf_reg(0x00C3, 0x0049);
    btdrv_write_rf_reg(0x0120, 0x0432);
    btdrv_write_rf_reg(0x0121, 0x0CE8);
    btdrv_write_rf_reg(0x0145, 0x0015);
    btdrv_write_rf_reg(0x0160, 0x00A0);
    btdrv_write_rf_reg(0x018A, 0x000F);
    btdrv_write_rf_reg(0x027D, 0x0000);
    btdrv_write_rf_reg(0x1007, 0x0241);
    btdrv_write_rf_reg(0x1038, 0x4000);
    btdrv_write_rf_reg(0x1039, 0x0000);
    btdrv_write_rf_reg(0x103A, 0x0000);
    btdrv_write_rf_reg(0x1070, 0x951F);
    btdrv_write_rf_reg(0x1076, 0x1FFF);
    btdrv_write_rf_reg(0x1077, 0xDD2F);
    btdrv_write_rf_reg(0x1078, 0x1113);

    //adc clk DIG
    BTDIGITAL_REG_WR(BESMDM_RX_RATE_CONVERTER_ADDR, 0x80400000);
    val_u32 = BTDIGITAL_REG(BESMDM_RX_ADC_ADDR);
    val_u32 &= ~(0x3 << 0);
    val_u32 |= (0x1 << 0);
    BTDIGITAL_REG_WR(BESMDM_RX_ADC_ADDR, val_u32);

    //dpd dig gain(dac gain)
    val_u32 = BTDIGITAL_REG(BESMDM_AM_PM_DELAY_TIME_ADDR);
    val_u32 &= ~(0xfff << 10);
    val_u32 |= (0x4a8 << 10);
    BTDIGITAL_REG_WR(BESMDM_AM_PM_DELAY_TIME_ADDR, val_u32);

    val_u32 = BTDIGITAL_REG(BESMDM_TX_DFE_MODE_ADDR);
    val_u32 &= ~(0x1 << 27);
    val_u32 |= (0x1 << 27);
    val_u32 &= ~(0x3 << 28);
    val_u32 |= (0x1 << 28);
    BTDIGITAL_REG_WR(BESMDM_TX_DFE_MODE_ADDR, val_u32);

    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0x01<<2);  // disable rx iqswap
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);
}

void dc_iq_calib_1605(void)
{
    uint32_t time_start = hal_sys_timer_get();
    BT_DRV_TRACE(1,"################dc_iq_calib_1605 start");

    dpdloop_pre();
    dpdloop_rf_set();

    bt_dc_cali();
    TRACE(1,"store dc cali comp value = %d, %d", dc_comp_val[0], dc_comp_val[1]);

    bt_iq_cali(1);
    bt_iq_cali(0);//iq cali 2nd
    bt_iq_cali(0);//iq cali 3rd
    TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val[0], iq_comp_val[1]);
    BT_DRV_TRACE(1,"-------------------dc_iq_calib_1605 end");

    dpdloop_post();
    BT_DRV_TRACE(1,"use time: %d ms", __TICKS_TO_MS(hal_sys_timer_get()-time_start));
}
#endif
#endif
