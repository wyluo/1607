#ifndef __USER_OTP_APP_H
#define __USER_OTP_APP_H

#ifdef __cplusplus
extern "C"
{
#endif

int user_otp_read(unsigned char *buf, unsigned int len);
int user_otp_write(unsigned char *buf, unsigned int len);
int user_otp_erase(void);

#ifdef __cplusplus
}
#endif

#endif