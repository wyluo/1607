CUR := $(shell pwd)

SRCS_CPP += phone_rpc_impl.cpp
SRCS_CPP += earbud_rpc_impl.cpp
SRCS_CPP += rpc_proxy.cpp

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(SRCS_CPP:.cpp=.o)
obj-y += $(OBJS)

subdir-ccflags-y += $(INCLUDES) $(DEFS)
