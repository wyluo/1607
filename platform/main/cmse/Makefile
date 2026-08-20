obj-y :=

ifeq ($(ARM_CMSE),1)
obj-y += tz_interface.o
ifeq ($(filter $(KERNEL),RTX5),$(KERNEL))
obj-y += tz_context.o
endif
obj-y += tz_trace.o
else ifeq ($(ARM_CMNS),1)
obj-y += tz_trace_ns.o
endif

ifneq ($(TZ_PROCESS_STACK_SLOTS),)
CFLAGS_tz_context.o += -DTZ_PROCESS_STACK_SLOTS=$(TZ_PROCESS_STACK_SLOTS)
endif

ifneq ($(TZ_PROCESS_STACK_SLOTS2),)
CFLAGS_tz_context.o += -DTZ_PROCESS_STACK_SLOTS2=$(TZ_PROCESS_STACK_SLOTS2)
endif

ifneq ($(TZ_PROCESS_STACK_SIZE1),)
CFLAGS_tz_context.o += -DTZ_PROCESS_STACK_SIZE1=$(TZ_PROCESS_STACK_SIZE1)
endif

ifneq ($(TZ_PROCESS_STACK_SIZE2),)
CFLAGS_tz_context.o += -DTZ_PROCESS_STACK_SIZE2=$(TZ_PROCESS_STACK_SIZE2)
endif

