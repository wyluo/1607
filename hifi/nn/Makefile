cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y :=
subdir-ccflags-y := -DBES_MODIFICATION

ifeq ($(CPU),hifi4)
obj-y += hifi4/
else
obj-y += hifi5/
endif

ifneq ($(ETHOSU_ARCH),)
obj-y += ethosu-driver/
subdir-ccflags-y += -DETHOSU -DETHOSU_ARCH=$(ETHOSU_ARCH)
endif

ifneq ($(NN_DATA_RAM_LOC),)
subdir-ccflags-y += -DNN_DATA_RAM_LOC=$(NN_DATA_RAM_LOC)
endif

ifneq ($(NN_MODEL_RAM_LOC),)
subdir-ccflags-y += -DNN_MODEL_RAM_LOC=$(NN_MODEL_RAM_LOC)
endif
