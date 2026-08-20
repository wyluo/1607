/***************************************************************************
 *
 * Copyright 2022-2023 BES.
 * All rights reserved. All unpublished rights reserved.
 *
 * No part of this work may be used or reproduced in any form or by any
 * means, or stored in a database or retrieval system, without prior written
 * permission of BES.
 *
 * Use of this work is governed by a license granted by BES.
 * This work contains confidential and proprietary information of
 * BES. which is protected by copyright, trade secret,
 * trademark and other intellectual property rights.
 *
 ****************************************************************************/
#include "capsensor_algorithm.h"
#include "hal_trace.h"
#include "string.h"
#include "stdlib.h"
#include "math.h"
#include "hal_timer.h"
#include "capsensor_driver.h"

#define CAP_TICKS_TO_MS(tick)    TICKS_TO_MS(tick)
#define SLIDE_BUF_LEN            10

enum CAPSENSOR_USER_T {
    capsensor_user_slide_ch0 = (1 << 0),
    capsensor_user_slide_ch1 = (1 << 1),
    capsensor_user_slide_ch2 = (1 << 2),
};
static enum CAPSENSOR_USER_T capsensor_common_map = 0;

static uint64_t key_state_pressed_timer_start[CAP_USED_TOUCH_NUM] = {0};
static uint64_t key_state_pressed_timer_stop[CAP_USED_TOUCH_NUM] = {0};
static uint8_t slide_flag = 0;
static uint8_t slide_center_flag = 0;
static float slide_buff[CAP_USED_TOUCH_NUM][SLIDE_BUF_LEN] = {0};
static float slide_buff_max[CAP_USED_TOUCH_NUM] = {0};
static float slide_front_buff[CAP_USED_TOUCH_NUM][SLIDE_BUF_LEN*2] = { 0 };
static float slide_last_buff[CAP_USED_TOUCH_NUM][SLIDE_BUF_LEN*2] = { 0 };
static float slide_moment_t1[CAP_USED_TOUCH_NUM] = {0};
static float slide_moment_t2[CAP_USED_TOUCH_NUM] = {0};
static signed int pressed_flag_index[CAP_USED_TOUCH_NUM] = { 0 };
static signed int keyup_flag_index[CAP_USED_TOUCH_NUM] = { 0 };
static signed int c2_delta_index[CAP_USED_TOUCH_NUM] = { 0 };
static signed int c4_delta_index[CAP_USED_TOUCH_NUM] = { 0 };
static bool pitch_formula_Di[CAP_USED_TOUCH_NUM] = { 0 };
static bool pitch_formula_Di_key_up[CAP_USED_TOUCH_NUM] = { 0 };

// Global variables
static bool click_up_flag[CAP_USED_TOUCH_NUM] = {0};
static bool reset_flag[CAP_USED_TOUCH_NUM] = {true};
struct cap_state_t cap_state[CAP_USED_TOUCH_NUM] = {0};
static uint8_t touch_data_index[CAP_USED_TOUCH_NUM] = {0};         //touch channel
static float touch_diffKr[CAP_USED_TOUCH_NUM] = {1.0f};
static int touch_diff[CAP_USED_TOUCH_NUM] = {0};
/* ===================== Local Function declaration ===================== */
/* calculate key value */
static uint8_t key_driver(int xin, float dc, uint8_t pre_state, uint8_t channels, uint64_t * timer_start, uint64_t * timer_stop);

#define    CAP_DETECT_BUF_LEN      8
#define    CAP_DETECT_AVE_N        6
#define    SAMP_DIFF_BUF_LEN       40
#define    CALCULATE_DATA_LENGTH   4
#define    CUR_OFFSET_BUF_LENGTH   5
#define    MIDDLE_OFFSET_BUF_LENGTH   21
#define    MIN_BUF_LEN             4

#if (CHIP_CAPSENSOR_VER > 0)
static float u_ref=0.02f;
#else
static float u_ref=0.15f;
#endif
static bool calculate_flag = true;
static uint8_t wear_data_index[CAP_USED_WEAR_NUM] = {0,1,2,3}; //detect channel: 0,1 //ref channel: 2,3
static int offset[CAP_DETECT_WEAR_NUM] = {0};
static int factory_offset[CAP_DETECT_WEAR_NUM] = {0};
static int learn_offset[CAP_DETECT_WEAR_NUM] = {0};
static int offset0_cur = 0;
static int offset1_cur = 0;
static int ear_state = 0;
static int in_box_state = 0;
static int samp_diff[CAP_DETECT_WEAR_NUM] = {0};
static float wear_diffKr[CAP_DETECT_WEAR_NUM] = {1.0f, 1.0f};
static int max_offset[CAP_DETECT_WEAR_NUM] = {0};
static int box_offset[CAP_DETECT_WEAR_NUM] = {0};
static int box_close_count = 0;
static int sensor0_wait_count = 0;
static int sensor1_wait_count = 0;
static int sensor0_off_count = 0;
static bool max_offset_set_flag = true;

static int sensor1_off_count = 0;
static bool sensor0_offear = false;
static bool sensor1_offear = false;
static bool offset0_learn_flag = false;
static bool offset1_learn_flag = false;
static float twopad_offear_kr[CAP_DETECT_WEAR_NUM] = {1.0f, 1.0f};

static uint8_t on_ear_delay_enable = 0;
static int mse_len=6;
static float scale_coef1=1.2f;
static int on_ear_delay_count1=0;
static int on_ear_delay_flag=0;
static uint8_t ear_wait_state = 0;

static uint64_t sample_cnt[CAP_USED_WEAR_NUM] = {0};

// signed int sample_cnt_get(uint8_t channels) {
//     assert(channels < CAP_USED_WEAR_NUM);
//     return sample_cnt[channels];
// }
static int cnt_gap_time = 0;
// static uint8_t two_ch_slide_thre = 3;
// static uint8_t three_ch_slide_thre = 5;

static float finger_pos = 0;

#define SLIDE_GAP_METHOD
#define SLIDE_VAR_METHOD

#ifdef SLIDE_VAR_METHOD
#define pos_var_thre 50
//var method
static float pos_former_var = 0;
static float pos_var_value = 0;
static float pos_mean_value = 0;
static float pos_count_value = 0;
#endif

static float finger_press_pos = 0;
static bool pos_judge_slide = false;
static bool current_pos_flag = true;
static float pos_data[CAP_USED_WEAR_NUM] = {0};

static uint16_t ms_per_cnt = 15;
#define pitch 30
static int8_t chan_long_press_flag       = -1;

#ifdef SLIDE_GAP_METHOD
static float pos_max_val = 0;
static float pos_min_val = 0;
static float pos_former_max_val = 0;
static float pos_former_min_val = 0;
static bool first_data_flag = true;
static int max_cnt = 0;
static int min_cnt = 0;
static int total_cnt = 0;
static float pos_gap_thre = 15;
#endif

#ifdef SLIDE_VAR_METHOD
static void welford_update_var(float currVal) {
    pos_count_value++;
    float delta = currVal - pos_mean_value;
    pos_mean_value += delta / pos_count_value;
    float delta2 = currVal - pos_mean_value;
    pos_var_value += delta * delta2;

    return;
}
#endif

static float swipe_distance = 0;
float capsensor_get_swipe_distance(void)
{
    return swipe_distance;
}

static bool slide_status_wait_release = false;

static inline float cal_finger_pos(float *data) {

    float data_v0 = data[0] > 0 ? 0 : data[0];
    float data_v1 = data[1] > 0 ? 0 : data[1];
    float data_v2 = data[2] > 0 ? 0 : data[2];

    float sum_of_data = data_v0 + data_v1 + data_v2;

    if (sum_of_data < 0) {
        return (data_v1 + data_v2 + data_v2) / sum_of_data * pitch;
    } else {
        return -1;
    }

}

static inline int cal_time_gap_for_cnt(int start_cnt, int stop_cnt) {
    return (stop_cnt - start_cnt) * ms_per_cnt;
}

void capsensor_get_ear_state(int* m_ear_state)
{
    *m_ear_state = ear_state;
}

void capsensor_get_offset_learn_flag(int* m_offset0_learn_flag, int* m_offset1_learn_flag)
{
    *m_offset0_learn_flag = offset0_learn_flag;
    *m_offset1_learn_flag = offset1_learn_flag;
}

void capsensor_set_factory_offset(int m_factory_offset0, int m_factory_offset1)
{
    factory_offset[0] = m_factory_offset0;
    factory_offset[1] = m_factory_offset1;
}

void capsensor_set_learn_offset(int m_learn_offset0, int m_learn_offset1)
{
    learn_offset[0] = m_learn_offset0;
    learn_offset[1] = m_learn_offset1;
}

void capsensor_get_learn_offset(int* m_learn_offset0, int* m_learn_offset1)
{
    *m_learn_offset0 = learn_offset[0];
    *m_learn_offset1 = learn_offset[1];
}

void capsensor_set_offset(int m_offset0, int m_offset1)
{
    if(m_offset0 == 0 || m_offset1 == 0)
    {
        calculate_flag = true;
    }
    offset[0] = m_offset0;
    offset[1] = m_offset1;
}

void capsensor_set_twopad_offear_kr(float m_twopad_offear_kr0, float m_twopad_offear_kr1)
{
    twopad_offear_kr[0] = m_twopad_offear_kr0;
    twopad_offear_kr[1] = m_twopad_offear_kr1;
}

void capsensor_set_wear_diffkr(float m_wear_diffKr0, float m_wear_diffKr1)
{
    wear_diffKr[0] = m_wear_diffKr0;
    wear_diffKr[1] = m_wear_diffKr1;
}

void capsensor_get_max_offset(int* m_max_offset0, int* m_max_offset1)
{
    *m_max_offset0 = max_offset[0];
    *m_max_offset1 = max_offset[1];
}

void capsensor_set_max_offset(int m_max_offset0_set, int m_max_offset1_set, bool m_max_offset_set_flag)
{
    max_offset[0] = m_max_offset0_set;
    max_offset[1] = m_max_offset1_set;
    max_offset_set_flag = m_max_offset_set_flag;
}

void capsensor_get_box_offset(int* m_box_offset0, int* m_box_offset1)
{
    *m_box_offset0 = box_offset[0];
    *m_box_offset1 = box_offset[1];
}

void capsensor_get_diff(int* m_wear_diff0, int* m_wear_diff1, int* m_touch_diff0, int* m_touch_diff1, int* m_touch_diff2)
{
    *m_wear_diff0 = (int)(samp_diff[0] * wear_diffKr[0]);
    *m_wear_diff1 = (int)(samp_diff[1] * wear_diffKr[1]);
    *m_touch_diff0 = (int)touch_diff[0];
    *m_touch_diff1 = (int)touch_diff[1];
    *m_touch_diff2 = (int)touch_diff[2];
}

void capsensor_set_box_state(int m_in_box_state)
{
    in_box_state = m_in_box_state;
}

void capsensor_get_box_state(int* m_in_box_state)
{
    *m_in_box_state = in_box_state;
}

void capsensor_set_calculate_flag(bool m_calculate_flag)
{
    calculate_flag = m_calculate_flag;
}

void capsensor_set_on_ear_delay_flag(bool m_on_ear_delay_flag)
{
    on_ear_delay_enable = m_on_ear_delay_flag;
}

void capsensor_get_app_para(int* m_offset0, int* m_offset1, int* m_offset0_cur, int* m_offset1_cur, int* m_ear_state)
{
    *m_offset0 = offset[0];
    *m_offset1 = offset[1];
    *m_offset0_cur = offset0_cur;
    *m_offset1_cur = offset1_cur;
    *m_ear_state = ear_state;
}

static int rootcase0 = 0;
static int rootcase1 = 0;
void capsensor_get_offset_learn_rootcase(int* m_rootcase0, int* m_rootcase1)
{
    *m_rootcase0 = rootcase0;
    *m_rootcase1 = rootcase1;
}

static int offear_rootcase = 0;
void capsensor_get_offear_rootcase(int* m_offear_rootcase)
{
    *m_offear_rootcase = offear_rootcase;
}

/***************************************************************************
 * @brief calcuate offset processing function
 *
 * @param data pointer of data
 * @param flag the flag of offset
 * @param count calculate count
 * @param offset pointer of data
 * @param cap_detect pointer of data
 * @param cap_ref pointer of data
 * @return bool true is calcuate successfully.
 ***************************************************************************/
static bool calculate_offset_value(uint32_t *data, bool flag, int16_t count, int * offset,  int *cap_detect, int *cap_ref)
{
    bool ret_val = false;
    static uint16_t cal_count = 0;   // calculate count.
    int16_t cal_count_max = count;   // calculate count max.
    int offset_val[CAP_DETECT_WEAR_NUM] = {0};
    static int offset_val_sum[CAP_DETECT_WEAR_NUM] = {0};

    if (flag == false) {
        cal_count = 0;
        memset(offset_val_sum, 0, sizeof(offset_val_sum));
        return ret_val;
    }

    for (uint8_t i = 0; i < CAP_DETECT_WEAR_NUM; i++) {
        offset_val[i] = (data[wear_data_index[i+2]] - data[wear_data_index[i]]); //offset:2-0 , 3-1
        cap_ref[i] = cap_ref[i] + data[wear_data_index[i+2]];       //ref:2 3
        cap_detect[i] = cap_detect[i] + data[wear_data_index[i]];   //det:0 1
        offset_val_sum[i] += offset_val[i];
    }

    // calculate offset value.
    if (flag == true) {
        cal_count++;
        if (cal_count >= cal_count_max) {
            offset[0] = offset_val_sum[0] / (cal_count);
            offset[1] = offset_val_sum[1] / (cal_count);

            cap_ref[0]=cap_ref[0]/(cal_count);
            cap_ref[1]=cap_ref[1]/(cal_count);

            cap_detect[0]=cap_detect[0]/(cal_count);
            cap_detect[1]=cap_detect[1]/(cal_count);

            cal_count = 0;
            memset(offset_val_sum,0,sizeof(offset_val_sum));
            ret_val   = true;
            CAPSENSOR_TRACE(0, "offset[0]=%d,  offset[1]=%d", (offset[0]), (offset[1]));
        }
    }
    return ret_val;
}

/***************************************************************************
 * @brief adc data calcuate processing function
 *
 * @param data pointer of data
 * @param len data len
 * @param ch_data_sum pointer of data
 * @return int none
 ***************************************************************************/
int calcuate_ch_adc_sum(struct capsensor_sample_data * data, int ch_num, uint32_t *ch_data_sum, int len)
{
    uint8_t i = 0;
    uint8_t j = 0;
    uint8_t repnum = len/ch_num;

    /* calculate data sum of each channels. */
    for (i = 0; i < ch_num; i++) { //ch_num
        ch_data_sum[i] = 0;   // clear channel i data sum.

        for (j = 0; j < repnum; j++) { //cap_repNum
            ch_data_sum[i] = ch_data_sum[i] + data[i * repnum + j].sdm;
            CAPSENSOR_TRACE(1, "ch:%d , sdm_data = %d", i, ch_data_sum[i]);
        }
    }

    return 0;
}

/***************************************************************************
 * @brief set capsensor_wear_ch
 *
 * @param void
 * @return void
 ***************************************************************************/
void capsensor_wear_config_init(void)  //detect channel: 0,1 //ref channel: 2,3
{
    wear_data_index[0] = cap_wear_config.wear_detect_channel_0;
    wear_data_index[1] = cap_wear_config.wear_detect_channel_1;
    wear_data_index[2] = cap_wear_config.wear_reference_channel_0;
    wear_data_index[3] = cap_wear_config.wear_reference_channel_1;
}

int mse_evaluation_stable1(int samp_diff0_last[],int samp_diff1_last[],uint8_t mse_len,float th1)
{
    float ave0=0;
    float ave1=0;
    float mse0=0,mse1=0;
    float max0=-1000,max1=-1000;
    float min0=1000,min1=1000;
    int mi0=-1,mi1=-1;
    int mj0=-1,mj1=-1;
    int i;

    ave0=samp_diff0_last[0];
    ave1=samp_diff1_last[0];
    for(i=1;i<mse_len;i++)
    {
        mse0 = mse0 + (float)fabs(samp_diff0_last[i]-ave0);
        mse0 = mse0 + (float)fabs(samp_diff1_last[i]-ave1);
    }
    mse0=mse0/(float)(mse_len-1)/2.0;
    mse1=mse0;

    for(i=0;i<mse_len;i++)
    {
        if(samp_diff0_last[i]>max0)
        {
            max0=samp_diff0_last[i];
            mi0=i;
        }
        if(samp_diff1_last[i]>max1)
        {
            max1=samp_diff1_last[i];
            mi1=i;
        }
        if(samp_diff0_last[i]<min0)
        {
            min0=samp_diff0_last[i];
            mj0=i;
        }
        if(samp_diff1_last[i]<min1)
        {
            min1=samp_diff1_last[i];
            mj1=i;
        }
    }
    if(mse_len==6)
    {
        if((mi0==2)||(mi0==3))
        {
            mse0=0;
            for(i=0;i<mse_len;i++)
            {
                mse0 = mse0 + (float)fabs(samp_diff0_last[i]-samp_diff0_last[mi0])*scale_coef1;
            }
        }
        else if((mj0==2)||(mj0==3))
        {
            mse0=0;
            for(i=0;i<mse_len;i++)
            {
                mse0 = mse0 + (float)fabs(samp_diff0_last[i]-samp_diff0_last[mj0])*scale_coef1;
            }
        }
        else
        {
            mse0=0;
            for(i=1;i<mse_len;i++)
            {
                mse0 = mse0 + (float)fabs(samp_diff0_last[i]-samp_diff0_last[0]);
            }
        }

        if((mi1==2)||(mi1==3))
        {
            for(i=0;i<mse_len;i++)
            {
                mse0 = mse0 + (float)fabs(samp_diff1_last[i]-samp_diff1_last[mi1])*scale_coef1;
            }
        }
        else if((mj1==2)||(mj1==3))
        {
            for(i=0;i<mse_len;i++)
            {
                mse0 = mse0 + (float)fabs(samp_diff1_last[i]-samp_diff1_last[mj1])*scale_coef1;
            }
        }
        else
        {
            for(i=1;i<mse_len;i++)
            {
                mse0 = mse0 + (float)fabs(samp_diff1_last[i]-samp_diff1_last[0]);
            }
        }
        mse0=mse0/(float)(mse_len-1)/2.0;
    }

    CAPSENSOR_TRACE(0, "mse_evaluation_stable1 mse0=%d", (int)(mse0));
    CAPSENSOR_TRACE(0, "mse_evaluation_stable1 mse1=%d", (int)(mse1));

    if(mse1>=th1)//unstable
        return(0);
    else if(mse0<th1) //return(2) peak,notch stable
        return(2);
    else
        return(1);
}

int capsensor_calculate_offset0_middle(int* m_cur_offset0_last, int m_len)
{
    int len = m_len;
    int cur_offset0_last_samp[len];

    for(int i = 0; i < len; i++)
    {
        cur_offset0_last_samp[i] = m_cur_offset0_last[i];
        //CAPSENSOR_TRACE(0, "cur_offset0_last_samp[%d]=%d", i, cur_offset0_last_samp[i]);
    }

    for (int i = 0; i < len - 1; i++)
     {
        for (int j = 0; j < len - i - 1; j++)
        {
            if (cur_offset0_last_samp[j] > cur_offset0_last_samp[j + 1])
            {
                    int temp =cur_offset0_last_samp[j];
					cur_offset0_last_samp[j] = cur_offset0_last_samp[j + 1];
					cur_offset0_last_samp[j + 1] = temp;
            }
        }
    }

    return cur_offset0_last_samp[len/2];
}

int capsensor_calculate_offset1_middle(int* m_cur_offset1_last, int m_len)
{
    int len = m_len;
    int cur_offset1_last_samp[len];
    for(int i = 0; i < len; i++)
    {
        cur_offset1_last_samp[i] = m_cur_offset1_last[i];
        //CAPSENSOR_TRACE(0, "cur_offset0_last_samp[%d]=%d", i, cur_offset0_last_samp[i]);
    }

    for (int i = 0; i < len - 1; i++)
     {
        for (int j = 0; j < len - i - 1; j++)
        {
            if (cur_offset1_last_samp[j] > cur_offset1_last_samp[j + 1])
            {
                    int temp =cur_offset1_last_samp[j];
					cur_offset1_last_samp[j] = cur_offset1_last_samp[j + 1];
					cur_offset1_last_samp[j + 1] = temp;
            }
        }
    }

    return cur_offset1_last_samp[len/2];
}

/***************************************************************************
 * @brief wear detection data processing function
 *
 * @param data pointer of data
 * @param len data len
 * @return CAP_KEY_STATUS
 ***************************************************************************/
CAP_KEY_STATUS capsensor_wear_process(struct capsensor_sample_data * data, int ch_num,  uint32_t * chan_data_sum, int len)
{
    static CAP_KEY_STATUS status;
    bool ret_val;
    uint8_t i = 0;
    offear_rootcase = 0;
    static uint8_t ear_on_count = 0;
    static uint8_t ear_off_count = 0;
    static uint16_t out_box_count = 0;
    static int baseline_middle_offset0 = 0;
    static int baseline_middle_offset1 = 0;
    static bool max_offset_set_flag = true;
    static bool out_box_flag = false;
    int twopadsum1 = 0;
    static int twopad_count1 = 0;
    int cur_offset0_mean = 0;
    int cur_offset1_mean = 0;
    int cur_offset0_std = 0;
    int cur_offset1_std = 0;
    static int cap_detect[CAP_DETECT_WEAR_NUM] = {0};
    static int cap_ref[CAP_DETECT_WEAR_NUM] = {0};
    static int cap_detect0_last[CAP_DETECT_BUF_LEN] = {0};
    static int cap_detect1_last[CAP_DETECT_BUF_LEN] = {0};
    static int samp_diff0_last[SAMP_DIFF_BUF_LEN] = {0};
    static int samp_diff1_last[SAMP_DIFF_BUF_LEN] = {0};
    static int cur_offset0_last[CUR_OFFSET_BUF_LENGTH] = {0};
    static int cur_offset1_last[CUR_OFFSET_BUF_LENGTH] = {0};
    static int middle_offset0_last[MIDDLE_OFFSET_BUF_LENGTH] = {0};
    static int middle_offset1_last[MIDDLE_OFFSET_BUF_LENGTH] = {0};
    static int samp_offset0_last[SAMP_DIFF_BUF_LEN] = {0};
    static int samp_offset1_last[SAMP_DIFF_BUF_LEN] = {0};
    static int initial_offset = CAP_DETECT_BUF_LEN - 1;
    int threshold_high[CAP_DETECT_WEAR_NUM] = {cap_wear_config.cap_wear_threshold_high1, cap_wear_config.cap_wear_threshold_high2};
    int threshold_low[CAP_DETECT_WEAR_NUM] = {cap_wear_config.cap_wear_threshold_low1, cap_wear_config.cap_wear_threshold_low2};

    calcuate_ch_adc_sum(data, ch_num, chan_data_sum, len);
    CAPSENSOR_TRACE(0, "chan_data_sum1=%d, chan_data_sum3=%d", (chan_data_sum[wear_data_index[1]]), (chan_data_sum[wear_data_index[3]])); //5,6
    CAPSENSOR_TRACE(0, "chan_data_sum0=%d, chan_data_sum2=%d", (chan_data_sum[wear_data_index[0]]), (chan_data_sum[wear_data_index[2]])); //3,4
    if (calculate_flag) {
        ret_val = calculate_offset_value(chan_data_sum, calculate_flag, CALCULATE_DATA_LENGTH, offset, cap_detect, cap_ref);
        if (!ret_val) {
            status.event = 0;
            return status;
        }
        calculate_flag = false;
    }

    for (i = 0; i < SAMP_DIFF_BUF_LEN - 1; i++) {
        samp_offset0_last[SAMP_DIFF_BUF_LEN - 1 - i] = samp_offset0_last[SAMP_DIFF_BUF_LEN - 2 - i];
        samp_offset1_last[SAMP_DIFF_BUF_LEN - 1 - i] = samp_offset1_last[SAMP_DIFF_BUF_LEN - 2 - i];
    }

    samp_offset0_last[0] = chan_data_sum[wear_data_index[2]] - chan_data_sum[wear_data_index[0]];
    samp_offset1_last[0] = chan_data_sum[wear_data_index[3]] - chan_data_sum[wear_data_index[1]];
    if (initial_offset >= 0) {
        cap_detect0_last[initial_offset] = chan_data_sum[wear_data_index[0]];
        cap_detect1_last[initial_offset] = chan_data_sum[wear_data_index[1]];

        if(initial_offset == 0) {
            cap_ref[0] = 0;
            cap_ref[1] = 0;
            for(i = 0; i < CAP_DETECT_BUF_LEN - 1; i++)
            {
                cap_ref[0] = cap_ref[0] + chan_data_sum[wear_data_index[2]];
                cap_ref[1] = cap_ref[1] + chan_data_sum[wear_data_index[3]];
            }
            cap_ref[0] = cap_ref[0] / (CAP_DETECT_BUF_LEN - 1);
            cap_ref[1] = cap_ref[1] / (CAP_DETECT_BUF_LEN - 1);
        }
        initial_offset--;
        if(initial_offset != -1) {
            status.event = 0;
            return status;
        }
    }

    cap_ref[0] = (int)((cap_ref[0] * (1 - u_ref)) + (chan_data_sum[wear_data_index[2]] * u_ref));  //DC
    cap_detect[0] = chan_data_sum[wear_data_index[0]];
    for (i = 0; i < CAP_DETECT_AVE_N - 1; i++) {
        cap_detect[0] = cap_detect[0] + cap_detect0_last[i];
    }
    cap_detect[0] = cap_detect[0] / (CAP_DETECT_AVE_N);
    samp_diff[0] = cap_ref[0] - cap_detect[0] - offset[0];

    cap_ref[1] = (int)((cap_ref[1] * (1 - u_ref)) + (chan_data_sum[wear_data_index[3]] * u_ref));
    cap_detect[1] = chan_data_sum[wear_data_index[1]];
    for (i = 0; i < CAP_DETECT_AVE_N - 1; i++) {
        cap_detect[1] = cap_detect[1] + cap_detect1_last[i];
    }
    cap_detect[1] = cap_detect[1] /(CAP_DETECT_AVE_N);
    samp_diff[1] = cap_ref[1] - cap_detect[1] - offset[1];
    CAPSENSOR_TRACE(0, "cap_ref[0]=%d, cap_ref[1]=%d", (int)(cap_ref[0]),  (int)(cap_ref[1]));
    CAPSENSOR_TRACE(0, "cap_detect[0]=%d, cap_detect[1]=%d",  (int)(cap_detect[0]),  (int)(cap_detect[1]));
    CAPSENSOR_TRACE(0, "samp_diff[0]=%d, samp_diff[1]=%d",  (int)(samp_diff[0]),  (int)(samp_diff[1]));
    CAPSENSOR_TRACE(0, "samp_diff[0]*Kr=%d, samp_diff[1]*Kr=%d",  (int)(samp_diff[0]*wear_diffKr[0]), (int)(samp_diff[1]*wear_diffKr[1]));
    CAPSENSOR_TRACE(0, "offset[0]=%d, offset[1]=%d",  (int)(offset[0]),  (int)(offset[1]));

    for (i = 0; i < CAP_DETECT_BUF_LEN - 1; i++) {
        cap_detect0_last[CAP_DETECT_BUF_LEN - 1 - i] = cap_detect0_last[CAP_DETECT_BUF_LEN - 2 - i];
        cap_detect1_last[CAP_DETECT_BUF_LEN - 1 - i] = cap_detect1_last[CAP_DETECT_BUF_LEN - 2 - i];
    }
    cap_detect0_last[0] = chan_data_sum[wear_data_index[0]];
    cap_detect1_last[0] = chan_data_sum[wear_data_index[1]];

    for (i=0;i<SAMP_DIFF_BUF_LEN-1;i++) {
        samp_diff0_last[SAMP_DIFF_BUF_LEN-1-i]=samp_diff0_last[SAMP_DIFF_BUF_LEN-2-i];
        samp_diff1_last[SAMP_DIFF_BUF_LEN-1-i]=samp_diff1_last[SAMP_DIFF_BUF_LEN-2-i];
    }
    samp_diff0_last[0]=samp_diff[0];
    samp_diff1_last[0]=samp_diff[1];

    offset0_cur=0;
    offset1_cur=0;
    for (i=0;i<MIN_BUF_LEN;i++) {
        offset0_cur=offset0_cur+samp_offset0_last[i];
        offset1_cur=offset1_cur+samp_offset1_last[i];
    }
    offset0_cur = offset0_cur / MIN_BUF_LEN;
    offset1_cur = offset1_cur / MIN_BUF_LEN;
    CAPSENSOR_TRACE(0, "offset0_cur=%d,  offset1_cur=%d", (int)(offset0_cur), (int)(offset1_cur));

    for (i=0;i<CUR_OFFSET_BUF_LENGTH-1;i++) {
        cur_offset0_last[CUR_OFFSET_BUF_LENGTH-1-i]=cur_offset0_last[CUR_OFFSET_BUF_LENGTH-2-i];
        cur_offset1_last[CUR_OFFSET_BUF_LENGTH-1-i]=cur_offset1_last[CUR_OFFSET_BUF_LENGTH-2-i];
    }
    cur_offset0_last[0]=offset0_cur;
    cur_offset1_last[0]=offset1_cur;

    if(cur_offset1_last[CUR_OFFSET_BUF_LENGTH - 1] != 0)
    {
        baseline_middle_offset0 = capsensor_calculate_offset0_middle(cur_offset0_last, CUR_OFFSET_BUF_LENGTH);
        baseline_middle_offset1 = capsensor_calculate_offset1_middle(cur_offset1_last, CUR_OFFSET_BUF_LENGTH);
        CAPSENSOR_TRACE(0, "baseline_middle_offset0=%d", baseline_middle_offset0);
        CAPSENSOR_TRACE(0, "baseline_middle_offset1=%d", baseline_middle_offset1);

        for (i=0;i<MIDDLE_OFFSET_BUF_LENGTH-1;i++)
        {
            middle_offset0_last[MIDDLE_OFFSET_BUF_LENGTH-1-i]=middle_offset0_last[MIDDLE_OFFSET_BUF_LENGTH-2-i];
            middle_offset1_last[MIDDLE_OFFSET_BUF_LENGTH-1-i]=middle_offset1_last[MIDDLE_OFFSET_BUF_LENGTH-2-i];
        }
        middle_offset0_last[0]=baseline_middle_offset0;
        middle_offset1_last[0]=baseline_middle_offset1;

        for(int i = 0; i < MIDDLE_OFFSET_BUF_LENGTH; i++)
        {
            cur_offset0_mean = cur_offset0_mean + middle_offset0_last[i];
            cur_offset1_mean = cur_offset1_mean + middle_offset1_last[i];
        }
        cur_offset0_mean = cur_offset0_mean/MIDDLE_OFFSET_BUF_LENGTH;
        cur_offset1_mean = cur_offset1_mean/MIDDLE_OFFSET_BUF_LENGTH;
        CAPSENSOR_TRACE(0, "cur_offset0_mean=%d", cur_offset0_mean);
        CAPSENSOR_TRACE(0, "cur_offset1_mean=%d", cur_offset1_mean);

        for(int i = 0; i < MIDDLE_OFFSET_BUF_LENGTH; i++)
        {
            cur_offset0_std = cur_offset0_std + abs(cur_offset0_mean - middle_offset0_last[i]);
            cur_offset1_std = cur_offset1_std + abs(cur_offset1_mean - middle_offset1_last[i]);
        }
        cur_offset0_std = cur_offset0_std/MIDDLE_OFFSET_BUF_LENGTH;
        cur_offset1_std = cur_offset1_std/MIDDLE_OFFSET_BUF_LENGTH;
        CAPSENSOR_TRACE(0, "cur_offset0_std=%d", cur_offset0_std);
        CAPSENSOR_TRACE(0, "cur_offset1_std=%d", cur_offset1_std);

#if (CHIP_CAPSENSOR_VER > 0)
        if (baseline_middle_offset0 > offset[0]) {
#else
        if (baseline_middle_offset0 < offset[0]) {
#endif
            if(!out_box_flag)
            {
                CAPSENSOR_TRACE(0, "baselineoffset update 0.65 middle offset[0]=%d", baseline_middle_offset0);
                offset[0] = (int)(offset[0]*0.65 + baseline_middle_offset0*0.35);
            }
            else
            {
                if(cur_offset0_std < cap_wear_config.cap_wear_offset0_update_std)
                {
                    baseline_middle_offset0 = capsensor_calculate_offset0_middle(middle_offset0_last, MIDDLE_OFFSET_BUF_LENGTH);
                    CAPSENSOR_TRACE(0, "baselineoffset update 0.65 offset[0]=%d", baseline_middle_offset0);
                    offset[0] = (int)(offset[0]*0.65 + baseline_middle_offset0*0.35);
                }
            }
        }
        else
        {
            if((abs)(offset[0] - baseline_middle_offset0) < cap_wear_config.cap_wear_offset0_update_threshold)
            {
                offset[0] = (int)(offset[0]*0.98 + baseline_middle_offset0*0.02);
                CAPSENSOR_TRACE(0, "baselineoffset update 0.98 offset[0]=%d", offset[0]);
            }
        }

#if (CHIP_CAPSENSOR_VER > 0)
        if (baseline_middle_offset1 > offset[1]) {
#else
        if (baseline_middle_offset1 < offset[1]) {
#endif
            if(!out_box_flag)
            {
                CAPSENSOR_TRACE(0, "baselineoffset update 0.65 middle offset[1]=%d", baseline_middle_offset1);
                offset[1] = (int)(offset[1]*0.65 + baseline_middle_offset1*0.35);
            }
            else
            {
                if(cur_offset1_std < cap_wear_config.cap_wear_offset1_update_std)
                {
                    baseline_middle_offset1 = capsensor_calculate_offset1_middle(middle_offset1_last, MIDDLE_OFFSET_BUF_LENGTH);
                    CAPSENSOR_TRACE(0, "baselineoffset update 0.65 offset[1]=%d", baseline_middle_offset1);
                    offset[1] = (int)(offset[1]*0.65 + baseline_middle_offset1*0.35);
                }
            }
        }
        else
        {
            if((abs)(offset[1] - baseline_middle_offset1) < cap_wear_config.cap_wear_offset1_update_threshold)
            {
                offset[1] = (int)(offset[1]*0.98 + baseline_middle_offset1*0.02);
                CAPSENSOR_TRACE(0, "baselineoffset update 0.98 offset[1]=%d", offset[1]);
            }
        }
    }

    if(middle_offset0_last[MIDDLE_OFFSET_BUF_LENGTH - 1] != 0)
    {
        if(cur_offset0_std < cap_wear_config.cap_wear_offset0_update_std)
        {
            baseline_middle_offset0 = capsensor_calculate_offset0_middle(middle_offset0_last, MIDDLE_OFFSET_BUF_LENGTH);
            CAPSENSOR_TRACE(0, "max_offset middle offset0=%d", baseline_middle_offset0);

            if(max_offset[0] == 0 && max_offset_set_flag)
            {
                max_offset[0] = baseline_middle_offset0;
                max_offset[1] = baseline_middle_offset1;
                max_offset_set_flag =  false;
                CAPSENSOR_TRACE(0, "max_offset0 first set=%d", max_offset[0]);
                CAPSENSOR_TRACE(0, "max_offset1 first set=%d", max_offset[1]);
            }

#if (CHIP_CAPSENSOR_VER > 0)
            if(max_offset[0] < baseline_middle_offset0)
#else
            if(max_offset[0] > baseline_middle_offset0)
#endif
            {
                max_offset[0] = baseline_middle_offset0;
                CAPSENSOR_TRACE(0, "update max_offset[0]=%d", max_offset[0]);
            }
        }

        if(cur_offset1_std < cap_wear_config.cap_wear_offset1_update_std)
        {
            baseline_middle_offset1 = capsensor_calculate_offset1_middle(middle_offset1_last, MIDDLE_OFFSET_BUF_LENGTH);
            CAPSENSOR_TRACE(0, "max_offset middle offset1=%d", baseline_middle_offset1);

            if(max_offset[0] == 0 && max_offset_set_flag)
            {
                max_offset[0] = baseline_middle_offset0;
                max_offset[1] = baseline_middle_offset1;
                max_offset_set_flag =  false;
                CAPSENSOR_TRACE(0, "max_offset0 first set=%d", max_offset[0]);
                CAPSENSOR_TRACE(0, "max_offset1 first set=%d", max_offset[1]);
            }

#if (CHIP_CAPSENSOR_VER > 0)
            if(max_offset[1] < baseline_middle_offset1)
#else
            if(max_offset[1] > baseline_middle_offset1)
#endif
            {
                max_offset[1] = baseline_middle_offset1;
                CAPSENSOR_TRACE(0, "update max_offset[1]=%d", max_offset[1]);
            }
        }
    }

    if(in_box_state == 0)
    {
        if(!out_box_flag)
        {
            CAPSENSOR_TRACE(0, "out_box_count ++");
            out_box_count++;
            if(out_box_count >= cap_wear_config.cap_wear_out_box_count)
            {
                CAPSENSOR_TRACE(0, "out_box_count flag OK!");
                out_box_count = 0;
                out_box_flag = true;
            }
        }
    }

    if(in_box_state == 2)
    {
        rootcase0 = 1;
        rootcase1 = 1;
        if(out_box_flag)
        {
            CAPSENSOR_TRACE(0, "box close count++");
            out_box_count = 0;
            box_close_count++;
            rootcase0 = 2;
            rootcase1 = 2;
            if(box_close_count >= cap_wear_config.cap_wear_in_box_count)
            {
                CAPSENSOR_TRACE(0, "box close count OK!");
                box_offset[0] = offset0_cur;
                box_offset[1] = offset1_cur;
                rootcase0 = 3;
                rootcase1 = 3;

#if (CHIP_CAPSENSOR_VER > 0)
                if(max_offset[0] > (box_offset[0] + cap_wear_config.cap_wear_in_box_diff1))
#else
                if(max_offset[0] < box_offset[0])
#endif
                {
                    rootcase0 = 4;
                    CAPSENSOR_TRACE(0, "box close max_offset[0] > box_offset[0]");
                    if(fabs(factory_offset[0] - max_offset[0]) < cap_wear_config.cap_wear_offset_max)
                    {
                        rootcase0 = 5;
                        if(!offset0_learn_flag)
                        {
                            CAPSENSOR_TRACE(0, "box close update before learn_offset[0]=%d", learn_offset[0]);
                            offset0_learn_flag = true;
                            //offset[0] = offset[0]*0.65 + max_offset[0]*0.35;
                            if(max_offset[0] > learn_offset[0])
                            {
                                learn_offset[0] = (int)(learn_offset[0]*0.6 + max_offset[0]*0.4);
                                CAPSENSOR_TRACE(0, "box close update 0.6 learn_offset[0]=%d", learn_offset[0]);
                            }
                            else
                            {
                                learn_offset[0] = (int)(learn_offset[0]*0.8 + max_offset[0]*0.2);
                                CAPSENSOR_TRACE(0, "box close update 0.8 learn_offset[0]=%d", learn_offset[0]);
                            }
                        }
                    }
                }

#if (CHIP_CAPSENSOR_VER > 0)
                if(max_offset[1] > (box_offset[1] + cap_wear_config.cap_wear_in_box_diff2))
#else
                if(max_offset[1] < box_offset[1])
#endif
                {
                    rootcase1 = 4;
                    CAPSENSOR_TRACE(0, "box close max_offset[1] > box_offset[1]");
                    if(fabs(factory_offset[1] - max_offset[1]) < cap_wear_config.cap_wear_offset_max)
                    {
                        rootcase1 = 5;
                        if(!offset1_learn_flag)
                        {
                            CAPSENSOR_TRACE(0, "box close update before learn_offset[1]=%d", learn_offset[1]);
                            offset1_learn_flag = true;
                            //offset[1] = offset[1]*0.65 + max_offset[1]*0.35;
                            if(max_offset[1] > learn_offset[1])
                            {
                                learn_offset[1] = (int)(learn_offset[1]*0.6 + max_offset[1]*0.4);
                                CAPSENSOR_TRACE(0, "box close update 0.6 learn_offset[1]=%d", learn_offset[1]);
                            }
                            else
                            {
                                learn_offset[1] = (int)(learn_offset[1]*0.8 + max_offset[1]*0.2);
                                CAPSENSOR_TRACE(0, "box close update 0.8 learn_offset[1]=%d", learn_offset[1]);
                            }
                        }
                    }
                }
            }
        }

        return status;
    }
    else
    {
        CAPSENSOR_TRACE(0, "offset learn flag false");
        offset0_learn_flag = false;
        offset1_learn_flag = false;
        box_close_count = 0;
        rootcase0 = 0;
        rootcase1 = 0;
    }

    if(in_box_state == 1)
    {
        CAPSENSOR_TRACE(0, "in_box_state change");
        ear_on_count = 0;
        out_box_count = 0;
        if(status.event == CAP_KEY_EVENT_ON_EAR)
        {
            ear_state = 0;
            status.event = CAP_KEY_EVENT_OFF_EAR;
        }

        return status;
    }

    int mse_eval_return=0;
    if(on_ear_delay_enable == 1)
    {
        if(on_ear_delay_flag==1)
        {
            on_ear_delay_count1++;
            if(ear_wait_state == 0)
            {
                ear_state = 0;
                on_ear_delay_flag=0;
                on_ear_delay_count1=0;
                status.event = CAP_KEY_EVENT_OFF_EAR;
            }
            else
            {
                mse_eval_return=mse_evaluation_stable1(samp_diff0_last, samp_diff1_last, mse_len, cap_wear_config.cap_wear_on_delay_mse_th);
                if((mse_eval_return==2) || (on_ear_delay_count1>=cap_wear_config.cap_wear_on_delay_count))
                {
                    on_ear_delay_flag=0;
                    on_ear_delay_count1=0;
                    status.event = CAP_KEY_EVENT_ON_EAR;
                    ear_state = 1;
                    ear_wait_state = 0;
                }
            }
        }
    }

#if (CHIP_CAPSENSOR_VER > 0)
    if ((samp_diff[0] <= threshold_high[0]) || (samp_diff[1] <= threshold_high[1])) {
#else
    if ((samp_diff[0] >= threshold_high[0]) && (samp_diff[1] >= threshold_high[1])) {
#endif
        CAPSENSOR_TRACE(0, "ON_EAR DECTECT");
        if (status.event != CAP_KEY_EVENT_ON_EAR && ear_wait_state == 0) {
            ear_on_count++;
            CAPSENSOR_TRACE(0, "ON_EAR DECTECT count: %d", ear_on_count);
            if (ear_on_count >= cap_wear_config.cap_wear_ear_on_state_win) {
                if(on_ear_delay_enable==0)
                {
                    ear_on_count = 0;
                    ear_state = 1;
                    status.event = CAP_KEY_EVENT_ON_EAR;
                    CAPSENSOR_TRACE(1, "status.event:%d", status.event);
                    CAPSENSOR_TRACE(0, "ON_EAR DECTECT");
                }
                else
                {
                    mse_eval_return=mse_evaluation_stable1(samp_diff0_last, samp_diff1_last, mse_len, cap_wear_config.cap_wear_on_delay_mse_th);
                    if(mse_eval_return==2)
                    {
                        ear_on_count = 0;
                        on_ear_delay_count1 = 0;
                        status.event = CAP_KEY_EVENT_ON_EAR;
                        ear_state = 1;
                        CAPSENSOR_TRACE(1, "status.event:%d", status.event);
                    }
                    else
                    {
                        ear_on_count = 0;
                        ear_wait_state = 1;
                        on_ear_delay_count1=0;
                        on_ear_delay_flag=1;
                    }
                }
            }
        }
        ear_off_count=0;
    }

#if (CHIP_CAPSENSOR_VER > 0)
    if ((samp_diff[0] > threshold_low[0]) && (samp_diff[1] > threshold_low[1])) {
#else
    if ((samp_diff[0] < threshold_low[0]) && (samp_diff[1] < threshold_low[1])) {
#endif
        CAPSENSOR_TRACE(0, "OFF_EAR DECTECT");
        ear_wait_state = 0;
        if (status.event == CAP_KEY_EVENT_ON_EAR) {
            ear_off_count++;
            CAPSENSOR_TRACE(0, "OFF_EAR DECTECT count: %d", ear_off_count);
            if (ear_off_count >= cap_wear_config.cap_wear_ear_off_state_win) {
                status.event = CAP_KEY_EVENT_OFF_EAR;
                ear_off_count = 0;
                ear_state = 0;
                offear_rootcase = 1;
                CAPSENSOR_TRACE(1, "status.event:%d", status.event);
                CAPSENSOR_TRACE(0, "OFF_EAR DECTECT");
            }
        }
        ear_on_count = 0;
    }

    int t1 = 0;
    if(samp_diff0_last[16] < -(cap_wear_config.cap_wear_jump_threshold1 + 3000))
    {
        CAPSENSOR_TRACE(0, " t1 = cap_wear_jump_threshold1 + 3000");
        t1 = -(cap_wear_config.cap_wear_jump_threshold1 + 3000);
    }
    else
    {
        CAPSENSOR_TRACE(0, " t1 = samp_diff0_last[16]");
        t1 = samp_diff0_last[16];
    }

#if (CHIP_CAPSENSOR_VER > 0)
    if(samp_diff0_last[0] - t1 > cap_wear_config.cap_wear_jump_threshold1)
#else
    if(samp_diff0_last[10] - samp_diff0_last[0] > cap_wear_config.cap_wear_jump_threshold1)
#endif
    {
        if (status.event == CAP_KEY_EVENT_ON_EAR)
        {
            sensor0_off_count++;
            CAPSENSOR_TRACE(0, "sensor0_off_count++=%d", sensor0_off_count);
            if(sensor0_off_count >= cap_wear_config.cap_wear_ear_off_state_win)
            {
                CAPSENSOR_TRACE(0, "sensor0_off_count OK");
                sensor0_offear = true;
                sensor0_wait_count = 0;
            }
        }
    }
    else
    {
        CAPSENSOR_TRACE(0, "sensor0_off_count = 0");
        sensor0_off_count = 0;
    }

    if(samp_diff1_last[16] < -(cap_wear_config.cap_wear_jump_threshold2 + 3000))
    {
        CAPSENSOR_TRACE(0, " t1 = cap_wear_jump_threshold2 + 3000");
        t1 = -(cap_wear_config.cap_wear_jump_threshold2 + 3000);
    }
    else
    {
        CAPSENSOR_TRACE(0, " t1 = samp_diff1_last[16]");
        t1 = samp_diff1_last[16];
    }

#if (CHIP_CAPSENSOR_VER > 0)
    if(samp_diff1_last[0] - t1 > cap_wear_config.cap_wear_jump_threshold2)
#else
    if(samp_diff1_last[10] - samp_diff1_last[0] > cap_wear_config.cap_wear_jump_threshold2)
#endif
    {
        if (status.event == CAP_KEY_EVENT_ON_EAR)
        {
            sensor1_off_count++;
            CAPSENSOR_TRACE(0, "sensor1_off_count++=%d", sensor1_off_count);
            if(sensor1_off_count >= cap_wear_config.cap_wear_ear_off_state_win)
            {
                CAPSENSOR_TRACE(0, "sensor1_off_count OK");
                sensor1_offear = true;
                sensor1_wait_count = 0;
            }
        }
    }
    else
    {
         CAPSENSOR_TRACE(0, "sensor1_off_count = 0");
        sensor1_off_count = 0;
    }

   if(sensor0_offear)
    {
        sensor0_wait_count++;
        CAPSENSOR_TRACE(0, "sensor0_wait_count++=%d", sensor0_wait_count);
        if(sensor0_wait_count > 10)
        {
            CAPSENSOR_TRACE(0, "sensor0_wait_count > 10");
            sensor0_offear = false;
        }
        else
        {
            if(sensor1_offear)
            {
                if(status.event == CAP_KEY_EVENT_ON_EAR)
                {
                    CAPSENSOR_TRACE(0, "jump judge OK");
                    status.event = CAP_KEY_EVENT_OFF_EAR;
                    ear_state = 0;
                    ear_wait_state = 0;
                    ear_off_count = 0;
                    offset[0] = (int)(offset[0]*0.5 + offset0_cur*0.5);
                    offset[1] = (int)(offset[1]*0.5 + offset1_cur*0.5);
                    CAPSENSOR_TRACE(0, "jump offset learn offset[0]=%d,offset[1]=%d", offset[0], offset[1]);
                    sensor0_offear = false;
                    sensor1_offear = false;
                    CAPSENSOR_TRACE(1, "status.event:%d", status.event);
                }
            }
        }
    }

    if(sensor1_offear)
    {
        sensor1_wait_count++;
        CAPSENSOR_TRACE(0, "sensor1_wait_count++=%d", sensor1_wait_count);
        if(sensor1_wait_count >= 10)
        {
            CAPSENSOR_TRACE(0, "sensor1_wait_count > 10");
            sensor1_offear = false;
        }
        else
        {
            if(sensor0_offear)
            {
                if(status.event == CAP_KEY_EVENT_ON_EAR)
                {
                    CAPSENSOR_TRACE(0, "jump judge OK");
                    status.event = CAP_KEY_EVENT_OFF_EAR;
                    ear_state = 0;
                    ear_wait_state = 0;
                    ear_off_count = 0;
                    offset[0] = (int)(offset[0]*0.5 + offset0_cur*0.5);
                    offset[1] = (int)(offset[1]*0.5 + offset1_cur*0.5);
                    CAPSENSOR_TRACE(0, "jump offset learn offset[0]=%d,offset[1]=%d", offset[0], offset[1]);
                    sensor1_offear = false;
                    sensor0_offear = false;
                    CAPSENSOR_TRACE(1, "status.event:%d", status.event);
                }
            }
        }
    }

    //two pads calculate
    if (status.event == CAP_KEY_EVENT_ON_EAR) {
        twopadsum1 = abs((int)(samp_diff[0] * wear_diffKr[0] * twopad_offear_kr[0]) + (int)(samp_diff[1] * wear_diffKr[1] * twopad_offear_kr[1]));
        if (twopadsum1 < cap_wear_config.cap_wear_twopad_threshold1) {
            twopad_count1++;
            CAPSENSOR_TRACE(0, "TWOPAD DECTECT count:%d", twopad_count1);
        } else {
            twopad_count1 = 0;
        }
        if (twopad_count1 >= cap_wear_config.cap_wear_twopad_state_win1) {
            if (status.event == CAP_KEY_EVENT_ON_EAR) {
                twopad_count1 = 0;
                ear_state = 0;
                ear_wait_state = 0;
                status.event = CAP_KEY_EVENT_OFF_EAR;
                CAPSENSOR_TRACE(1, "cap sensor two pads off ear!!");
            }
        }
    }

    return status;
}

static float d1 = 0.0;
static float d2 = 0.0;

void capsensor_get_touch_pos(int16_t* m_finger_pos, int16_t* m_finger_press_pos, int16_t* m_pos_count_value, int16_t* m_pos_former_max_val, int16_t* m_pos_former_min_val)
{
    *m_finger_pos = (int16_t)(finger_pos*10);
    *m_finger_press_pos = (int16_t)(finger_press_pos*10);
    *m_pos_count_value = (int16_t)pos_count_value;
    *m_pos_former_max_val = (int16_t)(pos_former_max_val*10);
    *m_pos_former_min_val = (int16_t)(pos_former_min_val*10);
}

void capsensor_get_touch_d1d2(int16_t* m_touch_d1, int16_t* m_touch_d2)
{
    *m_touch_d1 = (int16_t)(d1 * 1000);
    *m_touch_d2 = (int16_t)(d2 * 1000);
}

void capsensor_set_touch_diffkr(float m_touch_diffKr0, float m_touch_diffKr1, float m_touch_diffKr2)
{
    touch_diffKr[0] = m_touch_diffKr0;
    touch_diffKr[1] = m_touch_diffKr1;
    touch_diffKr[2] = m_touch_diffKr2;
}

/***************************************************************************
 * @brief set capsensor_touch_ch
 *
 * @param void
 * @return void
 ***************************************************************************/
void capsensor_touch_config_init(void)
{
    touch_data_index[0] = cap_touch_config.slide_channel_0;
    touch_data_index[1] = cap_touch_config.slide_channel_1;
    touch_data_index[2] = cap_touch_config.slide_channel_2;
}

void capsensor_set_pos_gap_thre(float m_pos_gap_thre)
{
    pos_gap_thre = m_pos_gap_thre;
}

void capsensor_set_ms_per_cnt(uint16_t m_ms_per_cnt)
{
    ms_per_cnt = m_ms_per_cnt;
}
/***************************************************************************
 * @brief calculate dc value
 *
 * @param xin sum of cap data
 * @return float dc value
 ***************************************************************************/
float dc_value(int xin, uint8_t index)
{
    static float dc[CAP_USED_TOUCH_NUM] = {0};
    static int count_ini[CAP_USED_TOUCH_NUM] = {0};
    static uint32_t reset_start[CAP_USED_TOUCH_NUM] = {0};
    static uint32_t reset_stop[CAP_USED_TOUCH_NUM] = {0};

    if (reset_flag[index] == true) {
        count_ini[index] = 0;
        reset_flag[index] = false;
    }

    if (count_ini[index] == 0) {
        dc[index] = (float)xin;
        count_ini[index]++;
    } else if (count_ini[index] < 8) {
        dc[index] = dc[index] * (float)0.875 + xin * (float)0.125;
        count_ini[index]++;
    } else {
        if (xin < dc[index] && fabs(xin - dc[index]) < fabs(cap_touch_config.cap_keyup_th)) {
            dc[index] = dc[index] * (float)0.99 + xin * (float)0.01;
            reset_start[index] = sample_cnt[index];
        } else if(xin > dc[index]) {
            dc[index] = dc[index] * (float)0.6 + xin * (float)0.4;
            reset_start[index] = sample_cnt[index];
        } else {
            reset_stop[index] = sample_cnt[index];
            cnt_gap_time = cal_time_gap_for_cnt(reset_start[index], reset_stop[index]);
            if (cnt_gap_time >= cap_touch_config.cap_dc_reset_interval) {  //ms
                count_ini[index]   = 8;//0;
                dc[index] = (float)xin;
                reset_start[index] = sample_cnt[index];
            }
        }
    }
    return dc[index];
}

static void calucate_cap_max_value(uint8_t channels)
{
    slide_buff_max[channels] = slide_front_buff[channels][0]; //????????????????????

    for (int i = 1; i < SLIDE_BUF_LEN*2; i++) {

        if (fabs(slide_front_buff[channels][i]) > fabs(slide_buff_max[channels])) { //?????????????��????????
            slide_buff_max[channels] = slide_front_buff[channels][i];  // update max cap value
        }
    }
}

static float calucate_th1_moment(uint8_t channels)
{
    float t1 = 0;
    float target = (slide_buff_max[channels] * 0.5f);  // ?????
    float closest = slide_front_buff[channels][9];      // ????keydown???????????????
    // float minDistance = fabsf(slide_front_buff[channels][9] - target);  // ???????��????

    for (int i = 4; i < SLIDE_BUF_LEN + 5; i++) { //slide_front_buff[4]-[14]
        // float distance = fabsf(slide_front_buff[channels][i] - target);
        //CAPSENSOR_TRACE(0,"minDistance:%d, distance%d slide_front_buff[%d][%d]:%d  target:%d", (int)minDistance, (int)distance, channels, i, (int)slide_front_buff[channels][i], (int)target);
        // if (distance <= minDistance && slide_front_buff[channels][i] < target && slide_front_buff[channels][i-1] > target && slide_front_buff[channels][i] < slide_front_buff[channels][i-1]) {
        if (slide_front_buff[channels][i] < target && slide_front_buff[channels][i-1] > target) {
            // minDistance = distance;
            closest = slide_front_buff[channels][i];

            t1 = (target - slide_front_buff[channels][i-1])/(closest - slide_front_buff[channels][i-1]);
            c2_delta_index[channels] = i - (SLIDE_BUF_LEN - 1);
#if CAPSENSOR_FLOAT_PRINTF
            CAPSENSOR_TRACE(0, "[0] index:%d c2:%d c1=%d, th1*max= %d", i, (int)closest, (int)slide_front_buff[channels][i-1],  (int)target);
            CAPSENSOR_TRACE(0, "[%s] c2 index:%d", __func__, c2_delta_index[channels]);
#endif
        }
    }

    if (t1 == 0 && target < slide_front_buff[channels][8] && target > closest) {
        t1 = (target - slide_front_buff[channels][8]) / (closest - slide_front_buff[channels][8]);
        c2_delta_index[channels] = 0;
#if CAPSENSOR_FLOAT_PRINTF
        CAPSENSOR_TRACE(0, "[1] c2:%d c1=%d, th1*max= %d\n", (int)closest, (int)slide_front_buff[channels][8], (int)target);
        CAPSENSOR_TRACE(0, "[%s] c2 index:%d", __func__, c2_delta_index[channels]);
#endif
    }

    return t1;
}

// static float calucate_th2_moment(uint8_t channels)
// {
//     float t2 = 0;
//     float target = (slide_buff_max[channels] * 0.5f);  // Ŀ����
//     float closest = slide_last_buff[channels][9];      // ����keyupʱ����Ŀ���������
//     // float minDistance = fabsf(slide_last_buff[channels][9] - target);  // ��ʼ����С����

//     for (int j = 4; j < SLIDE_BUF_LEN + 5; j++) { //slide_last_buff[4]-[14]
//         // float distance = fabsf(slide_last_buff[channels][j] - target);
//         //CAPSENSOR_TRACE(0,"minDistance:%d, distance%d slide_last_buff[%d][%d]:%d  target:%d", (int)minDistance, (int)distance, channels, j, (int)slide_last_buff[channels][j], (int)target);
//         // if (distance <= minDistance && slide_last_buff[channels][j] > target && slide_last_buff[channels][j - 1] < target && slide_last_buff[channels][j] > slide_last_buff[channels][j - 1]) {
//         if (slide_last_buff[channels][j] > target && slide_last_buff[channels][j - 1] < target) {
//             // minDistance = distance;
//             closest = slide_last_buff[channels][j];

//             t2 = (slide_last_buff[channels][j-1] - target)/(slide_last_buff[channels][j-1] - closest);
//             c4_delta_index[channels] = j - (SLIDE_BUF_LEN - 1);
// #if CAPSENSOR_FLOAT_PRINTF
//             CAPSENSOR_TRACE(0, "[0] index:%d c4:%d c3=%d, th2*max= %d", j, (int)closest, (int)slide_last_buff[channels][j-1],  (int)target);
//             CAPSENSOR_TRACE(0, "[%s] c4 index:%d", __func__, c4_delta_index[channels]);
// #endif
//         }
//     }

//     if (t2 == 0 && target > slide_last_buff[channels][8] && target < closest) {
//         t2 = (slide_last_buff[channels][8] - target) / (slide_last_buff[channels][8] - closest);
//         c4_delta_index[channels] = 0;
// #if CAPSENSOR_FLOAT_PRINTF
//         CAPSENSOR_TRACE(0, "[1] c4:%d c3=%d, th2*max= %d\n", (int)closest, (int)slide_last_buff[channels][8], (int)target);
//         CAPSENSOR_TRACE(0, "[%s] c4 index:%d", __func__, c4_delta_index[channels]);
// #endif
//     }

//     return t2;
// }

void find_front_buf_len_point(uint8_t channels)
{
    for (uint8_t i = 10; i < SLIDE_BUF_LEN*2; i++) {
        slide_front_buff[channels][i] = 0;
    }
    for (uint8_t i = 0; i < SLIDE_BUF_LEN; i++) {
        slide_front_buff[channels][SLIDE_BUF_LEN - i - 1] = slide_buff[channels][SLIDE_BUF_LEN - i - 1];
    }
}

void find_last_buf_len_point(uint8_t channels)
{
    for (uint8_t i = 10; i < SLIDE_BUF_LEN*2; i++) {
        slide_last_buff[channels][i] = 0;
    }
    for (uint8_t i = 0; i < SLIDE_BUF_LEN; i++) {
        slide_last_buff[channels][SLIDE_BUF_LEN - i - 1] = slide_buff[channels][SLIDE_BUF_LEN - i - 1];
    }
}

/***************************************************************************
 * @brief calculate the states of touch button
 *
 * @param xin sum of cap data
 * @param dc value from dc_value()
 * @param pre_state the Previous state
 * @param channels used channels
 * @return uint8_t touch button event
 ***************************************************************************/
static uint8_t key_driver(int xin, float dc, uint8_t pre_state, uint8_t channels, uint64_t * timer_start, uint64_t * timer_stop)
{
    uint8_t key_return = CAP_KEY_EVENT_NONE;
    float t1;
    float keydown_threshold;
    static float key_pressure_sum[CAP_USED_TOUCH_NUM] = {0};
    
    static bool long_press_reset             = 0;
    static bool longlong_press_flag          = 0;

    cap_state[channels].pre_state = pre_state;

    if (chan_long_press_flag >= 0 && cap_state[chan_long_press_flag].cur_state == KEY_STATE_WAIT_RELEASE) {
        if (channels != chan_long_press_flag) {
            timer_start[channels] = sample_cnt[channels];
            cap_state[channels].pre_state = CAP_KEY_EVENT_NONE;
            cap_state[channels].cur_state = KEY_STATE_WAIT_RELEASE;
            CAPSENSOR_TRACE(1, "chan_long_press_flag:%d no match chan:%d", chan_long_press_flag, channels);
            return key_return;
        }
    }

    switch(cap_state[channels].cur_state)
    {
        case KEY_STATE_NONE:
            if (cap_state[channels].pre_state == KEY_STATE_PRESSED)    // detect touch pressed.
            {
                keydown_threshold = cap_touch_config.cap_keydown_th * CAP_SECOND_CLICK_TH_FACTOR;
            }
            else
            {
                keydown_threshold = cap_touch_config.cap_keydown_th;
            }

            if((xin - dc) < (float)keydown_threshold)
            {
                click_up_flag[channels] = false;
                CAPSENSOR_TRACE(1, "<0> touch pressed = %f < %f", (double)(xin - dc), (double)keydown_threshold);
                t1 = (float)(xin - dc) / cap_touch_config.cap_keydown_th;
                if(t1 > 3) t1 = 3;
                key_pressure_sum[channels] = t1;

                cap_state[channels].cur_state = KEY_STATE_PRESSED;
                timer_start[channels] = sample_cnt[channels];
                key_return = CAP_KEY_EVENT_DOWN;
                key_state_pressed_timer_start[channels] = timer_start[channels];
                CAPSENSOR_TRACE(1, "<0> touch keydown[%d] ,timer:%lld ", channels, key_state_pressed_timer_start[channels]);

                find_front_buf_len_point(channels);
                pressed_flag_index[channels] = 0;

                pitch_formula_Di[channels] = true;  //��ʼ����X��ʽ�ı�־
            }
            break;
        case KEY_STATE_PRESSED:
            keydown_threshold = cap_touch_config.cap_keyup_th * CAP_SECOND_CLICK_TH_FACTOR;
            if((xin - dc) < (float)keydown_threshold)
            {
                CAPSENSOR_TRACE(1, "<1> touch pressed[%d] = %f < %f", channels, (double)(xin - dc), (double)keydown_threshold);
                t1 = (float)(xin - dc) / cap_touch_config.cap_keydown_th;
                if(t1 > 3) t1 = 3;
                key_pressure_sum[channels] += t1;

                timer_stop[channels] = sample_cnt[channels];

                if (pressed_flag_index[channels] < 10) {
                    slide_front_buff[channels][pressed_flag_index[channels] + SLIDE_BUF_LEN] = (float)xin - dc;
                    pressed_flag_index[channels]++;
                }

                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                if (cnt_gap_time >= cap_touch_config.cap_key_long_interval)
                {
                    click_up_flag[channels] = false;
                    if (cap_state[channels].pre_state == CAP_KEY_EVENT_CLICK)
                    {
                        CAPSENSOR_TRACE(1, "CAP_KEY_CLICK AND LONG_INTERVAL %d", cnt_gap_time);
                        key_return = CAP_KEY_EVENT_CLICK_AND_LONGPRESS;
                    } else {
                        CAPSENSOR_TRACE(1, "CAP_KEY_LONG_INTERVAL %d", cnt_gap_time);
                        if (long_press_reset == false) {
                            key_return = CAP_KEY_EVENT_LONGPRESS;
                        }
                    }

                    slide_flag = 0;
                    chan_long_press_flag = channels;
                    cap_state[channels].cur_state = KEY_STATE_WAIT_RELEASE;

                    timer_start[channels] = sample_cnt[channels];
                }
            }
            else
            {
                pitch_formula_Di[channels] = false;  //ֹͣ����X��ʽ�ı�־
                pitch_formula_Di_key_up[channels] = true;  //����ʱ��һ֡
                click_up_flag[channels] = true;
                CAPSENSOR_TRACE(1, "<1> touch pressed[%d] = %f > %f", channels, (double)(xin - dc), (double)keydown_threshold);
                if (cap_state[channels].pre_state == KEY_STATE_PRESSED)
                {
                    keydown_threshold = 2 * (CAP_SAMP_FS / 100) * CAP_SECOND_CLICK_TH_FACTOR;   //CAP_SAMP_FS
                }
                else
                {
                    keydown_threshold = 2 * (CAP_SAMP_FS / 100);    //CAP_SAMP_FS
                }

                if(key_pressure_sum[channels] < keydown_threshold)
                {
                    CAPSENSOR_TRACE(1, "key_pressure_sum[%d] %f < %f!", channels, (double)key_pressure_sum[channels], (double)keydown_threshold);
                    cap_state[channels].cur_state = KEY_STATE_NONE;
                    timer_start[channels] = sample_cnt[channels];
                }
                else
                {
                    timer_stop[channels] = sample_cnt[channels];
                    key_state_pressed_timer_stop[channels] = timer_stop[channels];
                    CAPSENSOR_TRACE(1, "<0> touch keyup[%d] ,timer:%lld ", channels, key_state_pressed_timer_stop[channels]);
                    cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                    CAPSENSOR_TRACE(1, "timer = %d key_click!", cnt_gap_time);

                    calucate_cap_max_value(channels); //??????????????10????????????
                    slide_moment_t1[channels] = calucate_th1_moment(channels); //??t1??��??????

                    find_last_buf_len_point(channels); //???????????10????
#if CAPSENSOR_FLOAT_PRINTF
                    int sdm_int = (int)slide_moment_t1[channels];
                    int sdm_float = (int)((slide_moment_t1[channels]-(float)(sdm_int))*1000000);
                    CAPSENSOR_TRACE(1, "[%s] slide_moment_t1_float[%d] = %d.%06d !!!", __func__, channels, sdm_int, sdm_float);
#endif
                    uint16_t cap_key_click_min_duration_thre = 0;
                    if (cap_state[channels].pre_state < CAP_KEY_EVENT_CLICK)
                    cap_key_click_min_duration_thre = cap_touch_config.cap_key_click_min_duration;
                    cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);

                    if ((cnt_gap_time < cap_touch_config.cap_key_click_max_duration) &&
                        (cnt_gap_time > cap_key_click_min_duration_thre))
                    {
                        key_return = CAP_KEY_EVENT_CLICK;
                        keyup_flag_index[channels] = 0;
                    }
                    else
                    {
                        slide_flag = 0;
                        CAPSENSOR_TRACE(1, "KEY_STATE_PRESSED-->APP_KEY_EVENT_UP!");
                        key_return = CAP_KEY_EVENT_UP;
                    }
                    cap_state[channels].cur_state = KEY_STATE_NONE;
                    if (slide_status_wait_release)
                    key_return = CAP_KEY_EVENT_NONE;
                    timer_start[channels] = sample_cnt[channels];
                }
            }
            break;
        case KEY_STATE_WAIT_RELEASE:
            if ((xin - dc) > cap_touch_config.cap_keyup_th)
            {
                click_up_flag[channels] = true;
                reset_flag[channels]= false;
                longlong_press_flag = false;
                long_press_reset    = false;
                chan_long_press_flag= -1;
                key_return          = CAP_KEY_EVENT_UP;
                cap_state[channels].cur_state = KEY_STATE_NONE;
                cap_state[channels].pre_state = CAP_KEY_EVENT_NONE;
                timer_start[channels] = sample_cnt[channels];
                CAPSENSOR_TRACE(1, "APP_KEY_EVENT_UP!");
            }
            else
            {
                click_up_flag[channels] = false;
                timer_stop[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                if (cnt_gap_time >= ((cap_touch_config.cap_key_longlong_interval - cap_touch_config.cap_key_long_interval)))
                {
                    if (longlong_press_flag == false)
                    {
                        reset_flag[channels]= false;
                        longlong_press_flag = true;
                        long_press_reset    = true;
                        if (cap_state[channels].pre_state == CAP_KEY_EVENT_CLICK)
                        {
                            key_return = CAP_KEY_EVENT_CLICK_AND_LONGLONGPRESS;
                        }
                        else if(cap_state[channels].pre_state == CAP_KEY_EVENT_DOUBLECLICK)
                        {
                            key_return = CAP_KEY_EVENT_DOUBLECLICK_AND_LONGLONGPRESS;
                        }
                        else if(cap_state[channels].pre_state == CAP_KEY_EVENT_TRIPLECLICK)
                        {
                            key_return = CAP_KEY_EVENT_TRIPLECLICK_AND_LONGLONGPRESS;
                        }
                        else
                        {
                            key_return = CAP_KEY_EVENT_LONGLONGPRESS;
                        }
                        CAPSENSOR_TRACE(1, "CAP_KEY_LONGLONG_INTERVAL");
                    }
                    timer_start[channels] = sample_cnt[channels];
                }
            }
            break;
        default :
            CAPSENSOR_TRACE(0, "unknown state!");
            break;
    }

    return key_return;
}   /* end key_driver */

// static uint8_t cap_get_user(uint8_t channels)
// {
//     uint8_t user_map = 0;
//     user_map = (1 << channels);
//     return user_map;
// }

static uint8_t capsensor_event_judge(uint64_t * timer_start, uint64_t * timer_stop)
{
    uint8_t key_event = CAP_KEY_EVENT_NONE;
    if (cap_state[0].cur_state ==  CAP_KEY_EVENT_NONE
            && cap_state[1].cur_state == CAP_KEY_EVENT_NONE
            && cap_state[2].cur_state == CAP_KEY_EVENT_NONE) {
        bool clear_state_flag = false;
        if (cap_state[0].pre_state >= cap_state[1].pre_state && cap_state[0].pre_state >= cap_state[2].pre_state) {
            cnt_gap_time = cal_time_gap_for_cnt(timer_start[0], timer_stop[0]);
            if (cnt_gap_time >= cap_touch_config.cap_key_double_interval) {
                key_event = cap_state[0].pre_state;
                clear_state_flag = true;
                CAPSENSOR_TRACE(1, "key_event=%d", key_event);
            }
        } else if (cap_state[1].pre_state >= cap_state[0].pre_state && cap_state[1].pre_state >= cap_state[2].pre_state) {
            cnt_gap_time = cal_time_gap_for_cnt(timer_start[1], timer_stop[1]);
            if (cnt_gap_time >= cap_touch_config.cap_key_double_interval) {
                key_event = cap_state[1].pre_state;
                clear_state_flag = true;
                CAPSENSOR_TRACE(1, "key_event=%d", key_event);
            }
        } else if (cap_state[2].pre_state >= cap_state[0].pre_state && cap_state[2].pre_state >= cap_state[1].pre_state) {
            cnt_gap_time = cal_time_gap_for_cnt(timer_start[2], timer_stop[2]);
            if (cnt_gap_time >= cap_touch_config.cap_key_double_interval) {
                key_event = cap_state[2].pre_state;
                clear_state_flag = true;
                CAPSENSOR_TRACE(1, "key_event=%d", key_event);
            }
        }

        if (clear_state_flag) {
            slide_flag = 0;
            slide_center_flag = 0;
            for(uint8_t i=0;i < 3;i++) {
                reset_flag[i] = false;
                cap_state[i].pre_state = CAP_KEY_EVENT_NONE;
                slide_moment_t1[i] = 0;
                slide_moment_t2[i] = 0;
                c2_delta_index[i] = 0;
                c4_delta_index[i] = 0;
                pressed_flag_index[i] = 0;
                keyup_flag_index[i] = 0;
            }
        }
    }

    return key_event;
}

/***************************************************************************
 * @brief get touch key result
 *
 * @param xin sum of cap data
 * @param dc value from dc_value()
 * @param key storage key value
 * @param channels used channels
 * @return uint8_t return the final button event
 ***************************************************************************/
static bool slide_happend_before_long_press = false;
uint8_t key_read(int xin, float dc, uint8_t *key, uint8_t channels, uint64_t * timer_start, uint64_t * timer_stop)
{
    uint8_t key_return = CAP_KEY_EVENT_NONE;

    for (uint8_t i = SLIDE_BUF_LEN - 1; i > 0; i--) {
        slide_buff[channels][SLIDE_BUF_LEN - 1 - i] = slide_buff[channels][SLIDE_BUF_LEN - i];
    }

    slide_buff[channels][9] = (float)xin-dc;

    *key = key_driver(xin, dc, cap_state[channels].pre_state, channels, timer_start, timer_stop);

    CAPSENSOR_TRACE(0, "key driver result %d", *key);
    CAPSENSOR_TRACE(0, "channels %d, pre_state  %d, cur_state %d", channels, cap_state[channels].pre_state, cap_state[channels].cur_state);

    CAPSENSOR_TRACE(0, "slide_status_wait_release %d", slide_status_wait_release);

    if (cap_state[0].cur_state == CAP_KEY_EVENT_NONE &&
        cap_state[1].cur_state == CAP_KEY_EVENT_NONE &&
        cap_state[2].cur_state == CAP_KEY_EVENT_NONE) {
            slide_happend_before_long_press = false;
            slide_status_wait_release = false;
            pos_former_max_val = 0;
            pos_former_min_val = 0;
            first_data_flag = true;
            pos_judge_slide = false;
            CAPSENSOR_TRACE(0, "===slide_status_wait_release true -> false===");
        }

    // slide event not reported, reach long press time
    if (!slide_status_wait_release && chan_long_press_flag >= 0) {
        slide_status_wait_release = true;
        pos_former_max_val = 0;
        pos_former_min_val = 0;
        first_data_flag = true;
        pos_count_value = 0;
        pos_var_value = 0;
        pos_mean_value = 0;
    }
    
    // slide event reported before reaching long press time
    if (slide_status_wait_release && chan_long_press_flag == -1) {
        slide_happend_before_long_press = true;
        *key = CAP_KEY_EVENT_NONE;
        for (int i = 0; i < CAP_USED_TOUCH_NUM; i++) {
            click_up_flag[i] = false;
        }
    }

    // Beacuse slide event reported before reaching long press time, not report long press event
    // even press time is longer than long press time.
    if (slide_status_wait_release && chan_long_press_flag != -1 
        && slide_happend_before_long_press) {
        *key = CAP_KEY_EVENT_NONE;
    }
    

    if ((cap_state[0].cur_state != CAP_KEY_EVENT_NONE || 
        cap_state[1].cur_state != CAP_KEY_EVENT_NONE || 
        cap_state[2].cur_state != CAP_KEY_EVENT_NONE) && !slide_status_wait_release) {
        if (current_pos_flag) {
            // pos_judge_slide = false;
            current_pos_flag = false;
            finger_press_pos = finger_pos;

            #ifdef SLIDE_GAP_METHOD
            // gap method
            if (first_data_flag) {
                CAPSENSOR_TRACE(0, "===start record x-pos===");
                pos_former_max_val = 0;
                pos_former_min_val = 0;
                pos_judge_slide = false;
                if (finger_pos >= 0) {
                    pos_max_val = finger_pos;
                    pos_min_val = finger_pos;
                } else {
                    pos_max_val = 0;
                    pos_min_val = 0;
                }

                first_data_flag = false;
                max_cnt = 0;
                min_cnt = 0;
                total_cnt = 0;
            } else {
                pos_former_max_val = pos_max_val;
                pos_former_min_val = pos_min_val;
		CAPSENSOR_TRACE(0,"capsensor state max & min val %d, %d", (int)(pos_former_max_val*10), (int)(pos_former_min_val*10));
                total_cnt++;
                if (finger_pos > pos_max_val && finger_pos >= 0) {
                    pos_max_val = finger_pos;
                    max_cnt = total_cnt;
                }
                if (finger_pos < pos_min_val && finger_pos >= 0) {
                    pos_min_val = finger_pos;
                    min_cnt = total_cnt;
                }
            }
            #endif

            #ifdef SLIDE_VAR_METHOD
            // var method
            pos_former_var = pos_var_value;
            welford_update_var(finger_pos);
            #endif
        }
    } else {
        if (current_pos_flag) {
            #ifdef SLIDE_GAP_METHOD
            // gap method
            float pos_cur_gap = pos_former_max_val - pos_former_min_val;
            CAPSENSOR_TRACE(0, "x_pos gap %d.%.2d",(int)pos_cur_gap,(int)((pos_cur_gap-(int)(pos_cur_gap))*100));
            if (!slide_status_wait_release && pos_cur_gap > pos_gap_thre) {
                pos_judge_slide = true;

                CAPSENSOR_TRACE(0, "x_pos judge slide when all channels release");
                CAPSENSOR_TRACE(0, "max_cnt %d, min_cnt %d",max_cnt,min_cnt);
            }

            current_pos_flag = false;
            // finger_press_pos = 0;

            // first_data_flag = true;
            // pos_former_max_val = 0;
            // pos_former_min_val = 0;
            #endif

            #ifdef SLIDE_VAR_METHOD
            // var method
            if (pos_count_value > 1)
            pos_var_value =  pos_former_var / (pos_count_value-1);

            // if (pos_var_value > pos_var_thre)
            // pos_judge_slide = true;

            current_pos_flag = false;
            finger_press_pos = 0;

            pos_var_value = 0;
            pos_count_value = 0;
            pos_mean_value = 0;
            #endif
        }
    }

    float pos_cur_gap = pos_former_max_val - pos_former_min_val;
    CAPSENSOR_TRACE(0, "x_pos gap %d.%.2d",(int)pos_cur_gap,(int)((pos_cur_gap-(int)(pos_cur_gap))*100));
    if (!slide_status_wait_release && pos_cur_gap > pos_gap_thre) {
        swipe_distance = pos_cur_gap;
        slide_status_wait_release = true;
        pos_judge_slide = true;
        pos_former_max_val = 0;
        pos_former_min_val = 0;
        first_data_flag = true;
        pos_var_value = 0;
        pos_count_value = 0;
        pos_mean_value = 0;
        CAPSENSOR_TRACE(0, "x_pos judge slide when there stil have channels not released");
        CAPSENSOR_TRACE(0, "max_cnt %d, min_cnt %d",max_cnt,min_cnt);
    } else {
        pos_judge_slide = false;
    }



    if (pos_judge_slide) {

        if (max_cnt < min_cnt) {
            key_return = CAP_KEY_EVENT_UPSLIDE;
            CAPSENSOR_TRACE(0,"capensor state = raw finger position correct upslide!");
            for (uint8_t i = 0;i < 3;i++) {
                cap_state[i].pre_state = CAP_KEY_EVENT_NONE;
            }

            for (uint8_t i = 0;i < 3;i++) {
                pressed_flag_index[i] = 0;
                keyup_flag_index[i] = 0;
            }
            return key_return;
        } else if (max_cnt > min_cnt ) {
            key_return = CAP_KEY_EVENT_DOWNSLIDE;

            CAPSENSOR_TRACE(0,"capensor state = raw finger position correct downslide!");
            for (uint8_t i = 0;i < 3;i++) {
                cap_state[i].pre_state = CAP_KEY_EVENT_NONE;
            }

            for (uint8_t i = 0;i < 3;i++) {
                pressed_flag_index[i] = 0;
                keyup_flag_index[i] = 0;
            }
            return key_return;
        }

       
    }

    switch(cap_state[channels].pre_state)
    {
        case CAP_KEY_EVENT_NONE:
            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                timer_start[channels] = sample_cnt[channels];
                cap_state[channels].pre_state = CAP_KEY_EVENT_CLICK;
                // CAPSENSOR_TRACE(0, "cap_state[channels].pre_state  NONE--->CLICK");
            }
            else
            {
                key_return = *key;
                // CAPSENSOR_TRACE(0, "slide -1 cap_state[i].pre_state -->NONE");
            }
            break;
        case CAP_KEY_EVENT_CLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }

            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_DOUBLECLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " double click times =%d", cnt_gap_time);
            }
            else if (*key == CAP_KEY_EVENT_CLICK_AND_LONGPRESS)
            {
                key_return = CAP_KEY_EVENT_CLICK_AND_LONGPRESS;
                // cap_state[channels].pre_state = CAP_KEY_EVENT_NONE;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " one click and long click times =%d", cnt_gap_time);
            }
            else if (*key == CAP_KEY_EVENT_CLICK_AND_LONGLONGPRESS)
            {
                key_return = CAP_KEY_EVENT_CLICK_AND_LONGLONGPRESS;
                reset_flag[channels] = false;
                //cap_state[channels].pre_state = APP_KEY_EVENT_NONE;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " one click and longlong click times =%d", cnt_gap_time);
            }
            else
            {
                if(click_up_flag[channels])
                {
                    timer_stop[channels] = sample_cnt[channels];
                    cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                    CAPSENSOR_TRACE(1, " slide_flag status =%d", slide_flag);
                    CAPSENSOR_TRACE(1, " single click cnt_gap_time =%d", cnt_gap_time);
                    if (!pos_judge_slide && !slide_status_wait_release && cnt_gap_time >= cap_touch_config.cap_key_double_interval)
                    {
                        // capsensor_common_map &= ~cap_get_user(channels);
                        if (capsensor_common_map == 0) {
                            key_return = capsensor_event_judge(timer_start, timer_stop);
                            CAPSENSOR_TRACE(1, "one click times =%d", cnt_gap_time);
                        } else {
                            CAPSENSOR_TRACE(1, "capsensor_common_map =%d , other channel pressed!!!", capsensor_common_map);
                        }
                    }
                }
            }
            break;
        case CAP_KEY_EVENT_DOUBLECLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }
            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_TRIPLECLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " triple click times =%d", cnt_gap_time);
            }
            else if (*key == CAP_KEY_EVENT_DOUBLECLICK_AND_LONGLONGPRESS)
            {
                key_return = CAP_KEY_EVENT_DOUBLECLICK_AND_LONGLONGPRESS;
                reset_flag[channels] = false;
                //cap_state[channels].pre_state = APP_KEY_EVENT_NONE;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " double click and longlong click times =%d", cnt_gap_time);
            }
            else
            {
                if(click_up_flag[channels])
                {
                    timer_stop[channels] = sample_cnt[channels];
                    cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                    if (!slide_status_wait_release && cnt_gap_time >= cap_touch_config.cap_key_triple_interval)
                    {
                        // capsensor_common_map &= ~cap_get_user(channels);
                        if (capsensor_common_map == 0) {
                            key_return = capsensor_event_judge(timer_start, timer_stop);
                            CAPSENSOR_TRACE(1, "double click times =%d", cnt_gap_time);
                        } else {
                            CAPSENSOR_TRACE(1, "capsensor_common_map =%d , other channel pressed!!!", capsensor_common_map);
                        }
                    }
                }
            }
            break;
        case CAP_KEY_EVENT_TRIPLECLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }
            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_ULTRACLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " four click times =%d", cnt_gap_time);
            }
            else if (*key == CAP_KEY_EVENT_TRIPLECLICK_AND_LONGLONGPRESS)
            {
                key_return = CAP_KEY_EVENT_TRIPLECLICK_AND_LONGLONGPRESS;
                reset_flag[channels] = false;
                //cap_state[channels].pre_state = APP_KEY_EVENT_NONE;
                timer_stop[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " triple click and longlong click times =%d", cnt_gap_time);
            }
            else
            {
                if(click_up_flag[channels])
                {
                    timer_stop[channels] = sample_cnt[channels];
                    cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                    if (!slide_status_wait_release && cnt_gap_time >= cap_touch_config.cap_key_ultra_interval)
                    {
                        // capsensor_common_map &= ~cap_get_user(channels);
                        if (capsensor_common_map == 0) {
                            key_return = capsensor_event_judge(timer_start, timer_stop);
                            CAPSENSOR_TRACE(1, "triple click time =%d", cnt_gap_time);
                        } else {
                            CAPSENSOR_TRACE(1, "capsensor_common_map =%d , other channel pressed!!!", capsensor_common_map);
                        }
                    }
                }
            }
            break;
        case CAP_KEY_EVENT_ULTRACLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }
            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_RAMPAGECLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " five click times =%d", cnt_gap_time);
            }
            else
            {
                timer_stop[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                if (cnt_gap_time >= cap_touch_config.cap_key_rampage_interval)
                {
                    //capsensor_common_map &= ~cap_get_user(channels);
                    if (capsensor_common_map == 0) {
                        key_return = capsensor_event_judge(timer_start, timer_stop);
                        CAPSENSOR_TRACE(1, "four click time =%d", cnt_gap_time);
                    } else {
                        CAPSENSOR_TRACE(1, "capsensor_common_map =%d , other channel pressed!!!", capsensor_common_map);
                    }
                }
            }
            break;
        case CAP_KEY_EVENT_RAMPAGECLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }
            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_SIXCLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " six click times =%d", cnt_gap_time);
            }
            else
            {
                timer_stop[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                if (cnt_gap_time >= cap_touch_config.cap_key_rampage_interval)
                {
                    //capsensor_common_map &= ~cap_get_user(channels);
                    if (capsensor_common_map == 0) {
                        key_return = capsensor_event_judge(timer_start, timer_stop);
                        CAPSENSOR_TRACE(1, "five click time =%d", cnt_gap_time);
                    } else {
                        CAPSENSOR_TRACE(1, "capsensor_common_map =%d , other channel pressed!!!", capsensor_common_map);
                    }
                }
            }
            break;

        case CAP_KEY_EVENT_SIXCLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }

            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_SEVENCLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " seven click times =%d", cnt_gap_time);
            }
            else
            {
                timer_stop[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                if (cnt_gap_time >= cap_touch_config.cap_key_rampage_interval)
                {
                    key_return = CAP_KEY_EVENT_SIXCLICK;
                    reset_flag[channels] = false;
                    cap_state[channels].pre_state = CAP_KEY_EVENT_NONE;
                    CAPSENSOR_TRACE(1, "six click times =%d", cnt_gap_time);
                }
            }
            break;
        case CAP_KEY_EVENT_SEVENCLICK:
            if(*key == CAP_KEY_EVENT_DOWN)
            {
                key_return = CAP_KEY_EVENT_DOWN;
            }

            if (*key == CAP_KEY_EVENT_CLICK)
            {
                key_return = CAP_KEY_EVENT_UP;
                cap_state[channels].pre_state = CAP_KEY_EVENT_SEVENCLICK;
                timer_start[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                CAPSENSOR_TRACE(1, " seven click times =%d", cnt_gap_time);
            }
            else
            {
                timer_stop[channels] = sample_cnt[channels];
                cnt_gap_time = cal_time_gap_for_cnt(timer_start[channels], timer_stop[channels]);
                if (cnt_gap_time >= cap_touch_config.cap_key_rampage_interval)
                {
                    key_return = CAP_KEY_EVENT_SEVENCLICK;
                    reset_flag[channels] = false;
                    cap_state[channels].pre_state = CAP_KEY_EVENT_NONE;
                    CAPSENSOR_TRACE(1, "seven click times =%d", cnt_gap_time);
                }
            }
            break;
    }

    return key_return;
}   /* end key_read */

/***************************************************************************
 * @brief touch key data processing function
 *
 * @param data pointer of data
 * @param len data len
 * @return CAP_KEY_STATUS
 ***************************************************************************/
CAP_KEY_STATUS capsensor_touch_process(struct capsensor_sample_data * data, int ch_num,  uint32_t * chan_data_sum, int len, uint64_t * timer_start, uint64_t * timer_stop)
{
    int32_t samp1;
    int32_t samp_array[CAP_USED_TOUCH_NUM];
    float dc[CAP_USED_TOUCH_NUM];
    uint8_t key     = 0;
    uint8_t keydown = 0;
    uint8_t counti  = 0;
    CAP_KEY_STATUS status;

    for (uint8_t i = 0; i < CAP_USED_TOUCH_NUM; i++) {
        sample_cnt[i]++;
    }

    calcuate_ch_adc_sum(data, ch_num, chan_data_sum, len);

    for (uint8_t i = 0; i < CAP_USED_TOUCH_NUM; i++) {
#if (CHIP_CAPSENSOR_VER > 0)
        samp1 = -chan_data_sum[touch_data_index[i]];
#else
        samp1 = chan_data_sum[touch_data_index[i]];
#endif
        dc[i] = dc_value(samp1, i);
        samp_array[i] = samp1;
        pos_data[i] = (float)(samp1 - dc[i]);
        touch_diff[i] = (int)(samp1 - dc[i]);
        CAPSENSOR_TRACE(0, "ch index = %d, dc = %d, smap1 = %d, samp1-dc = %d\n", touch_data_index[i], (int)dc[i], samp1, samp1-(int)dc[i]);
    }

    current_pos_flag = true;
    finger_pos = cal_finger_pos(pos_data);

    for (uint8_t i = 0; i < CAP_USED_TOUCH_NUM; i++) {

        if ((keydown == CAP_KEY_EVENT_CLICK) || (keydown == CAP_KEY_EVENT_UP)) { //debounce
            counti++;
            if (counti >= (CAP_SAMP_FS / 10 - 1)) {
                keydown = 0;
                counti  = 0;
            }
            CAPSENSOR_TRACE(1, "counti = %d", counti);
        } else {
            key = key_read(samp_array[i], dc[i], &keydown, i, timer_start, timer_stop);
        }

        if (key > CAP_KEY_EVENT_NONE) {
             switch (key) {
                case CAP_KEY_EVENT_DOWN:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is click down", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_UP:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is click up", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_CLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is single click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_DOUBLECLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is double click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_TRIPLECLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is triple click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_ULTRACLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is ultra click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_RAMPAGECLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is rampage click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_SIXCLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is six click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_SEVENCLICK:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is seven click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_LONGPRESS:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is long click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_LONGLONGPRESS:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is longlong click", touch_data_index[i], status.event);
                break;

                case CAP_KEY_EVENT_UPSLIDE:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is upsilde click", touch_data_index[i], status.event);
                    // CAPSENSOR_TRACE(0, "capsensor state [d1]1= : %d.%04d", (int)d1, (int)((d1-(int)d1)*10000));
                    // CAPSENSOR_TRACE(0, "capsensor state [d2]1= : %d.%04d",  (int)d2, (int)((d2-(int)d2)*10000));
                break;

                case CAP_KEY_EVENT_DOWNSLIDE:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is downslide click", touch_data_index[i], status.event);
                    // CAPSENSOR_TRACE(0, "capsensor state [d1]2= : %d.%04d", (int)d1, (int)((d1-(int)d1)*10000));
                    // CAPSENSOR_TRACE(0, "capsensor state [d2]2= : %d.%04d",  (int)d2, (int)((d2-(int)d2)*10000));
                break;

                case CAP_KEY_EVENT_CLICK_AND_LONGPRESS:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is click and long click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_CLICK_AND_LONGLONGPRESS:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is click and longlong click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_DOUBLECLICK_AND_LONGLONGPRESS:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is double click and longlong click", touch_data_index[i], status.event);
                    break;

                case CAP_KEY_EVENT_TRIPLECLICK_AND_LONGLONGPRESS:
                    status.event = key;
                    CAPSENSOR_TRACE(1, "chan=%d presskey=%d is triple click and longlong click", touch_data_index[i], status.event);
                    break;

                default:
                    CAPSENSOR_TRACE(0, "invalid key =%d", key);
                    key = CAP_KEY_EVENT_NONE;
                    break;
            }
        }
        keydown = CAP_KEY_EVENT_NONE;
        key = CAP_KEY_EVENT_NONE;
    }
    /* end of new code */

    return status;
}

