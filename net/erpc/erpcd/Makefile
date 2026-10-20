CUR := $(shell pwd)

INCLUDES += -Inet/erpc/api

SRCS_CPP += erpcd.cpp

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(SRCS_CPP:.cpp=.o)
obj-y += $(OBJS)

subdir-ccflags-y += $(INCLUDES) $(DEFS)