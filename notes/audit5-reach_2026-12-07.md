# Audit 5, section 3: the reach.py link split and the EEPROM class (wk-fix5b, 2026-12-07)

Answers section 3 of the morning's audit (`notes/audit5_2026-12-07.md` in the main checkout,
not committed). The tool change is commit `9a3a857ebb` on `claude/wk-fix5b`. The counts below come
from one run of `build/venv/bin/python tools/portcov/reach.py --tsv OUT` at that commit. `gen/` was
current with main: the worktree's base `gen/` predated aac53c6865 (IntrSIO32 seeded) and failed the
closure recheck, so the main checkout's `gen/` from 05:58 was used. `coverage/ledger.tsv` is the
committed ledger. No ledger rebuild and no replays were run.

## Counts

2,848 functions in the C progress inventory have no ROM agreement.

| class | count |
|---|---:|
| unreachable: static | 957 |
| data-selected | 754 |
| code-reachable | 583 |
| link: needs link hardware or a partner | 371 |
| proven (dead_code groups) | 81 |
| unreachable: unused script command | 58 |
| link caller only: ordinary function whose only callers are link code (new) | 38 |
| replaced by the port hardware layer (new) | 6 |

Within the 371 link functions, the split gives these **estimates**: 54 adapter alone and 317
needs a partner. Before the change the link class had 409 functions (56 "hardware only" and 353
"needs a partner (upper bound)", as the audit counted). The 38 ordinary functions moved out to their
own class: 14 Player, 14 Menus/HUD/dialogue, 4 Engine core, 3 Effects, 2 Scene actors, 1 Hardware.

## What is proven and what is estimated

* **Proven** (static graph, the same rule as before): every one of the 371 is link code that a
  static path reaches. For each of the 38, every static path passes through link code.
* **Proven from the build**: the 6 "replaced" functions. The class comes from `port_replaced()`,
  which reads `PORT_UNITS` from `port/build_game.py` (with `ast`, so nothing is imported) and the
  non-static definitions in those files, and is not a hand list. `build_game.py` links port
  definitions in place of game ones. The 6 are the five `Eeprom_*` entry points that
  `port/hw/cartridge.c` defines, plus `Eeprom_TransferDma3`, which only `Eeprom_ReadBlock` calls
  (the "only through a port stand-in" rule, applied only to `port/hw/` units). The rule does not
  apply to dispatchers such as `port/core/callback.c`, whose stand-ins still call the game. No other
  PORT_UNITS definition is a no-agreement C-inventory function today.
* **Estimated**: the 54/317 split. It follows direct calls (and an RFU request's own `rfu_CB_`
  callback) from reviewed seeds, does not enter reviewed gates, and drops the reviewed guarded call
  sites. Every seed, gate and guarded call now carries a one-line reason in `reach.py`. Each reason
  says whether the matched C was read ("C read") or whether it rests on the SDK's documented flow
  ("flow"). The split does not evaluate conditions in general, so a call site nobody reviewed can
  still be wrong in either direction. Of the 317 partner functions, 303 are there only because no
  direct-call path from a seed reaches them. They are partner by default, not by proof.
* Known gap that is not encoded: `RfuManager_ApplyRequestResult` calls
  `RfuManager_DisconnectAndWait(15)` after a failed SP start with `pcswitch_flag == PCSWITCH_2ND_SP`.
  That may happen with no peer. The split does not follow that callback either way.

## The audit's names, as the tool now classes them

Every name has a unit test in `tools/portcov/test_reach.py` (`AuditFiveLinkTests`, `ClassTests`).
Every call edge the tests use was checked against the real `reach.Graph`, except one stand-in seed
hop (noted in the test).

| function | now | reason |
|---|---|---|
| rfu_changeSendTarget | partner (est.) | guarded call from RfuManager_DropFailingTargets: busy NI send slot over the fail limit |
| rfu_NI_stopReceivingData | partner (est.) | guarded call from RfuManager_DropFailingTargets: busy NI recv slot |
| RfuManager_DisconnectAndWait | partner (est.) | guarded calls from UpdateChildAdmissions (connSlotFlag), CheckChildNameSend (LMAN state after connecting), RfuManager_Stop (link recovery) |
| rfu_REQ_disconnect | partner (est.) | no direct-call path from a seed: RfuManager_DisconnectAndWait is now behind guarded calls, and the other callers (Wireless_DisconnectAllSlots, the session updates) are not reached from a seed |
| RfuManager_RequestMscCycleCompletion | partner (est.) | guarded call: LMAN_STATE_SEND_CHILD_NAME / WAIT_CHILD_DISCONNECT |
| rfu_STC_removeLinkData | partner (est.) | guarded call from rfu_CB_defaultCallback: loop over connSlotFlag / linkLossSlotFlag |
| rfu_setRecvBuffer | adapter (est.) | from seed Wireless_StartChildSearch |
| WirelessController_RebuildAvailablePeerList | adapter (est.) | from seed Wireless_SelectParentFromInput |
| WirelessController_StartConfiguredLink | adapter (est.) | seed: a controller operation, C read |
| RfuManager_StartConfiguration | adapter (est.) | seed: configures the adapter, C read |
| Wireless_RequestAdapterStop | adapter (est.) | seed: a controller operation, C read |
| Wireless_ResetAfterError | adapter (est.) | seed: a controller operation, C read |
| MessageWindow_IsCreated | link caller only | call from ScriptPanel_OpenTextWindow |
| TextWindowManager_DestroyAllWindows | link caller only | call from WirelessStatusMenu_InitDisplay |
| ClockPanel_CaptureTime | link caller only | call from SceneMenu_UpdateRecords |
| Count_TryQueueCommand | link caller only | call from WirelessGameItems_PublishPendingEffects |
| Eeprom_SetCapacity, _ReadBlock, _WriteBlock, _VerifyBlock, _WriteBlockWithFullDelay | replaced | port/hw/cartridge.c defines it |
| Eeprom_TransferDma3 | replaced | only through the port stand-in Eeprom_ReadBlock |

## Output

`--tsv` has two new columns, `link_estimate` and `link_reason`, filled for link functions.
`--list` appends the same information.

## Open

* A sound split needs condition-aware reachability: abstract values for `gRfuLinkManager.state`,
  `connSlotFlag`, `linkLossSlotFlag` and the slot states, plus following the controller's
  operation table from its data words. Until that exists, quote the split only as an estimate.
* Many "flow" reasons were not re-read against the matched C. Reading them is the next review
  step, starting with `rfu_REQ_sendData`/`recvData` and the recovery gates.
