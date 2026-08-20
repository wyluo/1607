cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c $(cur_dir)src/*.cpp $(cur_dir)src/*.S))
obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

# 7 command
LIB_BIN_DIR := thirdparty/lib/cyberon
kws_lib-y := libCSpotter.a
kws_lib-y += libLVAD_arm-none-eabi_cm4.a

obj-y += kws_lib.o

ifeq ($(KWS_IN_RAM),1)
AFLAGS_mod.o += -DKWS_IN_RAM
endif

AFLAGS_mod.o += -Wa,-Ithirdparty/cyberon_lib/data
# 3 command
#obj-y += libCSpotter_32bit_16k_24d_100frame_JBL.a \
				 #libLVAD_arm-none-eabi_cm4.a

