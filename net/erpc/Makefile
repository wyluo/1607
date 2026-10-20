
PTAH_ERPC := erpc_c
PTAH_ERPC_ABS := net/erpc/erpc_c

INCLUDES += -Inet/net_music/common/base/debug
INCLUDES += -Inet/net_music/common/base/cmsis_pthread
INCLUDES += -Inet/net_music/common/base/cJSON
INCLUDES += -Inet/net_music/common/base/net
INCLUDES += -Inet/net_music/common/base
INCLUDES += -I$(PTAH_ERPC_ABS)/../
INCLUDES += -I$(PTAH_ERPC_ABS)/config
INCLUDES += -I$(PTAH_ERPC_ABS)/infra  
INCLUDES += -I$(PTAH_ERPC_ABS)/port  
INCLUDES += -I$(PTAH_ERPC_ABS)/setup  
INCLUDES += -I$(PTAH_ERPC_ABS)/transports
INCLUDES += -Inet/erpc/erpc_api
INCLUDES += -Inet/erpc/api_wrapper

DEFS += -DNDEBUG   
DEFS += -DERPC_HAS_POSIX
DEFS += -DERPC_DEFAULT_BUFFER_SIZE=1024
DEFS += -DERPC_ALLOCATION_POLICY=0
ifeq ($(NET_ERPC_PORT_STDLIB),1)
DEFS += -DNET_ERPC_PORT_STDLIB
endif

SUBDIR += erpc_c/
# SUBDIR += api/
SUBDIR += test/
SUBDIR += erpcd/
SUBDIR += erpc_api/
SUBDIR += api_wrapper/

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(SRCS_CPP:.cpp=.o)
obj-y += $(OBJS)
obj-y += $(SUBDIR)

subdir-ccflags-y += $(INCLUDES) $(DEFS)