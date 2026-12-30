obj-y := xzx_side.o

ccflags-y += -Iplatform/hal

# Debug only, see config/best1607_ibrt/xzx_cfg.mk
ifeq ($(strip $(XZX_FORCE_SIDE)),left)
ccflags-y += -DXZX_FORCE_SIDE=XZX_SIDE_LEFT
else ifeq ($(strip $(XZX_FORCE_SIDE)),right)
ccflags-y += -DXZX_FORCE_SIDE=XZX_SIDE_RIGHT
endif
