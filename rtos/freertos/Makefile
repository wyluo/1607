obj-y := CMSIS/RTOS2/FreeRTOS/ Source/

ifeq ($(OS_HAVE_POSIX),1)
obj-y +=  POSIX/
endif

subdir-ccflags-y += -Iplatform/cmsis/inc -Iplatform/hal
