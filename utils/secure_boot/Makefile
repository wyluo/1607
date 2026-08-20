
obj-y := ed25519/ mincrypt/

ifeq ($(ROM_BUILD),1)
obj-y += pub_keys/
endif

ifeq ($(SEC_ENG_ROM_ONLY),1)
subdir-ccflags-y += -DSEC_ENG_ROM_ONLY
endif

ifeq ($(MEASURE_HASH_TIME),1)
subdir-ccflags-y += -DMEASURE_HASH_TIME
endif

SECURE_BOOT_LIB_NAME := libsecureboot

$(SECURE_BOOT_LIB_NAME)-y := $(obj-y)

obj-y := $(SECURE_BOOT_LIB_NAME).a
