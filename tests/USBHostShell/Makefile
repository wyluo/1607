cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))

ifeq ($(PROGRAMMER),1)
obj-y += ../../tests/anc_usb/app_ramrun_start.c
endif

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

obj-y += ../../platform/drivers/codec/ ../../platform/drivers/ana/ ../../utils/hwtimer_list/ ../../services/audioflinger/

obj-y += ../../platform/main/startup_main.o

ccflags-y :=\
	-Iplatform/drivers/codec -Iplatform/drivers/ana -Iutils/hwtimer_list \
	-Iservices/audioflinger

subdir-ccflags-y := -Iplatform/drivers/ana

ifneq ($(DEBUG_PORT),)
CFLAGS_test_main.o += -DDEBUG_PORT=$(DEBUG_PORT)
endif

ifeq ($(USB_SLEEP_TEST),1)
CFLAGS_USBHost.o += -DUSB_SLEEP_TEST
endif

ifeq ($(USB_WAKEUP_OPEN),1)
CFLAGS_USBHost.o += -DUSB_WAKEUP_OPEN
endif

ifeq ($(USB_WAKEUP_RESET),1)
CFLAGS_USBHost.o += -DUSB_WAKEUP_RESET
endif

ifeq ($(BOOT_LOADER_ENTRY_HOOK),1)
asflags-y += -DBOOT_LOADER_ENTRY_HOOK
endif
ifeq ($(BOOT_LOADER_PRE_INIT_HOOK),1)
asflags-y += -DBOOT_LOADER_PRE_INIT_HOOK
endif
ifeq ($(BOOT_LOADER_POST_INIT_HOOK),1)
asflags-y += -DBOOT_LOADER_POST_INIT_HOOK
endif
ifeq ($(NO_NVIC_INIT),1)
asflags-y += -DNO_NVIC_INIT
endif
ifeq ($(NO_BOOT_INIT),1)
asflags-y += -DNO_BOOT_INIT
endif
ifeq ($(NO_SYSTEM_INIT),1)
asflags-y += -DNO_SYSTEM_INIT
endif

ifeq ($(PROGRAMMER),1)
ccflags-y += -Iutils/boot_struct
ifeq ($(PROGRAMMER_BOOT_ENTRY_HOOK),1)
ccflags-y += -DPROGRAMMER_BOOT_ENTRY_HOOK
endif
endif
