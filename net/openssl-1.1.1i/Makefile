obj-y := crypto/

#cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

#obj_s 	:= $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
#obj_c 	:= $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
#obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

#obj_c 	+= $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/*.c))
#obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)crypto/*.cpp))

#obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y += \
    -I$(src)/include/

HW_TRNG_EN ?= 1
ifeq ($(HW_TRNG_EN),1)
subdir-ccflags-y += -DHW_TRNG_EN
endif
