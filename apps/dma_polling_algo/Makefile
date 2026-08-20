
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/*.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y := \
    -Iapps/dma_polling_algo/inc \
    -Iapps/audio_dump/include \
    -Iservices/dma_polling/dsp \
    -Iservices/dma_polling/app \
    -Iservices/dma_polling/common \
    -Iservices/audio_dump/include \
    -Iservices/audioflinger \
    -Iapps/common
