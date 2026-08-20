cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))
obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj-y := $(obj_c:.c=.o) $(obj_cpp:.cpp=.o) $(obj_s:.S=.o)

# select a target below to build
GPIO_PERIPH_TEST    ?= 0
SPI_PERIPH_TEST     ?= 0
UART_PERIPH_TEST    ?= 0
TIMER_PERIPH_TEST   ?= 0
DMA_PERIPH_TEST     ?= 0
PWM_PERIPH_TEST     ?= 0
I2C_PERIPH_TEST     ?= 0
WATCHDOG_PERIPH_TEST?= 0
I2S_PERIPH_TEST     ?= 0
ADCKEY_TEST         ?= 0
IR_TEST             ?= 0
# different target configurations
ifeq ($(GPIO_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DGPIO_PERIPH_TEST
obj-y += gpio/
endif

ifeq ($(SPI_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DSPI_PERIPH_TEST
export W25Q_HW ?=1
ifeq ($(W25Q_HW),1)
KBUILD_CPPFLAGS += -DW25Q_HW_TEST
endif
obj-y += spi/
endif

ifeq ($(UART_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DUART_PERIPH_TEST
obj-y += uart/
endif

ifeq ($(TIMER_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DTIMER_PERIPH_TEST
obj-y += timer/
endif

ifeq ($(DMA_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DDMA_PERIPH_TEST
obj-y += dma/
endif

ifeq ($(PWM_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DPWM_PERIPH_TEST
export PWM_BEEP_HW ?= 1
ifeq ($(PWM_BEEP_HW),1)
KBUILD_CPPFLAGS += -DPWM_BEEP_TEST
endif
obj-y += pwm/
endif

ifeq ($(I2C_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DI2C_PERIPH_TEST
export DHT10_HW ?=1
ifeq ($(DHT10_HW),1)
KBUILD_CPPFLAGS += -DDHT10_HW_TEST
endif
obj-y += i2c/
endif

ifeq ($(WATCHDOG_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DWATCHDOG_PERIPH_TEST
obj-y += watchdog/
endif

ifeq ($(I2S_PERIPH_TEST),1)
KBUILD_CPPFLAGS += -DI2S_PERIPH_TEST
obj-y += i2s/
endif

ifeq ($(ADCKEY_TEST),1)
KBUILD_CPPFLAGS += -DADCKEY_TEST
obj-y += adckey/
endif

ifeq ($(IR_TEST),1)
KBUILD_CPPFLAGS += -DIR_TEST
obj-y += ir/
endif

ccflags-y += -Iapps/aiot_generic/prj/tests/bsp \
             -Iapps/aiot_generic/ \
             -Iplatform/drivers/ \
             -Iplatform/hal/ \
             -Iplatform/hal/$(CHIP)/
