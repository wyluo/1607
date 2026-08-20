cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

REEDSOLOMON_LIB_NAME := libreedsolomon

CFLAGS_rs.o += -DBESLIB_INFO=$(BESLIB_INFO)

$(REEDSOLOMON_LIB_NAME)-y := $(src_obj)

obj-y += $(REEDSOLOMON_LIB_NAME).a
