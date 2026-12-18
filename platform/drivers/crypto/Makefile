cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
src_obj := $(src_obj:.c=.o)
src_obj := $(src_obj:.cpp=.o)
src_obj := $(src_obj:.S=.o)

LIB_BIN_DIR := platform/drivers/crypto/

CRYPTO_LIB_NAME := libcrypto

ifeq ($(RTOS),1)
CRYPTO_LIB_NAME := $(CRYPTO_LIB_NAME)_rtos
endif

ifeq ($(ARM_CMSE),1)
CRYPTO_LIB_NAME := $(CRYPTO_LIB_NAME)_cmse
endif

ifeq ($(ARM_CMNS),1)
CRYPTO_LIB_NAME := $(CRYPTO_LIB_NAME)_cmns
endif

obj-y := $(CRYPTO_LIB_NAME).a

ifeq ($(FPGA),1)
obj-y += ../../../utils/heap/
endif

ccflags-y += \
	-Iutils/heap \

ccflags-y += \
	-Wno-implicit-fallthrough
