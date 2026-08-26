---
name: bes-dongle-development
description: Maintain, diagnose, and extend the BES RC SDK dongle application and its bta_dongle integration. Use for changes involving app_dongle_open, audio data paths, scan/connect/stream behavior, dongle modes, LE Audio transport parameters, or dongle test commands under bthost/apps/bta_apps/dongle. Do not use for unrelated Bluetooth profiles that do not pass through the dongle application or bta_dongle service.
---

# BES Dongle Development

Treat `bthost/apps/bta_apps/dongle/src/app_dongle.cpp` as application policy and orchestration, and `bthost/host/inc/bta/dongle/bta_dongle.h` plus its implementation as the service contract.

Before changing behavior, read [references/module-map.md](references/module-map.md). For a narrow comment, formatting, or declaration-only change, inspect only the directly affected files.

## Workflow

1. Locate the caller and requested mode. Start with `app_dongle_init`, `app_dongle_open`, or the command table in `app_dongle_test.cpp`; do not assume `app_dongle_open` is the complete lifecycle.
2. Trace `input_type` and `output_type` through `app_dongle_prepare_path_param`, `bta_dongle_open_t`, the service implementation, and `app_dongle_event_cb`.
3. Identify relevant compile-time branches: connection counts, BLE host/stereo configuration, frame duration, low-latency mode, GSBC/LHDC, and HDT/HDTP.
4. Make the smallest coherent change across application policy, public API, service implementation, build configuration, and test commands. Do not edit all layers when the contract is unchanged.
5. Validate with targeted searches, the relevant product build when discoverable, and runtime traces or dongle commands when hardware is available. Separate completed static/build checks from hardware behavior not exercised.

## Invariants

- Zero-initialize `bta_dongle_open_t` and path unions before populating them.
- Prepare both input and output parameters; each union member must match its `BTA_DONGLE_DATA_PATH_*` discriminator.
- Keep LE Audio timing and payload fields consistent. When changing SDU/ISO interval, frame octets, PHY, BN, NSE, FT, or CIS count, inspect codec/frame-duration macros and one-CIS scaling/two-CIS copy logic as a unit.
- API returns report request acceptance; completion/status arrive asynchronously through `app_dongle_event_cb`.
- Keep scan intent (`scan_enable`) distinct from service scan state. Callbacks may restart scanning until the connection limit is reached.
- Validate addresses and service info before dereferencing/copying. New callbacks must check event status before follow-up actions.
- When adding a path or mode, update each applicable mapping: path preparation, connection limit, mode initialization, event behavior, declarations, build flags, and test commands.
- Preserve source/sink direction semantics; `cig_id` is meaningful only for LE Audio unicast output.
- For LE Audio LHDC, verify `LEA_LHDC` and its required transport feature are present in every active codec/main-core build command; also search for later assignments that override `BLE_AUDIO_ENABLED`.

## Review focus

Look for wrong union selection, uninitialized fields, unsupported path pairs, inconsistent LE Audio units, connection-count mismatches, unchecked callback failures, scan loops, and close/deinit state cleared on the wrong return condition. Report suspected pre-existing defects separately; do not silently broaden the patch.

