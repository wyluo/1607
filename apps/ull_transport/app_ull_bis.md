# ULL BIS API Documentation

## Overview

The ULL BIS (Ultra-Low Latency Broadcast Isochronous Stream) module provides a point-to-point audio streaming pipeline over BLE ISO channels. It supports two device roles:

- **SOURCE**: captures microphone data and streams it over BLE BIS.
- **SINK**: receives BIS audio data and plays it back via I2S.

The module is gated by the compile-time macro `ULL_BIS_SUPPORT` and exposes a minimal C API declared in [`app_ull_bis.h`](app_ull_bis.h).

---

## Data Types

### `enum ULL_BIS_ROLE_T`

Device role for the BIS stream.

| Enumerator        | Value | Description                                      |
|-------------------|-------|--------------------------------------------------|
| `ULL_BIS_SOURCE`  | 0     | Audio source: capture mic and stream over BIS    |
| `ULL_BIS_SINK`    | 1     | Audio sink: receive BIS and play via I2S         |
| `ULL_BIS_ROLE_MAX`| —     | Sentinel                                         |

### `ull_bis_hp_bit_t`

High-priority feature bitmask.

| Flag                    | Value | Description              |
|-------------------------|-------|--------------------------|
| `APP_ULL_BIS_HDT_E_EN`  | 0x01  | HDT-E bit, 4M PHY enable |
| `APP_ULL_BIS_HB_EN`     | 0x02  | BIG higher band bit      |

### `struct ull_bis_stream_cfg_t`

Runtime stream configuration passed to `ull_bis_open()`. Each field is treated independently — a value of `0` means "use the compile-time default" for that field, so callers may override only a subset of parameters.

| Field         | Type      | Description                                              |
|---------------|-----------|----------------------------------------------------------|
| `frame_us`    | `uint32_t`| Frame duration in microseconds (e.g. 750, 1000)         |
| `mic_chn_num` | `uint32_t`| Number of microphone channels (1..8, 0 = default)       |
| `irc`         | `uint32_t`| BIG retransmission count (1..7, 0 = default)            |
| `hb_en`       | `uint32_t`| BIG higher band enable (0 = disable, 1 = enable)       |

> The numeric values map to the BES audio/BLE parameters:
> - `mic_chn_num` → `enum AUD_CHANNEL_NUM_T` (1..8)
> - `irc`         → BIG retransmission count (1..7)
> - `hb_en`       → controls `APP_ULL_BIS_HB_EN` (0x02); `APP_ULL_BIS_HDT_E_EN` (0x01) is always on

---

## API Reference

### `ull_bis_open`

```c
void ull_bis_open(enum ULL_BIS_ROLE_T role,
                  const struct ull_bis_stream_cfg_t *cfg);
```

Open a ULL BIS audio stream with the given role and configuration.

**Behavior:**

1. Initializes the internal environment (`ull_bis_env`).
2. Validates the configuration — invalid enum values fall back to defaults with a trace warning.
3. Pre-computes derived timing parameters (`sdu_intvl_us`, `iso_intvl_us`, `max_pdu`, `frame_len`, `tune_interval_dma_cnt`).
4. Allocates the frame cache buffer via `syspool_get_buff`.
5. Requests system frequency `APP_SYSFREQ_208M` and disables BT sleep.
6. Starts role-specific subsystems:
   - **SOURCE**: starts BLE scanning and microphone capture.
   - **SINK**: starts BLE advertising, microphone capture, and I2S playback.

**Parameters:**

| Parameter | Type                              | Description                                                        |
|-----------|-----------------------------------|--------------------------------------------------------------------|
| `role`    | `enum ULL_BIS_ROLE_T`             | The device role (`ULL_BIS_SOURCE` or `ULL_BIS_SINK`).              |
| `cfg`     | `const struct ull_bis_stream_cfg_t *` | Pointer to stream configuration, or `NULL` to use all defaults. Individual fields set to 0 also fall back to defaults. |

**Example:**

```c
/* Open as source with default configuration */
ull_bis_open(ULL_BIS_SOURCE, NULL);

/* Open as source with custom frame duration and channel count */
struct ull_bis_stream_cfg_t cfg = {
    .frame_us = 1000,
    .mic_chn_num = 2,
    /* mic_sample_rate and bit_depth use defaults (0) */
};
ull_bis_open(ULL_BIS_SOURCE, &cfg);

/* Open as sink */
ull_bis_open(ULL_BIS_SINK, NULL);
```

---

### `ull_bis_close`

```c
void ull_bis_close(void);
```

Close the currently open ULL BIS audio stream.

Stops all BLE and audio subsystems in reverse order of `ull_bis_open()`:

1. Stops BLE scanning (SOURCE) or advertising (SINK).
2. Stops and closes the microphone capture stream.
3. Stops and closes the I2S playback stream (SINK only).
4. Re-enables BT sleep.
5. Releases the system frequency request (back to `APP_SYSFREQ_32K`).

**Thread safety:** Safe to call multiple times; a no-op if no stream is currently open (guarded by the internal `opened` flag).

**Example:**

```c
ull_bis_close();
```

---

### `ull_bis_set_iso_quality_report`

```c
void ull_bis_set_iso_quality_report(bool enable, uint16_t evt_cnt_thr);
```

Enable or disable the controller-side ISO quality report (a.k.a. *metrics*) on the **sink** side. Over a window of `evt_cnt_thr` BIG events, the controller reports the CRC-error count and the actual lost-packet count for the BIS stream.

**Behavior:**

1. Caches the `enable` flag and the window span (`evt_cnt_thr`) in `ull_bis_env`.
2. If `evt_cnt_thr` is `0`, the previously configured (or default `0x03E8` = 1000) span is kept.
3. If the sink stream is **already established** (`opened` and role is `ULL_BIS_SINK`), the setting is pushed to the controller immediately via `bes_bt_me_dbg_set_iso_quality_rep_thr()`; otherwise it is applied automatically the next time the sink link is set up.
4. Disabled by default. Has no effect in the source role.

When enabled, the HCI command carries the window span; when disabled, the span is sent as `0` so the controller stops reporting.

**Parameters:**

| Parameter     | Type       | Description                                                                 |
|---------------|------------|-----------------------------------------------------------------------------|
| `enable`      | `bool`     | `true` to enable reporting, `false` to disable.                             |
| `evt_cnt_thr` | `uint16_t` | BIG-event span of one stats window (e.g. `0x03E8` = 1000). `0` keeps the current/default span. |

**Example:**

```c
/* Enable metrics with a 1000-BIG-event window */
ull_bis_set_iso_quality_report(true, 0x03E8);

/* Enable using the current/default window */
ull_bis_set_iso_quality_report(true, 0);

/* Disable metrics */
ull_bis_set_iso_quality_report(false, 0);
```

---

### `ull_bis_terminate_big`

```c
void ull_bis_terminate_big(uint8_t reason);
```

Actively terminate the current ULL BIS (low-latency BIG). Sends the vendor debug HCI command `HCI_DBG_TERMINATE_LOW_LATENCY_BIG` (`0xFE8B`) carrying the current BIS handle and the given disconnect reason.

**Behavior:**

1. No-op if no stream is currently open.
2. Reads the runtime BIS handle via `bes_ble_bis_ull_get_handle()` and fills `struct hci_dbg_terminate_low_latency_big { uint16_t bis_handle; uint8_t reason; }`.
3. Pushes the raw command down via `gap_send_raw_hci_cmd(0xFE8B, ...)`.
4. The local audio/data path is **not** torn down immediately. It is closed in the HCI command-complete callback (`ull_bis_hci_cmp_handler`) once the controller acknowledges the BIG termination, so that the audio shutdown stays in step with the controller state and no stale ISO-buffer data is moved while the BIG is still up.

**Parameters:**

| Parameter | Type      | Description                                                        |
|-----------|-----------|--------------------------------------------------------------------|
| `reason`  | `uint8_t` | Disconnect reason code (e.g. `0x13` = Remote User Terminated).     |

**Raw HCI command layout** (assuming `bis_handle = 0x0203`, `reason = 0x13`):

```
01 8b fe 03 03 02 13
```

| Bytes   | Meaning                              |
|---------|--------------------------------------|
| `01`    | HCI command packet type              |
| `8b fe` | Opcode `0xFE8B`                      |
| `03`    | Parameter length (3 bytes)           |
| `03 02` | `bis_handle` = `0x0203` (little-endian) |
| `13`    | `reason`                             |

**Example:**

```c
/* Terminate the current ULL BIS with reason 0x13 */
ull_bis_terminate_big(0x13);
```

---

## Command-Line Interface

The module registers shell commands via `app_tws_ibrt_ui_test.cpp` (when `ULL_BIS_SUPPORT` is defined):

### `ull_bis_source [frame_us mic_chn_num irc hb_en]`

Open as SOURCE with optional parameters. All four parameters are parsed as unsigned integers via `sscanf`. Omitted or zero-valued parameters fall back to defaults.

| Argument      | Type   | Default | Example values       |
|---------------|--------|---------|----------------------|
| `frame_us`    | uint   | 750     | 750, 1000            |
| `mic_chn_num` | uint   | 3       | 1, 2, 3, 4           |
| `irc`         | uint   | 3       | 1, 2, 3, 4, 5, 6, 7  |
| `hb_en`       | uint   | 1       | 0 (disable), 1 (enable) |

> `APP_ULL_BIS_HDT_E_EN` (HDT-E / 4M PHY) is always enabled regardless of `hb_en`.

**Examples:**

```
ull_bis_source                      # all defaults
ull_bis_source 750 3 3 1           # explicit defaults (HB on)
ull_bis_source 1000 2 5 0          # disable HB
ull_bis_source 750                 # override frame_us only
```

### `ull_bis_sink`

Open as SINK with default configuration. Takes no parameters.

```
ull_bis_sink
```

### `ull_bis_metrics <enable> [evt_cnt]`

Enable or disable the ISO quality report (metrics) on the sink side. Wraps `ull_bis_set_iso_quality_report()`. Parsed via `sscanf`; `enable` is required, `evt_cnt` is optional. Disabled by default.

| Argument  | Type | Default       | Description                                                       |
|-----------|------|---------------|-------------------------------------------------------------------|
| `enable`  | uint | —             | `1` = enable reporting, `0` = disable.                            |
| `evt_cnt` | uint | 1000 (0x03E8) | Stats-window span in BIG events. Omitted or `0` keeps current/default. |

> Metrics only take effect in the SINK role. If issued before the sink link is established, the setting is cached and applied on the next sink setup. `evt_cnt` corresponds to the `E8 03` field in the raw HCI command.

**Examples:**

```
ull_bis_metrics 1 1000             # enable, 1000-BIG-event window (0x03E8)
ull_bis_metrics 1                  # enable, use current/default window
ull_bis_metrics 0                  # disable
```

### `ull_bis_terminate`

Actively terminate the current ULL BIS (low-latency BIG). Takes no parameters. Wraps `ull_bis_terminate_big()` with a fixed disconnect reason of `0x13` (Remote User Terminated). Sends HCI opcode `0xFE8B`; the local audio path is closed once the controller acknowledges the termination.

```
ull_bis_terminate
```

---

## Compile-Time Defaults

The following macros in `app_ull_bis.cpp` define the defaults used when `cfg` is `NULL` or a field is `0`:

| Macro              | Default              | Description                     |
|--------------------|----------------------|---------------------------------|
| `FRAME_US`         | 750                  | Frame duration (us)             |
| `MIC_CHN_NUM`      | `AUD_CHANNEL_NUM_3`  | Microphone channel count        |
| `MIC_SAMPLE_RATE`  | `AUD_SAMPRATE_48000`| Microphone sample rate         |
| `BIT_DEPTH`        | `AUD_BITS_16`        | Sample bit depth                |
| `ULL_BIS_IRC`      | 3                    | BIG retransmission count        |
| `APP_ULL_BIS_HDT_E_EN` | 0x01             | HDT-E (5G/4M PHY) enable bit   |
| `ULL_BIS_ISO_QR_DEFAULT_EVT_CNT` | 0x03E8 (1000) | Default ISO quality-report window span (BIG events); reporting itself defaults to disabled |

Derived values (computed in `ull_bis_open`):

| Field                   | Formula                                  |
|-------------------------|------------------------------------------|
| `sdu_intvl_us`          | `frame_us`                               |
| `iso_intvl_us`          | `sdu_intvl_us * 5`                       |
| `max_pdu`               | `chn * rate * bits / 1000 / 8 * frame_us / 1000` |
| `frame_len`             | same as `max_pdu`                        |
| `tune_interval_dma_cnt` | `2 * iso_intvl_us / sdu_intvl_us`        |

---

## File Layout

| File                                  | Description                          |
|---------------------------------------|--------------------------------------|
| [`app_ull_bis.h`](app_ull_bis.h)      | Public API declarations and types    |
| [`app_ull_bis.cpp`](app_ull_bis.cpp)  | Implementation                       |
