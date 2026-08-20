cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

ifeq ($(DISPLAY_TEST_LIB),1)

obj_c := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c))

obj-y := $(obj_c:.c=.o)

subdir-ccflags-y += \
    -Iplatform/hal \
    -Iplatform/drivers/graphic \
    -Iplatform/drivers/graphic/lcd \
    -Iplatform/drivers/graphic/lcdc \
    -Iplatform/drivers/graphic/fb \
    -Iplatform/drivers/graphic/gpu \
    -Iplatform/drivers/graphic/gpu/drv/vglite/inc \
    -Iplatform/drivers/graphic/gpu/drv/vglite/VGLiteKernel \
    -Iplatform/drivers/graphic/gpu/draw_test \
    -Iutils/cqueue

subdir-ccflags-y += -DDISPLAY_TEST_LIB

ifeq ($(DISPLAY_TEST_QSPI),1)
subdir-ccflags-y += -DDISPLAY_TEST_QSPI
else ifeq ($(DISPLAY_TEST_DSI),1)
subdir-ccflags-y += -DDISPLAY_TEST_DSI
else # select by CHIP ID
ifneq ($(filter best1306p best1503,$(CHIP)),)
subdir-ccflags-y += -DDISPLAY_TEST_QSPI
endif

ifneq ($(filter best1502x best1600 best1700 best2009,$(CHIP)),)
subdir-ccflags-y += -DDISPLAY_TEST_DSI
endif
endif

ifeq ($(TEST_LCD),nr320x320)
subdir-ccflags-y += -DTEST_LCD_NR320X320
else ifeq ($(TEST_LCD),nr240x320)
subdir-ccflags-y += -DTEST_LCD_NR240X320
else ifeq ($(TEST_LCD),qr960x960)
subdir-ccflags-y += -DTEST_LCD_QR960X960
else
subdir-ccflags-y += -DTEST_LCD_RM69330
endif

endif
