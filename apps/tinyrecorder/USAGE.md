# TinyRecorder Usage Guide

Version: `0.0.4`

## 1. Overview

TinyRecorder is a lightweight audio recording module. It provides a complete recording pipeline from audio capture, encoding, to file output, with support for pause/resume, stop, and abort-with-discard operations.

## 2. API Reference

### Header

```c
#include "tinyrec.h"
```

### 2.1 Create / Destroy

```c
TINYREC_HANDLE_T tinyrec_create(void);
int              tinyrec_destroy(TINYREC_HANDLE_T handle);
```

- `tinyrec_create` creates a recorder instance and returns an opaque handle. Global initialization is performed automatically on the first call.
- `tinyrec_destroy` destroys the instance and releases all associated resources. If a recording session is active, it will be discarded automatically.

### 2.2 Device Configuration

```c
int tinyrec_device(TINYREC_HANDLE_T handle, struct TINYREC_DEVICE_CFG_T *device_cfg);
```

Configures the audio input device. **Must be called once before starting any recording.**

### 2.3 Recording Control

```c
int tinyrec_record(TINYREC_HANDLE_T handle, struct TINYREC_FILE_CFG_T *file_cfg, struct TINYREC_ENCODE_CFG_T *encode_cfg);
int tinyrec_pause(TINYREC_HANDLE_T handle);
int tinyrec_resume(TINYREC_HANDLE_T handle);
int tinyrec_stop(TINYREC_HANDLE_T handle);
int tinyrec_quit(TINYREC_HANDLE_T handle);
```

| API | Description |
|-----|-------------|
| `tinyrec_record` | Start recording with the specified output file and encoder |
| `tinyrec_pause` | Pause an active recording (stops capture, retains recorded data) |
| `tinyrec_resume` | Resume a paused recording |
| `tinyrec_stop` | Stop recording, flush remaining data and keep the output file |
| `tinyrec_quit` | Abort recording, discard and delete the output file |

### 2.4 External PCM Data Push

```c
int tinyrec_pcm_push_data(TINYREC_HANDLE_T handle, uint8_t *data, uint32_t size);
```

Only available when the device type is `TINYREC_DEVICE_PCM`. The caller pushes PCM data into the recorder externally.

### 2.5 Return Codes

All functions return an `int` error code defined in `tinyrec_errno.h`:

| Error Code | Value | Description |
|------------|-------|-------------|
| `TINYREC_OK` | 0 | Success |
| `TINYREC_ERR_INVALID_ARG` | -1 | Invalid argument |
| `TINYREC_ERR_INVALID_STATE` | -2 | Operation not allowed in current state |
| `TINYREC_ERR_NOT_FOUND` | -3 | Invalid handle or recorder not found |
| `TINYREC_ERR_RESOURCE_BUSY` | -4 | Resource is exclusively held |
| `TINYREC_ERR_NO_MEMORY` | -5 | Memory allocation failed |
| `TINYREC_ERR_UNSUPPORTED` | -6 | Unsupported configuration |
| `TINYREC_ERR_FULL` | -7 | Buffer full |
| `TINYREC_ERR_EMPTY` | -8 | Buffer empty |
| `TINYREC_ERR_IO` | -9 | File I/O error |
| `TINYREC_ERR_BACKEND` | -10 | Backend driver error |
| `TINYREC_ERR_INTERNAL` | -11 | Internal error |
| `TINYREC_ERR_BUSY` | -12 | Another command is in progress |

Helper functions:

```c
tinyrec_is_ok(ret)     // ret == 0
tinyrec_is_error(ret)  // ret < 0
```

## 3. Configuration Structures

### Device Configuration

```c
struct TINYREC_DEVICE_CFG_T {
    enum TINYREC_DEVICE_ID_E dev_id;
    uint32_t samprate;                   // Sample rate in Hz, e.g. 16000, 48000
    uint32_t bit_depth;                  // Bit depth, only 16 or 24 supported
    uint32_t channels;                   // Number of channels, e.g. 1, 2
    uint32_t frame_ms;                   // Frame duration in ms, e.g. 20
};
```

### Encoder Configuration

```c
struct TINYREC_ENCODE_CFG_T {
    enum TINYREC_ENCODE_E enc_id;
    int bitrate;                          // Target bitrate in bps, effective for Opus, e.g. 16000
};
```

### File Output Configuration

```c
struct TINYREC_FILE_CFG_T {
    enum TINYREC_FILE_FORMAT_E fmt_id;
    char *filename;                       // Output file path, must not be NULL or empty
};
```

## 4. State Machine

- **IDLE**: Initial state, awaiting device configuration
- **READY**: Device configured, ready to start recording
- **RECORDING**: Actively recording
- **PAUSED**: Recording paused, can resume or stop
- **FLUSHING**: Flushing remaining data to file (internal state)
- **STOPPED**: Recording stopped, can start a new recording session
- **ERROR**: Runtime error occurred, can be exited via stop()/quit()

**Note:** From the `STOPPED` state, `tinyrec_record()` can be called directly to start a new recording session without reconfiguring the device.

## 5. Usage Examples

See `apps/tinyrecorder/test/tinyrec_test.c`

## 6. Build Configuration

This appp is enabled by `APP_TINYRECORDER`

### Compile-Time Configuration Macros

These can be overridden via Makefile variables:

| Variable | Default | Description |
|----------|---------|-------------|
| `TINYREC_HEAP_SIZE` | `40960` (40KiB) | Dedicated heap memory size |
| `TINYREC_THREAD_STACK_SIZE` | `6144` (6KiB) | Worker thread stack size (Opus encoding needs a large stack) |
| `TINYREC_OUT_BUF_SIZE` | `4096` (4KiB) | File write buffer size (aligned to NVM page size) |
| `TINYREC_RINGBUF_FRAMES` | `2` | Number of frames the ring buffer can hold |
| `TINYREC_LOG_LEVEL` | `LOG_LEVEL_INFO` (1) | Log verbosity level |
| `TINYREC_TEST` | `0` | Set to 1 to compile test code |

Example:

```makefile
TINYREC_HEAP_SIZE := 81920
TINYREC_LOG_LEVEL := 0x00
TINYREC_TEST := 1
```

### Log Levels

| Level | Value | Description |
|-------|-------|-------------|
| `LOG_LEVEL_DBG` | 0x00 | All messages |
| `LOG_LEVEL_INFO` | 0x01 | INFO and above (default) |
| `LOG_LEVEL_WARN` | 0x02 | WARN and ERROR only |
| `LOG_LEVEL_ERROR` | 0x03 | ERROR only |
| `LOG_LEVEL_MUTE` | 0x04 | Silent |

## 7. Important Notes

1. **Calling Order**: Must follow `tinyrec_create()` → `tinyrec_device()` → `tinyrec_record()`. Device configuration cannot be skipped.
2. **Memory Planning**: The default heap is 40KiB. Plan total memory based on `frame_size` and output buffer sizes. Opus encoding requires additional memory for the internal encoder.
3. **Multiple Recordings**: After `tinyrec_stop()`, the recorder enters the `STOPPED` state. `tinyrec_record()` can be called again directly to start a new session without reconfiguring the device.