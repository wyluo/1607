cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj_c :=
#obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

ifeq ($(CHIP_HAS_GPU),1)
obj_c += gpu/
endif

ifeq ($(CHIP_HAS_DMA2D),1)
obj_c += dma2d/
endif

ifeq ($(CHIP_HAS_LCDC),1)
obj_c += lcdc/
endif

ifeq ($(CHIP_HAS_PNGDEC),1)
obj_c += pngdec/
endif

ifeq ($(GAMU_TEST),1)
obj_c += gamu/
endif

ifeq ($(TEST_WITH_GPU),1)
subdir-ccflags-y += -DTEST_WITH_GPU
endif

ifeq ($(GRAPHIC_TEST),1)
obj_c += test_main.c check_raw_image.c
endif

ifeq ($(FBTEST_DRV),1)
obj_c += lcd/
obj_c += fb/
endif

ifeq ($(RTOS),1)
ifeq ($(NUTTX_BUILD),1)
obj_c += osl/gra_wakelock.c
else
obj_c += osl/
subdir-ccflags-y += -Iplatform/drivers/graphic/osl/
endif
endif

obj-y := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)


ifeq ($(GRADRV_TMST), 1)
subdir-ccflags-y += -DGRAPHICDRV_TIME_STATIS
endif

ifeq ($(GRADRV_DEBUG), 1)
subdir-ccflags-y += -DGRAPHIC_DRV_DEBUG
endif

ifeq ($(TEST_WITH_LCD), 1)
subdir-ccflags-y += -DTEST_WITH_LCD
endif

ifeq ($(BAREMETAL), 1)
subdir-ccflags-y += -D_BAREMETAL=1
endif

ifneq ($(BOARD_NAME), )
subdir-ccflags-y += -DBOARD_NAME=$(BOARD_NAME)
endif

ifeq ($(USE_GAMU_FB), 1)
subdir-ccflags-y += -DUSE_GAMU_FB
endif

subdir-ccflags-y += \
				   -Iutils/heap/ \
				   -Iplatform/drivers/graphic \
				   -Iplatform/drivers/graphic/fb \
				   -Iplatform/drivers/graphic/lcdc \
				   -Iplatform/drivers/graphic/lcd \
				   -Iplatform/drivers/graphic/dma2d \

