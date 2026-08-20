
#ifdef APP_NET_MUSIC_XPLAY_SUPPORT
#include "app_xplay.h"
#endif

#ifdef APP_NET_MUSIC_UART_SUPPORT
extern int app_user_uart_init(void);
#endif

#ifdef APP_NET_MUSIC_I2C_SUPPORT
extern int app_user_i2c_slave_init(void);
#endif

void net_music_app_main_entry(void)
{
#ifdef APP_NET_MUSIC_UART_SUPPORT
    app_user_uart_init();
#endif
#ifdef APP_NET_MUSIC_I2C_SUPPORT
    app_user_i2c_slave_init();
#endif
#ifdef APP_NET_MUSIC_XPLAY_SUPPORT
    app_xplay_init();
#endif
}
