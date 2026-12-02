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
