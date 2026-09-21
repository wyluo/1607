cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_s := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.S))
obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.cpp))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y += -Iutils/hwtimer_list

ifeq ($(CAMERA_SENSOR_DEBUG),1)
ccflags-y += -DCAMERA_SENSOR_DEBUG
endif

ifeq ($(CAMERA_I2C_DEV_GC6133), 1)
ccflags-y += -DCAMERA_I2C_DEV_GC6133
else ifeq ($(CAMERA_I2C_DEV_GC032A), 1)
ccflags-y += -DCAMERA_I2C_DEV_GC032A
else ifeq ($(CAMERA_I2C_DEV_GC0310), 1)
ccflags-y += -DCAMERA_I2C_DEV_GC0310
else ifeq ($(CAMERA_I2C_DEV_OC0TB1B), 1)
ccflags-y += -DCAMERA_I2C_DEV_OC0TB1B
else ifeq ($(CAMERA_I2C_DEV_OS04E10), 1)
ccflags-y += -DCAMERA_I2C_DEV_OS04E10
else ifeq ($(CAMERA_I2C_DEV_SIM), 1)
ccflags-y += -DCAMERA_I2C_DEV_SIM
else
ccflags-y += -DCAMERA_I2C_DEV_NULL
endif
