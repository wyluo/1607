cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/efuse_pgm_$(CHIP).c))
ifeq ($(src_obj),)
src_obj += src/efuse_pgm_dummy.c
endif
src_obj := $(src_obj:.c=.o)

EFUSE_PGM_LIB_NAME := libefuse_pgm

$(EFUSE_PGM_LIB_NAME)-y := $(src_obj)

obj-y := $(EFUSE_PGM_LIB_NAME).a

ccflags-y += -Iplatform/drivers/ana -Iutils/efuse_pgm/inc

