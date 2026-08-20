cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/i2c/*.c))
obj_cpp := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/i2c/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/spi/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/spi/*.cpp))

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/uart/*.c))
obj_cpp += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/uart/*.cpp))

ifeq ($(SPI_MASTER_DEMO),1)
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/spi/demo/*.c))
endif

obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/peripheral/imu_42688/Invn/Drivers/Icm426xx/Icm426xxDriver_HL.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/peripheral/imu_42688/Invn/Drivers/Icm426xx/helperClockCalib.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/peripheral/imu_42688/Invn/Drivers/Icm426xx/Icm426xxTransport.c))
obj_c += $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)src/peripheral/imu_42688/Invn/Drivers/Icm426xx/Icm426xxSelfTest.c))

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)

ccflags-y +=  \
    -Iplatform/drivers/capsensor/ \
    -Iservices/capsensor/capsensor_algorithm/ \
    -Iconfig/sensor_hub/ \
	-Iservices/camera/input/src/peripheral/imu_42688/ \
    -Iapps/common/ \
    -Iservices/camera/input/src/spi/ \
    -Iservices/camera/input/src/uart/
