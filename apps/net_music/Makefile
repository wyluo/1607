
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(obj-y:.c=.o)

# For application.
ifeq ($(APP_NET_MUSIC_UART_SUPPORT),1)
DEFS += -DAPP_NET_MUSIC_UART_SUPPORT
obj-y += uart/
endif

ifeq ($(APP_NET_MUSIC_I2C_SUPPORT),1)
DEFS += -DAPP_NET_MUSIC_I2C_SUPPORT
obj-y += i2c_slave/
endif

ifeq ($(APP_NET_MUSIC_XPLAY_SUPPORT),1)
DEFS += -DAPP_NET_MUSIC_XPLAY_SUPPORT
INCLUDES += -Iapps/net_music/xplay
obj-y += xplay/
endif

# For test.
ifeq ($(APP_NET_MUSIC_UART_TEST),1)
obj-y += example/uart/
endif

ccflags-y += $(INCLUDES) $(DEFS)
