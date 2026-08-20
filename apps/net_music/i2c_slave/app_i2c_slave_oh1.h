#ifndef _APP_USER_I2C_SLAVE_DONGLE_TEST_H_
#define _APP_USER_I2C_SLAVE_DONGLE_TEST_H_

int app_user_i2c_slave_oh1_process_rx_data(char* rx_data, int size);
void app_user_i2c_slave_oh1_process_tx_data(void* rx_data, uint32_t size);
void app_user_i2c_slave_oh1_writable_process(uint32_t reg_addr, void** buf, uint32_t* len);

#endif  // _APP_USER_I2C_SLAVE_DONGLE_TEST_H_
