cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))
SHANHAI_LIB_NAME := shanhailib
ifeq ($(GEN_LIB), 1)
shanhailib_obj :=
shanhailib_obj += tee/
shanhailib_obj += pal/

$(SHANHAI_LIB_NAME)-y := $(shanhailib_obj)
obj-y := $(SHANHAI_LIB_NAME).a
else
ifeq ($(SDK), 1)
obj-y := $(SHANHAI_LIB_NAME).a
else
obj-y += tee/ \
		 pal/
endif # SDK=1
endif
