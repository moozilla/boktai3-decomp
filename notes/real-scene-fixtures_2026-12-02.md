# Real-scene port coverage fixtures

Tags: #port #coverage #scripts #actors #menu

## Solar Bank deposit

[Recipe](../tools/portcov/recipes/solar-bank-deposit.json) starts from the
ordinary translation checkpoint `0066`, generated with the bank tooling and
verified by SHA-256. The RTC is fixed at 2025-11-13 12:00 UTC and the raw sensor
stays at 232. Controller input selects Bank/Loan on the San Miguel town map,
walks to the right booth, opens Solar Bank, and deposits four units.

The map uses registry key `3F74` at GCL 2554. Map selection 6 calls GCL 2559,
which enters native counter scene 2146 through entrance 7. GCL 2133 loads
map `D20D`, tileset `C914`, HP geometry `94F9`, and terrain overlay
`proc_894(0x78E3, 4)`. GCL 2134 places the right booth at world (1024, 768).
Its interaction calls 2135, which selects entrance 47. GCL 2152 then opens
scene 2147. That scene runs its own startup procedures and creates Solar Bank
through key `7F5E` (081BC27C), instance `FFA9`, greeting 1325, and exit
procedure 2150. Return to the counter uses entrance 48, at world (1152, 896).

After the opening animation, A enters amount selection. A 25-poll Right hold
sets four increments from wallet to bank, followed by A to commit the change.
The reviewed input polls are zero-based.

| Poll | Scene | Wallet | Bank | Outcome |
| ---: | ---: | ---: | ---: | --- |
| 2239 | 2147 | 960 | 4137 | The edited amount is awaiting confirmation. |
| 2248 | 2147 | 956 | 4141 | The game state contains the committed amounts. |
| 2468 | 2146 | 956 | 4141 | The player is back at the counter and the deposit persists. |

The fixed `solar-bank-v1` observer samples `gGameState` presence, scene, and
the fields written by SolarBank_UpdateTransferInput (081BB904) at offsets
`0x77C` and `0x7B0`. The existing bank smoke checks a panel task and idle
survival. This recipe exercises amount entry, digit refresh, transfer,
confirmation and destruction through the native scene, along with the
counter's native TerrainOverlay (catalog E28B).

The ledger's `portcov-v3` comparator agreed from boot through poll 2468. The
scene observer separately checked all three rows in fresh port and ROM runs.
Run both checks when integrating the recipe. The additional observer uses the
same private battery and controller schedule.

```sh
build/venv/bin/python tools/portcov/rebuild.py -j2 --only '^auto/solar-bank-deposit$'
node tools/portcov/verify-scene-outcome.mjs tools/portcov/recipes/solar-bank-deposit.json build/port/game/game-blocks.wasm
```
