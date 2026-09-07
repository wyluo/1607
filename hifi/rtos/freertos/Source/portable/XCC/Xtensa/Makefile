
obj-y := port.o portasm.o portclib.o xtensa_context.o xtensa_intr_asm.o \
	xtensa_overlay_os_hook.o xtensa_vectors.o xtensa_intr.o \
	xtensa_coproc_handler.o

ifneq ($(OS_TASKCNT),)
ccflags-y += -DOS_TASKCNT=$(OS_TASKCNT)
endif

ifneq ($(OS_SCHEDULERSTKSIZE),)
ccflags-y += -DOS_SCHEDULERSTKSIZE=$(OS_SCHEDULERSTKSIZE)
endif

ifneq ($(OS_IDLESTKSIZE),)
ccflags-y += -DOS_IDLESTKSIZE=$(OS_IDLESTKSIZE)
endif

subdir-asflags-y += -mno-text-section-literals