## MFB FUNC
- only connected mobile, key func vaild .
- music seen:
    double click L/R earphone play/pause music[single earphone same]
    four click L/R earphone start voice assistant, double click cancel[single earphone same]
    triple click R earphone forward[single earphone same]
    triple click L earphone backward[single earphone same]
    long press R earphone vol+, continue long press R earphone vol up to max with every 600ms[single earphone same][HFP seen same]
    long press L earphone vol-, continue long press L earphone vol down to min with every 600ms[single earphone same][HFP seen same]

- HFP seen:
    incoming call, single click L/R, answer call,
                    double click L/R, reject call .[single earphone same]
 
    calling, single click L/R, hangup call,
                if incoming call when calling, double click L/R, reject incoming, hold calling,
                if incoming call when calling, single click L/R, answer incoming, hangup calling .[single earphone same]

## Details (confirmed on 2026-12-30)
Implemented in `user_code/mfb_key/`, built and host tested, not tested on the board yet. Board test: `docs/key_func_test.md`.

### When keys work
- At least one mobile/PC connected. No mobile, or OTA in progress: no key works, also not power off or pairing.
- With TWS connected either earphone works. The slave sends its key to the master, only the master decides.
- L/R is the physical side (GPIO34, low = left), not the TWS role.
- Wearing is not checked. Capsensor cases are discussed later.
- Anything not listed here does nothing, e.g. a single click with music.

### Music / idle / voice assistant
| Key | L | R |
|---|---|---|
| Double click | play/pause | play/pause |
| Triple click | backward | forward |
| Four clicks | start voice assistant | start voice assistant |
| Double click in the voice assistant | only stop it | only stop it |

### Call (L = R)
| State | Single click | Double click |
|---|---|---|
| Incoming | answer | reject |
| Outgoing / calling | hang up | - |
| Incoming while calling, same or other mobile | hang up the current call, answer | reject the incoming call, keep the current one |
| Outgoing, other mobile rings | hang up the outgoing call, answer | reject the incoming call |
| Same mobile: one call active, one on hold | hang up the active call, resume the held one | - |
| Only a call on hold | end it | - |
| Both mobiles in a call | hang up the current call, change to the other one, resume it if it is on hold | - |
| Both mobiles ring | answer the one that is ringing now | reject the one that is ringing now |
| Call audio, but no call or assistant state from the mobile | - | send "stop voice assistant" |

- Two mobiles, which one a key controls: call or incoming call > playing music > last used. Last used = the last one that played music, by key or on the mobile. A short notification sound does not count.
- Some app calls do not report a call state. They cannot be ended with the key.

### Volume (long press)
- L down, R up. First step after 1.5 s, then one step every 600 ms until release, min or max.
- With call audio the call volume changes, while music is played the music volume.
- No audio is played: a long press does nothing, as in BES. Also while a mobile rings without sending ring tone audio.
- Steps as in BES, 0 to 16 for music and calls. Level 0 is mute (-99 dB). The mobile itself can only set calls down to level 1 (-45 dB).
- Separate volume tables in `config/best1607_ibrt/tgt_hardware.c`: `codec_dac_a2dp_vol` and `codec_dac_hfp_vol`, both start with the BES values. `codec_dac_vol` is used for everything else.

### Removed BES keys
- 5 s press (power off), freeman mode, pairing, change of the audio between two mobiles.
- Factory mode by a 10 s press at power on. The other ways into the factory mode stay.
- USB download and OTA keys while charging.
- FN1 to FN3 test keys. Use the log UART commands to open / close the box.

### TODO
- [ ] Prompt tone at min / max volume: it repeats every 600 ms while the key is held. Separate change.
- [ ] Capsensor cases, e.g. keys only while worn.
- [ ] Board test, see `docs/key_func_test.md`.
