obj-y :=
obj_c :=
ccflags-y :=
cur_dir := $(dir $(lastword $(MAKEFILE_LIST)))

export OPENAI_ROOT := services/aiot/openai
#########################  INCLUDE  ##############################
 INCLUDES += -I$(OPENAI_ROOT)
 INCLUDES += -I$(OPENAI_ROOT)/openai_api
 INCLUDES += -I$(OPENAI_ROOT)/audio
 INCLUDES += -I$(OPENAI_ROOT)/audio/resource
 INCLUDES += -I$(OPENAI_ROOT)/utils
 INCLUDES += -I$(OPENAI_ROOT)/tts_player
 INCLUDES += -I$(OPENAI_ROOT)/tts_player/decode
 INCLUDES += -I$(OPENAI_ROOT)/tts_player/source

 INCLUDES += -Iapps/key
 INCLUDES += -Inet/libcurl/include
 INCLUDES += -Inet/mbedtls/include
ifeq ($(XF_CHATGPT_TEST), 1)
 INCLUDES +=  -Iapps/xf_main_demo/include
else
 INCLUDES += -Inet/net_music/common/base/cJSON
endif
 INCLUDES += -Inet/net_music
 INCLUDES += -Inet/net_music/http_media
 INCLUDES += -Inet/net_music/http_media/src
 INCLUDES += -Inet/net_music/common/base
 INCLUDES += -Inet/net_music/common/base/sink
 INCLUDES += -Inet/net_music/common/base/vfile
 INCLUDES += -Inet/net_music/common/base/recorder
 INCLUDES += -Inet/net_music/common/base/cmsis_pthread
 INCLUDES += -Iservices/aiot/alsa_adapter/
 INCLUDES += -Iservices/aiot/codec/minimp3_2/minimp3
#########################  SRCS  ##############################
#api
 obj_c += openai_api/api.c
 obj_c += openai_api/api_map.c
 obj_c += openai_api/chat_completions.c
 obj_c += openai_api/completions.c
 obj_c += openai_api/audio_transcriptions.c
#utils
 obj_c += utils/http.c
 obj_c += utils/url_encode.c
ifeq ($(XF_CHATGPT_TEST), 1)
 obj_c += utils/cJSON_tool.c
endif
 #obj_c += utils/test_http.c
#audio
 obj_c += audio/test_recorder_to_wav.c
 obj_c += audio/play_pcm.c
 obj_c += audio/play_question.c
#tts_player
 obj_c += tts_player/decode/audio_decoder_mp3.c
 obj_c += tts_player/decode/audio_demuxer_mp3.c
 obj_c += tts_player/decode/decoder.c
 obj_c += tts_player/decode/demuxer.c
 obj_c += tts_player/decode/minimp3_wrapper.c
 obj_c += tts_player/source/src.c
 obj_c += tts_player/source/src_http.c
 obj_c += tts_player/src_tts.c
 obj_c += tts_player/sync_time.c
 obj_c += tts_player/tts_player.c
#main
 obj_c += chat.c
 obj_c += openai_audio.c
 obj_c += user.c
 obj_c += openai_key.c
 obj_c += eshell_openai.c

src_obj := $(obj_c:.c=.o) $(obj_s:.S=.o) $(obj_cpp:.cpp=.o)
obj-y := $(src_obj)

ifneq ($(NET_MUSIC_SUPPORT), 1)
ifneq ($(XF_CHATGPT_TEST), 1)
obj-y += ../../../net/net_music/
endif
endif

ccflags-y := $(INCLUDES)
