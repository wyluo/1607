#ifndef __MODE_COUNT_H__
#define __MODE_COUNT_H__

#ifdef __cplusplus
extern "C" {
#endif


extern uint8_t	I2C_Read_NBytes(uint8_t add, uint8_t reg, uint8_t rlen, uint8_t *pBuf);
extern uint32_t get_dt(void);

/*

Input para:

gyro sensor raw:float gx, float gy, float gz;
acc sensor raw:float ax, float ay, float az;

Output para:

float *pitch, float *roll, float *yaw

extern uint8_t	I2C_Read_NBytes(uint8_t add, uint8_t reg, uint8_t rlen, uint8_t *pBuf);
//I2C读写函数接口，请根据所移植的平台具体实现，参数add为芯片I2C的7bit地址，参数reg为芯片内寄存器地址
extern uint32_t get_dt(void);
//获取系统当前的时间，单位us
API eg：
	float grf[3] = {0};
	float acf[3] = {0};
	float yaw,pitch,roll;
 	float no1, no2, no3, no4, no5, no6;
	float outq0, outq1, outq2, outq3;
	float gyroRateCompen[3];
	float accRateCompen[3];
	
		Working(grf[0], grf[1], grf[2],
      acf[0],acf[1],acf[2],
      0, 0.0f, 0.9f, 8.0f, 0.50f, 0.50f, &pitch, &roll, &yaw, &outq0, &outq1, &outq2, &outq3, 
      gyroRateCompen, accRateCompen, &no1, &no2, &no3, &no4, &no5, &no6);

*/

//void Working(float gx, float gy, float gz, float ax, float ay, float az, int ts, float a, float b, float aratio, float th1, float th2, float *pitch, float *roll, float *yaw, float *qq0, float *qq1, float *qq2, float *qq3, float *gyroRateCompen, float *accRateCompen, float *one, float *two, float *three, float *four, float *five, float 
//*six);

void Working(float gx, float gy, float gz, float ax, float ay, float az, int ts, float a, float b, float aratio, 
float th1, float th2, float *pitch, float *roll, float *yaw, float *qq0, float *qq1, float *qq2,float *qq3, float *gyroRateCompen, float *accRateCompen, 
float *one, float *two, float *three, float *four, float *five, float *six);

#ifdef __cplusplus
}
#endif

#endif