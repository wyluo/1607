cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))


obj-y :=

obj-y += $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y +=  \
	-Iutils/signal_generator \
	-Iutils/local_pcm \
	-Iapps/audioplayers \
	-Iservices/audio_dump/include \
	$(AUDIO_ALGORITHMS_INCLUDES) \
	-Itests/speech_test \
	-Itests/speech_test/vqe_impl/inc