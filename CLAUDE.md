# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## What this is

Bestechnic (BES) firmware SDK (RC07 base) for BT/TWS earbud SoCs: best1607 is the focus, with best1505/1605/1700/1702 in the same tree. Bare-metal C on ARM (Cortex-M55 cores, RTOS), built with a Linux-kbuild-style recursive Makefile. Many modules ship only as prebuilt `.a` libs (BT stack, BT service, multimedia, speech).

`manifest.xml` is a flattened `repo` manifest. Subtrees such as `bthost/`, `multimedia/`, `nn/`, `hifi/` and `libc_adapter/` were separate upstream repos, but here everything is one git repo. Many commits are cherry-picks from upstream Gerrit, with the upstream hash in the message. `*.a` and `*.bin` are stored in Git LFS.

## Build

The toolchain is `arm-none-eabi-gcc` (GNU Arm Embedded 10.3-2021.10, installed under `/usr/bin/gcc-arm-none-eabi-10.3-2021.10/bin`).

Always build through a customer script in `tools/cust/`. A single firmware is several `make` invocations with long, matching option lists. The current 1607 build:

```bash
./tools/cust/build_1607_cmd_16.sh chip=best1607 tgt=best1607_ibrt decoder=cp_decode_customer ble=1 ctkd=1 capsensor=1 multilink=2 ota=1 compressed_ota=1 aac=1
```

- Running a script with no arguments prints its option list and example commands.
- `BUILD_JOBS=N` caps parallelism (the default is `nproc`).
- At the end, the script prints the exact `make ...` line for each stage. To rebuild one stage after an edit, rerun that line verbatim. Single objects can be built by adding `dir/file.o` to the same line. Options must match exactly, or the configuration (and the selected prebuilt lib names) changes.
- Plain make: `make T=<config dir> CHIP=<chip> [VAR=val ...] [V=1] [W=1|2|3] [dir/ | dir/file.o | lst | clean | allclean]`. Output goes to `out/<T>/`. Run `make help` for the full list.
- Before building, `lib_check.sh` dry-runs every stage (`make COMPILE_ONLY=1 -n -k`) and aborts with a list of missing `.a` libs or missing sources. If it reports a missing lib, the option set does not match the lib package. Options such as `ble`, `lea`, `enc`, `anc`, `decoder` and `stereo_open` change lib file names, for example `libbt_stack_ble_btgatt_..._BT_SVC_FW_PRODUCT_EARBUDS.a`.

**Destructive script options:** `clean=1` and `-r` (release) run `rm -rf lib/bes/ out`. That deletes the prebuilt libs for *every* chip, so recover them with `git checkout -- lib/bes`. `-r` also sources `tools/release/relsw_ibrt_common`, which is not in this repo.

There is no host-side test suite. Validation means getting a full build to succeed. `tests/` holds on-target test firmware (coremark, hwtest, ota_boot, …), selected by a target's `core-y`.

## Multi-stage, multi-core image

For best1607 with `decoder=cp_decode_customer`, the script builds four images in this order:

1. `T=prod_test/ota_copy` – the OTA bootloader, written to `out/prod_test/ota_copy/`.
2. `T=cp_subsys` – the M55 core 1 subsystem image (audio decode, voice/ANC assist, speech).
3. `T=cp_subsys1` – the M55 core 2 subsystem image.
4. `T=best1607_ibrt` – the main BT host image on M55 core 0 (`M55C0_AS_MAIN_MCU=1`). `platform/drivers/cp_subsys*/Makefile` embeds `out/cp_subsys/cp_subsys.bin` and `out/cp_subsys1/cp_subsys1.bin` into it with `.incbin`.

Order matters: a change in cp_subsys code needs both a cp_subsys rebuild and a main-image rebuild. With `compressed_ota=1`, the script then produces `out/best1607_ibrt/best1607_ibrt_compress.bin` using `tools/build_compressed_ota.sh` and `tools/generate_crc32_of_image.py`.
if choose bes app `BLE OTA 2.0`, need choose `best1607_ibrt_compress.bin.converted.bin` .

Cross-core features are wired with paired flags on both sides. For example, `A2DP_DECODER_CROSS_CORE_USE_M55`, `GAF_*_CROSS_CORE_USE_M55` and `APP_RPC_*` go on the main side, with matching flags on the cp_subsys side. When enabling a feature, check whether it needs flags in more than one stage of the script.

## Configuration layers

- `config/<T>/target.mk` is the per-target config (`T=` names a directory under `config/`). It sets defaults with `?=`, so script/command-line variables override them. It also selects top-level source dirs via `init-y`/`core-y`, and holds board files such as `tgt_hardware.c/h`, `audio_cfg.c` and `anc_cfg.c`.
- `config/<CHIP>/*.mk` (e.g. `config/best1607/`) holds chip-level fragments included by target.mk: `mem_cfg.mk` (memory map), `bt_config.mk`, `anc_cfg.mk`, `lea_config.mk`, `capsensor_cfg.mk`, …
- `config/chips/<chip>.mk` holds chip definitions. `config/common.mk` (~4k lines) maps feature variables (`BLE=1`, `ANC_APP=1`, …) to `-D` macros and extra `core-y` dirs. Look here to see what a flag actually does.
- Each source dir has a kbuild-style `Makefile` (`obj-y`, `subdir-ccflags-y`, `ccflags-y`). Core rules live in `scripts/build.mk` and `scripts/include.mk`.

## Prebuilt libs vs. source

An archive listed in a Makefile's `obj-y` (e.g. `foo.a` with `foo-y := ...`) is compiled from source if its source files exist. Otherwise it is copied from `$(BES_LIB_DIR)` (see `scripts/build.mk`). The scripts set `BES_LIB_DIR=lib/bes/<chip>/<chip>_<NN>`. `GEN_LIB=1` (release mode) does the reverse and writes freshly built archives into that dir.

## Customer build script / lib package convention

Each customer configuration is a pair:
- `tools/cust/build_<chip>_cmd_<NN>.sh`, usually derived from `build_<chip>_cmd_base.sh`;
- `lib/bes/<chip>/<chip>_<NN>/`, the matching prebuilt libs.

When a script's `PROJECT_LIB_ALIAS_NAME` is empty, the alias `<chip>_<NN>` comes from the script's file name. The base script hard-codes `1607_01`. Adding a configuration means adding both the script and its libs (commit style: "Add 1607 16 sh and libs.").

Some scripts (e.g. `build_1607_cmd_15.sh`) can cherry-pick Gerrit changes before the build and revert them afterwards. They do this through `tools/cust/gerrit_pick.sh`, controlled by `GERRIT_PICK`, `GERRIT_REVERT` and `GERRIT_PICK_REVERT` (env vars or args). The header comment of `gerrit_pick.sh` documents the state file and conflict handling.

## Source layout (top level)

- `apps/`: application layer (`main`, `earbuds`, `btapp`, `anc`, `voice_assist`, `ota`, …)
- `services/`: middleware (audioflinger, bt_app, gfps, tota, ota, nv_section, …)
- `bthost/`: BT host stack (mostly headers; the implementation is prebuilt)
- `platform/`: `hal/` and `drivers/` (chip-specific code in `*_best1607*` files), `cmsis/`, `main/`
- `multimedia/`: codecs, audio and algorithms
- `rtos/`, `utils/`, `thirdparty/`, `net/`, `nn/` (TFLite-micro/Ethos-U55), `hifi/` (separate HiFi DSP tree, not used by the 1607 flow)
- `scripts/`: make infrastructure and linker scripts (`scripts/link/*.lds.S`)

## Code mod
- For non-BES modifications, use the `XZX_CODE macro` .
- XZX make config lives in `config/best1607_ibrt/xzx_cfg.mk`. It defines `export XZX_CODE ?= 1` and `KBUILD_CPPFLAGS += -DXZX_CODE`, and holds XZX-only make settings. Put new XZX make settings there, not in BES files.
- It is pulled in only by the build command. `tools/cust/build_1607_cmd_16.sh` appends `XZX_CFG=config/best1607_ibrt/xzx_cfg.mk` to all four make stages, and the top of `config/common.mk` does `include $(srctree)/$(XZX_CFG)`. So it is read after `config/<T>/target.mk` and before the rest of `common.mk`. Other scripts that build `T=best1607_ibrt` (cmd_01–15) are unaffected. Build with `XZX_CODE=0` to get original BES behavior.
- Because `xzx_cfg.mk` is read before most of `common.mk`, any value it derives from common.mk results must use deferred `=` / `?=`, never `:=`. Example: `FLASH_IMAGE_SIZE` is built from `NEW_IMAGE_FLASH_OFFSET`, which the OTA block computes later.
- In C/C++, use `#ifdef XZX_CODE` … `#else` (original BES code) … `#endif`.
- In make and shell inside BES files, use `ifeq ($(XZX_CODE),1)` … `endif` (make), bracketed by `# XZX_CODE begin: <reason>` / `# XZX_CODE end` comments.
- Existing XZX changes:
  - In `xzx_cfg.mk`: the `FLASH_IMAGE_SIZE` limit (app image ≤ `NEW_IMAGE_FLASH_OFFSET - OTA_CODE_OFFSET`; 0x4C0000-0x22000 for this build). It applies only to OTA builds without `FLASH_REMAP`/`USE_MULTI_FLASH`.
  - The `XZX_CFG` include hook at the top of `config/common.mk`.
  - The `XZX_CFG_ARG` block in `build_1607_cmd_16.sh`.
  - A2DP audio process chain (main image only, `ifeq ($(T),best1607_ibrt)` in `xzx_cfg.mk`): HW DAC IIR EQ, SW IIR EQ, DRC, dynamic boost, bass enhancer, dynamic EQ and the SW limiter are on. Order in `audio_process_run()`: SW gain → bass enhancer (2ch) → 2ch→1ch → dynamic boost → dynamic EQ → SW IIR EQ → DRC → limiter → 1ch→2ch, then HW DAC IIR EQ in the codec. `AUDIO_LIMITER := 1` is set in `xzx_cfg.mk` (common.mk also forces it with `AUDIO_BASS_ENHANCER`). The full flow is written up in `~/code/code/docs/audio.md`. Code fixes these need:
    - `audio_process.c`: `dynamic_boost_create()` takes 6 args in the prebuilt lib. The 5th (hw_ch_num) must be `sw_ch_num`, because the lib asserts `frame_size == pcm_len / hw_ch_num` on the already-folded buffer. Dynamic boost memory goes in the audio heap, since the lib uses `audio_malloc`.
    - `audio_process_eq.c`: the dynamic boost EQ is mixed into the HW DAC IIR only, not into both EQs. `bt_audio_set_dynamcic_boost_eq_cfg()` no longer uses `audio_eq_hw_dac_iir_cfg_list2` without `IIR_EQ_PROCESS_LR_2CH`.
    - `config/best1607_ibrt/audio_cfg.c` + `tgt_hardware.c`: `audio_dynamic_boost_cfg`, taken from `best1607_tws`.
    - `audio_process.c` (`audio_process_open()`): under tuning, the dynamic EQ on/off comes from the RAM copy (`audio_process.dynamic_eq_cfg.switch_on`), so a tuned `dyeq` switch survives A2DP stop/start. Dynamic EQ and limiter configs are BES defaults in `audio_cfg.c` (the dynamic EQ default has band 1 at +6 dB / 100 Hz).
  - Default A2DP volume is max (main image, `xzx_cfg.mk`): `export AUDIO_OUTPUT_VOLUME_DEFAULT := 16` (0 dB SW gain). `target.mk` sets 16 without `export`, so `platform/hal/Makefile` used its own default of 10 (-18 dB). HFP stays at 10 through `XZX_HFP_VOLUME_DEFAULT` (`nvrecord_bt.c`, `app_bt_stream.cpp`, `app_earbuds.cpp`). It applies to newly paired phones only: paired phones keep the volume in their NV record, and AVRCP absolute volume from the phone overrides it.
  - Log UART (main image, `xzx_cfg.mk`): `TRACE_BUF_SIZE := 50*1024` (BES 32K; must stay below 64K, `uint16_t` pointers) and `TRACE_BAUD_RATE := 3000000` (BES 1152000). They follow the log port, so with `XZX_EQ_TUNING=1` they apply to UART1 and tuning on UART0 stays 115200. The `ota_copy` bootloader log is also set to 3000000 (its buffer is unchanged); its download UART uses `DOWNLOAD_UART_BAUD_RATE` and is not affected.
  - UART EQ tuning (main image only, `XZX_EQ_TUNING ?= 1` in `xzx_cfg.mk`; build with `XZX_EQ_TUNING=0` for mass production, which leaves tuning out and puts log back on UART0). It sets `DEBUG_PORT := 2` (log on UART1, P1_6/P1_7) and `PC_CMD_UART_ID := 0` (tuning on UART0, P2_2/P2_3, 115200 8N1). The two variables count differently (DEBUG_PORT 1 = UART0, PC_CMD_UART_ID 0 = UART0) and must not pick the same UART. `PC_CMD_UART_ID` makes common.mk define `AUDIO_EQ_TUNING` for the whole image, which turns on the `*_UPDATE_CFG` paths:
    - Commands go PC → UART0 → `hal_cmd_run()` in the app thread (`apps/cmd/app_cmd.cpp`) → callbacks registered in `audio_process_init()`. Live ones in this build: `dac_iir_eq`, `sw_iir_eq`, `drc`, `virtualbass`, `wdrc` (dynamic boost), `dyeq` (dynamic EQ), `limiter`, plus `get_info`/`ping`/`cmd`. The reply's "crc" field echoes the request value on success and carries the callback's return code otherwise, so a PC tool "CRC mismatch ... Got: 2" means the callback returned 2.
    - When they take effect: `drc`/`virtualbass`/`wdrc`/`dyeq`/`limiter` set `audio_process.*_update` and `audio_process_run()` applies them on the next frame (`drc`/`virtualbass`/`limiter` return 2 unless music is playing; `dyeq` and `wdrc` accept a cfg any time). `dac_iir_eq` is handed to the audio thread (`hw_dac_iir_cfg_pending`) and applied on the next frame or at `audio_process_eq_open()`. `sw_iir_eq` calls `iir_set_cfg()` directly from the app thread (original BES).
    - Under `AUDIO_EQ_TUNING`, `audio_process_eq_update()` does nothing at A2DP start, and every stage runs from RAM copies (`audio_eq.*_cfg`, `audio_process.*_cfg`). These are loaded from `audio_cfg.c` at boot and survive stop/start, but are lost on reboot (`AUDIO_SECTION_ENABLE=0`). Tuned values must be copied into `audio_cfg.c` by hand.
    - `audio_process_eq.c` (`XZX_HW_DAC_IIR_TUNING`): the dynamic boost EQ update mixes into the tuned `audio_eq.hw_dac_iir_cfg`, not the built-in table, and the boost EQ compensation (`audio_process_open()` in `audio_process.c` too) uses the tuned cfg. A tuned DAC EQ may have at most `IIR_PARAM_NUM - MAX_BOOST_EQ_NUM` (16) active bands; 0 dB peak/shelf bands are dropped first, then it returns 2.
    - `hal_cmd.c`: reply payload grown to 512 bytes (`get_info` overflowed the old 87), with truncation. Command table `HAL_CMD_LIST_NUM` grown from 10 to 20: this build registers 11 commands, and a full table silently dropped the last one (`ping`, tool error `Got: 4294967294` = -2 "name not found"); a full table now logs `list full`. Adding a tuning feature adds a command, so recount against this limit.
    - `audio_process_tuning.c` `get_flow()` (the `get_info` "flow" key the PC tool uses to light up modules) is built from the compile flags under XZX; the BES original hard-codes every module, including `hw_eq_limiter`/`hw_drc`/`spatial_audio` that this build lacks. Current value: `virtual_bass,dynamic_eq,sw_eq,sw_drc,sw_limiter,hw_dac_eq` (dynamic boost has no flow name).
    - `AUDIO_EQ_TUNING`'s 104M A2DP sysfreq minimum in `sbc_player_reselect_freq()` is never reached in this build (cross-core decoder returns early); the DRC/limiter 208M below applies instead, tuning on or off.
  - A2DP sysfreq 208M (main image): the audio process chain needs 208M on M55 core 0. BES code did not deliver it, which overloaded the CPU about 5 s after start (when the 208M start boost ends) and ended in the `app_audio_thread.c` `osMailAlloc error` assert. The first two changes below were tested on the board and still crashed, because the third was missing; with the third added (commit `87324e87`), the user's SBC playback stress test on 2026-12-23 has not reproduced the assert so far. Analysis: `~/code/code/docs/ASSERT_EXCEPTION_CHECK/assert_exception_check.md` §8.
    - `services/audio_bt/app_bt_stream.cpp` (`sbc_player_reselect_freq()`): with `__AUDIO_DRC__` or `__AUDIO_LIMITER__`, return `APP_SYSFREQ_208M` before the `A2DP_DECODER_CROSS_CORE` early returns (48M for SBC).
    - `apps/audioplayers/a2dp_decoder/a2dp_decoder.cpp` (`app_audio_set_a2dp_freq()`): the 104M used for 30 s after an underflow is a minimum and no longer lowers a higher request.
    - `services/audio_process/audio_process.c` (`audio_virtual_bass_set_freq()`): runs about 0.4 s after start when the bass enhancer opens and replaces the A2DP normal freq (BES: 104M on, 52M off). Now 208M for both with DRC/limiter.
    - `apps/audioplayers/a2dp_decoder/a2dp_decoder_cc_bth.cpp` (`a2dp_decoder_bth_pcm_overflow_retrigger()`): BES requests a retrigger (STOP + START) per lost frame on PCM queue overflow, so one burst could fill the 20-entry `app_audio` mailbox. Now skipped while a retrigger is on process and the last overflow request is under 4 s old (longer than the 3.5 s trigger checker timeout; the limit covers a stale flag). Do not move this check into `app_ibrt_if_force_audio_retrigger()`: `audio_trigger_ibrt.cpp` retriggers on purpose while the flag is set. Not yet built or tested on the board.
    - `freq` values in the log are enum indexes: 7 = 26M, 11 = 48M/52M, 13 = 72M/78M, 15 = 104M, 19 = 208M. Expect 19 in `[A2DP_PLAYER] sysfreq`, in the `[BOOST] freq` right after `audio_virtual_bass_set_freq`, and for user `[17]` in `SYSFREQ USER FREQ` (`[15]` = 19 is only the 5 s start boost).
  - Power on enters both scan mode (main image): on `TW24`, `xzx_cfg.mk` sets `POWER_ON_ENTER_BOTH_SCAN_MODE := 1`, and `apps/main/apps.cpp` reports box open and enters pairing mode, because the enhanced TWS UI overwrites a direct access mode write. **Keep for now**: once the charging case communication works, ask the user whether to drop it. If dropped, remove both the `apps.cpp` change and the `xzx_cfg.mk` switch.
  - TW24 code in `user_code/` (main image). Protocol, test items and flash layout: `~/code/code/docs/tw24/tw24_spp.md`. Host test: `sh user_code/spp_factory/test/run.sh`. Built, not tested on the board yet.
    - `user_code/board/`: left / right by GPIO34 (`xzx_side_get()`), used by `app_tws_ibrt_ui_test.cpp`. Always built. Debug only: `XZX_FORCE_SIDE=left|right` (environment variable of the build script, default empty) ignores GPIO34; do not use it for mass production.
    - `user_code/spp_factory/`: factory test over SPP (RFCOMM channel 30). `XZX_SPP_FACTORY=0` leaves it out. BES files only include `xzx_hook.h`.
    - Flash sections `xzx_user_data` (0x7F7000, 4K main + 4K backup) and `xzx_factory_data` (0x7F9000, 4K) at the front of the tail area (`tail_section.lds.S`, `LDS_SECTION_FLAGS`).
    - Cap sensor: 4 channels, detect CH0/CH1, reference CH2/CH3. DAC DC calibration: left channel only, retried once, then boots without compensation instead of an ASSERT.
  - Charging case communication (main image): `user_code/case_comm/`, `XZX_CASE_COMM=0` leaves it out. Protocol: `~/code/code/docs/tw24/TW24充电盒和耳机通信协议V1.0.xlsx`; exchange rules follow `~/code/code/docs/communication/50305/05_communication.md` §6. Host test: `sh user_code/case_comm/test/run.sh`. Built, not tested on the board yet.
    - All commands of protocol V1.0 are handled. Frames are parsed in the `communication_server` thread and handled in the app thread. The reply comes first; open / close / pairing then run at once, restart / power off / reset / tests after 300 ms.
    - A frame that is not accepted gets no reply: other side, wrong length, unknown command, OTA in progress or an action waiting (then only `02`, `06` and reading addresses work). Addresses are low byte first.
    - `02` / `03`: `bta_tws_box_event_entry()` OPEN / CLOSE, skipped if already in that state. `03` also leaves pairing mode and reports both addresses. `06`: pairing > connected > reconnecting > idle, high 4 bits = phones; role FF = TWS not connected.
    - `10`: new address = save, reply, restart. Same address = reply only. All 00 / FF = reply with the local address, nothing saved. No reply for the own address.
    - `21` (and `30 04`): deletes phone and BLE records, keeps the peer pairing, restarts. `30 02` ("single ear") = freeman mode. Both confirmed by the user on 2026-12-28. `30 20`: ship mode is the same as power off, because the best1813 `pmu_ext_shutdown()` ignores its `shipment` argument.
    - No dock / undock command exists and the charger state is not used for it: after `03` the earbud stays closed until `02`, `20` or a restart. Decided 2026-12-28: the case cuts 5V when the earbuds are full with the lid closed, so do not open the box on charger unplug. The case must send `02` on every lid open and repeat it until it gets a reply.
    - TWS connects after the restart because the power on flow reports box open (`POWER_ON_ENTER_BOTH_SCAN_MODE`). If that switch is dropped, set `HAL_SW_BOOTMODE_CUSTOM_OP2_AFTER_REBOOT` before `app_reset()` in `xzx_case_comm.cpp`. The power on flow does not know the lid state either: after a restart with the lid closed the case has to send `03` again.
    - `app_ibrt_initialize_nv_role_callback()`: with a peer address stored, right = master, left = slave (GPIO34), for every paired set. Two boards with the same side no longer connect.
    - UART: PMU single wire UART, UART3 on P7_2 / P7_3, 115200 8N1 (`SINGLE_WIRE_UART_PMU`, `SINGLE_WIRE_UART_PORT=3`); this is the chip's UART_COM pin, one wire half duplex, which the TW24 hardware uses. The pins are for the 2720Y / 2720HP package (PMU best1813, as on TW24); a 2720W (best1806p) needs `UARTCOM_ITN_IOMUX_INDEX=50` and `SINGLE_WIRE_UART_PORT=4` (P5_0 / P5_1). `communication_svr.cpp` keeps receiving while the charger is plugged in; otherwise it sleeps after 15 s and the first frame can be lost.
    - `SINGLE_WIRE_UART_PMU` is now always set in the main image, so test for single line download support with `XZX_SINGLE_LINE_DLD` instead.
  - BLE advertising for OTA (main image): `user_code/ble_adv/`, always built, started from `app_bta_init()` in `app_earbuds.cpp`. BES starts no advertising in this build. Legacy connectable, 100 ms, highest TX level; advertising data = flags + TOTA service UUID (16 x 0x86), scan response = BT name. Only the UI master advertises while TWS is connected, a single ear always does. The stack holds it back until the first TWS paging ends (about 5 s after boot). Built, not tested on the board yet.
  - TOTA v2 over BLE (main image), two BES bugs that left the BLE OTA channel dead. Built, not tested on the board yet.
    - `app_ble_tota.cpp` (`app_ble_tota_init()`): no longer clears `app_tota_event_cb`. `app_tota_init()` registers it earlier, in `bt_host_thread`, so the BES `memset` dropped every TOTA event (CCCD, data, MTU).
    - `services/tota_v2/app_tota.cpp` (`app_tota_send_via_datapath()`): notifications are sent with `connhdl`. BES passes the connection index, but the function it reaches expects a connection handle.
  - Stand-alone BLE OTA service (main image; "BLE OTA 2.0" in the BES app, service 16 x 0x66, characteristic 16 x 0x77). On the board (`b54fce17`, single ear) nRF Connect sees the service, notifications enable and the target role reads 1 (standalone). An actual OTA is not tested yet.
    - Off by default. The script argument `ble_ota=[tota|ble]` in `build_1607_cmd_16.sh` picks one channel: `tota` (default, "BLE TOTA OTA 2.0", `OTA_OVER_TOTA_ENABLED=1`, service 16 x 0x86) or `ble` (`OTA_OVER_TOTA_ENABLED=0`). With `ble`, OTA over TOTA (BLE and SPP) no longer works; the TOTA services and other TOTA commands stay. The 0x66 service has no handshake, encryption or pairing requirement.
    - `services/ota/ota_ble_adapter.c`: calls `app_ota_event_reg()` / `app_ota_send_rx_cfm()` directly, because the `1607_16` lib has no `bes_ble_ota_*()`.
    - `app_ble_ota.cpp` (`app_ble_ota_get_target_role()`): a single ear (UI role 0xff, TWS disconnected) counts as standalone; BES rejects its OTA writes.
  - Left / right and A2DP channel (main image): GPIO34 decides both, not the TWS role. Built, not tested on the board yet.
    - TWS connected: the channel of the physical side. TWS disconnected: L+R mix. `A2DP_AUDIO_STEREO_MIX_CTRL := 1` in `xzx_cfg.mk`, switched from `tws_link_state_changed_handler()` in `app_earbuds.cpp`, also during playback.
    - `audio_chnl_sel` must stay L or R. Do not set it to LRMERGE: the SBC / AAC PLC on M55 core 1 uses `chan - 2` as the channel index.
    - The BES lib sets side and channel by the TWS role when it rewrites the pairing info. `xzx_side_restore()` in `app_tws_ibrt_ui_test.cpp` puts them back; call it after any new `bta_tws_reconfig_nv_role()` / `bts_tws_if_update_tws_pairing_info()` call.
    - Logs: `[XZX_SIDE]`, and `chnl_sel` in `[a2dp_audio_stereo_mix_init]` / `[a2dp_audio_stereo_set_mix]` for the channel in use (1 = mix, 2 = L, 3 = R). `chnl` in the `[INIT] freq:%d codec:%d chnl:%d` log is the physical side, not the channel in use.
    - The 2ch→1ch fold in `audio_process_run()` keeps channel 0; both channels are equal after the channel select. The force-stereo branch in `app_bt_stream.cpp` checks `__AUDIO_BASS_ENHANCER__`, which that file does not get (it gets `AUDIO_BASS_ENHANCER`).

- MFB key functions (`BT_UI` branch, main image): `user_code/mfb_key/`. Requirement: `docs/key_func.md`, board test: `docs/key_func_test.md`, host test: `sh user_code/mfb_key/test/run.sh`. Built, not tested on the board yet.
  - `xzx_mfb_key_core.c` decides (no BES dependency), `xzx_mfb_key.cpp` reads the phone state and runs the action in the BT thread. The TWS slave sends its key to the master (custom TWS command `0x04`), so both earphones need this firmware.
  - `xzx_mfb_key_init()` replaces the whole BES key table. Keys that are not in it do nothing: no power off, pairing, freeman or FN test keys. The factory mode key at power on and the USB download / OTA keys while charging are left out in `apps.cpp`.
  - L/R comes from GPIO34 (`user_code/board/`, copied from `WY_MOD`). On `BT_UI` only the keys use it, not the TWS role or the audio channel.
  - Two phones: BES waits for an audio disconnect event before it answers the other phone, which never comes for a dialing call without audio. The core polls every 100 ms instead, for up to 3 s.
  - "Playing" comes from the AVRCP playback status if the phone supports it. The BES `a2dp_play_pause_flag` is set by every play / forward / backward key, also if the phone stays paused. The last used phone is remembered by address, checked every 1.5 s while a phone streams (started by a hook in `app_earbuds.cpp`) and at a key press.
  - Long press without audio does nothing (BES: no current music device). Kept on purpose, decided by the user on 2026-12-30.
  - `xzx_cfg.mk`: long press 1500 ms, repeat 600 ms (BES 500), `CODEC_DAC_MULTI_VOLUME_TABLE := 1` with `codec_dac_a2dp_vol` / `codec_dac_hfp_vol` in `tgt_hardware.c`.
  - Volume keys follow BES: level 0 (mute) to 16, also for calls. The prompt tone at min / max repeats while the key is held, to be changed separately.

- Cap sensor debug over SPP for the APK (`capsensor_debug_wy` branch, main image): `user_code/capsensor_spp/`, built only with `CAPSENSOR_SPP_SERVER=1` (set in `build_1607_cmd_16.sh`, debug only). Protocol: `~/code/code/capsensor_android_apk/docs/spp_protocol.md`, host test: `sh user_code/capsensor_spp/test/run.sh`. Built, not tested on the board yet.
  - `xzx_capsensor_spp_core.c` is the protocol (no BES dependency), `xzx_capsensor_spp.c` connects it. Requests run in the BT thread, samples in the cap sensor thread. V2 and the original BES format (V1) share one connection, only one of them reports. Both stop at a disconnect (BES kept V1 on).
  - `capsensor_algorithm.c`: the wear detection uses a RAM copy of `cap_wear_config` (a `#define` in that file). Tuned values are lost at a restart: copy them into `tgt_hardware_capsensor.h` by hand.
  - Recalibrate must go through `capsensor_wear_start_recalibrate()`. `capsensor_set_calculate_flag(true)` alone restarts the reference filter from 0 and reports a wrong on ear.

## Git
- Do not run `git commit` (including `--amend`) or `git push`. Leave changes in the working tree for the user to commit.
- do not run `git commit` only provide content, written entirely in English:
 1. bug symptom:
 2. reason:
 3. solution:
 4. effect:
 5. testing suggestions:
