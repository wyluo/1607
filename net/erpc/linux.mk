CUR := $(shell pwd)
CC := gcc
CXX := g++
AR := ar
INCLUDES = -I./
DEFS :=
SRCS :=
OBJS :=
LIBS :=

PTAH_ERPC := $(CUR)/erpc_c

CFLAGS += -std=gnu++17 -Wunused-variable -Wno-deprecated-register -Wno-narrowing -Werror  -Wno-free-nonheap-object -Os 



INCLUDES += -I$(PTAH_ERPC)/config  
INCLUDES += -I$(PTAH_ERPC)/infra  
INCLUDES += -I$(PTAH_ERPC)/port  
INCLUDES += -I$(PTAH_ERPC)/setup  
INCLUDES += -I$(PTAH_ERPC)/transports

DEFS += -DNDEBUG  

SRCS += $(PTAH_ERPC)/infra/erpc_arbitrated_client_manager.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_basic_codec.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_client_manager.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_crc16.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_framed_transport.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_message_buffer.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_message_loggers.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_pre_post_action.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_server.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_simple_server.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_transport_arbitrator.cpp
SRCS += $(PTAH_ERPC)/infra/erpc_utils.cpp

SRCS += $(PTAH_ERPC)/port/erpc_port_stdlib.cpp
SRCS += $(PTAH_ERPC)/port/erpc_serial.cpp
SRCS += $(PTAH_ERPC)/port/erpc_threading_pthreads.cpp

SRCS += $(PTAH_ERPC)/setup/erpc_arbitrated_client_setup.cpp
SRCS += $(PTAH_ERPC)/setup/erpc_client_setup.cpp
SRCS += $(PTAH_ERPC)/setup/erpc_server_setup.cpp
SRCS += $(PTAH_ERPC)/setup/erpc_setup_mbf_dynamic.cpp
SRCS += $(PTAH_ERPC)/setup/erpc_setup_mbf_static.cpp
SRCS += $(PTAH_ERPC)/setup/erpc_setup_serial.cpp
SRCS += $(PTAH_ERPC)/setup/erpc_setup_tcp.cpp

SRCS += $(PTAH_ERPC)/transports/erpc_inter_thread_buffer_transport.cpp
SRCS += $(PTAH_ERPC)/transports/erpc_serial_transport.cpp
SRCS += $(PTAH_ERPC)/transports/erpc_tcp_transport.cpp

LIBNAME = liberpc
TARGET := $(LIBNAME).a

OBJS += $(patsubst %.cpp,%.o,$(SRCS))

COMPILE := $(CC) $(DEFS) $(INCLUDES) $(CFLAGS)
COMPILE_CXX := $(CXX) $(DEFS) $(INCLUDES) $(CFLAGS)
LINK = $(CC)

all: $(TARGET)
	@echo Made all in `pwd`

$(LIBNAME).a: $(OBJS)
	ar -src $@ $(OBJS);

%.o:%.c
	@echo $@
	$(COMPILE)  -c $< -o $@

%.o:%.cpp
	@echo $@
	$(COMPILE_CXX)  -c $< -o $@	

clean:
	@for i in $(OBJS); do if [ -f $$i ];then rm $$i; fi done
	@for i in $(TARGET); do if [ -f $$i ];then rm $$i; fi done
	if [ -d $(CUR)/out ]; then rm -rf $(CUR)/out; fi


distclean: clean

install:

.PHONY: all clean install distclean app