CUR := $(shell pwd)

SRCS_CPP += WifiAudioRpc_Earbud_client.cpp
SRCS_CPP += WifiAudioRpc_Earbud_interface.cpp
SRCS_CPP += WifiAudioRpc_Earbud_server.cpp
SRCS_CPP += WifiAudioRpc_Phone_client.cpp
SRCS_CPP += WifiAudioRpc_Phone_interface.cpp
SRCS_CPP += WifiAudioRpc_Phone_server.cpp

OBJS += $(SRCS:.c=.o) $(obj_s:.S=.o) $(SRCS_CPP:.cpp=.o)
obj-y += $(OBJS)

subdir-ccflags-y += $(INCLUDES) $(DEFS)
