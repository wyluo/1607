
obj-y := Source/ CMSIS/RTOS2/FreeRTOS/
subdir-ccflags-y += -Iplatform/cmsis/inc -Iplatform/hal

ifeq ($(OSTICK_USE_FAST_TIMER),1)
subdir-ccflags-y += -DOSTICK_USE_FAST_TIMER
endif

ifneq ($(SYSTICK_CLKSRC_CPU),)
subdir-ccflags-y += -DSYSTICK_CLKSRC_CPU=$(SYSTICK_CLKSRC_CPU)
endif

ifneq ($(CPU_SYSTICK_CLOCK),)
subdir-ccflags-y += -DCPU_SYSTICK_CLOCK=$(CPU_SYSTICK_CLOCK)
endif

ifeq ($(CALIB_SLOW_TIMER),1)
subdir-ccflags-y += -DCALIB_SLOW_TIMER
endif
