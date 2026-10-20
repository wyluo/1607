

INCLUDES += -Inet/net_music/common/base/debug
INCLUDES += -Inet/erpc
INCLUDES += -Inet/erpc/erpcd

SRCS += test_main.c
SRCS += test_transport.c
SRCS += test_erpcd.c

# SRCS_CPP += test_api_client.cpp
# SRCS_CPP += test_api_server.cpp
# SRCS_CPP += test_api_client_dual.cpp
# SRCS_CPP += test_api_server_dual.cpp
# SRCS_CPP += test_api_client_dual_transport.cpp
# SRCS_CPP += test_api_server_dual_transport.cpp
# SRCS_CPP += test_erpc_bidirection.cpp
SRCS_CPP += test_api_wrapper_erpc_bidirection.cpp

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(SRCS_CPP:.cpp=.o)
obj-y += $(OBJS)
obj-y += $(SUBDIR)

ccflags-y := $(INCLUDES) $(DEFS)