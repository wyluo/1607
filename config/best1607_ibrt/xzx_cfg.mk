# XZX project config (non-BES modifications).
# Included at the top of config/common.mk when the build command passes
# XZX_CFG=config/best1607_ibrt/xzx_cfg.mk (see tools/cust/build_1607_cmd_16.sh, all build stages).
# Read after config/<T>/target.mk and before the rest of config/common.mk.

# Switch for all non-BES modifications (make: ifeq ($(XZX_CODE),1), C: #ifdef XZX_CODE).
# Build with XZX_CODE=0 to get the original BES behavior.
export XZX_CODE ?= 1

ifeq ($(XZX_CODE),1)
KBUILD_CPPFLAGS += -DXZX_CODE

# Limit the app image to [OTA_CODE_OFFSET, NEW_IMAGE_FLASH_OFFSET), so an oversized image fails at
# link time ("flash code size too large") instead of overlapping the OTA download area.
# Only for OTA builds without FLASH_REMAP / USE_MULTI_FLASH: BES has its own checks for remap, and
# multi-flash stores the new image in another flash.
# Keep these deferred (= / ?=, never :=): NEW_IMAGE_FLASH_OFFSET is only computed later, in the OTA
# block of config/common.mk, and common.mk expands FLASH_IMAGE_SIZE after that block.
XZX_FLASH_IMAGE_SIZE = $(if $(filter 1,$(OTA_ENABLE)),$(if $(filter 1,$(FLASH_REMAP) $(USE_MULTI_FLASH)),,$(if $(NEW_IMAGE_FLASH_OFFSET),$(NEW_IMAGE_FLASH_OFFSET)-$(OTA_CODE_OFFSET))))
FLASH_IMAGE_SIZE ?= $(XZX_FLASH_IMAGE_SIZE)
endif
