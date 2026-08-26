# Dongle module map

Use this reference when diagnosing or changing dongle behavior. Re-run the searches because the SDK evolves.

## Layers

- `bthost/apps/bta_apps/dongle/src/app_dongle.cpp`: defaults, environment, path parameter construction, event policy, scan/connect/stream control, open/close, and NV-mode initialization.
- `bthost/apps/bta_apps/dongle/inc/app_dongle.h`: application-facing types and entry points.
- `bthost/apps/bta_apps/dongle/src/app_dongle_test.cpp`: runtime diagnostic commands.
- `bthost/apps/bta_apps/dongle/Makefile`: source/include integration.
- `tools/cust/build_*_cmd*.sh`: product build entry points; inspect every selected decoder/main-core function because flags assembled for one core do not automatically reach another.
- `bthost/host/inc/bta/dongle/bta_dongle.h`: canonical path enum, open/path types, events, state/info, and BTA calls.
- Search for `int bta_dongle_open(` and `BTA_DONGLE_EVENT_OPEN` outside the app directory to locate the current service implementation.

```powershell
rg -n "app_dongle_(init|open|close)|NV_APP_DONGLE_" bthost apps config
rg -n "bta_dongle_open|BTA_DONGLE_DATA_PATH_|BTA_DONGLE_EVENT_" bthost
rg -n "APP_BT_DONGLE_|BLE_AUDIO_FRAME_DUR|AOB_LOW_LATENCY|HDT.*SUPPORT" bthost config apps
```

## Lifecycle

```text
app_dongle_init(mode)
  -> initialize codec ID
  -> map NV mode to output path
  -> app_dongle_open(USB, selected output)
       -> store path types
       -> prepare both path union members
       -> choose connection limit
       -> bta_dongle_open(open_param)
  -> app_dongle_start_scan()
```

Runtime is event-driven: scan report compares the peer name with the factory BT/BLE name, stops scanning, and connects; connect re-evaluates scan capacity and starts a source/sink stream; disconnect re-evaluates capacity and requests stream stop.

## Path policy

- AF-like inputs (`LINEIN`, `I2S`, `AMIC`, `DMIC`, `SPDIF`, `USER`) populate capture/playback PCM shape.
- `USB` configures TX/RX integration; `A2DP` automatic switching; `SCO` has no app-specific parameters.
- `LEA_UC` configures codec, CIG/CIS topology, timing, framing, PHY, and optional HDT fields. Test overrides activate when override PHY is nonzero.
- `LEA_BC` configures company/device IDs, volume sync, and encryption.
- `SMF` exists in the service enum but has no current application preparation case. Confirm ownership before adding it.

Connection policy groups A2DP/SCO under the classic limit and LEA_UC/LEA_BC under the LE limit. Pairing rescan explicitly handles A2DP, SCO, and LEA_UC; confirm broadcast behavior before changing it.

## Change checks

For a new path: confirm enum/union support, populate the matching union member, verify backend pair support, decide connection/scan/name/stream policy, then add mode/config/test exposure only when needed.

For LE Audio latency/quality: determine the active macro branch and codec, keep intervals/framing/PHY/BN/NSE/FT coherent, check one- and two-CIS layouts in TX and RX, and build materially different variants.

### LE Audio LHDC build enablement

When enabling LHDC for dongle LE Audio, do not reuse an A2DP-only `lhdc` option without tracing its emitted make variables.

- The dongle codec-ID branch requires both `LEA_LHDC` and `HDT_LE_SUPPORT`; `LEA_LHDC` alone falls back to the non-LHDC codec ID.
- Pass the LE Audio LHDC/HDT variables to each active compilation domain: the GAF codec/CP command and the BTH or main-MCU command. Inspect alternatives such as `cp_decode_customer()` and `main_mcu_decode_customer()` separately.
- Search the completed command assembly for later overrides. In particular, a trailing `BLE_AUDIO_ENABLED=0` can negate an earlier `CFG_BLE` containing `BLE_AUDIO_ENABLED=1`.
- Keep LE Audio LHDC enablement distinct from A2DP LHDC variables such as `A2DP_LHDC_ON`; they select different protocol paths.
- Validate the expanded command or printed build command contains `BLE_AUDIO_ENABLED=1 LEA_LHDC=1 HDT_LE_SUPPORT=1` on the intended main core, and `LEA_LHDC=1 HDT_LE_SUPPORT=1` on the codec core when cross-core GAF is enabled. Run `bash -n` and `git diff --check`, then perform the relevant product build when available.

For lifecycle/events: distinguish synchronous return from callback status, verify scan intent across all transitions, check address bounds, and exercise open -> scan -> connect -> stream -> disconnect -> rescan -> close including failures/repeats.

## Known review traps

- Current `app_dongle_close` clears `app_dongle_env` when close returns an error, not success. Confirm service semantics before changing this pre-existing behavior.
- Scan-stop tracing reads the `start_scan` union alias; use the matching member in new code.
- Scan report dereferences service info without an explicit null check.
- Connect callback starts a stream without checking connection event status. Flag it when relevant without silently broadening a patch.

