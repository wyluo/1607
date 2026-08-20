#ifndef __IMUSUPPORT_H_
#define __IMUSUPPORT_H_

#ifdef __cplusplus
extern "C" {
#endif

typedef struct
{
    short acc[3];
    short gyro[3];
}IMU_d;
typedef struct
{
    float acc[3];
    float gyro[3];
    float acc_offset[3];
    float gyro_offset[3];
}IMU_a;

void updateSensorData(IMU_d* rawdata);
void getOffset_block(IMU_d* rawdata, IMU_a* caldata);
void refreshOffset_gyro_nonblock(IMU_d* rawdata, IMU_a* caldata);
void cal_gyro_acc(IMU_d* rawdata, IMU_a* imudata_cal);
short filter(IMU_a* imudata_cal);
short predealData(IMU_d* rawdata,IMU_a* imudata_cal);

#ifdef __cplusplus
}
#endif

#endif