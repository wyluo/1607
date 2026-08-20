#ifndef __IAP2_DEF_SIMULATE_I2C__
#define __IAP2_DEF_SIMULATE_I2C__

#ifdef __cplusplus
extern "C" {
#endif

#include "hal_gpio.h"
#include "reg_gpio_v2.h"
#include "plat_types.h"

#define BOARD_HW_GPIO_I2C_MODULE

#ifdef BOARD_HW_GPIO_I2C_MODULE
#define IAP2_DEF_I2C_SLEEP_TIME 4

#define IAP2_DEF_BOARD_IOMUX_GPIO_I2C_SCL            HAL_IOMUX_PIN_P1_0
#define IAP2_DEF_BOARD_IOMUX_GPIO_I2C_SDA            HAL_IOMUX_PIN_P1_1
#define IAP2_DEF_BOARD_GPIO_GPIO_I2C_SCL             HAL_GPIO_PIN_P1_0
#define IAP2_DEF_BOARD_GPIO_GPIO_I2C_SDA             HAL_GPIO_PIN_P1_1

#define IAP2_DEF_I2C_IOMUX_SDA   IAP2_DEF_BOARD_IOMUX_GPIO_I2C_SDA
#define IAP2_DEF_I2C_IOMUX_SCL   IAP2_DEF_BOARD_IOMUX_GPIO_I2C_SCL
#define IAP2_DEF_I2C_SDA_PIN     IAP2_DEF_BOARD_GPIO_GPIO_I2C_SDA
#define IAP2_DEF_I2C_SCK_PIN     IAP2_DEF_BOARD_GPIO_GPIO_I2C_SCL

typedef struct {
    uint8_t i2c_sda_mux_io;
    uint8_t i2c_scl_mux_io;
    uint8_t i2c_sda_io;
    uint8_t i2c_sck_io;
} iap2_i2c_gpio_config_t;

void iap2_def_i2c_set_gpio_config(iap2_i2c_gpio_config_t* i2c_io_config);
void iap2_def_i2c_gpio_config_init();
void iap2_def_i2c_init(void);
int iap2_def_i2c_write_reg_data(u8 device_addr,u8 reg_addr,u8 *buf,int len);
int iap2_def_i2c_read_reg_data(u8 device_addr,u8 reg_addr,u8 *buf,int len);
#endif

#ifdef __cplusplus
}
#endif
#endif // __IAP2_DEF_SIMULATE_I2C__

