# -------------------------------------------
# Multi-Core eXchange Framework (MCX) features
# -------------------------------------------

ifeq ($(MCX_TARGET_NODE),)
$(error Please set MCX_TARGET_NODE)
endif

KBUILD_CPPFLAGS += -DMCX_ENABLE
KBUILD_CPPFLAGS += -DMCX_TARGET_NODE_$(MCX_TARGET_NODE)

ifeq ($(MCX_DSP_NODE),1)
KBUILD_CPPFLAGS += -DMCX_DSP_NODE
endif

ifeq ($(AUDIO_DEBUG_CMD),1)
export MCX_DEMO := 1
endif

ifeq ($(MCX_DEMO),1)
KBUILD_CPPFLAGS += -DMCX_DEMO
endif

include services/mcx/transports/mcx_transports.mk

comma := ,
mcx_field = $(word $(2),$(subst |, ,$(1)))

$(foreach t,$(MCX_TRANSPORTS),$(eval MCX_TRANSPORT_$(t)_USED := 0))
$(foreach t,$(MCX_TRANSPORTS), \
    $(if $(MCX_TRANSPORT_$(t)_MACRO_LIST), \
        $(eval $(MCX_TRANSPORT_$(t)_MACRO_LIST) :=)))

$(foreach link,$(MCX_LINKS), \
    $(eval __mcx_name := $(strip $(call mcx_field,$(link),1))) \
    $(eval __mcx_caps := $(subst $(comma), ,$(strip $(call mcx_field,$(link),2)))) \
    $(foreach t,$(__mcx_caps), \
        $(if $(MCX_TRANSPORT_$(t)_MACRO_LIST), \
            $(eval $(MCX_TRANSPORT_$(t)_MACRO_LIST) += $(MCX_TRANSPORT_$(t)_MACRO_PREFIX)_$(__mcx_name)))))

define mcx_link_setup
$$(eval __n  := $$(strip $(1)))
$$(eval __cs := $$(strip $(2)))
$$(eval __x1 := $$(strip $(3)))
$$(eval __x2 := $$(strip $(4)))
$$(eval __x3 := $$(strip $(5)))
$$(eval __x4 := $$(strip $(6)))
$$(eval __x5 := $$(strip $(7)))
ifneq ($$(MCX_$$(__n)),)
ifneq ($$(MCX_$$(__n)),0)

ifeq ($$(MCX_$$(__n)),1)
ifeq ($$(filter $$(MCX_DEFAULT_TRANSPORT),$$(subst $$(comma), ,$$(__cs))),)
MCX_$$(__n)_MODE := $$(firstword $$(subst $$(comma), ,$$(__cs)))
else
MCX_$$(__n)_MODE := $$(MCX_DEFAULT_TRANSPORT)
endif
else
ifeq ($$(filter $$(MCX_$$(__n)),$$(MCX_TRANSPORTS)),)
$$(error Invalid MCX_$$(__n)='$$(MCX_$$(__n))', expect 1 / 0 / one of: $$(MCX_TRANSPORTS))
endif
MCX_$$(__n)_MODE := $$(MCX_$$(__n))
endif

ifeq ($$(filter $$(MCX_$$(__n)_MODE),$$(subst $$(comma), ,$$(__cs))),)
$$(error MCX_$$(__n) does not support transport '$$(MCX_$$(__n)_MODE)', allowed: $$(__cs))
endif

KBUILD_CPPFLAGS += -DMCX_$$(__n)
export $$(MCX_TRANSPORT_$$(MCX_$$(__n)_MODE)_MACRO_PREFIX)_$$(__n) := 1

MCX_TRANSPORT_$$(MCX_$$(__n)_MODE)_USED := 1

MCX_$$(__n)_EXTRA_IDX := $$(MCX_TRANSPORT_$$(MCX_$$(__n)_MODE)_EXTRA_FIELD)
ifneq ($$(MCX_$$(__n)_EXTRA_IDX),)
MCX_$$(__n)_EXTRA_VAL := $$(call mcx_pick_extra,$$(MCX_$$(__n)_EXTRA_IDX),$$(__x1),$$(__x2),$$(__x3),$$(__x4))
ifneq ($$(MCX_$$(__n)_EXTRA_VAL),)
ifneq ($$(MCX_$$(__n)_EXTRA_VAL),-)
export $$(MCX_$$(__n)_EXTRA_VAL) := 1
endif
endif
endif

endif
endif
endef

mcx_pick_extra = $(if $(1),$(word $(1),$(2) $(3) $(4) $(5) $(6)),)

$(foreach link,$(MCX_LINKS),\
    $(eval $(call mcx_link_setup\
        ,$(call mcx_field,$(link),1)\
        ,$(call mcx_field,$(link),2)\
        ,$(call mcx_field,$(link),3)\
        ,$(call mcx_field,$(link),4)\
        ,$(call mcx_field,$(link),5)\
        ,$(call mcx_field,$(link),6)\
        ,$(call mcx_field,$(link),7))))

$(foreach t,$(MCX_TRANSPORTS), \
    $(if $(MCX_TRANSPORT_$(t)_GLOBAL_ENABLE), \
        $(eval export $(MCX_TRANSPORT_$(t)_GLOBAL_ENABLE) := $(MCX_TRANSPORT_$(t)_USED))))
$(foreach t,$(MCX_TRANSPORTS), \
    $(if $(MCX_TRANSPORT_$(t)_MACRO_LIST), \
        $(eval export $(MCX_TRANSPORT_$(t)_MACRO_LIST))))

ifeq ($(MCX_TRANSPORT_corebridge_USED),1)
export APP_RPC_ENABLE := 1
endif
