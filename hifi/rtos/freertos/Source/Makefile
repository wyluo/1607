
obj-y := list.o queue.o tasks.o timers.o stream_buffer.o event_groups.o croutine.o
obj-y += portable/MemMang/

ifeq ($(MPU),1)
obj-y += portable/Common/
endif

ifeq ($(CPU),m33)
obj-y += portable/GCC/ARM_CM33_NTZ/
else ifneq ($(filter $(CPU),$(SUPPORTED_XTENSA_CPUS)),)
obj-y += portable/XCC/Xtensa/
else
obj-y += portable/GCC/ARM_CM4F/
#obj-y += portable/GCC/ARM_CM4_MPU/
endif

