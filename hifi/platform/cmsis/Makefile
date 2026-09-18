
ifeq ($(NUTTX_BUILD),1)
obj-y := cmsis_nvic_nx.o
else
obj-y := cmsis_nvic.o
endif

obj-y += cmsis_intr.o system_utils.o system_XTENSA.o retarget.o

ccflags-y += -Iplatform/cmsis/inc -Iplatform/hal -Iplatform/hal/dsp -Iplatform/main -Iutils/hwtimer_list/

ifeq ($(OSTICK_USE_FAST_TIMER),1)
CFLAGS_system_utils.o += -DOSTICK_USE_FAST_TIMER
endif
