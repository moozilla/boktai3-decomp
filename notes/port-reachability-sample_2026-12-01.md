# December 1 port reachability sample

Tags: #port #coverage #tooling #scripts

The frozen population is every row of the baseline coverage ledger with
`in_progress=yes` and an empty `port_recipes` column. It contains 4,963 C
inventory addresses. The exact input revision, ledger SHA-256, and draw seed
are pinned in [reachability_sample.py](../tools/portcov/reachability_sample.py).
The tool can regenerate either the draw or the full address list after the
ledger is refreshed. The baseline frontier at the same revision has SHA-256
`820b6ed57bf84849be5e17f501ff60c6228869c0f75ff912392400393fdcca87`.

```sh
build/venv/bin/python tools/portcov/reachability_sample.py
build/venv/bin/python tools/portcov/reachability_sample.py --frame
```

The ledger's subsystem categories are the strata. Draw one address in each
stratum by taking the minimum SHA-256 of the UTF-8 seed, category and
uppercase eight-digit address separated by NUL bytes. Search in ROM order.
The small draw gives every stratum representation within one shift. A single
observation per stratum gives a noisy discovery estimate.

Each address gets up to **five minutes of elapsed search time** from the
first targeted source or runtime probe, including targeted replay. Prepare
shared tools, generate the frozen draw and collect its existing frontier rows
before opening the searches. End a search on a reproducible witness, a
demonstrated missing prerequisite, or at the deadline. Record the concrete
trigger, first blocking prerequisite or last tested lead. An address with
only static leads stays unresolved. Keep replacements and unfinished searches
out of the numerator and keep the original draw in the denominator.

Count a witness when a committed recipe reproduces the target body entry and
a reviewed closing outcome on both engines. Record any port-only entry or
observed split as a diagnostic. The weighted discovery fraction is
`sum(stratum_size * witnessed / drawn) / 4963`. It describes discovery under
this search budget, and the coordinator's rerun determines agreement credit.

| Stratum | Uncovered | Address | Function |
|---|---:|---|---|
| Minigames | 89 | 0801D9F4 | `ResultTutorial_BlinkScore` |
| Link and wireless | 443 | 08036568 | `Wireless_UpdateParentUniSession` |
| Menus, HUD and dialogue | 602 | 08062190 | `Shop_TickMoveSelection` |
| Monsters | 520 | 0818AFEC | `Armor_UpdateContactBoost` |
| Bosses | 385 | 0819E078 | `Hresvelgr_UpdateActionTwentyEightRequest` |
| Effects and presentation | 708 | 081D427C | `PaletteTransition_BlendSelectedBanks` |
| Field objects and hazards | 331 | 081FE9B0 | `sub_081FE9B0` |
| Engine core | 249 | 0821AF04 | `Script_RestoreContext` |
| Hardware, time and save | 70 | 082281CC | `SaveData_IsHeaderValid` |
| Scene actors and NPCs | 961 | 08237BAC | `ActorGlyphTrail_HideParticles` |
| Player | 393 | 0823F56C | `Player_UpdateChargedDashAttack` |
| Libraries | 212 | 0824A5D0 | `__subsf3` |

## Accessory Shop move selection (08062190)

[Ordinary controller movie](../tools/portcov/recipes/reachability-accessory-shop-move.json).
Continue checkpoint 0017 on each engine. Its battery is reproduced by
`tools/assets/saves.py bank --make` from the translation bank's San Miguel
checkpoint. On the town map, select the Accessory Shop, follow the diagonal
path to the counter, and use A to open the shopping panel in scene 2053.
Press Down to select the second mode, then A twice to start repositioning.
Move Right, press A to begin the swap transition, and back out to the shop
floor.

The required closing observation at zero-based poll **2399** is scene **2052**,
story **64**, saved and player life **49**, player position **(896, 256,
1152)** and sampled controller mask **0**, with game state, variables and
player present. The port first entered move selection at poll **2124** and
the swap transition at poll **2160**. The independent ROM execution map
contains both original entries and the projections matched through the
closing poll. The closing outcome is the return to the shop floor. The movie
did not observe an equipment swap.

## Flame Armor contact (0818AFEC)

[Ordinary controller movie](../tools/portcov/recipes/reachability-flame-armor-contact.json).
Continue checkpoint 0039 reproduced from the translation bank's pre-fight
Pirate Island checkpoint. Walk through scene 4572's north door to scene
4579, advance the introduction with A, and approach the Flame Armor
using Up+Right. Attack twice with B.

Procedure 4575 calls 4576 while story is below 128. Procedure 4576
calls 1634, which in turn invokes 1635 to spawn Armor variant 7. If
the Armor survives contact without its guard breaking, the variant-7
case in `Armor_UpdateBehaviorAfterContact` calls the sampled function.
All three bodies, starting with `Armor_ReceiveColliderContact`,
entered in the port at zero-based poll **2683** and appear in the
independent ROM execution trace.

The required closing observation at poll **2700** is scene **4579**,
story **127**, position **(2495, 512, 2622)** and controller mask **0**.
Game state, variables and player are present, with saved and player
life **256**. Both life samples dropped from **268** to **256** at poll
**2695** after the sampled entry. The expanded `portcov-v2` projection
also matched at all 2,701 polls. The single Armor combat task (ID 94)
fell from **1,482 HP** at poll **2682** to **1,335 HP** at **2683** on
both engines, and retained **1,335 HP** at the closing poll.

## Monster Book palette transition (081D427C)

[Ordinary controller movie](../tools/portcov/recipes/reachability-monster-book-palette.json).
Continue checkpoint 0066 from the translation bank's San Miguel visit after
Dark Castle. It already has zero-based Monster Book entry 62 unlocked. On
the town map, enter the library and approach the Monster Book counter to
open scene 2294. In the book, tap L five times, then Up to wrap from the
first row to entry 62. Open details and let the display animate. Press B
twice to return to the library floor.

The display's config for entry 62 selects `PaletteTransition_UpdateFade`.
The port first entered the sampled blend body at zero-based poll **2307**
and then entered `SceneDisplay_SwitchToAlternateDescriptor` at **2370**.
The independent ROM execution map contains both original entries. The
required closing observation at poll **2687** is scene **2293**,
story **175**, player position **(640, 256, 2176)** and controller mask
**0**, with game state, variables and player present and both life
samples **440**. The projection matched through that return to the
library floor.
