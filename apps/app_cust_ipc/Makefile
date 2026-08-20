cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o)

ccflags-y += -DAPP_CUST_IPC
subdir-ccflags-y += \
    -Iapps/app_eshell \
    -Iapps/app_dsp \
    -Iapps/dsp_m55 \
    -Iapps/app_rpc \
    -Iapps/app_rpc/rpc_m55_dsp \
    -Iapps/cross_core_common
