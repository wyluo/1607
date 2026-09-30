cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

obj-y := $(patsubst $(cur_dir)%,%,$(wildcard $(cur_dir)*.c $(cur_dir)*.cpp $(cur_dir)*.S))
obj-y := $(filter-out mcu_dsp_m55c1_app.cpp, $(obj-y))
obj-y := $(filter-out mcu_dsp_m55c2_app.cpp, $(obj-y))

obj-y := $(obj-y:.c=.o)
obj-y := $(obj-y:.cpp=.o)
obj-y := $(obj-y:.S=.o)

ccflags-y += -Iutils/cqueue -Iutils/heap -Iplatform/hal \
	-Iplatform/drivers/ana \
	-Iapps/common \
	-Iservices/audioflinger \
	-Iservices/bt_app \
	$(BLUETOOTH_ADAPTER_INCLUDES) \
	-Iutils/crc \
	-Iplatform/drivers/dsp_m55 \
	-Iplatform/drivers/dsp_m55c1 \
	-Itests/dsp_m55 \
	-Iapps/anc_assist/inc \
	-Iapps/anc_assist/src \
	-Itests/dsp_common \
	-Iapps/cross_core_common

ifeq ($(GSOUND_HOTWORD_DSP_CORE),M55)
ccflags-y += -Iservices/ai_voice/audio \
    -Iservices/ai_voice/protocol/gva/gsound_m55 \
    -Iservices/ai_voice/protocol/gva/gsound_custom/inc \
    -Iservices/ai_voice/protocol/gva/gsound_target/ \
    -Iservices/ai_voice/protocol/gva/gsound_target_api_read_only/ \
    -Iapps/audioplayers
endif

ifeq ($(CORE_BRIDGE_NO_PING_MSG),1)
ccflags-y += -DCORE_BRIDGE_NO_PING_MSG
endif

ifeq ($(APP_CUST_IPC),1)
ccflags-y += -DAPP_CUST_IPC
endif

ifeq ($(T), dsp_m55c1)
obj-y += app_dsp_m55c1.o
$(obj)/app_dsp_m55c1.o : $(src)/app_dsp_m55.cpp FORCE
	$(call if_changed_rule,cc_o_c++)
CFLAGS_app_dsp_m55c1.o += -DC1_API
obj-y := $(filter-out app_dsp_m55.o, $(obj-y))
endif

ifeq ($(DSP_M55C1), 1)
ifeq ($(T), dsp_m55c1)
else
obj-y += app_dsp_m55c1.o
$(obj)/app_dsp_m55c1.o : $(src)/app_dsp_m55.cpp FORCE
	$(call if_changed_rule,cc_o_c++)
CFLAGS_app_dsp_m55c1.o += -DC1_API
obj-y += mcu_dsp_m55c1_app.o
endif
endif

ifeq ($(T), cp_subsys1)
obj-y += app_dsp_m55c1.o
$(obj)/app_dsp_m55c1.o : $(src)/app_dsp_m55.cpp FORCE
	$(call if_changed_rule,cc_o_c++)
CFLAGS_app_dsp_m55c1.o += -DC1_API
obj-y := $(filter-out app_dsp_m55.o, $(obj-y))
endif

ifeq ($(CP1_AS_SUBSYS), 1)
ifeq ($(T), dsp_m55c1)
else
obj-y += app_dsp_m55c1.o
$(obj)/app_dsp_m55c1.o : $(src)/app_dsp_m55.cpp FORCE
	$(call if_changed_rule,cc_o_c++)
CFLAGS_app_dsp_m55c1.o += -DC1_API
CFLAGS_mcu_dsp_m55c1_app.o += -DCP1_AS_SUBSYS
obj-y += mcu_dsp_m55c1_app.o
endif
endif

ifeq ($(T), cp_subsys2)
obj-y += app_dsp_m55c2.o
$(obj)/app_dsp_m55c2.o : $(src)/app_dsp_m55.cpp FORCE
	$(call if_changed_rule,cc_o_c++)
CFLAGS_app_dsp_m55c2.o += -DC2_API
obj-y := $(filter-out app_dsp_m55.o, $(obj-y))
endif

ifeq ($(CP2_AS_SUBSYS), 1)
obj-y += app_dsp_m55c2.o
$(obj)/app_dsp_m55c2.o : $(src)/app_dsp_m55.cpp FORCE
	$(call if_changed_rule,cc_o_c++)
CFLAGS_app_dsp_m55c2.o += -DC2_API
obj-y += mcu_dsp_m55c2_app.o
endif

ifeq ($(CORE_BRIDGE_MULTI_HDLR),1)
ccflags-y += -DCORE_BRIDGE_MULTI_HDLR -Iplatform/drivers/stream_dma_rpc
endif

ifeq ($(DMA_AUDIO_APP),1)
ccflags-y += -DDMA_AUDIO_APP -Iservices/dma_audio/app -Iservices/dma_audio/common
endif