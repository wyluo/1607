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
#include "bt_drv_1607_internal.h"
#include "bt_drv_1607_config.h"
#include "bt_1607_reg_map.h"
#include CHIP_SPECIFIC_HDR(bt_drv_modem_reg_map)

#define MEM_1_BYBT_FOR_RXMEMDUMP   (EM_BASE_ADDR + 0x8000)
#define WBTXSRCLEN 1280  // 1024 -> 1280
#define DPDTANWAVE 5120
#define N_TXIQ 4

#define BESMDM_INT_TX_IQCOMP_2402   (BESMDM_INT_TX_IQCOMP_BASE + 0x8)
#define BAND_2G 0
#define BAND_5G 1

// #define PWR_CALI_DEBUG 1
// #define CBANK_DEBUG 1
// #define DC_CALI_DEBUG 1
// #define IQ_CALI_DEBUG 1
// #define DC_IQ_CALI_DEBUG_FE 1
// #define DPD_CALI_DEBUG 1
// #define RX_MEM_DUMP
// #define RX_DC_CAL


static const uint32_t tx2rand[WBTXSRCLEN] ={
    #include "lfm20m8x.txt"
};

static const uint32_t tx2rand_4ds_phase0[256] =
{
    #include "lfm20m2x.txt"
};

#ifdef DPD_ONCHIP_CAL
static const uint32_t DPD_TANWAVE[DPDTANWAVE] ={
    #include "dpd_tan_1607_amp_4095.txt"
};
#endif

static const int16_t TPC_DACRES_DB[][2] =
{
	{  0,   0},
	{  1,   1},
	{  2,   2},
	{  3,   4},
	{  4,   5},
	{  5,   6},
	{  6,   7},
	{  7,   8},
	{  8,  10},
	{  9,  11},
	{ 10,  13},
	{ 11,  14},
	{ 12,  15},
	{ 13,  17},
	{ 14,  18},
	{ 15,  20},
	{ 16,  22},
	{ 17,  23},
	{ 18,  25},
	{ 19,  27},
	{ 20,  29},
	{ 21,  31},
	{ 22,  33},
	{ 23,  35},
	{ 24,  37},
	{ 25,  39},
	{ 26,  40},
	{ 27,  42},
	{ 28,  44},
	{ 29,  47},
	{ 30,  49},
	{ 31,  51},
	{ 32,  54},
	{ 33,  56},
	{ 34,  58},
	{ 35,  61},
	{ 36,  63},
	{ 37,  69},
	{ 38,  72},
	{ 39,  75},
	{ 40,  78},
	{ 41,  81},
	{ 42,  83},
	{ 43,  86},
	{ 44,  89},
	{ 45,  93},
	{ 46,  96},
	{ 47,  99},
	{ 48, 102},
	{ 49, 106},
	{ 50, 110},
	{ 51, 113},
	{ 52, 117},
	{ 53, 120},
	{ 54, 124},
	{ 55, 127},
	{ 56, 144},
	{ 57, 148},
	{ 58, 152},
	{ 59, 156},
	{ 60, 161},
	{ 61, 166},
	{ 62, 170},
	{ 63, 175},
	{ 64, 180},
	{ 65, 185},
	{ 66, 190},
	{ 67, 198},
	{ 68, 203},
	{ 69, 208},
	{ 70, 214},
	{ 71, 219},
	{ 72, 226},
	{ 73, 231},
	{ 74, 238},
	{ 75, 244},
	{ 76, 250},
	{ 77, 255},
	{ 78, 305},
	{ 79, 312},
	{ 80, 319},
	{ 81, 329},
	{ 82, 336},
	{ 83, 344},
	{ 84, 351},
	{ 85, 360},
	{ 86, 368},
	{ 87, 376},
	{ 88, 383},
	{ 89, 404},
	{ 90, 413},
	{ 91, 423},
	{ 92, 431},
	{ 93, 441},
	{ 94, 454},
	{ 95, 464},
	{ 96, 473},
	{ 97, 484},
	{ 98, 495},
	{ 99, 505},
	{100, 511},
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
    btdrv_read_rf_reg(0x72, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x72, val_u16);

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
                                             uint8_t b_ifprintdump,uint32_t n_printlen, uint8_t b_ifcalc_dc, uint16_t channel, uint8_t cali_flag)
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

    //cfg_tx_mem_sel：mem0
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_rx_mem_sel：mem1
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 20);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //cfg_tx_sel
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 11);
    val_u32 |=  (0x1 << 11);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //delete samples before dump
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
    btdrv_read_rf_reg(0x72, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x72, val_u16);

    //set rc IF = 0
    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0xffff << 16);
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);

    //txon = 1, rxon = 1
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000 + channel);

    if (cali_flag == 1) {
        btdrv_read_rf_reg(0x1111, &val_u16);
        val_u16 &= ~(0x1f << 0);
        val_u16 |=  (0x17 << 0);
        btdrv_write_rf_reg(0x1111, val_u16);
    } else if (cali_flag == 2) {
        btdrv_read_rf_reg(0x1111, &val_u16);
        val_u16 &= ~(0x1f << 0);
        val_u16 |=  (0x08 << 0);
        btdrv_write_rf_reg(0x1111, val_u16);
    }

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

static uint32_t* bt_txon_tx_dpdloop_mem1rxdump(uint32_t n_rxdumplen, uint8_t b_ifprintdump, uint32_t n_printlen, uint8_t b_ifcalc_dc, uint16_t channel, uint8_t cali_flag)
{
    uint16_t val_u16;
    uint32_t val_u32;
    uint32_t* rxdes = (uint32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    uint16_t rx_timeout = 0;

    uint32_t rxlen = n_rxdumplen;

    dpdloop_mem_pre();

    memset(rxdes, 0, 4 * rxlen);

    //cfg_rx_mem_sel：mem1
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x3 << 20);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    //delete samples before dump
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

    // cfg_mem1_sel_mode is rx mode; mem1 bit[23:21]
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG0);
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
    val_u32 |=  ((0x2000 + rxlen - 1) << 0);
    BTDIGITAL_REG_WR(CFG_BT_TEST_RX_END_ADDR, val_u32);

    //trigger
    //rf_interface bit[12:0] = 0, set IF = 0
    btdrv_read_rf_reg(0x72, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x72, val_u16);

    //set rc IF = 0
    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0xffff << 16);
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);

    //txon = 1, rxon = 1
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000 + channel);

    if (cali_flag == 1) {
        btdrv_read_rf_reg(0x1111, &val_u16);
        val_u16 &= ~(0x1f << 0);
        val_u16 |=  (0x17 << 0);
        btdrv_write_rf_reg(0x1111, val_u16);
    } else if (cali_flag == 2) {
        btdrv_read_rf_reg(0x1111, &val_u16);
        val_u16 &= ~(0x1f << 0);
        val_u16 |=  (0x08 << 0);
        btdrv_write_rf_reg(0x1111, val_u16);
    }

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
static void bt_rf_calc_dc(float* rx_dc_re, float* rx_dc_im, float* rx_re_sigma, float* rx_im_sigma, int dump_flag)
{
    int sum_re, sum_im;
    uint32_t sum_re_sqr, sum_im_sqr;
    uint32_t val_u32;
    uint16_t val_u16;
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
    //trigger
    //rf_interface bit[12:0] = 0, set IF = 0
    btdrv_read_rf_reg(0x72, &val_u16);
    val_u16 &= ~(0x1fff << 0);
    btdrv_write_rf_reg(0x72, val_u16);

    //set rc IF = 0
    val_u32 = BTDIGITAL_REG(BESMDM_RX_IQ_SWAP_ADDR);
    val_u32 &= ~(0xffff << 16);
    BTDIGITAL_REG_WR(BESMDM_RX_IQ_SWAP_ADDR, val_u32);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x0000); // dr tx on
    btdrv_delay_us(10);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800A0000); // dr tx on

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG6);
    val_u32 |= (0x1 << 0);  // dc cal accelerator enable
    val_u32 &= ~(0x1fff << 1);
    val_u32 |= (0xfff << 1); // acc length fff-> 4096, reduce dump point for txcali duration
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG6, val_u32);//DC cali length
    targetlen = ((val_u32 >> 1) & 0x1fff);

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

    val_u32 = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);// reduce temperature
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
    int32_t dump_data_addr = MEM_1_BYBT_FOR_RXMEMDUMP + 0x40;
    int32_t acc_i = 0;
    int32_t acc_q = 0;
    int32_t golden_data, dump_data;
    int32_t golden_re, golden_im;
    uint32_t ugolden_re, ugolden_im;
    const uint32_t energy_thd =
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
            1e2;
#else
            1e2;
#endif

    int32_t dump_re, dump_im;
    uint32_t udump_re, udump_im;
    int32_t sum_re = 0;
    int32_t sum_im = 0;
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

    for (int kk = 0; kk <= 255; kk++) {
        dump_data = BTDIGITAL_REG(dump_data_addr + kk * 4);
        udump_re = dump_data & 0xffff;
        dump_re = (udump_re > 32767) ? (int)(udump_re - 65536) : (int)udump_re;
        sum_re += dump_re;
        udump_im = (dump_data >> 16) & 0xffff;
        dump_im = (udump_im > 32767) ? (int)(udump_im - 65536) : (int)udump_im;
        sum_im += dump_im;
    }
    sum_re = sum_re/256;
    sum_im = sum_im/256;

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
            acc_i = acc_i + golden_re * (dump_re - sum_re) + golden_im * (dump_im - sum_im);
            acc_q = acc_q + golden_re * (dump_im - sum_im) - golden_im * (dump_re - sum_re);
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
    if (sqrt(max_pwr) > ((double)energy_thd)) {
        xcorr_re = xcorr_result_des[maxpos * 2];
        xcorr_im = xcorr_result_des[maxpos * 2 + 1];
        ret_phi  = -((float)atan2(xcorr_im, xcorr_re));
    }
    #if DC_IQ_CALI_DEBUG_FE
    TRACE(1, "quad_phase=%d, maxpos = %d, %d + j * %d, phi = %d", quad_phase, maxpos, (int)(xcorr_re), (int)(xcorr_im), (int)(ret_phi*100.0));
    #endif
    return ret_phi;
}

static float bt_rf_process_rand_hwacc(uint8_t ifprint, uint8_t cali_flag)
{
    uint32_t val_u32;
    uint32_t len = WBTXSRCLEN;
    float ret_phi;

    bt_mem0tx_dpdloop_mem1rxdump(
        tx2rand, // *p_txmemsrc,
        len,       // n_txmemlen,
        len,      // n_rxdumplen,
        ifprint,         // b_ifprintdump,
        1280,       // n_printlen
        0,
        0,
        cali_flag);

btdrv_delay_us(1);

    //  tx/rx stop
    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 23);  //bit23 0x0 tx disable
    val_u32 &= ~(0x1 << 0);  //bit23 0x0 rx disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG1);
    val_u32 &= ~(0x1 << 22);  //bit23 0x0 tx disable
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG1, val_u32);

    ret_phi = xcorr_acc(0);
    return ret_phi;
}

void bt_rf_process_tone_hwacc_txmem(float Z[], uint8_t cali_flag)
{
    //int16_t* rxdes = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    bt_txon_tx_dpdloop_mem1rxdump(
        8192,      // n_rxdumplen,
        0,         // b_ifprintdump,
        2048,       // n_printlen
        0,
        0,
        cali_flag);

    int16_t* ptr0 = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    int32_t* ptr_sum = (int32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    ptr0 += 1500;
    ptr_sum += (7800-150); // block acc sum at end of MEM1
    memset(ptr_sum, 0, 150*4);
    int16_t* ptr;
    //
    // blockacc by sw, bc hw don't support at bt side
    //
    for(int ii=0; ii<40; ii++) {
        ptr = ptr0 + 150*ii;
        for(int jj=0; jj<75; jj++) {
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

    int nPtsPerCycle = 75;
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
#if DC_IQ_CALI_DEBUG_FE
    TRACE(1, "Z: <%d, %d, %d>", (int)round(Z[0]), (int)round(Z[1]), (int)round(Z[3]));
#endif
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

static void SetTxIQ4Polar(uint16_t amp_compen, uint16_t phase_compen, uint8_t band)
{
    uint32_t val_u32;

    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 &= ~(0x1 << 31);
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);

    if (band == BAND_2G) {
        BTDIGITAL_REG_WR((BESMDM_INT_TX_IQCOMP_BASE + 0x8), amp_compen+(phase_compen<<16));
    }
    else if (band == BAND_5G) {
        BTDIGITAL_REG_WR((0xd0310600), amp_compen+(phase_compen<<16));
    }
    else {
        BTDIGITAL_REG_WR((BESMDM_INT_TX_IQCOMP_BASE + 0x8), amp_compen+(phase_compen<<16));
    }

    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 |= (0x1 << 31);
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);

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
static int16_t dc_comp_val_5g[2] = {0, 0};
static int16_t TX_PWR_MAX_GAIN0 = 0;

static void iq_cali_by_phaseshift(float Z_1[], float Z_2[], float phi1, float phi2, uint8_t level_sel, uint8_t band)
{
    uint32_t IQ_cali_pre;
    if(band == BAND_2G) {
        IQ_cali_pre = BTDIGITAL_REG((BESMDM_INT_TX_IQCOMP_BASE + 0x8));
    }
    else if(band == BAND_5G) {
        IQ_cali_pre = BTDIGITAL_REG((0xd0310600));
    }
    else {
        IQ_cali_pre = BTDIGITAL_REG((BESMDM_INT_TX_IQCOMP_BASE + 0x8));
    }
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
    //inv2_txiq(numQ_tx,iq_comp);
    inv2(numQ_tx, iq_comp);
    comp_gain = (int16_t)round((iq_comp[0] - 1) * 2048 * 4);
    comp_phase = -((int16_t)round((iq_comp[1]) * 2048 * 4));
    iq_comp_val[0] = comp_gain + comp_gain_pre;
    iq_comp_val[1] = comp_phase + comp_phase_pre;

    int tmp_comp_gain = comp_gain;
    int tmp_comp_phase = comp_phase;

    total_comp_gain = tmp_comp_gain + comp_gain_pre;
    total_comp_phase = tmp_comp_phase + comp_phase_pre;
#if DC_IQ_CALI_DEBUG_FE
    TRACE(1, "[TxIQ] comp_gain = %d, comp_ph=%d", tmp_comp_gain, tmp_comp_phase);
    TRACE(1, "[TxIQ] tota_gain = %d, tota_ph=%d", total_comp_gain, total_comp_phase);
#endif
    total_comp_gain = (total_comp_gain < 0) ? (total_comp_gain + 16384) : total_comp_gain;
    total_comp_phase = (total_comp_phase < 0) ? (total_comp_phase + 16384) : total_comp_phase;

    uint16_t uphase = (uint16_t)total_comp_phase;
    uint16_t ugain = (uint16_t)total_comp_gain;
    SetTxIQ4Polar(ugain, uphase, band);
}

static void bt_dc_cali(uint8_t band)
{
    float rx_dc_re = 0, rx_dc_im = 0, sigma_re_dc = 0, sigma_im_dc = 0;
    float rx_dc_re_delta = 0, rx_dc_im_delta = 0;
    float rx_dc_re_default = 0, rx_dc_im_default = 0;
    short reg_dc_re = 0, reg_dc_im = 0;
    unsigned short u_reg_dc_re = 0, u_reg_dc_im = 0;
    short rad_sf = 4;
    int radius = 140*rad_sf;

    float diag_v0 = 0.002321995464853*1; //R=140*4, this value need /65536 further
    float diag_v1 = 7.281777777778422e+02; //R=140*4, this value need /65536 further

    float vec_y[6] = {0, 0, 0, 0, 0, 0};

    int opt_txdc_i = 0;
    int opt_txdc_q = 0;
    int temp_opt_txdc_i = 0;
    int temp_opt_txdc_q = 0;
    uint16_t val_u16 = 0;
    uint32_t val_u32 = 0;

    uint32_t Store_u32_Regs[3];
    uint32_t DC_COMP_ADDR;
    // store regs to local array
    Store_u32_Regs[0] = BTDIGITAL_REG(BESMDM_ONE_TONE_SET_GAIN_ADDR);
    Store_u32_Regs[1] = BTDIGITAL_REG(BT_BES_TESTMODE_ADDR);

    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, 0x800a0000);

    if (band == BAND_2G) {
        DC_COMP_ADDR = BESMDM_INT_TX_DCCOMP_BASE;
        btdrv_read_rf_reg(0x39, &val_u16);
        val_u16 &= ~(0x3 << 10); // dr tmx, close rf tx loop
        val_u16 |=  (0x2 << 10);
        btdrv_write_rf_reg(0x39, val_u16);
    }
    else if (band == BAND_5G) {
        DC_COMP_ADDR = 0xd0350080;
        btdrv_read_rf_reg(0x39, &val_u16);
        val_u16 &= ~(0x3 << 14); // dr tmx, close rf tx loop
        val_u16 |=  (0x2 << 14);
        btdrv_write_rf_reg(0x39, val_u16);
    } else{
        DC_COMP_ADDR = BESMDM_INT_TX_DCCOMP_BASE;
        btdrv_read_rf_reg(0x39, &val_u16);
        val_u16 &= ~(0x3 << 10); // dr tmx, close rf tx loop
        val_u16 |=  (0x2 << 10);
        btdrv_write_rf_reg(0x39, val_u16);
    }

#if DC_CALI_DEBUG
    BT_DRV_TRACE(1, "%s L%d Close txmixer", __FUNCTION__, __LINE__);
#endif
    rx_dc_re_default = 0.0;
    rx_dc_im_default = 0.0;

    val_u32 = BTDIGITAL_REG(BESMDM_ONE_TONE_SET_GAIN_ADDR); // tx tone 1 en, tone gain 0
    val_u32 &= ~(0x3f << 0);
    val_u32 |=  (0x11 << 0);
    val_u32 &= ~(0x3ff << 16);
    val_u32 |=  (0x0 << 16);
    BTDIGITAL_REG_WR(BESMDM_ONE_TONE_SET_GAIN_ADDR, val_u32);

    BTDIGITAL_REG_WR(BESMDM_INT_TX_DCCOMP_BASE, 0x0);

    for(int ii = 0; ii < 16; ii ++){
        bt_rf_calc_dc(&rx_dc_re, &rx_dc_im, &sigma_re_dc, &sigma_im_dc, 0);
        btdrv_delay_us(10);
#if DC_CALI_DEBUG
        BT_DRV_TRACE(1, "txdc_info  %d %d %d %d", (int)round(rx_dc_re*1000000), (int)round(rx_dc_im*1000000), (int)round(sigma_re_dc*1000000), (int)round(sigma_im_dc*1000000));
#endif
        rx_dc_re_default += rx_dc_re;
        rx_dc_im_default += rx_dc_im;
    }
    rx_dc_re_default /= 16.0;
    rx_dc_im_default /= 16.0;

    if (band == BAND_2G) {
        btdrv_read_rf_reg(0x39, &val_u16);
        val_u16 &= ~(0x3 << 10); // dr tmx, close rf tx loop
        val_u16 |=  (0x3 << 10);
        btdrv_write_rf_reg(0x39, val_u16);
    } else if (band == BAND_5G) {
        btdrv_read_rf_reg(0x39, &val_u16);
        val_u16 &= ~(0x3 << 14); // dr tmx, close rf tx loop
        val_u16 |=  (0x3 << 14);
        btdrv_write_rf_reg(0x39, val_u16);
    } else {
        btdrv_read_rf_reg(0x39, &val_u16);
        val_u16 &= ~(0x3 << 10); // dr tmx, close rf tx loop
        val_u16 |=  (0x3 << 10);
        btdrv_write_rf_reg(0x39, val_u16);
    }

    btdrv_delay_us(100);

    for(int t0 = 0; t0 < 360; t0 += 4) {
        reg_dc_re = (short)floor(radius * cos(t0 * 3.1415926 / 180.0) + (double)0.5);//128.0
        reg_dc_im = (short)floor(radius * sin(t0 * 3.1415926 / 180.0) + (double)0.5);
        u_reg_dc_re = (reg_dc_re >= 0) ? reg_dc_re : (reg_dc_re + 16384);
        u_reg_dc_im = (reg_dc_im >= 0) ? reg_dc_im : (reg_dc_im + 16384);

        val_u32 = BTDIGITAL_REG(DC_COMP_ADDR);
        val_u32 &= ~(0xfffffff << 0);
        val_u32 |= (u_reg_dc_re + u_reg_dc_im*16384);
        BTDIGITAL_REG_WR(DC_COMP_ADDR, val_u32);

        btdrv_delay_us(10);
        bt_rf_calc_dc(&rx_dc_re, &rx_dc_im, &sigma_re_dc, &sigma_im_dc, 0);

        rx_dc_re_delta = rx_dc_re - rx_dc_re_default;
        rx_dc_im_delta = rx_dc_im - rx_dc_im_default;
#if DC_CALI_DEBUG
        float pwr;
        pwr = rx_dc_re_delta*rx_dc_re_delta + rx_dc_im_delta*rx_dc_im_delta;
        BT_DRV_TRACE(1, "pwr_vs_theta: %d %d %d %d %d %d", t0 / 4, (int)pwr, (int)round(rx_dc_re*1000000), (int)round(rx_dc_im*1000000), reg_dc_re, reg_dc_im);
        btdrv_delay(1);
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

    temp_opt_txdc_i += (int)floor(opt_txdc[0] + 0.5);
    temp_opt_txdc_q += (int)floor(opt_txdc[1] + 0.5);
    opt_txdc_i = temp_opt_txdc_i;
    opt_txdc_q = temp_opt_txdc_q;

    opt_txdc_i = (opt_txdc_i < 0) ? (opt_txdc_i + 16384) : opt_txdc_i;
    opt_txdc_q = (opt_txdc_q < 0) ? (opt_txdc_q + 16384) : opt_txdc_q;

    uint16_t val_opt_i = (uint16_t)opt_txdc_i;
    uint16_t val_opt_q = (uint16_t)opt_txdc_q;
    BT_DRV_TRACE(1, "opt_txdc_i: %d opt_txdc_q: %d ", (int)temp_opt_txdc_i, (int)temp_opt_txdc_q);
    dc_comp_val[0] = val_opt_i;
    dc_comp_val[1] = val_opt_q;

    if (band == BAND_2G) {
        dc_comp_val[0] = val_opt_i;
        dc_comp_val[1] = val_opt_q;
    }
    else if (band == BAND_5G) {
        dc_comp_val_5g[0] = val_opt_i;
        dc_comp_val_5g[1] = val_opt_q;
    } else {
        dc_comp_val[0] = val_opt_i;
        dc_comp_val[1] = val_opt_q;
    }

    val_u32 = BTDIGITAL_REG(DC_COMP_ADDR);
    val_u32 &= ~(0xfffffff << 0);
    val_u32 |= ((val_opt_i & 0x3fff) << 0);
    val_u32 |= ((val_opt_q & 0x3fff) << 14);
    BTDIGITAL_REG_WR(DC_COMP_ADDR, val_u32);

    // restore regs
    BTDIGITAL_REG_WR(BESMDM_ONE_TONE_SET_GAIN_ADDR, Store_u32_Regs[0]);
    BTDIGITAL_REG_WR(BT_BES_TESTMODE_ADDR, Store_u32_Regs[1]);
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

static void bt_iq_cali(int iqcomp_rst, uint8_t band)
{
    uint16_t Store_u16_Regs[3]= {0, 0, 0};
    uint16_t val_u16;
    uint32_t val_u32;
    uint32_t IQ_COMP_ADDR;
    float Z0[4];
    float Z1[4];
    float phi0;
    float phi1;
    phi0 = iq_cali_phi[0];
    phi1 = iq_cali_phi[1];
    uint8_t cali_flag = 0;
    if (band == BAND_2G) {
        IQ_COMP_ADDR = BESMDM_INT_TX_IQCOMP_BASE + 0x8;
    } else if (band == BAND_5G) {
        IQ_COMP_ADDR = 0xd0310600;
    } else {
        IQ_COMP_ADDR = BESMDM_INT_TX_IQCOMP_BASE + 0x8;
    }
    if(iqcomp_rst == 1) {
    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 &= ~(0x1 << 31);
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);
    BTDIGITAL_REG_WR(IQ_COMP_ADDR, 0x0);
    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 |= (0x1 << 31);
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);
    }
    hw_iq_pre();
    // BTDIGITAL_REG_WR(BESMDM_REG_TX_DCCOMP_ADDR, 0x0);
    if (band == BAND_2G) {
        btdrv_read_rf_reg(0x10fe, &val_u16);
        Store_u16_Regs[1] = val_u16;
        val_u16 &= ~(0x1f << 8);
        val_u16 |=  (0x10 << 8);
        btdrv_write_rf_reg(0x10fe, val_u16);//phase shift

        btdrv_read_rf_reg(0x10fd, &val_u16);
        Store_u16_Regs[2] = val_u16;
        val_u16 &= ~(0x1f << 0);
        val_u16 |=  (0x1f << 0);
        btdrv_write_rf_reg(0x10fd, val_u16);//cap_pa_in

    } else if (band == BAND_5G) {
        cali_flag = 1;
    } else {
        btdrv_read_rf_reg(0x10fe, &val_u16);
        Store_u16_Regs[1] = val_u16;
        val_u16 &= ~(0x1f << 8);
        val_u16 |=  (0x10 << 8);
        btdrv_write_rf_reg(0x10fe, val_u16);

        btdrv_read_rf_reg(0x10fd, &val_u16);
        Store_u16_Regs[2] = val_u16;
        val_u16 &= ~(0x1f << 0);
        val_u16 |=  (0x1f << 0);
        btdrv_write_rf_reg(0x10fd, val_u16);
    }

    val_u32 = BTDIGITAL_REG(CFG_BT_TEST_TXRX_REG8);
    val_u32 &= ~(0x3fff << 18);
    val_u32 |=  (0x400 << 18); // delete first 1024 samples before dump
    BTDIGITAL_REG_WR(CFG_BT_TEST_TXRX_REG8, val_u32);

#ifdef RX_DC_CAL
    process_tone_calcdconly();
#endif
    if(iqcomp_rst == 1){
        phi0 = bt_rf_process_rand_hwacc(0, cali_flag);//only execute at 1st time
        iq_cali_phi[0] = phi0;
    }
    bt_rf_process_tone_hwacc_txmem(Z0, cali_flag);

    if (band == BAND_2G) {
        btdrv_read_rf_reg(0x10fe, &val_u16);
        val_u16 &= ~(0x1f << 8);
        val_u16 |=  (0x8 << 8);
        btdrv_write_rf_reg(0x10fe, val_u16);//phase shift
    } else if (band == BAND_5G) {
        cali_flag = 2;
    } else {
        btdrv_read_rf_reg(0x10fe, &val_u16);
        val_u16 &= ~(0x1f << 8);
        val_u16 |=  (0x8 << 8);
        btdrv_write_rf_reg(0x10fe, val_u16);
    }

    if(iqcomp_rst == 1){
        phi1 = bt_rf_process_rand_hwacc(0, cali_flag);
        iq_cali_phi[1] = phi1;
    }
    bt_rf_process_tone_hwacc_txmem(Z1, cali_flag);
    iq_cali_by_phaseshift(Z0, Z1, phi0, phi1, /*level_sel*/0, band);

    if (band == BAND_2G) {
        btdrv_write_rf_reg(0x10fe, Store_u16_Regs[1]);
        btdrv_write_rf_reg(0x10fd, Store_u16_Regs[2]);
    } else if (band == BAND_5G) {

    } else {
        btdrv_write_rf_reg(0x10fe, Store_u16_Regs[1]);
        btdrv_write_rf_reg(0x10fd, Store_u16_Regs[2]);
    }
    hw_iq_post();
}

void dc_iq_reg_fullband(void)
{
    uint32_t val_u32;
    uint32_t addr_comp_iq = BESMDM_INT_TX_IQCOMP_BASE;
    uint32_t comp_iq_u32 = 0;

    // set dc calib val
    val_u32 = dc_comp_val[0] | (dc_comp_val[1] << 14);
    BTDIGITAL_REG_WR(BESMDM_INT_TX_DCCOMP_BASE, val_u32);
    // set iq calib val
    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 &= ~(0x1 << 31);
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);//reset iq comp
    comp_iq_u32 = BTDIGITAL_REG((BESMDM_INT_TX_IQCOMP_BASE + 0x8));
    for (int i = 0; i < 128; i++){
        BTDIGITAL_REG_WR(addr_comp_iq + 4 * i, comp_iq_u32);
    }
    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 &= ~(0x1 << 31);
    val_u32 |= 0x1 << 31;
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);//reset iq comp

#ifdef DPD_ONCHIP_CAL
    val_u32 = BTDIGITAL_REG(DPD_DPD_EN);
    val_u32 &= ~(1 << 0);
    val_u32 |=  (1 << 0);//am dpd en
    val_u32 &= ~(1 << 3);
    val_u32 |=  (1 << 3);//pm dpd en
    BTDIGITAL_REG_WR(DPD_DPD_EN, val_u32);
#endif
}

void dc_iq_reg_fullband_5g(void)
{
    uint32_t val_u32;
    uint32_t addr_comp_iq = 0xd0310600;
    uint32_t comp_iq_u32 = 0;

    // set dc calib val
    val_u32 = dc_comp_val_5g[0] | (dc_comp_val_5g[1] << 14);
    for (int i = 0; i < 15; i++) {
        BTDIGITAL_REG_WR(0xd0350080 + 4 * i, val_u32);
    }
    // set iq calib val
    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 &= ~(0x1 << 31);
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);//reset iq comp
    comp_iq_u32 = BTDIGITAL_REG((0xd0310600));
    for (int i = 0; i < 15; i++) {
        BTDIGITAL_REG_WR(addr_comp_iq + 4 * i, comp_iq_u32);
    }
    val_u32 = BTDIGITAL_REG(BESMDM_IQMCNTL_ADDR_CT_ADDR);
    val_u32 &= ~(0x1 << 31);
    val_u32 |= 0x1 << 31;
    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, val_u32);//reset iq comp

#ifdef DPD_ONCHIP_CAL_5G
    val_u32 = BTDIGITAL_REG(DPD_DPD_EN);
    val_u32 &= ~(1 << 6);
    val_u32 |=  (1 << 6);//am dpd en
    val_u32 &= ~(1 << 7);
    val_u32 |=  (1 << 7);//pm dpd en
    BTDIGITAL_REG_WR(DPD_DPD_EN, val_u32);
#endif
}
#ifdef DPD_ONCHIP_CAL
static POSSIBLY_UNUSED void bt_rf_dpd_memtx_rxdump(uint8_t ifprint, uint8_t flg_dgain)
{
    uint32_t len_tx = DPDTANWAVE;
    uint32_t len_rx = 4096;
    uint32_t val_u32;
    if(flg_dgain) {
        val_u32 = BTDIGITAL_REG(DPD_TX_GAIN_DR);
        val_u32 |=  (0x1 << 30);
        val_u32 &= ~(0x3ff << 20);
        val_u32 |=  (0x1c0 << 20);
        BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, val_u32);//tx gain dr on
    }

    bt_mem0tx_dpdloop_mem1rxdump(
        DPD_TANWAVE, // *p_txmemsrc,
        len_tx,       // n_txmemlen,
        len_rx,      // n_rxdumplen,
        ifprint,         // b_ifprintdump,
        2048,       // n_printlen
        0,
        40,
        0);
    if(flg_dgain) {
        val_u32 = BTDIGITAL_REG(DPD_TX_GAIN_DR);
        val_u32 &= ~(0x1 << 30);
        val_u32 &= ~(0x3ff << 20);
        val_u32 |=  (0x200 << 20);
        BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, val_u32);//tx gain dr off
    }
};


static double fastPower(double base, int power) {
    double ret = 1.0;
    while (power > 0) {
        if ((power & 0x1) != 0) {
            ret = ret * base;
        }
        power = (power >> 0x1);
        base = base * base;
    }
    return ret;
}

static double myPow(double x, int n) {//faster power operation
    int power = n;
    return power > 0 ? fastPower(x, power) : fastPower((double)1.0/x, -power);
}

static void mat_mul_dxd2d(double *mat1_in, double *mat2_in, double *mat_out, int m, int n, int k)
{
    //TRACE("mat_mul, m = %d ,n = %d, k = %d", m, n, k);
    double tmp;

    for (int i = 0; i < m; i++) {
        for (int j = 0; j < k; j++) {
            mat_out[i * k + j] = 0;
            for (int t = 0; t < n; t++) {
                tmp = (double)(mat1_in[i * n + t]) * (double)(mat2_in[t * k + j]);
                mat_out[i * k + j] += (double)tmp;//m*k = m*n * n*k
            }
        }
    }
}

static void inv_n(double *A, double *B, int n) //Inverse of Nth order matrix
{
    int i, j, k;
    double max, temp;
    // double t[2][2];                //temp matrix
    double* t = (double*)bt_drv_malloc(sizeof(double) * n * n);

    //put A[n][n] to t[n][n]
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            t[i * n + j] = A[i * n + j];
        }
    }
    //init B to identity matrix
    for (i = 0; i < n; i++) {
        for (j = 0; j < n; j++) {
            B[i * n + j] = (i == j) ? (double)1 : 0;
        }
    }

    for (i = 0; i < n; i++) { //find the principal element
        max = t[i * n + i];
        k = i;
        for (j = i + 1; j < n; j++) {
            if (fabs(t[j * n + i]) > fabs(max)) {
                max = t[j * n + i];
                k = j;
            }
        }

        //if the row of the primary element is not the i-th row, exchange the rows
        if (k != i) {
            for (j = 0; j < n; j++) {
                temp = t[i * n + j];
                t[i * n + j] = t[k * n + j];
                t[k * n + j] = temp;
                //B Adjoint exchange
                temp = B[i * n + j];
                B[i * n + j] = B[k * n + j];
                B[k * n + j] = temp;
            }
        }
        if (t[i * n + i] == 0) {
            //printf("There is no inverse A!");
            return;
        }
        temp = t[i * n + i];
        for (j = 0; j < n; j++) {
            t[i * n + j] = t[i * n + j] / temp;
            B[i * n + j] = B[i * n + j] / (temp);
        }
        for (j = 0; j < n; j++) { //row 0->n
            if (j != i) {
                temp = t[j * n + i];
                for (k = 0; k < n; k++) {
                    t[j * n + k] = t[j * n + k] - t[i * n + k] * temp;
                    B[j * n + k] = B[j * n + k] - B[i * n + k] * (temp);
                }
            }
        }
    }
    bt_drv_free(t);
    return;
}

static POSSIBLY_UNUSED void sw_dpd_cali_2g()
{

    // TRACE(1, "hw_dpd complete...");

    // software dpd with dump triangle data
        uint32_t rxdes = MEM_1_BYBT_FOR_RXMEMDUMP;
        int32_t real1, imag1,real2,imag2;
        int32_t re_dc, im_dc;
        float tmp_val, tmp_val2;
        float maxAmp = 0;
        float minAmp = 16383;
        int32_t tmp_i32;
        float sf1 = 1.0;
        float sf2 = 0.5;
        int16_t nPass = 20;
        int32_t dpd_delay = 272;
        int32_t val_u32;
        uint16_t val_u16;

        float* p_table = (float*)bt_drv_malloc(sizeof(float) * 256);

        double* inv_mat_A_t_x_mat_A = (double*)bt_drv_malloc(sizeof(double) * 6 * 6);

        float* vec_b = (float*)bt_drv_malloc(sizeof(float) * 256);

        double* vec_y = (double*)bt_drv_malloc(sizeof(double) * 6);

        double AH_x_A[36];
        double AH_x_b[6];

        val_u32 = BTDIGITAL_REG(DPD_TABLE_WRITE_EN);
        val_u32 |=  (1 << 0);
        // val_u32 |=  (1 << 1);
        // val_u32 |=  (1 << 2);
        BTDIGITAL_REG_WR(DPD_TABLE_WRITE_EN, val_u32);//dpd_tabel_write_en

        // am table fitting
        memset(p_table, 0, sizeof(float) * 256);
        re_dc = 0;
        im_dc = 0;
        for (short i1 = 0; i1 < 200; i1 ++) {
            val_u32 = BTDIGITAL_REG(rxdes + 50 * 4 + 4 * i1);
            real2 = (val_u32 >> 0) & 0xffff;
            imag2 = (val_u32 >> 16) & 0xffff;
            real2 = (real2 > 32767) ? (real2 - 65536) : real2;
            imag2 = (imag2 > 32767) ? (imag2 - 65536) : imag2;
            re_dc += real2;
            im_dc += imag2;
#if DPD_CALI_DEBUG
        btdrv_delay(1);
        BT_DRV_TRACE(1, "re_dc im_dc =%x %x", real2,imag2);
#endif
        }
        re_dc =  (int)round((float)re_dc/200.0);
        im_dc =  (int)round((float)im_dc/200.0);
        for (short i1 = 0; i1 < 256; i1 ++) {
            real1 = 0;
            imag1 = 0;
            for (short i2 = 0; i2 < 4; i2++) {
                if ((i2 % 2) == 0) {// seg 0 or 2
                    val_u32 = BTDIGITAL_REG(rxdes + dpd_delay * 4 + 4 * (i2 * 256 + i1));
                } else {
                    val_u32 = BTDIGITAL_REG(rxdes + dpd_delay * 4 + 4 * (i2 * 256 + (255 - i1)));
                }
                    real2 = (val_u32 >> 0) & 0xffff;
                    imag2 = (val_u32 >> 16) & 0xffff;
                    real2 = (real2 > 32767) ? (real2 - 65536) : real2;
                    imag2 = (imag2 > 32767) ? (imag2 - 65536) : imag2;
                    real2 = real2 - re_dc;
                    imag2 = imag2 - im_dc;
                    if (i2 <= 1) {
                        real1 = real1 + real2;
                        imag1 = imag1 + imag2;
                    } else {
                        real1 = real1 - real2;
                        imag1 = imag1 - imag2;
                    }
            }
#if DPD_CALI_DEBUG
        btdrv_delay(1);
        BT_DRV_TRACE(1, "real imag =%x %x", real2,imag2);
#endif
            tmp_val = (float)sqrt(real1 * real1 + imag1 * imag1);
            p_table[i1] = tmp_val;
        }

        // find maximum value of amp
        for (short i1 = 0; i1 < 256; i1 ++) {
            if (p_table[i1] > maxAmp) {
                maxAmp = p_table[i1];
            }
        }
        // scaling
        for (short i1 = 0; i1 < 256; i1 ++) {
            p_table[i1] = p_table[i1] / maxAmp * (128.0 / 128.0);
            vec_b[i1] = (float)((i1 + 1) / 256.0 * 16383.0);
        }

        /*
        for (short i0=0; i0<5; i0++) {
            for (short i1=0; i1<5; i1++) {
                AH_x_A[i0*5+i1] = 0;
                for (short i2=0; i2<256; i2++) {
                    AH_x_A[i0*5+i1] += myPow(p_table[i2], i0+i1+2);
                }
            }
        }
        */

        float (*AH_x_A_temp)[256] = bt_drv_malloc(sizeof(float) * 12 * 256);

        for (int i = 0; i < 12; i++) {
            for (int j = 0; j < 256; j++) {
                if (i == 0) {
                    AH_x_A_temp[i][j] = p_table[j];
                } else {
                    AH_x_A_temp[i][j] = AH_x_A_temp[i-1][j] * p_table[j];
                }
            }
        }

        for (short i0=0; i0<5; i0++) {
            for (short i1=0; i1<5; i1++) {
                AH_x_A[i0*5+i1] = 0;
                for (int i2=0; i2<256; i2++) {
                    AH_x_A[i0*5+i1] += (double)AH_x_A_temp[i0+i1+2-1][i2];
                }
            }
        }

        bt_drv_free(AH_x_A_temp);

        for (short i0=0; i0<5; i0++) {
            AH_x_b[i0] = 0;
            for (short i2=0; i2<256; i2++) {
                AH_x_b[i0] += myPow(p_table[i2],i0+1)*(double)vec_b[i2];
            }
        }

        inv_n(AH_x_A, inv_mat_A_t_x_mat_A, 5);
        mat_mul_dxd2d(inv_mat_A_t_x_mat_A, AH_x_b, vec_y, 5, 5, 1);

#if 0
        TRACE(1,"vec_y (multiply 100) = %d, %d, %d, %d, %d", (int)(vec_y[0]*100), (int)(vec_y[1]*100), (int)(vec_y[2]*100), (int)(vec_y[3]*100), (int)(vec_y[4]*100));
#endif

        maxAmp = 0;
        double tmpdbl1, tmpdble2;
        for (short i1 = 0; i1 < 128; i1 ++) {//1ms
            tmpdbl1 = (double) ((i1 + 1.0) / 128.0);
            tmpdble2 = vec_y[0] * tmpdbl1 + vec_y[1] * myPow(tmpdbl1, 2) + vec_y[2] * myPow(tmpdbl1, 3) + vec_y[3] * myPow(tmpdbl1, 4) + vec_y[4] * myPow(tmpdbl1, 5);
            tmp_val2 = (float)tmpdble2;

            if (tmp_val2 > maxAmp) {
                maxAmp = tmp_val2;
            }
            if (tmp_val2 < minAmp) {
                minAmp = tmp_val2;
            }
            p_table[i1] = tmp_val2;
        }

#if 1 // classA
        // scaling
        for (short i1 = 31; i1 < 128; i1 ++)
        {
            p_table[i1] = p_table[i1] / maxAmp * (float)8191;
        }
        for (short i1 = 0; i1 < 31; i1 ++)
        {
            p_table[i1] = p_table[41] * (float)((i1 + 1.0) / 42.0);
        }
#else
        // scaling
        for (short i1 = 0; i1 < 128; i1 ++)
        {
            p_table[i1] = p_table[i1] / maxAmp * (float)8191.0;
        }
        for (short i1 = 0; i1 < 3; i1 ++)
        {
            p_table[i1] = p_table[3] * (float)((i1 + 1.0) / 4.0);
        }
#endif

        for (short i1 = 0; i1 < 128; i1 ++) {
            tmp_i32 = (int)p_table[i1];
            tmp_i32 = tmp_i32 & 0xffff;
            BTDIGITAL_REG_WR(DPD_AMP0_ADDR + (i1 << 2), tmp_i32);
#if DPD_CALI_DEBUG
        btdrv_delay(1);
        BT_DRV_TRACE(1, "amp_table=%x", tmp_i32);
#endif
        }//am table write

        // pm table fitting
        for (short i1 = 0; i1 < 256; i1 ++) {
            p_table[i1] = 0;
        }

        for (short i1 = 0; i1 < 256; i1 ++) {//6ms
            real1 = 0;
            imag1 = 0;
            for (short i2 = 0; i2 < 4; i2 ++) {
                if ((i2 % 2) == 0) {// seg 0 or 2
                    val_u32 = BTDIGITAL_REG(rxdes + dpd_delay * 4 + 4 * (i2 * 256 + i1));
                } else {
                    val_u32 = BTDIGITAL_REG(rxdes + dpd_delay * 4 + 4 * (i2 * 256 + (255 - i1)));
                }
                    real2 = (val_u32 >> 0) & 0xffff;
                    imag2 = (val_u32 >> 16) & 0xffff;
                    real2 = (real2 > 32767) ? (real2 - 65536) : real2;
                    imag2 = (imag2 > 32767) ? (imag2 - 65536) : imag2;
                    real2 = real2 - re_dc;
                    imag2 = imag2 - im_dc;
                    if (i2 <= 1) {
                        real1 = real1 + real2;
                        imag1 = imag1 + imag2;
                    } else {
                        real1 = real1 - real2;
                        imag1 = imag1 - imag2;
                    }
            }
            tmp_val = (float)(-atan((double)imag1 / (double)real1));
            if (i1 > 0) {
                while (fabs((double)tmp_val - (double)p_table[i1 - 1]) > (double)(4.0 / 2)) {
                    if ((tmp_val - p_table[i1 - 1]) <= 0) {
                        tmp_val = tmp_val + (float)3.1415926;
                    } else {
                        tmp_val = tmp_val - (float)3.1415926;
                    }
                }
            }
            p_table[i1] = tmp_val;
        }

        for (short i1 = nPass; i1 < 256; i1 ++) {
            tmp_val = (float)((i1 + 1.0) * 128.0 / 256.0 / 128.0) * sf1 + sf2;
            vec_b[i1 - nPass] = p_table[i1] - p_table[nPass];
        }
        for (short i0=0; i0<4; i0++) {
            for (short i1=0; i1<4; i1++) {
                AH_x_A[i0*4+i1] = 0;
                for (short i2=nPass; i2<256; i2++) {
                    tmp_val = (float)((i2 + 1.0) * 128.0 / 256.0 / 128.0) * sf1 + sf2;
                    //AH_x_A[i0*6+i1] += pow(tmp_val,i0)*pow(tmp_val,i1);
                    AH_x_A[i0*4+i1] += myPow(tmp_val,i0+i1);
                }
            }
        }
        for (short i0=0; i0<4; i0++) {
            AH_x_b[i0] = 0;
            for (short i2=nPass; i2<256; i2++) {
                tmp_val = (float)((i2 + 1.0) * 128.0 / 256.0 / 128.0) * sf1 + sf2;
                AH_x_b[i0] += myPow(tmp_val,i0)*(double)vec_b[i2-nPass];
            }
        }
        inv_n(AH_x_A, inv_mat_A_t_x_mat_A, 4);
        mat_mul_dxd2d(inv_mat_A_t_x_mat_A, AH_x_b, vec_y, 4, 4, 1);
        //
        for (short i1 = 127; i1 >= 0; i1--) {
            if (i1 >= 20) {
                tmpdbl1 = (double) (((i1 + 1) / 128.0) * sf1 + sf2);
                tmpdble2 = vec_y[0] + vec_y[1] * tmpdbl1 + vec_y[2] * myPow(tmpdbl1, 2) + vec_y[3] * myPow(tmpdbl1, 3);// + vec_y[4] * pow(tmp_val, 4) + vec_y[5] * pow(tmp_val, 5);
                tmp_val2 = (float)tmpdble2;

                tmp_i32 = (int) (tmp_val2 / 2.0 * (float)16383.0);
                tmp_i32 = tmp_i32 & 0xffff;
            }
#if DPD_CALI_DEBUG
        btdrv_delay(1);
        BT_DRV_TRACE(1, "phi_table=%x", tmp_i32);
#endif
            BTDIGITAL_REG_WR(DPD_AMP1_ADDR + (i1 << 2), tmp_i32);
        }

        // // linear table
        // for (short ii = 0; ii < 128; ii++) {
        //     if (ii < 127) {
        //         val_u32 = 128 * (ii + 1);
        //     } else {
        //         val_u32 = 16383;
        //     }
        //     BTDIGITAL_REG_WR(DPD_AMP0_ADDR + (ii << 2), val_u32);
        // }

        bt_drv_free(p_table);
        bt_drv_free(inv_mat_A_t_x_mat_A);
        bt_drv_free(vec_y);
        bt_drv_free(vec_b);

        val_u32 = BTDIGITAL_REG(DPD_TABLE_WRITE_EN);
        val_u32 &= ~(1 << 0);//dpd_tabel_write_en
        // val_u32 |=  (1 << 1);
        // val_u32 |=  (1 << 2);
        BTDIGITAL_REG_WR(DPD_TABLE_WRITE_EN, val_u32);
        val_u32 = BTDIGITAL_REG(DPD_DPD_EN);
        val_u32 &= ~(1 << 0);
        val_u32 |=  (1 << 0);//am dpd en
        val_u32 &= ~(1 << 3);
        val_u32 |=  (1 << 3);//pm dpd en
        BTDIGITAL_REG_WR(DPD_DPD_EN, val_u32);

        btdrv_read_rf_reg(0x11B1, &val_u16);
        val_u16 &= ~(0x1 << 15);
        val_u16 |=  (0x1 << 15);
        btdrv_write_rf_reg(0x11B1, val_u16);//bt_o_dpd_en

        btdrv_read_rf_reg(0x11B2, &val_u16);
        val_u16 &= ~(0x1 << 0);
        val_u16 |=  (0x1 << 0);
        btdrv_write_rf_reg(0x11B2, val_u16);//bt_o_dpd_en

    return;
}
#endif

static uint32_t dpd_dig_reg_back[][2] =
{
    {BESMDM_RX_IQ_SWAP_ADDR, 0},
    {BESMDM_RX_ADC_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {BESMDM_IQIMB2_ADDR, 0},
    {BESMDM_AM_PM_DELAY_TIME_ADDR, 0},
    {BESMDM_TX_DFE_MODE_ADDR, 0},
    {BESMDM_GSG_DHPI_NOM_ADDR,0},
};

static uint16_t dpd_reg_back[][2] =
{
    {0x0010, 0},
    {0x0011, 0},
    {0x10F6, 0},
    {0x10F7, 0},
    {0x10F8, 0},
    {0x109B, 0},
    {0x00E8, 0},
    {0x0072, 0},

    {0x00F6, 0},
    {0x00F7, 0},
    {0x00F8, 0},
    {0x00F9, 0},
    {0x00FA, 0},
    {0x00FB, 0},
    {0x0104, 0},
    {0x0105, 0},
    {0x01CC, 0},
    {0x01CF, 0},
    {0x01DD, 0},
    {0x01DE, 0},
    {0x01E5, 0},
    {0x01EC, 0},
    {0x1010, 0},
    {0x104F, 0},
    {0x009D, 0},
    {0x0039, 0},
    {0x10A4, 0},
    {0x11c3, 0},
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
    //dpd config
    //adc ini RF
    uint16_t val_u16;
    uint32_t val_u32;
    btdrv_write_rf_reg(0x0010, 0x0003);//dr i2v adc on
    btdrv_write_rf_reg(0x0011, 0x3880);//dr trx switch & lna off
    btdrv_read_rf_reg(0x10F6, &val_u16);
    val_u16 &= ~(0x1 << 15);
    val_u16 |=  (0x1 << 15);
    btdrv_write_rf_reg(0x10F6, val_u16);//dpd 2g en
    btdrv_write_rf_reg(0x10F8, 0x9C6C);//dr dpd bias
    btdrv_write_rf_reg(0x109B, 0x00B0);//dr tx tpc
    btdrv_write_rf_reg(0x00F6, 0x07C0);//reg_bt_tb0_rxgain1_0
    btdrv_write_rf_reg(0x00F7, 0x07C0);
    btdrv_write_rf_reg(0x00F8, 0x07C0);
    btdrv_write_rf_reg(0x00F9, 0x07A0);
    btdrv_write_rf_reg(0x00FA, 0x8FA0);
    btdrv_write_rf_reg(0x00FB, 0xBFA0);
    btdrv_write_rf_reg(0x0104, 0x0838);//reg_bt_tb0_rxgain2_6
    btdrv_write_rf_reg(0x0105, 0x0836);
    btdrv_write_rf_reg(0x104F, 0x0002);//reg_new_swagc_en_bt
    btdrv_write_rf_reg(0x10A4, 0x1000);

#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    btdrv_write_rf_reg(0x10F7, 0x9000);//dr dpd cap
    btdrv_write_rf_reg(0x00E8, 0x3717);//dr rx gain
    btdrv_write_rf_reg(0x11c3, 0x4c96);//higher pa slice gain for 2720w
#else
    btdrv_write_rf_reg(0x10F7, 0x8A10);//dr dpd cap
    btdrv_write_rf_reg(0x00E8, 0x32D6);//dr rx gain
#endif

    // btdrv_write_rf_reg(0x01eb,0x0030);
    btdrv_read_rf_reg(0x009d, &val_u16);
    val_u16 &= ~(0x1f << 0);
    val_u16 |=  (0x18 << 0);
    val_u16 |=  (0x1 << 6);
    btdrv_write_rf_reg(0x009d, val_u16);//reg_bt_dig_vco_rbit_2g_dr

    val_u32 = BTDIGITAL_REG(BESMDM_GSG_DHPI_NOM_ADDR);
    val_u32 &= ~(0x7f << 0);
    val_u32 |=  (0x1 << 0);
    BTDIGITAL_REG_WR(BESMDM_GSG_DHPI_NOM_ADDR, val_u32);//tx on frq 160k
}

float singletone_pwr_cal(uint16_t channel)
{
    hw_iq_pre();
    bt_txon_tx_dpdloop_mem1rxdump(
        4096,      // n_rxdumplen,
        0,         // b_ifprintdump,
        2048,       // n_printlen
        0,
        channel,
        0);
    int16_t* ptr0 = (int16_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    int32_t* ptr_sum = (int32_t*)MEM_1_BYBT_FOR_RXMEMDUMP;
    ptr0 += 1500;
    ptr_sum += (3900-150); // block acc sum at end of MEM1
    memset(ptr_sum, 0, 150*4);
    int16_t* ptr;
    //
    // blockacc by sw, bc hw don't support at bt side
    //
    for(int ii=0; ii<16; ii++) {
        ptr = ptr0 + 150*ii;
        for(int jj=0; jj<75; jj++) {
            ptr_sum[2*jj] += ptr[2*jj];
            ptr_sum[2*jj+1] += ptr[2*jj+1];
        }
    }
    int32_t re, im;
    float re_c, im_c;
    float sum_re = 0.0;
    float sum_im = 0.0;
    float pwr = 0;
    // float sum_I2 = 0, sum_Q2 = 0;

    int nPtsPerCycle = 75;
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
        pwr += re_c * re_c + im_c * im_c;
    }
    pwr = pwr/(nPtsPerCycle*1500);
    hw_iq_post();
    return pwr;
}

void bt_cbank_cali(uint16_t channel)
{
    int i_peak = 0;
    int j_peak = 0;
    int i_tmp = 0;
    int j_tmp = 0;
    int c_sclar = 8;
    uint16_t val_u16;
    uint32_t val_u32;
    int i_mid = 16;
    int j_mid = 16;
    float pwr_tmp = 0;
    float pwr_peak = 0;
    static const uint32_t reg_c_pa = 0x10fd;
    static const uint32_t reg_c_pad = 0x10fe;
    static const uint32_t reg_c_tmx = 0x1102;

    val_u32 = BTDIGITAL_REG(DPD_TX_GAIN_DR);
    val_u32 |=  (0x1 << 30);
    val_u32 &= ~(0x3ff << 20);
    val_u32 |=  (0x100 << 20);
    BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, val_u32);//tx gain dr on

    for (int cnt = 0; cnt < 4; cnt++) {
        for (int i = 0; i < 4; i++) {
            i_tmp = c_sclar * i + c_sclar/2 - 2 * c_sclar + i_mid;
            if(i_tmp < 0){
                i_tmp = 0;
            }
            if(i_tmp > 31){
                i_tmp = 31;
            }
            btdrv_read_rf_reg(reg_c_pa, &val_u16);
            val_u16 &= ~(0x1f << 0);
            val_u16 |=  ((i_tmp & 0x1f) << 0);
            btdrv_write_rf_reg(reg_c_pa, val_u16);
            for(int j = 0; j<4; j++)
            {
                j_tmp = c_sclar * j + c_sclar/2 - 2 * c_sclar + j_mid;
                if(j_tmp < 0){
                    j_tmp = 0;
                }
                if(j_tmp > 31){
                    j_tmp = 31;
                }
                btdrv_read_rf_reg(reg_c_pad, &val_u16);
                val_u16 &= ~(0x1f << 8);
                val_u16 |=  ((j_tmp & 0x1f) << 8);
                btdrv_write_rf_reg(reg_c_pad, val_u16);
                pwr_tmp = singletone_pwr_cal(channel);
            #if CBANK_DEBUG
                btdrv_delay(1);
                TRACE(1,"i_tmp = %d, j_tmp=%d, pwr_tmp = %d", i_tmp, j_tmp, (int)round(pwr_tmp));
            #endif
                if(pwr_tmp > pwr_peak)
                {
                    pwr_peak = pwr_tmp;
                    i_peak = i_tmp;
                    j_peak = j_tmp;
                }
            }
        }
        i_mid = i_peak;
        j_mid = j_peak;
        if(c_sclar == 2){
        #if CBANK_DEBUG
            btdrv_delay(1);
            TRACE(1,"step1,i_peak = %d, j_peak=%d, pwr_peak = %d", i_peak, j_peak, (int)round(pwr_peak));
        #endif
            btdrv_read_rf_reg(reg_c_pa, &val_u16);
            val_u16 &= ~(0x1f << 0);
            val_u16 |=  ((i_peak & 0x1f) << 0);
            btdrv_write_rf_reg(reg_c_pa, val_u16);

            btdrv_read_rf_reg(reg_c_pad, &val_u16);
            val_u16 &= ~(0x1f << 8);
            val_u16 |=  ((j_peak & 0x1f) << 8);
            btdrv_write_rf_reg(reg_c_pad, val_u16);
            break;
        }
        c_sclar = c_sclar/4;
    }
    i_tmp = j_tmp = 0;
    i_peak = j_peak = 0;
    pwr_tmp = pwr_peak = 0;
    i_mid = j_mid =16;
    c_sclar = 8;

    for (int cnt = 0; cnt < 4; cnt++) {
        for (int i = 0; i < 4; i++) {
            i_tmp = c_sclar * i + c_sclar/2 - 2 * c_sclar + i_mid;
            if(i_tmp < 0){
                i_tmp = 0;
            }
            if(i_tmp > 31){
                i_tmp = 31;
            }
            btdrv_read_rf_reg(reg_c_pad, &val_u16);
            val_u16 &= ~(0x1f << 3);
            val_u16 |=  ((i_tmp & 0x1f) << 3);
            btdrv_write_rf_reg(reg_c_pad, val_u16);
            for(int j = 0; j<4; j++)
            {
                j_tmp = c_sclar * j + c_sclar/2 - 2 * c_sclar + j_mid;
                if(j_tmp < 0){
                    j_tmp = 0;
                }
                if(j_tmp > 31){
                    j_tmp = 31;
                }
                btdrv_read_rf_reg(reg_c_tmx, &val_u16);
                val_u16 &= ~(0x1f << 0);
                val_u16 |=  ((j_tmp & 0x1f) << 0);
                btdrv_write_rf_reg(reg_c_tmx, val_u16);
                pwr_tmp = singletone_pwr_cal(channel);
            #if CBANK_DEBUG
                btdrv_delay(1);
                TRACE(1,"i_tmp = %d, j_tmp=%d, pwr_tmp = %d", i_tmp, j_tmp, (int)round(pwr_tmp));
            #endif
                if(pwr_tmp > pwr_peak)
                {
                    pwr_peak = pwr_tmp;
                    i_peak = i_tmp;
                    j_peak = j_tmp;
                }
            }
        }
        i_mid = i_peak;
        j_mid = j_peak;
        if(c_sclar == 2){
        #if CBANK_DEBUG
            btdrv_delay(1);
            TRACE(1,"step2, i_peak = %d, j_peak=%d, pwr_peak = %d", i_peak, j_peak, (int)round(pwr_peak));
        #endif
            btdrv_read_rf_reg(reg_c_pad, &val_u16);
            val_u16 &= ~(0x1f << 3);
            val_u16 |=  ((i_peak & 0x1f) << 3);
            btdrv_write_rf_reg(reg_c_pad, val_u16);

            btdrv_read_rf_reg(reg_c_tmx, &val_u16);
            val_u16 &= ~(0x1f << 0);
            val_u16 |=  ((j_peak & 0x1f) << 0);
            btdrv_write_rf_reg(reg_c_tmx, val_u16);
            break;
        }
        c_sclar = c_sclar/4;
    }
    val_u32 = BTDIGITAL_REG(DPD_TX_GAIN_DR);
    val_u32 &= ~(0x1 << 30);
    val_u32 &= ~(0x3ff << 20);
    val_u32 |=  (0x200 << 20);
    BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, val_u32);//tx gain dr on
}

static float compress_access_dB(void)
{
    uint32_t tx_gain_tmp;
    uint32_t val_u32;
    float pwr1, pwr2;
    float compress_dB;
    tx_gain_tmp = BTDIGITAL_REG(DPD_TX_GAIN_DR);

    val_u32 = BTDIGITAL_REG(DPD_TX_GAIN_DR);
    val_u32 |=  (0x1 << 30);
    val_u32 &= ~(0x3ff << 20);
    val_u32 |=  (0x200 << 20);
    BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, val_u32);//tx gain dr on

    pwr1 = singletone_pwr_cal(39);
    val_u32 = BTDIGITAL_REG(DPD_TX_GAIN_DR);
    val_u32 |=  (0x1 << 30);
    val_u32 &= ~(0x3ff << 20);
    val_u32 |=  (0x100 << 20);
    BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, val_u32);//tx gain dr on

    pwr2 = singletone_pwr_cal(39);
#if PWR_CALI_DEBUG
    TRACE(1,"pwr1 = %d, pwr2 = %d", (int)round(pwr1), (int)round(pwr2));
#endif
    BTDIGITAL_REG_WR(DPD_TX_GAIN_DR, tx_gain_tmp);//tx gain dr on
    compress_dB = 6 - 10 * ((float)log10(pwr1 * 1.0 / pwr2));
    return compress_dB;
}

void bt_compress_cali(void)
{
    int16_t gain_pre = 0;
    int16_t gain_tmp = 0;
    int16_t gain_defalut = 0;
    int16_t gain_fnl;
    uint16_t flag_pre = 0;
    uint16_t flag_tmp = 0;
    uint16_t val_u16;
    int16_t step = 8;
    float comp_dB_tmp = 0;
    float comp_dB_target = 2;
    float comp_dB_pre = 0;

    gain_tmp = 40;
    btdrv_read_rf_reg(0x11BB, &val_u16);
    gain_defalut = (val_u16 >> 3)&(0x1ff);
    gain_fnl = gain_defalut;
    TX_PWR_MAX_GAIN0 = gain_defalut;

    for (int iter_cnt = 0; iter_cnt < 30; iter_cnt++) {

        btdrv_read_rf_reg(0x11BB, &val_u16);
        val_u16 &= ~(0x1ff << 3);
        val_u16 |=  ((gain_tmp & 0x1ff) << 3);
        btdrv_write_rf_reg(0x11BB, val_u16);

        comp_dB_tmp = compress_access_dB();
#if PWR_CALI_DEBUG
        TRACE(1,"dac_res = %d, compress_access_dB = %d", gain_tmp, (int)round(comp_dB_tmp*1000.0));
#endif
        flag_tmp = (comp_dB_tmp >= comp_dB_target)? 1 : 0;

        if(iter_cnt == 0){
            flag_pre = flag_tmp;
        }

        if((comp_dB_tmp > comp_dB_target - 0.05) &&  (comp_dB_tmp < comp_dB_target + 0.05)){
            gain_fnl = gain_tmp;
            btdrv_delay(1);
            TRACE(1,"dac_res_fnl = %d", gain_fnl);
            break;
        }

        if(step == 1 && (comp_dB_tmp < comp_dB_target - 0.05) &&  (comp_dB_tmp < comp_dB_target + 0.05)){
            gain_fnl = fabs(comp_dB_tmp - comp_dB_target) < fabs(comp_dB_pre - comp_dB_target) ? gain_tmp : gain_pre;
            btdrv_delay(1);
            TRACE(1,"dac_res_fnl = %d, find_1dB mismatch", gain_fnl);
            break;
        }

        if(flag_tmp != flag_pre){
            step = step/2;
        }

        gain_pre = gain_tmp;
        comp_dB_pre = comp_dB_tmp;
        flag_pre = flag_tmp;

        if(flag_tmp)
        {
            gain_tmp = gain_tmp + step;
        }
        else{
            gain_tmp = gain_tmp - step;
        }

        if(gain_tmp <= 0){
            btdrv_delay(1);
            TRACE(1,"compress cali error!");
            gain_fnl = gain_defalut;
            break;
        }
    }

    btdrv_read_rf_reg(0x11BB, &val_u16);
    val_u16 &= ~(0x1ff << 3);
    val_u16 |=  ((gain_fnl & 0x1ff) << 3);
    btdrv_write_rf_reg(0x11BB, val_u16);

}

void dc_iq_calib_1607(void)
{
    uint32_t time_start = hal_sys_timer_get();
    uint16_t c_channel = 39;
    BT_DRV_TRACE(1,"################dc_iq_calib_1607 start");

    dpdloop_pre();
    dpdloop_rf_set();
    bt_cbank_cali(c_channel);
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    BT_DRV_TRACE(1,"bt compress cali skip");
#else
    bt_compress_cali();
#endif
    bt_dc_cali(BAND_2G);
    TRACE(1,"store dc cali comp value = %d, %d", dc_comp_val[0], dc_comp_val[1]);
#ifndef DPD_ONCHIP_CAL
    bt_iq_cali(1,BAND_2G);
    bt_iq_cali(0,BAND_2G);//iq cali 2nd
    bt_iq_cali(0,BAND_2G);//iq cali 3rd
    bt_iq_cali(0,BAND_2G);//iq cali 4th
    bt_iq_cali(0,BAND_2G);//iq cali 5th

    TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val[0], iq_comp_val[1]);
#endif
    BT_DRV_TRACE(1,"-------------------dc_iq_calib_1607 end");

    dpdloop_post();
    BT_DRV_TRACE(1,"use time: %d ms", __TICKS_TO_MS(hal_sys_timer_get()-time_start));
}

int dac_res_val_dB_get(uint16_t dac_ors_val)
{
    uint16_t tbl_size;
    int dac_ors_dB = 0;
    tbl_size = sizeof(TPC_DACRES_DB)/sizeof(TPC_DACRES_DB[0]);
    for(int i=1; i< tbl_size; i++){
        if(TPC_DACRES_DB[i][1] > dac_ors_val){
            if((TPC_DACRES_DB[i][1]-dac_ors_val) > (dac_ors_val-TPC_DACRES_DB[i-1][1])){
                dac_ors_dB = i-1;
            }
            else{
                dac_ors_dB = i;
            }
            break;
        }
    }
    return(dac_ors_dB);
}

void tpc_giantbl_set(void)
{
    uint16_t val_u16;
    uint16_t tpc_lv_max = 7;
    uint16_t dac_gain_ini = 0;
    uint16_t dac_gain_cal = 0;
    int dac_gain_dB_ini = 0;
    int dac_gain_dB_cal = 0;
    int dac_dB_gap = 0;
    uint16_t bt_tx_gain_addr_0 = 0x11B8;
    uint16_t ble_tx_gain_addr_0 = 0x1190;
    dac_gain_ini = TX_PWR_MAX_GAIN0;
    btdrv_read_rf_reg(0x11BB , &val_u16);
    dac_gain_cal = (val_u16 >> 3)&(0x1ff);
    if(TX_PWR_MAX_GAIN0 == 0)
    {
        TRACE(1,"tpc giantbl set error");
        dac_gain_ini = dac_gain_cal;
    }
    dac_dB_gap = dac_res_val_dB_get(dac_gain_cal) - dac_res_val_dB_get(dac_gain_ini);

#if PWR_CALI_DEBUG
    TRACE(1,"dac_ini = %d , dac_cal = %d, dac_dB_gap = %d", dac_gain_ini, dac_gain_cal, dac_dB_gap);
#endif

    for(int i=0; i< tpc_lv_max; i++){
        //bt tpc
        btdrv_read_rf_reg((bt_tx_gain_addr_0 + i), &val_u16);
#if PWR_CALI_DEBUG
        TRACE(1,"pwr_i = %d, bt txgain0 = %x", i, val_u16);
#endif

        dac_gain_ini = (val_u16 >> 3)&(0x1ff);
        dac_gain_dB_ini = dac_res_val_dB_get(dac_gain_ini);
        if(i < tpc_lv_max-1){
        dac_gain_dB_cal = dac_gain_dB_ini + dac_dB_gap;
        }
        else{
        dac_gain_dB_cal = dac_gain_dB_ini;
        }
        if(dac_gain_dB_cal < 0){
            dac_gain_dB_cal = 0;
        }
        if(dac_gain_dB_cal > 100){
            dac_gain_dB_cal = 100;
        }
        dac_gain_cal = TPC_DACRES_DB[dac_gain_dB_cal][1];
        bt_drv_bt_dac_res_set(i, dac_gain_cal);

#if PWR_CALI_DEBUG
        btdrv_read_rf_reg((bt_tx_gain_addr_0 + i), &val_u16);
        TRACE(1,"pwr_i = %d, bt txgain0 = %x", i, val_u16);
#endif
    //ble tpc
        btdrv_read_rf_reg((ble_tx_gain_addr_0 + i), &val_u16);

#if PWR_CALI_DEBUG
        TRACE(1,"pwr_i = %d, ble txgain0 = %x", i, val_u16);
#endif

        dac_gain_ini = (val_u16 >> 3)&(0x1ff);
        dac_gain_dB_ini = dac_res_val_dB_get(dac_gain_ini);
        dac_gain_dB_cal = dac_gain_dB_ini + dac_dB_gap;
        if(dac_gain_dB_cal < 0){
            dac_gain_dB_cal = 0;
        }
        if(dac_gain_dB_cal > 100){
            dac_gain_dB_cal = 100;
        }
        dac_gain_cal = TPC_DACRES_DB[dac_gain_dB_cal][1];
        bt_drv_ble_dac_res_set(i, dac_gain_cal);
#if PWR_CALI_DEBUG
        btdrv_read_rf_reg((ble_tx_gain_addr_0 + i), &val_u16);
        TRACE(1,"pwr_i = %d, ble txgain0 = %x", i, val_u16);
#endif
    }
}

#ifdef DPD_ONCHIP_CAL
void bt_dpd_cali(void)
{
    uint16_t val_u16;

    dpdloop_pre();
    dpdloop_rf_set();
#if (BT_VPA_CFG_TYPE == BT_VPA_COEX_MODE_HIGH_PWEF_MODE)
    TRACE(1,"2720w tx cali, skip dpd cali");
#else
    hw_iq_pre();
    bt_rf_dpd_memtx_rxdump(0, 1);
    sw_dpd_cali_2g();
    hw_iq_post();
#endif
    bt_iq_cali(1,BAND_2G);
    bt_iq_cali(0,BAND_2G);//iq cali 2nd
    bt_iq_cali(0,BAND_2G);//iq cali 3rd
    bt_iq_cali(0,BAND_2G);//iq cali 4th
    bt_iq_cali(0,BAND_2G);//iq cali 5th
    TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val[0], iq_comp_val[1]);
#if DPD_CALI_DEBUG
    hw_iq_pre();
    bt_rf_dpd_memtx_rxdump(0, 1);
    hw_iq_post();
#endif

    btdrv_read_rf_reg(0x11B1, &val_u16);
    val_u16 &= ~(0x1 << 15);
    btdrv_write_rf_reg(0x11B1, val_u16);//bt_o_dpd_en_off

    btdrv_read_rf_reg(0x11B2, &val_u16);
    val_u16 &= ~(0x1 << 0);
    btdrv_write_rf_reg(0x11B2, val_u16);//bt_o_dpd_en_off

    dpdloop_post();
    TRACE(1,"bt dpd cali complete!");
}
#endif
#endif
#endif

#ifdef TX_IQ_CAL_5G
static uint32_t dpd_dig_reg_back_5g[][2] =
{
    {BESMDM_RX_IQ_SWAP_ADDR, 0},
    {BESMDM_RX_ADC_ADDR, 0},
    {CFG_BT_TEST_TX_END_ADDR, 0},
    {BESMDM_IQIMB2_ADDR, 0},
    {BESMDM_AM_PM_DELAY_TIME_ADDR, 0},
    {BESMDM_TX_DFE_MODE_ADDR, 0},
    {BESMDM_GSG_DHPI_NOM_ADDR,0},
    {0xd022175c,0},
    {0xd0221760,0},
    {0x40086064,0},
};

static uint16_t dpd_reg_back_5g[][2] =
{
    {0x0010, 0},
    {0x0011, 0},
    {0x10F6, 0},
    {0x10F7, 0},
    {0x10F8, 0},
    {0x00E8, 0},
    {0x1036, 0},
    {0x00e9, 0},
    {0x1111, 0},
};

static void dpdloop_pre_5g(void)
{
    uint16_t tbl_size;
    uint16_t i;
    tbl_size = sizeof(dpd_reg_back_5g) / sizeof(dpd_reg_back_5g[0]);
    for (i = 0; i < tbl_size; i++) {
        btdrv_read_rf_reg(dpd_reg_back_5g[i][0], &dpd_reg_back_5g[i][1]);
    }
    tbl_size = sizeof(dpd_dig_reg_back_5g) / sizeof(dpd_dig_reg_back_5g[0]);
    for (i = 0; i < tbl_size; i++) {
        dpd_dig_reg_back_5g[i][1] = BTDIGITAL_REG(dpd_dig_reg_back_5g[i][0]);
    }
}

static void dpdloop_post_5g(void)
{
    uint16_t tbl_size;
    uint16_t i;
    tbl_size = sizeof(dpd_reg_back_5g) / sizeof(dpd_reg_back_5g[0]);
    for (i = 0; i < tbl_size; i++){
        btdrv_write_rf_reg(dpd_reg_back_5g[i][0], dpd_reg_back_5g[i][1]);
    }
    tbl_size = sizeof(dpd_dig_reg_back_5g) / sizeof(dpd_dig_reg_back_5g[0]);
    for (i = 0; i < tbl_size; i++){
        BTDIGITAL_REG_WR(dpd_dig_reg_back_5g[i][0], dpd_dig_reg_back_5g[i][1]);
    }
}

static void dpdloop_rf_set_5g(void)
{
    //dpd config
    //adc ini RF
    uint16_t val_u16;
    uint32_t val_u32;
    btdrv_write_rf_reg(0x0010, 0x0C03);//dr i2v adc on
    btdrv_write_rf_reg(0x0011, 0x3880);//dr trx switch & lna off

    btdrv_read_rf_reg(0x10F6, &val_u16);
    val_u16 &= ~(0x1 << 15);
    btdrv_write_rf_reg(0x10F6, val_u16);//dpd 2g off

    btdrv_write_rf_reg(0x10F7, 0x1629);//dr dpd cap
    btdrv_write_rf_reg(0x10F8, 0x9C22);//dr dpd bias
    btdrv_write_rf_reg(0x00E8, 0x2f36);//dr rx gain

    btdrv_read_rf_reg(0x1036, &val_u16);
    val_u16 &= ~(0x1ff << 5);
    val_u16 |=  (0x161 << 5);
    btdrv_write_rf_reg(0x1036, val_u16);//bt_i2v_ap

    btdrv_read_rf_reg(0x00e9, &val_u16);
    val_u16 &= ~(0xf << 0);
    val_u16 |=  (0x9 << 0);
    btdrv_write_rf_reg(0x00e9, val_u16);//reg_bt_i2v_op_stb_dr

    val_u32 = BTDIGITAL_REG(BESMDM_GSG_DHPI_NOM_ADDR);
    val_u32 &= ~(0x7f << 0);
    val_u32 |=  (0x1 << 0);
    BTDIGITAL_REG_WR(BESMDM_GSG_DHPI_NOM_ADDR, val_u32);//tx on frq 160k

    BTDIGITAL_REG_WR(0xd022175c, 0xf9180303);
    BTDIGITAL_REG_WR(0xd0221760, 0x8d003732);

    val_u32 = BTDIGITAL_REG(0x40086064);
    val_u32 &= ~(0x7 << 12);
    val_u32 |=  (0x5 << 12);
    BTDIGITAL_REG_WR(0x40086064, val_u32);

    BTDIGITAL_REG_WR(BESMDM_IQMCNTL_ADDR_CT_ADDR, 0x50000000);

}

void dc_iq_calib_1607_5g(void)
{
    uint32_t time_start = hal_sys_timer_get();
    BT_DRV_TRACE(1,"################dc_iq_calib_1607 5g start");

    dpdloop_pre_5g();
    dpdloop_rf_set_5g();
    bt_dc_cali(BAND_5G);
    TRACE(1,"store dc cali comp value = %d, %d", dc_comp_val_5g[0], dc_comp_val_5g[1]);

    bt_iq_cali(1,BAND_5G);
    bt_iq_cali(0,BAND_5G);//iq cali 2nd
    bt_iq_cali(0,BAND_5G);//iq cali 3rd

    TRACE(1,"store iq cali comp value = %d, %d", iq_comp_val[0], iq_comp_val[1]);
    BT_DRV_TRACE(1,"-------------------dc_iq_calib_1607 5g end");

    dpdloop_post_5g();
    BT_DRV_TRACE(1,"use time: %d ms", __TICKS_TO_MS(hal_sys_timer_get()-time_start));
}
#endif

#ifdef DPD_ONCHIP_CAL_5G
void bt_dpd_cali_5g(void)
{
    uint16_t val_u16;
    uint16_t val_u32;
    dpdloop_pre_5g();
    dpdloop_rf_set_5g();

    hw_iq_pre();
    bt_rf_dpd_memtx_rxdump(1, 0);
    sw_dpd_cali_2g();
    hw_iq_post();
    val_u32 = BTDIGITAL_REG(DPD_DPD_EN);
    val_u32 &= ~(1 << 0);
    val_u32 &= ~(1 << 3);
    val_u32 |=  (1 << 6);//am dpd en
    val_u32 |=  (1 << 7);//pm dpd en
    BTDIGITAL_REG_WR(DPD_DPD_EN, val_u32);

#if DPD_CALI_DEBUG
    hw_iq_pre();
    btdrv_read_rf_reg(0x11b1, &val_u16);
    TRACE(1,"0x11b1= 0x%x", (uint32_t)val_u16);
    btdrv_read_rf_reg(0x11b2, &val_u16);
    TRACE(1,"0x11b2= 0x%x", (uint32_t)val_u16);
    bt_rf_dpd_memtx_rxdump(1, 0);
    hw_iq_post();
#endif

    btdrv_read_rf_reg(0x11B1, &val_u16);
    val_u16 &= ~(0x1 << 15);
    btdrv_write_rf_reg(0x11B1, val_u16);//bt_o_dpd_en_off

    btdrv_read_rf_reg(0x11B2, &val_u16);
    val_u16 &= ~(0x1 << 0);
    btdrv_write_rf_reg(0x11B2, val_u16);//bt_o_dpd_en_off

    dpdloop_post_5g();
    TRACE(1,"bt dpd cali complete!");
}
#endif
