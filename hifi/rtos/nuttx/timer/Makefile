cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

src_obj := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp ))

src_obj := $(src_obj:.c=.o)
src_obj := $(src_obj:.cpp=.o)

obj-y += $(src_obj)

ccflags-y += -Iplatform/drivers/ana/ \
