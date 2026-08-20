export ARM2D_DIR := thirdparty/arm2d

ENABLE_ARM2D_DEMO ?= 1

ifeq ($(ENABLE_ARM2D_DEMO),1)
subdir-ccflags-y += -DENABLE_ARM2D_DEMO
endif

# keep this line for screen width aligned to 16 pixels
subdir-ccflags-y += -DTEST_WITH_GPU

subdir-ccflags-y += \
    -Wno-float-conversion \
    -Wno-nonnull-compare \
    -Wno-implicit-fallthrough \
    -Wno-int-conversion \
    -Wno-unused-function \
    -Wno-unused-value \
    -Wno-maybe-uninitialized \
    -Wno-double-promotion

subdir-ccflags-y += \
    -I$(ARM2D_DIR) \
    -I$(ARM2D_DIR)/bes-aos \
    -I$(ARM2D_DIR)/bes-aos/port \
    -I$(ARM2D_DIR)/bes-aos/scene \
    -I$(ARM2D_DIR)/Library/Include \
    -I$(ARM2D_DIR)/Helper/Include \
    -I$(ARM2D_DIR)/examples/common/asset \
    -I$(ARM2D_DIR)/examples/common/benchmark \
    -I$(ARM2D_DIR)/examples/common/controls \
    -I$(ARM2D_DIR)/examples/common/scenes/meter \
    -I$(ARM2D_DIR)/examples/common/scenes/watch \
    -Iplatform/hal \
    -Iplatform/drivers/ana \
    -Iplatform/drivers/graphic \
    -Iplatform/drivers/graphic/gpu \
    -Iplatform/drivers/graphic/gpu/drv/vglite/inc/ \
    -Iplatform/drivers/graphic/lcdc \
    -Iplatform/drivers/graphic/fb \
    -Iplatform/cmsis/inc \
    $(CMSIS_DSP_INCLUDE) \
    -Iinclude/cmsis_dsp \
    -Iutils/heap

ARM2D_SRCS := \
    ../Library/Source/arm_2d.c \
    ../Library/Source/arm_2d_alpha_blending.c \
    ../Library/Source/arm_2d_async.c \
    ../Library/Source/arm_2d_conversion.c \
    ../Library/Source/arm_2d_draw.c \
    ../Library/Source/arm_2d_helium.c \
    ../Library/Source/arm_2d_transform.c

ARM2D_SRCS += \
    ../Helper/Source/arm_2d_helper.c \
    ../Helper/Source/arm_2d_helper_list.c \
    ../Helper/Source/arm_2d_helper_pfb.c \
    ../Helper/Source/arm_2d_helper_scene.c

ARM2D_SRCS += \
    ../bes-aos/port/cmsis_rtos2.c \
    ../bes-aos/port/disp_adapter0.c \
    ../bes-aos/port/disp_dev.c \
    ../bes-aos/port/sys_timer.c

ifeq ($(ENABLE_ARM2D_DEMO),1)

ARM2D_SRCS += \
    ../bes-aos/demo.c \
    ../bes-aos/benchmark/main.c \
    ../bes-aos/scene/main.c \
    ../bes-aos/scene/arm_2d_scene_0.c \
    ../bes-aos/scene/arm_2d_scene_1.c \
    ../bes-aos/scene/arm_2d_scene_2.c \
    ../bes-aos/scene/arm_2d_scene_3.c \
    ../bes-aos/scene/arm_2d_scene_4.c

ARM2D_SRCS += \
    ../examples/common/asset/small_icon_sun.c \
    ../examples/common/asset/wave.c \
    ../examples/common/asset/clockface.c \
    ../examples/common/asset/cmsis_logo.c \
    ../examples/common/asset/battery_boarder_1.c \
    ../examples/common/asset/Lighting.c \
    ../examples/common/asset/background.c \
    ../examples/common/asset/MeterPanel.c \
    ../examples/common/asset/wifi_signal.c \
    ../examples/common/asset/watch_panel.c \
    ../examples/common/asset/software.c \
    ../examples/common/asset/white_dot.c \
    ../examples/common/asset/green28_28.c \
    ../examples/common/asset/SinWave.c \
    ../examples/common/asset/DigitsFont.c \
    ../examples/common/asset/blue_slashes.c \
    ../examples/common/asset/battery_gasgauge_block.c \
    ../examples/common/asset/pointer_sec.c \
    ../examples/common/asset/arrow.c \
    ../examples/common/asset/QuaterArc.c \
    ../examples/common/asset/helium.c \
    ../examples/common/asset/glass_reflection_wide.c \
    ../examples/common/asset/SpinWheel.c \
    ../examples/common/asset/glass_reflection_narrow.c \
    ../examples/common/asset/circle_small.c \
    ../examples/common/asset/gear_02.c \
    ../examples/common/asset/star.c \
    ../examples/common/asset/circle_mask.c \
    ../examples/common/asset/GreenCircle.c \
    ../examples/common/asset/battery_gasgauge_grade_boarder.c \
    ../examples/common/asset/gear_01.c \
    ../examples/common/asset/Pointer.c \
    ../examples/common/asset/ListCover.c \
    ../examples/common/benchmark/benchmark_generic.c \
    ../examples/common/benchmark/arm_2d_scene_benchmark_generic.c \
    ../examples/common/benchmark/arm_2d_scene_benchmark_watch_panel.c \
    ../examples/common/benchmark/benchmark_watch_panel.c \
    ../examples/common/benchmark/arm_2d_scene_benchmark_generic_cover.c \
    ../examples/common/benchmark/arm_2d_scene_benchmark_watch_panel_cover.c \
    ../examples/common/controls/progress_bar_flowing.c \
    ../examples/common/controls/busy_wheel.c \
    ../examples/common/controls/dynamic_nebula.c \
    ../examples/common/controls/progress_bar_drill.c \
    ../examples/common/controls/list_view.c \
    ../examples/common/controls/controls.c \
    ../examples/common/controls/progress_wheel.c \
    ../examples/common/controls/shape_round_corner_box.c \
    ../examples/common/controls/number_list.c \
    ../examples/common/controls/progress_bar_simple.c \
    ../examples/common/controls/lcd_printf.c \
    ../examples/common/controls/spinning_wheel.c \
    ../examples/common/controls/template/user_control_template.c \
    ../examples/common/controls/battery_gasgauge.c \
    ../examples/common/controls/GLCD_Fonts.c \
    ../examples/common/scenes/watch/arm_2d_scene_watch.c \
    ../examples/common/scenes/meter/arm_2d_scene_meter.c

endif

obj-y := $(ARM2D_SRCS:.c=.o)
