_demo_flags :=

ifeq ($(APP_BT_PROFILE_DEMO_ENABLE),1)
  _demo_flags += -D APP_BT_PROFILE_DEMO_ENABLE
endif

subdir-ccflags-y += -DMODULE=SERVICE $(_demo_flags)

obj-y += bt_profile_demo.o
