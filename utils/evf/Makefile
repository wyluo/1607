
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

EVF_LIB := libevf

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)impl/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)impl/*.cpp))

$(EVF_LIB)-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

obj-y += $(EVF_LIB).a

ccflags-y := \
	-Iplatform/cmsis/inc/ \
	-Iutils/evf \
	-Iutils/evf/impl \
	-Iutils/cqueue \
	$(EPLAYER_INCLUDES) \
	$(ECOMM_INCLUDES)