cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

# SBC_CLIENT ?= 1
SBC_SERVER ?= 1

ifeq ($(SBC_CLIENT),1)
obj-y += rpc_sbc_cli.o
endif

ifeq ($(SBC_SERVER),1)
obj-y += rpc_sbc_srv.o
endif

subdir-ccflags-y += -Iplatform/hal \
					-Iutils/cqueue \
					$(BES_MULTIMEDIA_INCLUDES) \
					-Iservices/bt_if_enhanced/inc \
					-Iservices/rpc/inc

