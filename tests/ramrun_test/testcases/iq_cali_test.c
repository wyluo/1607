/***************************************************************************
 *
 * Copyright 2015-2020 BES.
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
#ifdef IQ_CALI_TEST

#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include "pmu.h"
#include "hal_trace.h"
#include "hal_sysfreq.h"
#include "hal_dma.h"
#include "hal_btdump.h"
#include "bt_drv.h"

#define buffer_num        (6)       //min 1,The maximum value depends on the size of the RAM
#define buffer_size       (3*1024)  //word    ,dam max tx size = 0xFFF,HAL_DMA_MAX_DESC_XFER_SIZE
#define word_to_halfword  (2)

union unionDAM_data
{
  uint16_t DAM_dataInfo[buffer_num * buffer_size * word_to_halfword];
  struct
  {
    uint16_t DAM_data[buffer_num][buffer_size * word_to_halfword];
  }DAM_dataPackage;
}__attribute__((aligned(2)));

extern void btdrv_start_bt(void);
extern void check_mem_data(void* data, int len);
//extern int bt_iqimb_dma_enable ( short * dma_dst_data, uint16_t size);
extern volatile int iqimb_dma_status;
/***********************************matlab code*********************************
clear all;
close all;

%%%%%%%%%%%%% read in data %%%%%%%%%%%%%
fid=fopen('23.txt','r');
% for i=1:1
%     fgetl(fid);
% end
[data]=fscanf(fid,'%x',inf);
index = data > 32768; data(index) = data(index) - 65536;

num=1500;
data_i = data(1:2:num*4); data_q = data(2:2:num*4); %split data to I/Q
data_i = data_i(1:2:num*2); data_q = data_q(1:2:num*2); %discard the repeated data
data_i = data_i-mean(data_i); data_q = data_q-mean(data_q); %remove dc value

figure;
hold on; plot(data_i,'b*-'); grid on;
hold on; plot(data_q,'r*-');
%break;
%%%%%%%%%%%%% filter high fre noise %%%%%%%%%%%%%
fs = 13e6; bw = 1.7e6;
[A B] = butter(10,bw/(fs/2),'low');
% fvtool(A,B,13e6)
data_i_lpf = filter(A,B,data_i);
data_q_lpf = filter(A,B,data_q);
% data_i_lpf = data_i;
% data_q_lpf = data_q;
% figure;
% plot(data_i,'b-'); grid on;
% hold on; plot(data_i_lpf,'r-');

%%%%%%%%%%%%% calculate delta phs and amp %%%%%%%%%%%%%
wave_i = data_i_lpf(81:end);%discard first 80 unsettled points of filter output
wave_q = data_q_lpf(81:end);
num = num - 80;

wave_start = wave_i(1:40);%40 ponits is about x1.5 cycle of 500K
[value_start index_start] = max(wave_start);%find the max value/index in first 40 points
wave_end = wave_i(num-39:num);
[value_end index_end] = max(wave_end);%find the max value/index in last 40 points
wave_i = wave_i(index_start:num-(40-index_end)-1);%make waves start and end at peak of sinewave which means integer cycle
wave_q = wave_q(index_start:num-(40-index_end)-1);
num = num-index_start+1-(40-index_end+1);

amp_i = sqrt(sum(wave_i.^2)/num)*1.414213562373095;%make I/Q to be the same amplitude
amp_q = sqrt(sum(wave_q.^2)/num)*1.414213562373095;
delta_amp_dB = 20*log10(amp_i/amp_q)
wave_i = wave_i/(amp_i/amp_q);

figure;
hold on; plot(wave_i,'b*-'); grid on;
hold on; plot(wave_q,'r*-');

avr = (sum(wave_i.*wave_q)/(amp_q^2))/num;
delta_phs = acos(avr*2)/pi*180

%%%%%%%%%%%%%%%% cplx fft %%%%%%%%%%%%%
% wave_cplx = wave_i + j*wave_q;
% wave_cplx = wave_i;
% nfft=length(wave_cplx);
% window = hann(nfft);
% fft_pwr_cplx = 10*log10(abs(fft(wave_cplx.*window,nfft)/nfft).^2);
% fbin = fs/nfft;
% fx = fbin*[0:1:nfft/2];
% figure;
% semilogx(fx,fft_pwr_cplx(1:round(nfft/2)),'r-');grid on; hold on;

%%%%%%%%%%%%%%%% IQ Compensation %%%%%%%%%%%%%
*******************************************************************************/
static uint8_t ButterworthFilter(uint16_t *data, uint32_t datalength, float *pdelta_phs, float *pdelta_amp_dB)
{
  uint32_t i = 0;
  uint32_t j = 0;

#define pi                  ((float)(3.141592653589793))
#define num                 (600*buffer_num)//(1500*buffer_num)
#define butter_N            (10+1)  //Filter order
#define remove_head_length  (80)
#define max_data_length     (buffer_num*buffer_size*word_to_halfword+1024)
#define pick_max_data_len   (40)
#define max_data_value      (150)

  static int32_t temp_data[max_data_length] = {0};
  static float data_i[num * 2] = {0.0};
  static float data_q[num * 2] = {0.0};
  static float sum_i = 0.0;
  static float sum_q = 0.0;
  static float mean_i = 0.0;
  static float mean_q = 0.0;

  //Note: In order not to let the stack overflow, all global variables are used,@tanwenchen  ,2020-06-19
  //Filter coefficient, calculated by matlab
  static float butter_A[butter_N] = { 1.60788555272828e-05,
                                      0.000160788555272828,
                                      0.000723548498727726,
                                      0.00192946266327394 ,
                                      0.00337655966072939 ,
                                      0.00405187159287527 ,
                                      0.00337655966072939 ,
                                      0.00192946266327394 ,
                                      0.000723548498727726,
                                      0.000160788555272828,
                                      1.60788555272828e-05,
                                    };
  static float butter_B[butter_N] = { 1 ,
                                      -4.75625815931549 ,
                                      10.9712232920882  ,
                                      -15.8047609969460 ,
                                      15.5799282165915  ,
                                      -10.9034030359435 ,
                                      5.45881296650456  ,
                                      -1.92322060894647 ,
                                      0.454979192720614 ,
                                      -0.0651071964561710,
                                      0.00427107776278315,
                                    };
  static float data_i_lpf[num * 2] = {0.0};
  static float data_q_lpf[num * 2] = {0.0};
  static float wave_i[num * 2] = {0.0};
  static float wave_q[num * 2] = {0.0};
  static float amp_i = 0.0;
  static float amp_q = 0.0;
  static float delta_amp_dB = 0.0;
  static float avr = 0.0;
  static float delta_phs = 0.0;

  if(datalength > max_data_length)
  {
    TRACE(0,"error:data length too long,location=%s,Line=%d,datalength=%d",__FUNCTION__,__LINE__,datalength);
    return 1;//length error
  }
  //Restore to signed data
  for (i = 0; i < datalength; i++)
  {
    if (data[i] > 32768)
    {
      temp_data[i] = data[i] - 65536;

      temp_data[i+1]=0-temp_data[i];
      if(temp_data[i+1] > max_data_value)
      {
        TRACE(0,"error:data too large,location=%s,Line=%d,temp_data[%d]=%d",__FUNCTION__,__LINE__,i,temp_data[i]);
        return 2;
      }
    }
    else
    {
      temp_data[i] = data[i];
      if(temp_data[i] > max_data_value)
      {
        TRACE(0,"error:data too large,location=%s,Line=%d,temp_data[%d]=%d",__FUNCTION__,__LINE__,i,temp_data[i]);
        return 3;
      }
    }
  }
  //split data to I/Q
  for (j = 0, i = 0; i < 4 * num; i += 2)
  {
    data_i[j] = (float)temp_data[i + 0];
    data_q[j] = (float)temp_data[i + 1];
    j++;
  }
  //discard the repeated data
  for (j = 0, i = 0; i < 2 * num; i += 2)
  {
    data_i[j] = data_i[i + 0];
    data_q[j] = data_q[i + 0];
    j++;
  }
  //Calculate the sum
  sum_i = 0.0;
  sum_q = 0.0;
  for (i = 0; i < j; i++)
  {
    sum_i += data_i[i];
    sum_q += data_q[i];
  }
  //Calculate the mean
  mean_i = (float)sum_i / (float)j;
  mean_q = (float)sum_q / (float)j;
  //remove dc value
  for (i = 0; i < j; i++)
  {
    data_i[i] -= mean_i;
    data_q[i] -= mean_q;
  }
  //filter principle
  /*
  Yn    :outout data
  Xn    :input  data
  Ax,Bx :butter Filter coefficient
  Yn=A0*Xn+A1*X(n-1)+A2*X(n-2)+A3*X(n-3)+A4*X(n-4)+A5*X(n-5)+A6*X(n-6)+A7*X(n-7)+A8*X(n-8)+A9*X(n-9)+A10*X(n-10)-(
     B0*Yn+B1*Y(n-1)+B2*Y(n-2)+B3*Y(n-3)+B4*Y(n-4)+B5*Y(n-5)+B6*Y(n-6)+B7*Y(n-7)+B8*Y(n-8)+B9*Y(n-9)+B10*Y(n-10))

  B0-Yyn = 0, so it can be removed                        tanwenchen  2020-06-16
  */
  static float Y_n_i[butter_N] = {0.0}; //filter windows
  static float Y_n_q[butter_N] = {0.0}; //filter windows
  for (i = 0; i < j; i++)
  {
    switch(i)
    {
      case 0:
      {
        //i
        data_i_lpf[i]=butter_A[i]*data_i[i];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[i]*data_q[i];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 1:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[1]+
                      butter_A[1]*data_i[0]-
                                                butter_B[1]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[1]+
                      butter_A[1]*data_q[0]-
                                                butter_B[1]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 2:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[2]+
                      butter_A[1]*data_i[1]+
                      butter_A[2]*data_i[0]-
                                                butter_B[1]*Y_n_i[1]-
                                                butter_B[2]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[2]+
                      butter_A[1]*data_q[1]+
                      butter_A[2]*data_q[0]-
                                                butter_B[1]*Y_n_q[1]-
                                                butter_B[2]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 3:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[3]+
                      butter_A[1]*data_i[2]+
                      butter_A[2]*data_i[1]+
                      butter_A[3]*data_i[0]-
                                                butter_B[1]*Y_n_i[2]-
                                                butter_B[2]*Y_n_i[1]-
                                                butter_B[3]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[3]+
                      butter_A[1]*data_q[2]+
                      butter_A[2]*data_q[1]+
                      butter_A[3]*data_q[0]-
                                                butter_B[1]*Y_n_q[2]-
                                                butter_B[2]*Y_n_q[1]-
                                                butter_B[3]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 4:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[4]+
                      butter_A[1]*data_i[3]+
                      butter_A[2]*data_i[2]+
                      butter_A[3]*data_i[1]+
                      butter_A[4]*data_i[0]-
                                                butter_B[1]*Y_n_i[3]-
                                                butter_B[2]*Y_n_i[2]-
                                                butter_B[3]*Y_n_i[1]-
                                                butter_B[4]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[4]+
                      butter_A[1]*data_q[3]+
                      butter_A[2]*data_q[2]+
                      butter_A[3]*data_q[1]+
                      butter_A[4]*data_q[0]-
                                                butter_B[1]*Y_n_q[3]-
                                                butter_B[2]*Y_n_q[2]-
                                                butter_B[3]*Y_n_q[1]-
                                                butter_B[4]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 5:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[5]+
                      butter_A[1]*data_i[4]+
                      butter_A[2]*data_i[3]+
                      butter_A[3]*data_i[2]+
                      butter_A[4]*data_i[1]+
                      butter_A[5]*data_i[0]-
                                                butter_B[1]*Y_n_i[4]-
                                                butter_B[2]*Y_n_i[3]-
                                                butter_B[3]*Y_n_i[2]-
                                                butter_B[4]*Y_n_i[1]-
                                                butter_B[5]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[5]+
                      butter_A[1]*data_q[4]+
                      butter_A[2]*data_q[3]+
                      butter_A[3]*data_q[2]+
                      butter_A[4]*data_q[1]+
                      butter_A[5]*data_q[0]-
                                                butter_B[1]*Y_n_q[4]-
                                                butter_B[2]*Y_n_q[3]-
                                                butter_B[3]*Y_n_q[2]-
                                                butter_B[4]*Y_n_q[1]-
                                                butter_B[5]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 6:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[6]+
                      butter_A[1]*data_i[5]+
                      butter_A[2]*data_i[4]+
                      butter_A[3]*data_i[3]+
                      butter_A[4]*data_i[2]+
                      butter_A[5]*data_i[1]+
                      butter_A[6]*data_i[0]-
                                                butter_B[1]*Y_n_i[5]-
                                                butter_B[2]*Y_n_i[4]-
                                                butter_B[3]*Y_n_i[3]-
                                                butter_B[4]*Y_n_i[2]-
                                                butter_B[5]*Y_n_i[1]-
                                                butter_B[6]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[6]+
                      butter_A[1]*data_q[5]+
                      butter_A[2]*data_q[4]+
                      butter_A[3]*data_q[3]+
                      butter_A[4]*data_q[2]+
                      butter_A[5]*data_q[1]+
                      butter_A[6]*data_q[0]-
                                                butter_B[1]*Y_n_q[5]-
                                                butter_B[2]*Y_n_q[4]-
                                                butter_B[3]*Y_n_q[3]-
                                                butter_B[4]*Y_n_q[2]-
                                                butter_B[5]*Y_n_q[1]-
                                                butter_B[6]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 7:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[7]+
                      butter_A[1]*data_i[6]+
                      butter_A[2]*data_i[5]+
                      butter_A[3]*data_i[4]+
                      butter_A[4]*data_i[3]+
                      butter_A[5]*data_i[2]+
                      butter_A[6]*data_i[1]+
                      butter_A[7]*data_i[0]-
                                                butter_B[1]*Y_n_i[6]-
                                                butter_B[2]*Y_n_i[5]-
                                                butter_B[3]*Y_n_i[4]-
                                                butter_B[4]*Y_n_i[3]-
                                                butter_B[5]*Y_n_i[2]-
                                                butter_B[6]*Y_n_i[1]-
                                                butter_B[7]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[7]+
                      butter_A[1]*data_q[6]+
                      butter_A[2]*data_q[5]+
                      butter_A[3]*data_q[4]+
                      butter_A[4]*data_q[3]+
                      butter_A[5]*data_q[2]+
                      butter_A[6]*data_q[1]+
                      butter_A[7]*data_q[0]-
                                                butter_B[1]*Y_n_q[6]-
                                                butter_B[2]*Y_n_q[5]-
                                                butter_B[3]*Y_n_q[4]-
                                                butter_B[4]*Y_n_q[3]-
                                                butter_B[5]*Y_n_q[2]-
                                                butter_B[6]*Y_n_q[1]-
                                                butter_B[7]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 8:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[8]+
                      butter_A[1]*data_i[7]+
                      butter_A[2]*data_i[6]+
                      butter_A[3]*data_i[5]+
                      butter_A[4]*data_i[4]+
                      butter_A[5]*data_i[3]+
                      butter_A[6]*data_i[2]+
                      butter_A[7]*data_i[1]+
                      butter_A[8]*data_i[0]-
                                                butter_B[1]*Y_n_i[7]-
                                                butter_B[2]*Y_n_i[6]-
                                                butter_B[3]*Y_n_i[5]-
                                                butter_B[4]*Y_n_i[4]-
                                                butter_B[5]*Y_n_i[3]-
                                                butter_B[6]*Y_n_i[2]-
                                                butter_B[7]*Y_n_i[1]-
                                                butter_B[8]*Y_n_i[0];
        Y_n_i[i]=data_i_lpf[i];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[8]+
                      butter_A[1]*data_q[7]+
                      butter_A[2]*data_q[6]+
                      butter_A[3]*data_q[5]+
                      butter_A[4]*data_q[4]+
                      butter_A[5]*data_q[3]+
                      butter_A[6]*data_q[2]+
                      butter_A[7]*data_q[1]+
                      butter_A[8]*data_q[0]-
                                                butter_B[1]*Y_n_q[7]-
                                                butter_B[2]*Y_n_q[6]-
                                                butter_B[3]*Y_n_q[5]-
                                                butter_B[4]*Y_n_q[4]-
                                                butter_B[5]*Y_n_q[3]-
                                                butter_B[6]*Y_n_q[2]-
                                                butter_B[7]*Y_n_q[1]-
                                                butter_B[8]*Y_n_q[0];
        Y_n_q[i]=data_q_lpf[i];
        break;
      }
      case 9:
      {
        //i
        data_i_lpf[i]=butter_A[0]*data_i[9]+
                      butter_A[1]*data_i[8]+
                      butter_A[2]*data_i[7]+
                      butter_A[3]*data_i[6]+
                      butter_A[4]*data_i[5]+
                      butter_A[5]*data_i[4]+
                      butter_A[6]*data_i[3]+
                      butter_A[7]*data_i[2]+
                      butter_A[8]*data_i[1]+
                      butter_A[9]*data_i[0]-
                                                butter_B[1]*Y_n_i[8]-
                                                butter_B[2]*Y_n_i[7]-
                                                butter_B[3]*Y_n_i[6]-
                                                butter_B[4]*Y_n_i[5]-
                                                butter_B[5]*Y_n_i[4]-
                                                butter_B[6]*Y_n_i[3]-
                                                butter_B[7]*Y_n_i[2]-
                                                butter_B[8]*Y_n_i[1]-
                                                butter_B[9]*Y_n_i[0];

        //q
        data_q_lpf[i]=butter_A[0]*data_q[9]+
                      butter_A[1]*data_q[8]+
                      butter_A[2]*data_q[7]+
                      butter_A[3]*data_q[6]+
                      butter_A[4]*data_q[5]+
                      butter_A[5]*data_q[4]+
                      butter_A[6]*data_q[3]+
                      butter_A[7]*data_q[2]+
                      butter_A[8]*data_q[1]+
                      butter_A[9]*data_q[0]-
                                                butter_B[1]*Y_n_q[8]-
                                                butter_B[2]*Y_n_q[7]-
                                                butter_B[3]*Y_n_q[6]-
                                                butter_B[4]*Y_n_q[5]-
                                                butter_B[5]*Y_n_q[4]-
                                                butter_B[6]*Y_n_q[3]-
                                                butter_B[7]*Y_n_q[2]-
                                                butter_B[8]*Y_n_q[1]-
                                                butter_B[9]*Y_n_q[0];
        break;
      }
      default:
      {
        //i
        data_i_lpf[i]=butter_A[ 0]*data_i[i-0 ]+
                      butter_A[ 1]*data_i[i-1 ]+
                      butter_A[ 2]*data_i[i-2 ]+
                      butter_A[ 3]*data_i[i-3 ]+
                      butter_A[ 4]*data_i[i-4 ]+
                      butter_A[ 5]*data_i[i-5 ]+
                      butter_A[ 6]*data_i[i-6 ]+
                      butter_A[ 7]*data_i[i-7 ]+
                      butter_A[ 8]*data_i[i-8 ]+
                      butter_A[ 9]*data_i[i-9 ]+
                      butter_A[10]*data_i[i-10]-
                                                  butter_B[ 1]*data_i_lpf[i- 1]-
                                                  butter_B[ 2]*data_i_lpf[i- 2]-
                                                  butter_B[ 3]*data_i_lpf[i- 3]-
                                                  butter_B[ 4]*data_i_lpf[i- 4]-
                                                  butter_B[ 5]*data_i_lpf[i- 5]-
                                                  butter_B[ 6]*data_i_lpf[i- 6]-
                                                  butter_B[ 7]*data_i_lpf[i- 7]-
                                                  butter_B[ 8]*data_i_lpf[i- 8]-
                                                  butter_B[ 9]*data_i_lpf[i- 9]-
                                                  butter_B[10]*data_i_lpf[i-10];

        //q
        data_q_lpf[i]=butter_A[ 0]*data_q[i-0 ]+
                      butter_A[ 1]*data_q[i-1 ]+
                      butter_A[ 2]*data_q[i-2 ]+
                      butter_A[ 3]*data_q[i-3 ]+
                      butter_A[ 4]*data_q[i-4 ]+
                      butter_A[ 5]*data_q[i-5 ]+
                      butter_A[ 6]*data_q[i-6 ]+
                      butter_A[ 7]*data_q[i-7 ]+
                      butter_A[ 8]*data_q[i-8 ]+
                      butter_A[ 9]*data_q[i-9 ]+
                      butter_A[10]*data_q[i-10]-
                                                  butter_B[ 1]*data_q_lpf[i- 1]-
                                                  butter_B[ 2]*data_q_lpf[i- 2]-
                                                  butter_B[ 3]*data_q_lpf[i- 3]-
                                                  butter_B[ 4]*data_q_lpf[i- 4]-
                                                  butter_B[ 5]*data_q_lpf[i- 5]-
                                                  butter_B[ 6]*data_q_lpf[i- 6]-
                                                  butter_B[ 7]*data_q_lpf[i- 7]-
                                                  butter_B[ 8]*data_q_lpf[i- 8]-
                                                  butter_B[ 9]*data_q_lpf[i- 9]-
                                                  butter_B[10]*data_q_lpf[i-10];
        break;
      }
    }
  }

  if (j > remove_head_length)
  {
    j = j - remove_head_length;
  }
  else
  {
    TRACE(0,"error:data length too short,location=%s,Line=%d,j=%d",__FUNCTION__,__LINE__,j);
    return 4;
  }
  //remove head
  for (i = 0; i < j; i++)
  {
    wave_i[i] = data_i_lpf[i + remove_head_length];
    wave_q[i] = data_q_lpf[i + remove_head_length];
  }
  /*----------------------------------------------------------------------------
  Fang Fei said:
  At present, the accuracy of the calculation phase method depends on the integer
  sinewave period, and the frequency of each chip is not fixed, can not directly
  calculate how many points are just integer cycle. So I added a program to make
  the last calculation of the waveform used by phase start and end from the peak
  of sinewave to ensure the integer cycle.  tanwenchen   2020-06-28 */

  float wave_start_max = 0.0;
  float wave_end_max = 0.0;
  uint32_t index_start=0;
  uint32_t index_end=0;

  //find start index
  for(i=0;i<pick_max_data_len;i++)
  {
    if(i==0)
    {
      wave_start_max=wave_i[i];
    }
    else
    {
      if(wave_i[i] > wave_start_max)
      {
        wave_start_max=wave_i[i];
        index_start=i;
      }
    }
  }
  //find end index
  for(i=0;i<pick_max_data_len;i++)
  {
    if(i==0)
    {
      wave_end_max=wave_i[j-pick_max_data_len+1+i-1];//j counts from 1, so here needs to be reduced by one
    }
    else
    {
      if(wave_i[j-pick_max_data_len+1+i-1] > wave_end_max)
      {
        wave_end_max=wave_i[j-pick_max_data_len+1+i-1];
        index_end=i;
      }
    }
  }
  //remove tail
  j=j-pick_max_data_len+1+index_end-1+1-1;//j counts from 1, so here's a plus one,remove the max ponit,it is the start ponit,so here needs to be reduced by one(+1-1)
  //remove head
  for (i = 0; i < j-index_start; i++)
  {
    wave_i[i] = wave_i[i + index_start];
    wave_q[i] = wave_q[i + index_start];
  }
  j=j-index_start;//update head length
  //----------------------------------------------------------------------------
  sum_i = 0.0;
  sum_q = 0.0;
  for (i = 0; i < j; i++)
  {
    sum_i += wave_i[i] * wave_i[i];
    sum_q += wave_q[i] * wave_q[i];
  }
  amp_i = (float)sqrt(sum_i / (float)j) * (float)1.414213562373095;
  amp_q = (float)sqrt(sum_q / (float)j) * (float)1.414213562373095;
  delta_amp_dB = (float)20 * (float)log10(amp_i / amp_q);
  for (i = 0; i < j; i++)
  {
    wave_i[i] = wave_i[i] / (amp_i / amp_q);
  }

  //Calculate the sum
  sum_i = 0.0;
  for (i = 0; i < j; i++)
  {
    sum_i += wave_i[i] * wave_q[i];
  }
  avr = (sum_i / (amp_q * amp_q)) / (float)j;
  delta_phs = (float)acos(avr * 2) / pi * 180;

  *pdelta_phs     = delta_phs;
  *pdelta_amp_dB  = delta_amp_dB;

  //temp_data[0]=(int32_t)(delta_phs*1000);
  //temp_data[1]=(int32_t)(delta_amp_dB*1000);
  //TRACE(2,"delta_amp_dB=%d,delta_phs=%d",temp_data[1],temp_data[0]);
  return 0;
}
static void efuse_pmu_write(uint8_t reg, uint16_t val)
{
  uint16_t reversedVal = val;

  //reversedVal = ((reversedVal&0xFF) << 8)|(reversedVal>>8);
  pmu_write(ITNPMU_REG(reg), reversedVal);
}
//page range:0~0x0F
void efuse_write_2300ZA(uint8_t page, uint16_t val)
{
  efuse_pmu_write(0x46, 0x0001);
  efuse_pmu_write(0x46, 0x0009);
  efuse_pmu_write(0x46, 0x0019);

  uint32_t data_to_write = (val << 16) + val;

  for (uint32_t i = 0; i < 32; i++)
  {
    if ((data_to_write >> i) & 0x1)
    {
      uint32_t efuse_addr = page + 16 * i;
      uint32_t data_need_to_be_written = 0x0019 | (efuse_addr << 6);

      efuse_pmu_write(0x46, data_need_to_be_written);
      data_need_to_be_written = data_need_to_be_written | 0x20;
      efuse_pmu_write(0x46, data_need_to_be_written);
      data_need_to_be_written = data_need_to_be_written & 0xFFDF;
      efuse_pmu_write(0x46, data_need_to_be_written);
    }
  }
  efuse_pmu_write(0x46, 0x0009);
  efuse_pmu_write(0x46, 0x0001);
  efuse_pmu_write(0x46, 0x0000);
}
static void iq_cali_Process(uint16_t *ADdata,uint32_t datasize)
{
  //------------------iq cali data get and write function-----------------
  //                                           tanwenchen 2020-06-20@BJBES

  #define     __REG(x)                          (*(volatile unsigned int *)(x))
  #define     addr_save_iq_cali_data  __REG(0x400800F0)    //reserved addr

  #define addr_efuse        0x0D
  #define max_iq_cali_data  127
  #define start_bit_Integer 4
  #define start_bit_Symbol  11
  #define Fail_Symbol       0xFA11
  #define Succ_Symbol       0x9A55
  //#define efuse_read        1

  float delta_phs=0;
  float delta_amp_dB=0;
  uint32_t u32delta_phs=0;
  uint32_t u32delta_amp_dB=0;

  uint8_t  flag=0;
  uint16_t efuse_iq_cali_data=0;
  uint16_t temp=0;
#ifdef efuse_read
  uint16_t internal_efuse_data[32]={0};
#endif

  //---------------calc delta_phs---------------
  flag=ButterworthFilter((uint16_t *)ADdata,datasize,&delta_phs,&delta_amp_dB);
  if(flag)
  {
    addr_save_iq_cali_data=Fail_Symbol;
    TRACE(0,"ButterworthFilter fail,return=%d,value[0x400800F0]=0x%04X",flag,addr_save_iq_cali_data);
    return;
  }

  //---------------print data---------------
#if (IQ_CALI_ADDATA_LOG > 0)
  check_mem_data((uint16_t *)ADdata, datasize);
#endif

  //output test data
  u32delta_amp_dB=(uint32_t)(delta_amp_dB*1000000);
  u32delta_phs=(uint32_t)(delta_phs*1000000);

  TRACE(3,"delta_amp_dB*1000000=%u,delta_phs*1000000=%u",u32delta_amp_dB,u32delta_phs);

  //---------------Format iq cali data---------------
  /*
  data -=90;
  Bit[15~12]：reserved,4bits，default 0
  Bit[11]   ：Symbol bits，1bit，1 for negative, 0 for positive
  Bit[10~4] ：Integer part，7bits
  Bit[3~0]  ：Fractional part，4bits
  */
  delta_phs -=(float)90.0;
  if(delta_phs < 0)
  {
    flag=1;
    delta_phs =0-delta_phs;
  }
  efuse_iq_cali_data=(uint16_t)delta_phs;
  delta_phs=delta_phs-efuse_iq_cali_data;
  delta_phs=delta_phs*(float)16.0;

  temp=(uint16_t)(delta_phs*(float)10.0);
  temp %=10;
  if(temp >= 5)
  {
    delta_phs +=(float)1.0;
  }
  temp =(uint16_t)delta_phs;

  if(efuse_iq_cali_data > max_iq_cali_data)
  {
    efuse_iq_cali_data=max_iq_cali_data;
  }
  efuse_iq_cali_data <<=start_bit_Integer;
  if(flag)
  {
    flag=0;
    efuse_iq_cali_data |=(1<<start_bit_Symbol);
  }
  efuse_iq_cali_data |=temp;

  //-------------write final iq cali data---------------
#ifndef efuse_read
  //write final iq cali data to RAM
  addr_save_iq_cali_data=efuse_iq_cali_data;
  TRACE(0,"efuse_iq_cali_data=0x%04X",efuse_iq_cali_data);

  //compare data
  temp=addr_save_iq_cali_data;
  if(temp==efuse_iq_cali_data)
  {
    TRACE(0,"iq cali efuse write success,value[0x400800F0]=0x%04X",temp);
  }
  else
  {
    addr_save_iq_cali_data=Fail_Symbol;
    TRACE(0,"iq cali efuse write fail,value[0x400800F0]=0x%04X",temp);
  }
#else
  //write final iq cali data to efuse
  efuse_write_2300ZA(addr_efuse,efuse_iq_cali_data);
  TRACE(0,"efuse_iq_cali_data=0x%04X",efuse_iq_cali_data);

  //compare data
  pmu_get_efuse(addr_efuse,&temp);
  if(temp==efuse_iq_cali_data)
  {
    addr_save_iq_cali_data=Succ_Symbol;
    TRACE(0,"iq cali efuse write success,value[0x0D]=0x%02X",temp);
  }
  else
  {
    addr_save_iq_cali_data=Fail_Symbol;
    TRACE(0,"iq cali efuse write fail,value[0x0D]=0x%02X",temp);
  }
#endif

  //-------------efuse read test---------------
#ifdef efuse_read
  efuse_write_2300ZA(0x0C,0xAA55);
  efuse_write_2300ZA(0x0E,0xAAAA);
  efuse_write_2300ZA(0x0F,0x5555);
  for(uint8_t i=0;i<16;i++)
  {
    pmu_get_efuse(i,&internal_efuse_data[i]);
    TRACE(0,"internal_efuse_data[%02d]=0x%04X",i,internal_efuse_data[i]);
  }
#endif
}

static uint8_t g_dma_channel = HAL_DMA_CHAN_NONE;

static void iqimb_dma_dout_handler_ext(uint32_t remains, uint32_t error, struct HAL_DMA_DESC_T *lli)
{
  if (g_dma_channel != HAL_DMA_CHAN_NONE)
  {
    hal_audma_free_chan(g_dma_channel);
  }
#ifdef BTDUMP_BASE
  hal_btdump_disable();
#endif
  iqimb_dma_status = 0;
  return;
}

static uint8_t bt_iqimb_dma_enable_ext(uint16_t (*dma_dst_data)[buffer_size * word_to_halfword], uint32_t size)
{
  uint8_t i=0;
  static struct HAL_DMA_CH_CFG_T iqimb_dma_cfg;
  static struct HAL_DMA_DESC_T   iqimb_dma_desc[buffer_num];

  iqimb_dma_status = 1;

  memset(&iqimb_dma_cfg, 0, sizeof(iqimb_dma_cfg));

  iqimb_dma_cfg.ch = hal_audma_get_chan(HAL_AUDMA_BTDUMP,HAL_DMA_HIGH_PRIO);
  ASSERT((HAL_DMA_CHAN_NONE != iqimb_dma_cfg.ch), "hal_audma_get_chan failed.");
  g_dma_channel = iqimb_dma_cfg.ch;           //backup dma channel for interrupt free

  iqimb_dma_cfg.dst_bsize = HAL_DMA_BSIZE_16;
  iqimb_dma_cfg.dst_periph = 0; //useless
  iqimb_dma_cfg.dst_width = HAL_DMA_WIDTH_WORD;
  iqimb_dma_cfg.handler = (HAL_DMA_IRQ_HANDLER_T)iqimb_dma_dout_handler_ext;
  iqimb_dma_cfg.src = 0; // useless
  iqimb_dma_cfg.src_bsize = HAL_DMA_BSIZE_4;
  iqimb_dma_cfg.src_periph = HAL_AUDMA_BTDUMP;
  iqimb_dma_cfg.src_tsize = size;//1600; //1600*2/26=123us
  iqimb_dma_cfg.src_width = HAL_DMA_WIDTH_WORD;
  iqimb_dma_cfg.try_burst = 1;
  iqimb_dma_cfg.type = HAL_DMA_FLOW_P2M_DMA;

  for(i=0;i<buffer_num;i++)
  {
    memset(&iqimb_dma_desc[i], 0, sizeof(iqimb_dma_desc[i]));
    iqimb_dma_cfg.dst = (uint32_t)(dma_dst_data[i]);
    if(i<(buffer_num-1))
    {
      hal_audma_init_desc(&iqimb_dma_desc[i], &iqimb_dma_cfg, &iqimb_dma_desc[i+1], 0);
    }
    else
    {
      hal_audma_init_desc(&iqimb_dma_desc[i], &iqimb_dma_cfg, 0, 1);
    }
  }
  hal_audma_sg_start(&iqimb_dma_desc[0], &iqimb_dma_cfg);

  //nop wait
  for(volatile int i=0; i<5000; i++);
#ifdef BTDUMP_BASE
  hal_btdump_enable();
#endif

  return 1;
}
static void iq_cali_getADData_Process(void)
{
  static union unionDAM_data unDAM_data;
  uint8_t  flag=0;

#ifdef unionDAM_data_Test
  TRACE(0,"----------------------------------------------------start");
  for(u8 i=0;i<buffer_num;i++)
  {
    for(u32 j=0;j<buffer_size * word_to_halfword;j++)
    {
      unDAM_data.DAM_dataPackage.DAM_data[i][j]=j;
    }
  }
  TRACE(0,"----------------------------------------------------end");
  check_mem_data((uint16_t *)unDAM_data.DAM_dataInfo, buffer_size * word_to_halfword * buffer_num);
  return;
#endif

  //bt_iqimb_dma_enable((short *)DAM_data,buffer_size);//dma max read 8K
  bt_iqimb_dma_enable_ext(unDAM_data.DAM_dataPackage.DAM_data, buffer_size);//Total reads 3K*6=18K 4bytes
  while(1)
  {
    if(iqimb_dma_status==0)
    {
      break;
    }
    else
    {
      if(!flag)
      {
        flag=1;
        TRACE(0,"wait dma complete,location=%s,Line=%d",__FUNCTION__,__LINE__);
      }
    }
  }

  //call iq cali process
  iq_cali_Process(unDAM_data.DAM_dataInfo,buffer_size * word_to_halfword * buffer_num);//DMA width 4 bytes(4 bytes at a time),Here's 2 bytes, so multiply by 2
}


#define     __REG(x)      (*(volatile unsigned int *)(x))
#define     run_ctrl      __REG(0x400800F4)    //reserved addr
#define     Key_RST       (0xA520205A)
#define     RST_SET       __REG(0xD0350220)    //RST_SET,Supplied by Li Hua
#define     RST_CLR       __REG(0xD0350224)    //RST_CLR,Supplied by Li Hua

int iq_cali_test(void)
{
    int r = 0;

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_26M);
    hal_cmu_init_pll_selection();
    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_104M);

    //btdrv_rf_init --> bt_iq_calibration_setup--> btIqCalibration--> btdrv_tx_iq_cal--> return ,2020-06-19
    btdrv_start_bt();

    run_ctrl=Key_RST;
    while (1) {
        if(run_ctrl)
        {
            //No reset when the first run is due because it was reset at initialization
            if(run_ctrl != Key_RST)
            {
              //Reset 2426RX and ADC, otherwise an exception will occur after long hours of work
              RST_SET = (1<<27)+(1<<0);
              btdrv_delay(1);           //delay min 3 clk
              RST_CLR = (1<<27)+(1<<0);
              btdrv_delay(1);           //delay min 20us
            }
            run_ctrl=0;
            iq_cali_getADData_Process();
            //TRACE(0,"If you want to run it again, write 0xAA to address 0x400800F4");
            //TRACE(0,"\r\n\r\n");
            break;
        }
    }

    hal_sysfreq_req(HAL_SYSFREQ_USER_INIT, HAL_CMU_FREQ_32K);
    return r;
}

int test_main(void) __attribute__((weak,alias("iq_cali_test")));

#endif /* IQ_CALI_TEST */
