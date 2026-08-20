cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += \
    -Iservices/aiot/ota_secboot/ \
    -Ithirdparty/littlefs/flash_partition/ \
    -Iutils/kfifo/ \
    -Inet/libcurl/include/ \
    -Iutils/eshell/ \
    -I$(LWIP_ROOT)/src/include/$(POSIX_PATH)/ \
    -Iplatform/hal/ \
    -Iservices/ota/bes_ota/inc/ \
    -Iservices/norflash_api/ \
    -Iservices/ota/ \
    -Iplatform/drivers/ \
