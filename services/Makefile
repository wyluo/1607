obj-y := \
    ../utils/crc/       \
    ../utils/heap/      \
    ../utils/hsm/       \
    osif/               \
    overlay/            \
    nv_section/         \
    norflash_api/       \
    audio_manager/

ifneq ($(BTH_SUBSYS_ONLY),1)
obj-y +=            \
    audio_bt/       \
    audio_dump/     \
    audioflinger/   \
    hw_dsp/         \
    bt_sync/        \
    communication/
endif

ifeq ($(AUDIO_PROCESS_ENABLE),1)
obj-y += audio_process/
endif

ifeq ($(ANC_CFG_FROM_BIN),1)
obj-y += cfg_bin/
endif

ifeq ($(SPEECH_BONE_SENSOR),1)
obj-y += bone_sensor/
endif

ifeq ($(CS_ALGO_ENABLED),1)
obj-y += chsd/
endif

ifneq ($(I2S_PLAYBACK_USE_ADCX), )
obj-y += i2s_playback/
endif

ifeq ($(BINAURAL_RECORD_PROCESS),1)
obj-y += binaural_record_process/
endif

ifneq ($(filter 1,$(INTERCONNECTION) $(INTERACTION) $(AI_VOICE)),)
obj-y += interconnection/
endif

ifeq ($(BTHOST_ENABLE),1)
obj-y += ../bthost/
endif

ifeq ($(BTHCI_ENABLE),1)
obj-y += bthci/
endif

ifneq ($(filter 1,$(AI_VOICE) $(IBRT) $(TOTA_v2)),)
obj-y += ../utils/kfifo/
endif

ifeq ($(AI_VOICE),1)
obj-y += ai_voice/
obj-y += app_ai/
endif

ifeq ($(AUTO_TEST),1)
obj-y += auto_test/
endif

ifeq ($(MCX_ENABLE),1)
obj-y += mcx/
endif

ifeq ($(VOICE_RECOGNITION),1)
obj-y += voice_recognition/
endif

ifeq ($(APP_ANC_TEST),1)
obj-y += anc_spp_tool/
endif

ifeq ($(TEST_OVER_THE_AIR),1)
obj-y += tota/
endif

ifeq ($(TEST_OVER_THE_AIR_v2),1)
obj-y += tota_v2/
endif

ifeq ($(OTA_ENABLE),1)
ifeq ($(FPGA_IBRT_OTA),1)
obj-y += fpga_ibrt_ota/
else
obj-y += ota/
endif
endif

ifeq ($(TILE_DATAPATH_ENABLED),1)
obj-y += ../thirdparty/tile/
endif

ifeq ($(GFPS_ENABLE),1)
obj-y += gfps/
endif

ifeq ($(RSA_SHA),1)
obj-y +=../utils/sha256/
endif

ifeq ($(AES256_FOR_BIN),1)
obj-y +=../utils/aes256/
endif

ifeq ($(THROUGH_PUT),1)
obj-y += through_put/
endif

ifeq ($(EPLAYER_ON),1)
obj-y += eplayer/eplayer/
ifeq ($(EPLAYER_TEST),1)
obj-y += eplayer/tests/
endif
endif

ifeq ($(ETRANSPORT_ON),1)
obj-y += etransport/
endif

ifeq ($(ECOMM_ON),1)
obj-y += ecomm/
endif

ifeq ($(BT_WATCH_SERVICE_ON),1)
ifeq ($(BT_WATCH_SERVICE_NATIVE),1)
obj-y += bt_watch_service/native/
endif
ifeq ($(BT_WATCH_SERVICE_DISTRIBUTE),1)
obj-y += bt_watch_service/distribute/
endif
ifeq ($(BT_WATCH_SERVICE_TEST),1)
obj-y += bt_watch_service/tests/
endif
endif

ifeq ($(EAUDIO_ON),1)
obj-y += eaudio/
obj-y += eaudio/device/
obj-y += eaudio/policy/
obj-y += eaudio/effect/
obj-y += eaudio/resample/
obj-y += eaudio/heap/
ifeq ($(EAUDIO_TEST),1)
obj-y += eaudio/tests/
endif
endif

ifeq ($(TDM_RELAY),1)
obj-y += tdm_relay/
endif

ifeq ($(BLE_WALKIE_TALKIE),1)
obj-y += walkie_talkie/
endif

ifeq ($(SPEECH_ALGO_DSP_TEST),1)
obj-y += speech_algo_dsp_test/
endif

ifeq ($(ACTIVITY_MANAGER_ENABLE),1)
obj-y += activity_manager/
endif

ifneq ($(APP_MCPP_CLI),)
obj-y += mcpp/
endif

ifeq ($(CAPSENSOR_ENABLE),1)
obj-y += capsensor/
endif

ifeq ($(BLE),1)
ifeq ($(BLE_AUDIO_ENABLED),1)
obj-y += ../shared_apps/lea_player/
endif
endif

ifeq ($(OPENAMP_ENABLE),1)
obj-y += openamp/
endif

ifeq ($(HEAD_TRACK_ENABLE),1)
obj-y += head_track/
endif

ifeq ($(BT_RF_TEST_MODULE),1)
obj-y += bt_rftest/
endif

ifneq ($(filter $(BT_COEX_SUPPORT),$(VALID_BT_COEX_VALUES)),)
obj-y += bt_coex_manager/
endif

ifeq ($(RM_CTRL_ENABLE),1)
obj-y += remote_control/
endif

