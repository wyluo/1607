
obj-y :=
ccflags-y :=
subdir-ccflags-y :=
INCLUDES :=
DEFS :=
SUBDIR :=

PTAH_ERPC_ABS := net/erpc/erpc_c

# INCLUDES += -I$(PTAH_ERPC_ABS)/../
# INCLUDES += -I$(PTAH_ERPC_ABS)/config  
# INCLUDES += -I$(PTAH_ERPC_ABS)/infra  
# INCLUDES += -I$(PTAH_ERPC_ABS)/port  
# INCLUDES += -I$(PTAH_ERPC_ABS)/setup  
# INCLUDES += -I$(PTAH_ERPC_ABS)/transports
DEFS += -DERPC_DEFAULT_BUFFER_SIZE=1024
DEFS += -DERPC_ALLOCATION_POLICY=0

SRCS_CPP += infra/erpc_arbitrated_client_manager.cpp
SRCS_CPP += infra/erpc_basic_codec.cpp
SRCS_CPP += infra/erpc_client_manager.cpp
SRCS_CPP += infra/erpc_crc16.cpp
SRCS_CPP += infra/erpc_framed_transport.cpp
SRCS_CPP += infra/erpc_message_buffer.cpp
SRCS_CPP += infra/erpc_message_loggers.cpp
SRCS_CPP += infra/erpc_pre_post_action.cpp
SRCS_CPP += infra/erpc_server.cpp
SRCS_CPP += infra/erpc_simple_server.cpp
SRCS_CPP += infra/erpc_transport_arbitrator.cpp
SRCS_CPP += infra/erpc_utils.cpp

SRCS_CPP += port/erpc_port_stdlib.cpp
# SRCS_CPP += port/erpc_serial.cpp
SRCS_CPP += port/erpc_threading_pthreads.cpp

SRCS_CPP += setup/erpc_arbitrated_client_setup.cpp
SRCS_CPP += setup/erpc_client_setup.cpp
SRCS_CPP += setup/erpc_server_setup.cpp
SRCS_CPP += setup/erpc_setup_mbf_dynamic.cpp
SRCS_CPP += setup/erpc_setup_mbf_static.cpp
# SRCS_CPP += setup/erpc_setup_serial.cpp
SRCS_CPP += setup/erpc_setup_tcp.cpp

SRCS_CPP += transports/erpc_inter_thread_buffer_transport.cpp
# SRCS_CPP += transports/erpc_serial_transport.cpp
SRCS_CPP += transports/erpc_tcp_transport_bes.cpp

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(SRCS_CPP:.cpp=.o)
obj-y += $(OBJS)
obj-y += $(SUBDIR)

subdir-ccflags-y += $(INCLUDES) $(DEFS)
