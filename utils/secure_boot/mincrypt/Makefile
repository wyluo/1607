cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj-y := $(obj-y:.c=.o)

ccflags-y += -Iutils/secure_boot/inc

ifeq ($(RSA_PKCS1_PSS_PADDING),1)
ccflags-y  += -DRSA_PKCS1_PSS_PADDING
endif

ifeq ($(RSA_TEST),1)
CFLAGS_rsa.o += -DRSA_TEST
endif

CFLAGS_rsa.o += -O2
#ccflags-y += -O2
