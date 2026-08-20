
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ECOMM_LIB := libecomm

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)api/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)api/*.cpp))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)component/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)component/*.cpp))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ecomm/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ecomm/*.cpp))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ecomm/platform/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ecomm/platform/*.cpp))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ecomm/transport/bes_spi_slave/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ecomm/transport/bes_spi_slave/*.cpp))

$(ECOMM_LIB)-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += $(ECOMM_LIB).a

ccflags-y := \
	-Iplatform/cmsis/inc/ \
	-Iutils/crc \
	-Iutils/cqueue \
	$(EPLAYER_INCLUDES) \
	$(ECOMM_INCLUDES)