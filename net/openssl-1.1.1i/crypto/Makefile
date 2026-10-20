#obj-y := bn/ ec/
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.s))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c)) $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bn/*.c)) 
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)ec/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)sha/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)asn1/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)buffer/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)stack/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)objects/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)lhash/*.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)bio/*.c))
ifeq ($(OWE_SUPPORT), 1)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)evp/*.c))
endif
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

subdir-ccflags-y := \
	-Iplatform/drivers
