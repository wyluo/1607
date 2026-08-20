#include "cmsis_os.h"
#include "string.h"
#include "apple_cert.h"
#include "hal_uart.h"
#include "hal_i2c.h"
#include "hal_gpio.h"
#include "bthost_logger.h"
//#include "bes_hal_board.h"

#include "mfi_def_i2c_module.h"
#include "hal_timer.h"


#define TITLE_STR(x)        #x
#define AppleCertLog(num,title,value,...)   do{LOG_I("[IAP2]" title ":" value,##__VA_ARGS__);}while(0)
#define AppleCertLogI(num,x,...)    AppleCertLog(num,TITLE_STR(AppleCertLogI),x,##__VA_ARGS__ )
#define AppleCertLogD(num,x,...)    AppleCertLog(num,TITLE_STR(AppleCertLogD),x,##__VA_ARGS__ )
#define AppleCertLogW(num,x,...)    AppleCertLog(num,TITLE_STR(AppleCertLogW),x,##__VA_ARGS__ )
#define AppleCertLogE(num,x,...)    AppleCertLog(num,TITLE_STR(AppleCertLogE),x,##__VA_ARGS__ )

static i2c_read_reg_data_cb  g_i2c_read_reg_data_cb = iap2_def_i2c_read_reg_data;
static i2c_write_reg_data_cb g_i2c_write_reg_data_cb = iap2_def_i2c_write_reg_data;

void iap2_register_mfi_i2c_read_and_write_callback(i2c_read_reg_data_cb read_cb, i2c_write_reg_data_cb write_cb)
{
    g_i2c_read_reg_data_cb = read_cb;
    g_i2c_write_reg_data_cb = write_cb;
    AppleCertLogI(1, "[IAP2]register mfi i2c_read_cb: %p", read_cb);
    AppleCertLogI(1, "[IAP2]register mfi i2c_write_cb: %p", write_cb);
}

int read_apple_version(void){

#ifdef BOARD_HW_GPIO_I2C_MODULE
    int ret;
    u8 version=0;
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,DEVICE_VERSION_REG,(u8 *)&version,1);
    if(ret<0){
        AppleCertLogE(0,"read DEVICE_VERSION fail: ret=%d \r\n", ret);
    }else{
        AppleCertLogI(1," DEVICE_VERSION = %d, ret=%d \r\n", version, ret);
    }
    return ret;
    #if 0
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,FIRMWARE_VERSION_REG,(u8 *)&version,1);
    if(ret<0){
        AppleCertLogE(0,"read FIRMWARE_VERSION fail \r\n");
    }else{
        AppleCertLogI(1," FIRMWARE_VERSION = %d \r\n",version);
    }
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,AP_MAJOR_VERSION_REG,(u8 *)&version,1);
    if(ret<0){
        AppleCertLogE(0,"read FIRMWARE_VERSION fail \r\n");
    }else{
        AppleCertLogI(1," FIRMWARE_VERSION = %d \r\n",version);
    }
    uint8_t test = 0;
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,SELF_TEST_REG,(u8 *)&test,1);
    if(ret<0){
        AppleCertLogE(0,"read SELF_TEST_REG fail \r\n");
    }else{
        AppleCertLogI(1," SELF_TEST_REG = %d \r\n",test);
    }
    u8 data = 10;
    ret = g_i2c_write_reg_data_cb(COPROCESSOR_ADDR,SELF_TEST_REG,&data,1);
    if(ret<0){
        AppleCertLogE(0,"write SELF_TEST_REG fail \r\n");
    }
    test = 0;
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,SELF_TEST_REG,(u8 *)&test,1);
    if(ret<0){
        AppleCertLogE(0,"read SELF_TEST_REG fail \r\n");
    }else{
        AppleCertLogI(1," SELF_TEST_REG = %d \r\n",test);
    }
    return ret;
    #endif
#else 
    return -1;
#endif
    
}

int read_accessory_certificate_serial_number(u8 *buf,u16 buf_len){
#ifdef BOARD_HW_GPIO_I2C_MODULE
    if(buf_len<31 || buf == NULL){
        AppleCertLogE(0,"buf is small \r\n");
        return -1;
    }

    int ret;
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,CERTIFICATE_SERIAL_NUMBER,buf,31);
    if(ret<0){
        AppleCertLogE(0,"read CERTIFICATE_SERIAL_NUMBER fail \r\n");
        return -1;
    }
    return 32;
#else
    return -1;
#endif
}


int read_apple_cert_data(u8 *buf,u16 buf_len){
    
#ifdef BOARD_HW_GPIO_I2C_MODULE
    u8 ret = -1;
    u8 temp_buf[2]={0};
    int cert_len;
    int i = 0;
    
    if(buf == NULL)return -1;
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,ACCESSORY_CERTIFICATE_DATA_LEN_REG,(u8 *)&temp_buf,sizeof(temp_buf));
    if(ret<0){
        AppleCertLogE(0,"read cert len fail \r\n");
        return ret;
    }
    cert_len = temp_buf[1]|(temp_buf[0]<<8);
    AppleCertLogI(1,"cert len = %d \r\n",cert_len);
    if(buf_len<cert_len){
        AppleCertLogE(0,"buf is small\r\n");
        return -1;
    }
    for(i=0;i< (cert_len/128);i++){
        ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,ACCESSORY_CERTIFICATE_DATA_REG+i,(u8 *)&buf[i*128],128);
        if(ret<0){
            AppleCertLogE(1,"read ACCESSORY_CERTIFICATE_DATA_REG %d fail \r\n",i);
            return -1;
        }
    }
    if(cert_len%128){
        int pos = cert_len - cert_len%128;
        ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,ACCESSORY_CERTIFICATE_DATA_REG+i,(u8 *)&buf[pos],cert_len%128);
        if(ret<0){
            AppleCertLogE(0,"read ACCESSORY_CERTIFICATE_DATA_REG fail \r\n");
            return -1;
        }
    }
    return cert_len;
#else
    return -1;
#endif
    
}

int read_challenge_response_data(u8 *challenge_buf,u16 challenge_len,u8 *challenge_response_buf,u16 response_buf_len){
#ifdef BOARD_HW_GPIO_I2C_MODULE
    int ret = 0;
    int status=0;
    u8 temp_buf[2]={0};
    int response_len = 0;
    
    temp_buf[0] = challenge_len>>8;
    temp_buf[1] = challenge_len&0xff;
    AppleCertLogI(1,"challenge_len %d",challenge_len);
    AppleCertLogI(0,"CHALLENGE_DATA_LEN_REG");
    ret = g_i2c_write_reg_data_cb(COPROCESSOR_ADDR,CHALLENGE_DATA_LEN_REG,(u8 *)&temp_buf,sizeof(temp_buf));
    if(ret<0){
        AppleCertLogE(0,"write challenge len fail\r\n");
        return ret;
    }
    AppleCertLogI(0,"CHALLENGE_DATA_REG");
    ret = g_i2c_write_reg_data_cb(COPROCESSOR_ADDR,CHALLENGE_DATA_REG,challenge_buf,challenge_len);
    if(ret<0){
        AppleCertLogE(0,"write challenge data fail\r\n");
        return ret;
    }
    u8 reg = 0x01;
    AppleCertLogI(0,"WIRTE CONTROL_STATUS_REG");
    ret = g_i2c_write_reg_data_cb(COPROCESSOR_ADDR,CONTROL_STATUS_REG,&reg,1);
    if(ret<0){
        AppleCertLogE(0,"write control status fail\r\n");
        return ret;
    }
    osDelay(10);
    AppleCertLogI(0,"READ CONTROL_STATUS_REG");
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,CONTROL_STATUS_REG,(u8 *)&status,1);
    if(ret<0){
        AppleCertLogE(0,"read control status fail\r\n");
            return ret;
    }
    AppleCertLogI(2,"status %d ret = %d",status,ret);
    if((status&0x70)!= 0x10){
        AppleCertLogE(1,"response generated fail %d \r\n",status&0x80);
        return -1;
    }
    memset(temp_buf,0,sizeof(temp_buf));
    AppleCertLogI(0,"READ CHALLENGE_RESPONSE_LEN_REG");
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,CHALLENGE_RESPONSE_LEN_REG,(u8 *)&temp_buf,sizeof(temp_buf));
    if(ret<0){
        AppleCertLogE(0,"read response len fail\r\n");
        return ret;
    }
    response_len = (temp_buf[0]<<8) | temp_buf[1];
    AppleCertLogI(1,"CHALLENGE_RESPONSE_LEN %d",response_len);
    if((response_buf_len<response_len)||(challenge_response_buf == NULL)){
        AppleCertLogE(0,"response_buf_len is small \r\n");
        return -1;
    }
    
    ret = g_i2c_read_reg_data_cb(COPROCESSOR_ADDR,CHALLENGE_RESPONSE_DATA_REG,challenge_response_buf,response_len);
    if(ret<0){
        AppleCertLogE(0,"read response len fail\r\n");
        return ret;
    }
    return response_len;
#else 
    return 0;
#endif
}
