//#include "rt_TypeDef.h"
#include "cmsis_os.h"
#include "bthost_logger.h"
#include "mfi_def_i2c_module.h"
//#include "rt_Time.h"
#include "hal_timer.h"
#include "hal_gpio.h"
#include "hal_i2c.h"

#define TITLE_STR(x)        #x
#define SimulateI2cLog(num,title,value,...) do{LOG_I("[IAP2]" title ":" value,##__VA_ARGS__);}while(0)
#define SimulateI2cLogI(num,x,...)  SimulateI2cLog(num,TITLE_STR(SimulateI2cLogI),x,##__VA_ARGS__ )
#define SimulateI2cLogD(num,x,...)  SimulateI2cLog(num,TITLE_STR(SimulateI2cLogD),x,##__VA_ARGS__ )
#define SimulateI2cLogW(num,x,...)  SimulateI2cLog(num,TITLE_STR(SimulateI2cLogW),x,##__VA_ARGS__ )
#define SimulateI2cLogE(num,x,...)  SimulateI2cLog(num,TITLE_STR(SimulateI2cLogE),x,##__VA_ARGS__ )


#ifdef BOARD_HW_GPIO_I2C_MODULE

static bool i2c_init_flag = false;
static iap2_i2c_gpio_config_t i2c_gpio_config;
static bool i2c_gpio_config_init_flag = false;

void iap2_def_i2c_delay(int delay_us){ // delay 4us
    hal_sys_timer_delay_us(delay_us);
}

void iap2_def_i2c_sda(u8 state)
{
    if(i2c_gpio_config_init_flag)
    {
        if (state&0x01)
            hal_gpio_pin_set(i2c_gpio_config.i2c_sda_io);
        else
            hal_gpio_pin_clr(i2c_gpio_config.i2c_sda_io);
    }
    else
    {
        if (state&0x01)
            hal_gpio_pin_set(IAP2_DEF_I2C_SDA_PIN);
        else
            hal_gpio_pin_clr(IAP2_DEF_I2C_SDA_PIN);
    }
}


void iap2_def_i2c_sck(u8 state)
{
    if(i2c_gpio_config_init_flag)
    {
        if (state&0x01)
            hal_gpio_pin_set(i2c_gpio_config.i2c_sck_io);
        else
            hal_gpio_pin_clr(i2c_gpio_config.i2c_sck_io);
    }
    else
    {
        if (state&0x01)
            hal_gpio_pin_set(IAP2_DEF_I2C_SCK_PIN);
        else
            hal_gpio_pin_clr(IAP2_DEF_I2C_SCK_PIN);
    }
}

void iap2_def_i2c_set_gpio_config(iap2_i2c_gpio_config_t* i2c_io_config)
{
    if(i2c_io_config == NULL)
    {
        SimulateI2cLogI(0, "%s: i2c_io_config is NULL", __func__);
        return;
    }

    i2c_gpio_config.i2c_sda_mux_io = i2c_io_config->i2c_sda_mux_io;
    i2c_gpio_config.i2c_scl_mux_io = i2c_io_config->i2c_scl_mux_io;
    i2c_gpio_config.i2c_sda_io = i2c_io_config->i2c_sda_io;
    i2c_gpio_config.i2c_sck_io = i2c_io_config->i2c_sck_io;

    SimulateI2cLogI(0, "%s: i2c_io_config: %d %d %d %d", __func__,
                    i2c_gpio_config.i2c_sda_mux_io, i2c_gpio_config.i2c_scl_mux_io,
                    i2c_gpio_config.i2c_sda_io, i2c_gpio_config.i2c_sck_io);
    i2c_gpio_config_init_flag = true; // use diy i2c ios
}

void iap2_def_i2c_gpio_config_init()
{
    if(!i2c_gpio_config_init_flag) // use default
    {
        i2c_gpio_config.i2c_sda_mux_io = IAP2_DEF_I2C_IOMUX_SDA;
        i2c_gpio_config.i2c_scl_mux_io = IAP2_DEF_I2C_IOMUX_SCL;
        i2c_gpio_config.i2c_sda_io = IAP2_DEF_I2C_SDA_PIN;
        i2c_gpio_config.i2c_sck_io = IAP2_DEF_I2C_SCK_PIN;

        SimulateI2cLogI(0, "%s: use default i2c_io_config: %d %d %d %d", __func__,
                    i2c_gpio_config.i2c_sda_mux_io, i2c_gpio_config.i2c_scl_mux_io,
                    i2c_gpio_config.i2c_sda_io, i2c_gpio_config.i2c_sck_io);
        return;
    }
    
    SimulateI2cLogI(0, "%s: use user i2c_io_config: %d %d %d %d", __func__,
                    i2c_gpio_config.i2c_sda_mux_io, i2c_gpio_config.i2c_scl_mux_io,
                    i2c_gpio_config.i2c_sda_io, i2c_gpio_config.i2c_sck_io);
}

void iap2_def_i2c_init(void)
{
#if 0
    struct HAL_GPIO_I2C_CONFIG_T I2C_cfg = {IAP2_DEF_I2C_IOMUX_SCL, IAP2_DEF_I2C_IOMUX_SDA}; 
    hal_gpio_i2c_initialize(&I2C_cfg);
#else
    if(i2c_init_flag == true)
        return;
    if(i2c_gpio_config_init_flag) // use user i2c gpio config
    {
        struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_codex[] = {
            {i2c_gpio_config.i2c_scl_mux_io, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL}, //clk
            {i2c_gpio_config.i2c_sda_mux_io, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL}, // data
        };
        hal_iomux_init(pinmux_codex, ARRAY_SIZE(pinmux_codex));
        hal_gpio_pin_set_dir(i2c_gpio_config.i2c_sck_io, HAL_GPIO_DIR_OUT, 1); // clk
        hal_gpio_pin_set_dir(i2c_gpio_config.i2c_sda_io, HAL_GPIO_DIR_OUT, 1); // data
    }
    else
    {
        struct HAL_IOMUX_PIN_FUNCTION_MAP pinmux_codex[] = {
            {IAP2_DEF_I2C_IOMUX_SCL, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL}, //clk
            {IAP2_DEF_I2C_IOMUX_SDA, HAL_IOMUX_FUNC_GPIO, HAL_IOMUX_PIN_VOLTAGE_VIO, HAL_IOMUX_PIN_NOPULL}, // data
        };
        hal_iomux_init(pinmux_codex, ARRAY_SIZE(pinmux_codex));
        hal_gpio_pin_set_dir(IAP2_DEF_I2C_SCK_PIN, HAL_GPIO_DIR_OUT, 1); // clk
        hal_gpio_pin_set_dir(IAP2_DEF_I2C_SDA_PIN, HAL_GPIO_DIR_OUT, 1); // data
    }
    i2c_init_flag = true;
    //osDelay(20);
    SimulateI2cLogI(0,"iap2_def_i2c_init \r\n");
#endif
}

void iap2_def_i2c_start(void)
{
#if 0
    hal_gpio_i2c_start();
#else
    iap2_def_i2c_sda(1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sda(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
#endif
}

void iap2_def_i2c_stop(void)
{
#if 0
    hal_gpio_i2c_stop();
#else
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sda(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sda(1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
#endif
}

void iap2_def_i2c_send_ack(u8 state)
{
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sda((state?0:1));
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sda(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
}

u8 iap2_def_i2c_read(void){
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    return hal_gpio_pin_get_val(i2c_gpio_config.i2c_sda_io);
}

u8 iap2_def_i2c_check_ack(void)
{
    u8 ack;
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    hal_gpio_pin_set_dir(i2c_gpio_config.i2c_sda_io,HAL_GPIO_DIR_IN,1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    ack = iap2_def_i2c_read(); 
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    hal_gpio_pin_set_dir(i2c_gpio_config.i2c_sda_io,HAL_GPIO_DIR_OUT,0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    return (ack?0:1);
}

u8 iap2_def_i2c_readByte(void)
{
    u8 data = 0;
    u8 data_bit;
    u8 i =8;
    
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    hal_gpio_pin_set_dir(i2c_gpio_config.i2c_sda_io,HAL_GPIO_DIR_IN,1);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);

    while(i--)
    {
        data<<=1;
        iap2_def_i2c_sck(0);
        iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
        iap2_def_i2c_sck(1);
        iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
        data_bit = hal_gpio_pin_get_val(i2c_gpio_config.i2c_sda_io);
        if(data_bit){
            data|=0x01;
        }
    }
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    hal_gpio_pin_set_dir(i2c_gpio_config.i2c_sda_io,HAL_GPIO_DIR_OUT,0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    return data;
}

void iap2_def_i2c_writeByte(u8 data)
{
    u8 i=8;
    while(i--)
    {
            iap2_def_i2c_sck(0);
            iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
            if(data&0x80)
                    iap2_def_i2c_sda(1); 
            else
                    iap2_def_i2c_sda(0);
            data<<=1;
            iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
            iap2_def_i2c_sck(1);
            iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
    }
    iap2_def_i2c_sck(0);
    iap2_def_i2c_delay(IAP2_DEF_I2C_SLEEP_TIME);
}

int iap2_def_i2c_write_reg_data(u8 device_addr,u8 reg_addr,u8 *buf,int len){
    int ret = 0,retry=0;
    
    iap2_def_i2c_init();
loop1:  
    iap2_def_i2c_start();
    iap2_def_i2c_writeByte((device_addr<<1)&0xFE); // write device addr
    ret = iap2_def_i2c_check_ack();
    if(!ret){
        iap2_def_i2c_delay(500);
        if(retry++>100){
            iap2_def_i2c_stop();
            SimulateI2cLogE(0,"write device_addr fail\r\n");
            return -1;
        }
        goto loop1;
    }
    iap2_def_i2c_writeByte(reg_addr);
    ret = iap2_def_i2c_check_ack();
    if(!ret){
        iap2_def_i2c_stop();
        SimulateI2cLogE(0,"write reg_addr no ack \r\n");
        return -1;
    }
    for(int i=0;i<len;i++){
        iap2_def_i2c_writeByte(buf[i]);
        ret = iap2_def_i2c_check_ack();
        if(!ret){
            iap2_def_i2c_stop();
            SimulateI2cLogE(1,"write data no ack %d \r\n",i);
            return -1;
        }
    }
    iap2_def_i2c_stop();
    return ret;
}

int iap2_def_i2c_read_reg_data(u8 device_addr,u8 reg_addr,u8 *buf,int len){
    int ret = 0,retry=0;
    iap2_def_i2c_init();
loop1:
    iap2_def_i2c_start();
    iap2_def_i2c_writeByte((device_addr<<1)&0xFE); // write device addr
    ret = iap2_def_i2c_check_ack();
    if(!ret){
        iap2_def_i2c_delay(500);
        if(retry++>1000){
            SimulateI2cLogE(0,"read device_addr fail\r\n");
            return -1;
        }
        goto loop1;
    }
    iap2_def_i2c_writeByte(reg_addr);
    ret = iap2_def_i2c_check_ack();
    if(!ret){
        iap2_def_i2c_stop();
        SimulateI2cLogE(0,"read reg_addr no ack \r\n");
        return -1;
    }
    iap2_def_i2c_stop();
    retry = 0;
loop2:
    iap2_def_i2c_start();
    iap2_def_i2c_writeByte((device_addr<<1)|0x01); // write device addr
    ret = iap2_def_i2c_check_ack();
    if(!ret){
        iap2_def_i2c_delay(500);
        if(retry++>100){
            SimulateI2cLogE(0,"write device read addr fail \r\n");
            return -1;
        }
        goto loop2;
    }
    for(int i=0;i<len;i++){
        buf[i] = iap2_def_i2c_readByte();
        if(i==(len-1))
            iap2_def_i2c_send_ack(0);
        else
            iap2_def_i2c_send_ack(1);
    }
    iap2_def_i2c_stop();
    return ret;
}

#endif
