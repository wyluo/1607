## earphone power on
- earphone without any mobile/pc paried list or mobile/pc record, power on enter pairing, time is 5min, if timeout poweroff.
- earphone with any mobile/pc paired record, power on enter reconnect(page mobile) `page time 15 seconds`, page timeout enter pairing `pairing time 5min`, pairing timeout shutdown.

## Disconnect mobile enter pairing
- if connected one mobile, the phone actively disconnects, earbuds enter pairing `pairing time 5min`, timeout shutdown.
- connected tws mobile, only one phone actively disconnects, earbuds do not change, two phones all actively disconnects, earbuds enter pairing `pairing time 5min`, timeout shutdown.

## Power on without a record (line 2)

### Trigger (all must be true)
- Power on with no mobile/PC pairing record. TWS pairing info between left and right does not count as a record.
- Not charging. In the case with the lid open, the case does not charge the earphone, so this requirement applies there too.

### Behavior
1. Enter pairing mode automatically and start a 5 min timer.
2. First mobile/PC connected within 5 min: stop the timer and exit pairing mode.
3. No mobile/PC connected within 5 min: power off.
4. Lid closed or charging starts during the 5 min: stop the timer and exit pairing mode. This requirement no longer powers off the earphone.

### TWS state
| State | Handling |
|---|---|
| TWS connected | Judged by the master's record. On timeout, both earphones power off together. |
| Single earphone (no TWS, so no master/slave role) | Judged by its own record. On timeout, it powers off alone. |
| TWS connects during the 5 min | The master's remaining time counts. The slave stops its own timer. |
| TWS disconnects during the 5 min | Each earphone continues with the remaining time and powers off alone on timeout. |

## Power on with a record (line 3)
Confirmed on 2026-12-30. Implemented in `user_code/power_on_pairing/`, built and host tested, not tested on the board yet.

### Trigger (all must be true)
- Power on, lid open, with at least one mobile/PC pairing record. TWS pairing info does not count as a record.
- Not charging.

### Behavior
1. Reconnect: page the recorded mobiles/PCs for 15 s in total, not per device. The 15 s start at the first mobile page, not at power on.
2. Any one mobile/PC connected within the 15 s: success. Do not enter pairing, do not power off. Whether the second one is still paged stays as in BES.
3. None connected after 15 s: stop paging mobiles/PCs, enter pairing mode and start a new 5 min timer.
4. During pairing the earphone no longer pages mobiles/PCs. A new one that pairs or a recorded one that connects by itself is a success: stop the timer and exit pairing mode.
5. None connected within the 5 min: power off. At most about 5 min 15 s from the start of the reconnect.
6. Lid closed or charging starts: stop the reconnect, the pairing and the timer. This requirement no longer powers off the earphone.

### TWS state
| State | Handling |
|---|---|
| TWS connected | The master's record, phase and remaining time count. On timeout, both earphones power off together. |
| Single earphone | Uses its own record and powers off alone. |
| TWS connects during the flow | The slave takes over the master's phase and remaining time. |
| TWS disconnects during the flow | Each earphone continues alone and powers off alone on timeout. |

### Edge cases
- A mobile is just connecting when the 15 s end: wait for the result. Connected is a success, failed enters pairing.
- A recorded mobile connects by itself during the 15 s: success.
- TWS disconnects during the reconnect and this earphone has no record: enter pairing directly, 5 min.
- Lid closed and opened again without a new power on: the flow starts again, same as line 2.
- Having a record must not cancel the pairing of line 3. That check is only for the pairing of line 2.
- Low priority, confirmed on 2026-12-30: the master is in the pairing of line 2 (no record) and gets a record when TWS connects. Stop the line 2 timer and go on with line 3 (reconnect 15 s, then pairing 5 min, then power off).
  - Rare for users, whose earphones are already paired with each other. It needs a mobile that was paired with only one earphone in use, and the other one, without the record, as master.
  - Without this the earphones would neither enter pairing again nor power off while the mobile is away.

### BES paging (prebuilt lib `1607_16` disassembled, not tested on the board)
- One earphone pages one device at a time, in the order TWS, mobile 1, mobile 2, about 5.1 s each. TWS and mobile are not paged at the same time.
- With TWS connected only the master pages the mobiles.
- Single earphone: about 5 s of the 15 s go to paging the peer, so with 2 records each mobile is paged only once. Accepted, the BES order is kept.
- BES stops after 3 pages per mobile and has no 15 s limit, so the 15 s need an own timer.

## Mobile actively disconnects (line 5-7)
Confirmed on 2026-12-30. Implemented in `user_code/power_on_pairing/`, built and host tested, not tested on the board yet. "tws mobile" in line 7 means two mobiles.

### Trigger (all must be true)
- A mobile/PC actively disconnects: disconnect on the mobile, Bluetooth switched off or pairing deleted on the mobile.
- No mobile/PC is connected afterwards. With two connected, only the last one that disconnects counts.
- Lid open and not charging.
- It does not matter when it happens: during use, or after a mobile connected in the flow of line 2 or line 3.

### Behavior
1. Enter pairing mode and start a new 5 min timer.
2. Do not page any mobile/PC during pairing, including the one that just disconnected. A running reconnect is stopped.
3. Any mobile/PC connected within the 5 min, a new one or a recorded one that connects by itself: stop the timer and exit pairing mode.
4. None connected within the 5 min: power off.
5. Lid closed or charging starts: stop the timer and exit pairing mode. This requirement does not power off the earphone.

### Cases
| Case | Handling |
|---|---|
| One connected, it actively disconnects | Enter pairing. |
| Two connected, one actively disconnects | No change, the other one stays in use. |
| Two connected, both actively disconnect one after the other | Enter pairing when the last one disconnects. |
| Mobile 1 is out of range and being reconnected, mobile 2 actively disconnects | Stop the reconnect, enter pairing. |
| Mobile 1 actively disconnects, mobile 2 (the last one) is lost out of range | Not this requirement. |
| Pairing deleted on the mobile, no record left | Enter pairing, same as above. |
| A mobile connects in the flow of line 2 or line 3, then actively disconnects | Enter pairing with a new 5 min timer. |

### TWS state
Same as line 2 and line 3: the master's state and remaining time count, both earphones enter pairing and power off together. A single earphone acts alone. TWS disconnects during the 5 min: each continues with the remaining time. TWS connects: the slave takes over the master's remaining time.

### How it is judged
- By the HCI reason of the last mobile that was really connected (encrypted). 0x08 (link timeout) is not an active disconnect, every other reason is. BES pages a mobile again only after 0x08.
- Device log of 2026-12-30 (single earphone, Android and iPhone: disconnect, Bluetooth off, pairing deleted): all 8 disconnects have reason 0x13, no page afterwards. PC not tested.
- Judged about 1 s after the disconnect, when the lid, the charger and the link of the slave are up to date.
- A power off that is already running does not start pairing.
- Master lid closed or charging: the slave enters pairing alone.
- Lid closed and opened again before the mobile is gone: the disconnect belongs to the lid close, not to the mobile. It is handled as a lid open (line 3): reconnect 15 s, pairing 5 min, power off. Condition: the mobile was connected when the lid closed, reason 0x16 at most 10 s after the lid opened again, not charging. Confirmed on 2026-12-30.

### Not this requirement
- The earphone disconnects the mobile itself, e.g. the case sends lid closed. Details belong to the charging case communication.

## Common

### Connection number
- By default, up to 2 mobiles/PCs can be connected at the same time.

### TODO
- [ ] Synchronized power off when TWS is connected: implemented in `user_code/power_on_pairing/` (the master sends the remaining time and the power off to the slave). Built, not tested on the board yet, see `docs/power_on_pairing_test.md`.
- [x] Check in the BES code whether the mobile/PC info is passed to the new master after a master/slave switch. Result (code and prebuilt lib `1607_16` read, not tested on the board):
  - The record is copied before the switch, not by it: when a phone connects while TWS is connected, the master sends the record and the slave saves it. The slave therefore normally has the record too.
  - When TWS connects, both earphones also merge records, but this build uses `BTA_TWS_NV_MERGE_SCOPE_MINIMAL`: only the phones loaded by the UI are merged. Opening the box loads the 2 latest phones, so in the normal flow at least one record should reach the other earphone. Older phones are not merged.
- [ ] Test on the board whether the record can be missing on the new master with the current merge scope. Decide after that whether to change it to `BTA_TWS_NV_MERGE_SCOPE_FULL`; keep it unchanged for now.
- [ ] Test line 3 on the board: R1-R14 and record merge scenario 5 in `docs/power_on_pairing_test.md`.
- [ ] Known issues, reviewed on 2026-12-30 and reproduced in the host test only. Decision: not fixed now, look at them again when the charging case communication is integrated. In all of them the earphone neither enters pairing nor powers off.
  - Lid open is handled before the charging state is updated (BES debounces the unplug, about 150-200 ms): judged as charging, never checked again. Also affects line 2. Most likely with the real case. Proposal: check again when charging ends while the lid is open.
  - Lid closed and opened again quickly while the mobile link is still going down: judged as "mobile connected", the flow does not start. Proposal: only an encrypted link counts as connected. Fixed on 2026-12-30 for a mobile that was really connected (encrypted) when the lid closed, see "How it is judged". Still open: the mobile is just connecting (not encrypted yet) when the lid closes, and the lid opens again before that link is gone. The earphone then neither reconnects, enters pairing nor powers off. Decision on 2026-12-30: handle it together with the charging case communication.
  - The slave is just connecting a mobile when TWS connects, and that connection fails: both earphones have already cancelled. Same proposal.
  - To be decided: charging starts and ends during the flow with the lid open. Now the flow does not start again. Proposal: start it again.
- [ ] Test line 5-7 on the board: D1-D16 in `docs/power_on_pairing_test.md`.
- [ ] Review findings for line 5-7 with TWS connected, found on 2026-12-30 and reproduced in the host test only. Decision: code not changed, first measure on the board how often they happen (P1-P3 in `docs/power_on_pairing_test.md`), then decide what to change.
  - P1: both lids are closed, master first, the roles switch, and both lids are opened again at once. Now: pairing directly, the mobile is not reconnected. Expected: reconnect 15 s first. Reason: at the lid close only the mobiles of the master are remembered. Proposal: also count the mobiles the slave follows.
  - P2: the master's lid is closed within 1 s after the mobile disconnected, the slave stays open. Now: the slave neither enters pairing nor powers off. Reason: the lid close drops the disconnect that is not judged yet. Proposal: tell the slave at the lid close.
  - P3: the roles switch within 1 s after the mobile disconnected. Now: neither earphone enters pairing or powers off. Reason: the old master leaves it to the new one, which did not note the disconnect. Proposal: the slave notes it too and judges it if it is the master 1 s later and TWS is still connected. Not when TWS is disconnected (D12).

### Out of scope
- Mobile/PC lost by link timeout, e.g. out of range, battery empty or crashed: defined in a later requirement.
