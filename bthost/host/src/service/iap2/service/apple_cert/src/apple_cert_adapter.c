#include "apple_cert_adapter.h"
#include "apple_cert.h"
#include "mfi_def_i2c_module.h"
#include "iap2_service_if.h"

static bool g_iap2_mfi_i2c_use_state = false;

void apple_cert_adpt_set_mfi_i2c_use_state(bool state)
{
    g_iap2_mfi_i2c_use_state = state;
}

bool apple_cert_adpt_get_mfi_i2c_is_idle()
{
    return g_iap2_mfi_i2c_use_state == false;
}

int apple_cert_adpt_read_apple_version(void)
{
    return read_apple_version();
}

int apple_cert_adpt_read_accessory_certificate_serial_number(u8 *buf,u16 buf_len)
{
    return read_accessory_certificate_serial_number(buf, buf_len);
}

int apple_cert_adpt_read_challenge_response_data(u8 *challenge_buf,u16 challenge_len,u8 *challenge_response_buf,u16 response_buf_len)
{
    return read_challenge_response_data(challenge_buf, challenge_len, challenge_response_buf, response_buf_len);
}

int apple_cert_adpt_read_accessory_certificate_data(u8 *buf,u16 buf_len)
{
    return read_apple_cert_data(buf, buf_len);
}

int apple_cert_adpt_iap2_buf_parse(u8 *buf, u32 length)
{
    return 0;
}

void apple_cert_adpt_i2c_init(void)
{
    if(iap2_service_get_config()->enable_default_i2c_module)
    {
        iap2_def_i2c_gpio_config_init();
        iap2_def_i2c_init();
    }
}
