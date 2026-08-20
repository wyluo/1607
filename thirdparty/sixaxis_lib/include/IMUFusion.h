#ifndef __IMUFusion_h
#define __IMUFusion_h

#ifdef __cplusplus
extern "C" {
#endif

//The input elements for IMUfusion
typedef struct{
    float acc_cal[3];
    float gyro_cal[3];
    float alpha;
    float beta;
    float th1;
    float th2;
} IMUinput;
//The outputs of IMUfusion
typedef struct{
    float pitch;
    float roll;
    float yaw;
    float qq0;
    float qq1;
    float qq2;
    float qq3;
    float V_e1[3];
    float V_e2[3];
    float V_e3[3];
} IMUoutput;
//The struct for the IMUfusion function
typedef struct{
IMUinput input;
IMUoutput output;
}IMUfusion;
void ImuFusion(IMUfusion* IMUdata);

#ifdef __cplusplus
}
#endif

#endif
