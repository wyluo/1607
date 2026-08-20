cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.S))

ccflags-y := -Iutils/rom_utils \
             -Iutils/boot_struct \
             -Iplatform/drivers/ana \
             -Iutils/secure_boot/inc \
             -Iutils/rom_utils \
             -Iservices/bt_app

#CFLAGS_user_secure_boot.o := -O0

CFLAGS_user_secure_boot.o += -DUSER_SECURE_BOOT_JUMP_ENTRY_ADDR=$(USER_SECURE_BOOT_JUMP_ENTRY_ADDR)

ifneq ($(PMU_SIMU_SECURITY_VAL),)
CFLAGS_user_secure_boot.o += -DPMU_SIMU_SECURITY_VAL=$(PMU_SIMU_SECURITY_VAL)
endif

#USER_SECURE_BOOT_ROM_VERIFY ?= 1
ifeq ($(USER_SECURE_BOOT_ROM_VERIFY),1)
CFLAGS_user_secure_boot.o += -DUSER_SECURE_BOOT_ROM_VERIFY
else
CFLAGS_user_secure_boot.o += -Iutils/secure_boot/inc
ifeq ($(NO_SEC_ENG),1)
CFLAGS_user_secure_boot.o += -DNO_SEC_ENG
endif
endif

lib_user_secure_boot-y := $(obj-y:.c=.o)

obj-y := lib_user_secure_boot.a
