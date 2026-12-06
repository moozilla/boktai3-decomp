# Reviewed outcomes for the `auto/` movies (2026-12-06)

Branch `claude/wk-outcomes-b`. This note covers the `auto/` recipes whose strict
portcov-v3 interval already agreed on both engines but which had no reviewed
outcome, so the ledger gave them no credit. The two groups are the ordinary-play
recipes and the staged-on-both recipes, worked in order of how many uncredited
functions each one restores.

## Result

- 131 recipes now carry a reviewed source. Every one was measured with the partial ledger
  (`tools/portcov/rebuild.py -j2 --entry-only --only '^auto/(...)$'`), and every
  one gave port `pass`, ROM `match`, and the reviewed source satisfied on both
  engines at the final poll (`yes: <source>` in the partial SUMMARY).
- **843 functions regain credit** against the committed `origin/main:coverage/ledger.tsv`.
  This counts each function once: an original-body trace entry in the strict ROM
  interval, first reached before the closing poll, that the committed ledger lists as
  `in_progress=yes` with `rom_agreement_kind=none`.
  - By category: Menus, HUD and dialogue 208; Link and wireless 150; Effects and
    presentation 129; Field objects and hazards 115; Scene actors and NPCs 113;
    Monsters 39; Player 25; Bosses 23; Engine core 20; Libraries 11; Hardware, time
    and save 8; Minigames 2.
  - The per-recipe column below is each recipe's own set, so recipes overlap.
    Rows with 0 still pass, but other credited recipes already cover their functions.
- `coverage/*` was not regenerated. The ledger owner's next full rebuild picks the
  credit up.

## Method

- No ledger or comparator code changed. The only edits are the recipe JSON files.
- **Outcome choice.** Each value was read from the engines' own projection streams in
  the existing runs. Where possible, the closing state is something the movie causes:
  a boss or room-actor HP change or absence, a story or scene change, a shop balance,
  a forge count, a menu page, or a storage slot. Polls that only restate the start
  state were not used as the outcome.
- **Staged recipes with one command** got a `stageWitness`, so the ledger runs the
  command-omitted control on both engines. Each witness compares the closing poll
  with the control:
  - Position, scene, story and playerLife witnesses differ from the control in the
    projection itself.
  - The fade-level and resultMenu witnesses were probed on the port first, to
    confirm the control shows a different value.
- **Staged recipes with several commands**, or whose control changes the poll count,
  got an `expectedOutcome`. For each, a port replay without the commands confirmed
  that the closing state differs:
  - `link-session-record-menu`: scene 1447, against 6595 in the control.
  - `lane9-solar-minimum-staged`: 3056 with life 40, against 3043 with life 108.
  - `wireless-startup-and-exit`: the control has 1767 polls against 1712 and stays
    at story 192.
  - The two `axe-room-*` recipes and `pirate-island-poison-hand-setup` also differ.
  - Not verified: `pirate-island-octopus-despawn` (0 gain).
- **Battery-header-only staged pilots** (solar baseline, no commands) got an
  `expectedOutcome` or a portcov-v3 boss outcome on the fight's result.

### Known weak spots (checked, but coarser than ideal)

- `reachability-pause-accessory-transactions`, `lane9-gun-equipment-sort`,
  `lane9-eeprom-save` and `lane9-stop-return` check the HUD page and route, not the
  exact item, sort result or save contents.
- The clock-doll recipes check the route and closing scene, not the message ID.
- `reachability-screamer-defeat` checks scene and story, not Screamer HP.
- The `lane9-link-unlock-*` recipes check the route, not whether the unlock was
  accepted.
- The coffin-bike recipes check the room actor or route, not the projectile itself.
- The shop recipes use `solar-bank-v1`, whose bank field at game+0x7b0 also holds
  the shop balance.

## Credited recipes

| Recipe | Mode | Reviewed source | Outcome | Functions regaining credit |
|---|---|---|---|---|
| `auto/axe-room-intro-transition` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t1647: scene 1479, story 64, life 153 | 3 |
| `auto/axe-room-white-forest` | staged-on-both | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t1836: scene 3865, story 95, life 220, playerLife 220, pos | 0 |
| `auto/b26` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t38406: scene 3452, story 85, life 163, playerLife 163, pos | 15 |
| `auto/b29` | play | expectedOutcome | 8 polls; t1: scene 1430, story 1, life 990 -> t95704: scene 1928, story 97, life 220, playerLife 220, pos | 4 |
| `auto/b29s` | staged-on-both | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t132486: scene 2127, story 97, life 220 | 4 |
| `auto/b35` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t136673: scene 2569, story 97, life 220 | 7 |
| `auto/b36` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t136673: scene 2569, story 97, life 220 | shared with b35 |
| `auto/b37` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t135899: scene 2569, story 97, life 220 | 6 |
| `auto/b38` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t138932: scene 2569, story 97, life 220 | 6 |
| `auto/cannon-battery-configuration` | staged-on-both | stageWitness | close t1731; scene 1447 (control 6595) | 15 |
| `auto/catalog-collection-menu` | staged-on-both | stageWitness | close t1729; scene 2293 (control 6595) | 18 |
| `auto/collection-book-navigation` | staged-on-both | stageWitness | close t1458; scene 2537 (control 6595) | 20 |
| `auto/course-selection-panel` | staged-on-both | stageWitness | close t1746; scene 2209 (control 6595) | 32 |
| `auto/dark-castle-armor-combat-palette` | staged-on-both | stageWitness | close t1676; position [2048, 512, 4096] (control [2048, 512, 2816]) | 8 |
| `auto/dark-generator-control-panel` | staged-on-both | stageWitness | close t1838; position [2176, 0, 1152] (control [1168, 256, 2166]) | 0 |
| `auto/encoded-record-message-menu` | staged-on-both | stageWitness | close t1739; scene 6551 (control 6595); story 1 (control 192) | 0 |
| `auto/lane9-bike-local` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t1735: scene 6339, story 192, life 460 | 38 |
| `auto/lane9-clock-doll-full-moon` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2780: scene 2537, story 149, life 340, playerLife 340, pos | 22 |
| `auto/lane9-clock-doll-monday` | play | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t2214: scene 2537, story 64, life 49, playerLife 49, pos | 1 |
| `auto/lane9-clock-doll-other-moon` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2780: scene 2537, story 149, life 340, playerLife 340, pos | 21 |
| `auto/lane9-clock-doll-sunday` | play | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t2214: scene 2537, story 64, life 49, playerLife 49, pos | 1 |
| `auto/lane9-data-cancel` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2088: scene 6595, story 192, life 460 | 37 |
| `auto/lane9-eeprom-game-clear` | play | expectedOutcome | 8 polls; t1: scene 1430, story 1, life 990 -> t8768: scene 6551, story 1, life 990 | 1 |
| `auto/lane9-eeprom-reload` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t3672: scene 4025, story 114, life 280, playerLife 280, pos | 5 |
| `auto/lane9-eeprom-save` | play | outcome:Open the pause menu Save page and confirm the save | named checks: Open the pause menu Save page and confirm the save | 5 |
| `auto/lane9-first-boot-empty-slots` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t3066: scene 1470, story -1, life 990 | 0 |
| `auto/lane9-first-boot-settings` | play | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t1540: scene 1470, story 1, life 990 | 0 |
| `auto/lane9-flame-shutter` | play | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t13301: scene 3011, story 38, life 111, playerLife 111, pos | 0 |
| `auto/lane9-gun-equipment-sort` | play | outcome:Open the Solar Gun equipment page, move a frame and confirm Sort | named checks: Open the Solar Gun equipment page, move a frame and confirm Sort | 13 |
| `auto/lane9-link-local` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t2028: scene 1486, story 192, life 460 | 11 |
| `auto/lane9-link-no-save` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t3142: scene 1447, story -1, life 990 | 5 |
| `auto/lane9-link-unlock-fresh-save` | play | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t35690: scene 2724, story 9, life 40 | 13 |
| `auto/lane9-link-unlock-input` | play | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t1871: scene 6595, story 192, life 460 | 5 |
| `auto/lane9-record-book-sealed` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t3391: scene 2293, story 64, life 49, playerLife 49, pos | 0 |
| `auto/lane9-rfu-cancel` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2569: scene 1486, story 194, life 460 | 102 |
| `auto/lane9-rfu-no-adapter` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2540: scene 1652, story 194, life 460 | 83 |
| `auto/lane9-solar-minimum-staged` | staged-on-both | expectedOutcome | 12 polls; t1: scene 1430, story 1, life 990 -> t32905: scene 3056, story 42, life 40, playerLife 40, pos | 8 |
| `auto/lane9-stop-return` | play | outcome:Open the pause menu Sleep page, accept Sleep and resume | named checks: Open the pause menu Sleep page, accept Sleep and resume | 3 |
| `auto/link-connection-panel-disconnected` | staged-on-both | stageWitness | close t1404; fadeLevels [4, 4] (control [3, 64]) | 12 |
| `auto/link-score-panel` | staged-on-both | stageWitness | close t1404; fadeLevels [4, 4] (control [3, 64]) | 15 |
| `auto/link-session-record-menu` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t1799: scene 6595, story 192, life 460 | 70 |
| `auto/lost-paradise-move-sequence` | staged-on-both | stageWitness | close t1806; scene 6079 (control 6165); life 362 (control 460) | 37 |
| `auto/monster-book-bestiary` | staged-on-both | stageWitness | close t1713; scene 2293 (control 6595) | 0 |
| `auto/nidhoggr-form-two-movement-effects` | staged-on-both | stageWitness | close t1902; playerLife 228 (control 274) | 0 |
| `auto/pilot-ancient-tree-coffin` | staged-on-both | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t4855: scene 3641, story 84, life 204, playerLife 204, pos | 6 |
| `auto/pilot-hresvelgr-central-root` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 3588, boss 135932988 hp absent -> t3717: scene 3588, playerLife 145, boss 135932988 hp 1016 | 1 |
| `auto/pilot-hresvelgr-skylight` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 3588, boss 135932988 hp absent -> t3656: scene 3588, playerLife 145, boss 135932988 hp 819 | 6 |
| `auto/pilot-nidhoggr-deck-cannons` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1722: scene 4906, playerLife 320, boss 135885900 hp absent -> t2468: scene 4906, playerLife 320, boss 135885900 hp 5154 | 0 |
| `auto/pilot-nidhoggr-deck-defeat` | staged-on-both | outcome:portcov-v3 | portcov-v3, 5 samples; t1722: scene 4906, playerLife 320, boss 135885900 hp absent -> t5878: scene 4915, playerLife 320, boss 135885900 hp absent | 42 |
| `auto/pilot-nidhoggr-deck-second-phase` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1722: scene 4906, playerLife 320, boss 135885900 hp absent -> t4220: scene 4906, playerLife 320, boss 135885900 hp 2535 | 2 |
| `auto/pilot-nidhoggr-duel` | staged-on-both | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t2174: scene 4859, story 145, life 320, playerLife 320, pos | 13 |
| `auto/pilot-nidhoggr-full-battle` | staged-on-both | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t8896: scene 4859, story 145, life 320, playerLife 320, pos | 55 |
| `auto/pilot-ratatosk-clone-counter` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 5965, boss 136293748 hp absent -> t3192: scene 5965, playerLife 372, boss 136293748 hp 1937 | 0 |
| `auto/pilot-ratatosk-first-volley` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 5965, boss 136293748 hp absent -> t2287: scene 5965, playerLife 372, boss 136293748 hp 3296 | 0 |
| `auto/pilot-ratatosk-full-battle` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t6093: scene 6195, story 172, life 372, playerLife 372, pos | 0 |
| `auto/pilot-ratatosk-orbit-counter` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 5965, boss 136293748 hp absent -> t2729: scene 5965, playerLife 372, boss 136293748 hp 2681 | 0 |
| `auto/pilot-ratatosk-sun-orb` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 5965, boss 136293748 hp absent -> t3633: scene 5965, playerLife 372, boss 136293748 hp 1208 | 0 |
| `auto/pilot-sabata-defeat` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 4233, boss 135789984 hp absent -> t7311: scene 4227, playerLife 280, boss 135789984 hp absent | 106 |
| `auto/pilot-sabata-ice-lanes` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 4233, boss 135789984 hp absent -> t5951: scene 4233, playerLife 280, boss 135789984 hp 402 | 56 |
| `auto/pilot-sabata-orb-volleys` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 4233, boss 135789984 hp absent -> t7183: scene 4233, playerLife 260, boss 135789984 hp 148 | 101 |
| `auto/pilot-sabata-return-to-sun` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 4233, boss 135789984 hp absent -> t4362: scene 4233, playerLife 280, boss 135789984 hp 1312 | 34 |
| `auto/pilot-sabata-solar-flare` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 4233, boss 135789984 hp absent -> t4775: scene 4233, playerLife 280, boss 135789984 hp 805 | 42 |
| `auto/pilot-sabata-sunlit-lunge` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 4233, boss 135789984 hp absent -> t2338: scene 4233, playerLife 280, boss 135789984 hp 1562 | 29 |
| `auto/pilot-vanargand-first-break` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 6165, boss 135978396 hp absent -> t1995: scene 6165, playerLife 460, boss 135978396 hp 7316 | 0 |
| `auto/pilot-vanargand-left-claw` | staged-on-both | outcome:portcov-v3 | portcov-v3, 4 samples; t1680: scene 6165, boss 135978396 hp absent -> t2308: scene 6165, playerLife 460, boss 135978396 hp 7316 | 2 |
| `auto/pilot-white-forest-bomber` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t8043: scene 3917, story 96, life 200, playerLife 200, pos | 0 |
| `auto/pilot-white-forest-fireball` | staged-on-both | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t20741: scene 3960, story 99, life 133, playerLife 133, pos | 1 |
| `auto/pilot-white-forest-frost-lens` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t16289: scene 3984, story 99, life 144, playerLife 144, pos | 1 |
| `auto/pilot-white-forest-ghoul` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t6315: scene 3917, story 96, life 220, playerLife 220, pos | 0 |
| `auto/pilot-white-forest-ice-plate` | staged-on-both | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t14654: scene 3955, story 98, life 184, playerLife 184, pos | 0 |
| `auto/pilot-white-forest-side-door` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2017: scene 4205, story 110, life 231, playerLife 231, pos | 0 |
| `auto/pilot-white-forest-trinity-wall` | staged-on-both | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t12272: scene 3938, story 98, life 184, playerLife 184, pos | 0 |
| `auto/pirate-island-cannon-departure` | staged-on-both | stageWitness | close t1695; position [1920, 512, 420] (control [1936, 512, 618]) | 29 |
| `auto/pirate-island-octopus-despawn` | staged-on-both | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t1819: scene 4359, story 118, life 280 | 0 |
| `auto/pirate-island-poison-hand-setup` | staged-on-both | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t1403: scene 4579, story 128, life 280, playerLife 280, pos | 5 |
| `auto/pirate-island-scene-message` | staged-on-both | stageWitness | close t1403; position [3155, 512, 1419] (control [3140, 512, 1408]) | 6 |
| `auto/pirate-island-ship-wheel` | staged-on-both | stageWitness | close t1403; position [2944, 768, 3712] (control [2944, 256, 3712]) | 4 |
| `auto/reachability-accessory-shop-move` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t2399: scene 2052, story 64, life 49, playerLife 49, pos | 4 |
| `auto/reachability-accessory-shop-transactions` | play | outcome:solar-bank-v1 | solar-bank-v1 scene observer | 7 |
| `auto/reachability-bronze-armor-facing-action` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t1399: scene 2799, playerLife 98, boss 2147483648 hp absent -> t4608: scene 2803, playerLife 88, boss 2147483648 hp 224 | 2 |
| `auto/reachability-carmilla-paradise-scene` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t4804: scene 6138, story 185, life 460, playerLife 460, pos | 0 |
| `auto/reachability-coffin-bike-fairy-tail` | play | outcome:portcov-v3 | portcov-v3, 3 samples; t1309: scene 6322, boss 136256504 hp absent -> t7525: scene 6322, boss 136256504 hp 1000 | 27 |
| `auto/reachability-coffin-bike-mine` | play | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t5483: scene 6288, story 117, life 280 | 13 |
| `auto/reachability-coffin-bike-sidewinder` | play | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t4898: scene 6288, story 117, life 280 | 15 |
| `auto/reachability-coffin-bike-spread` | play | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t5483: scene 6288, story 117, life 280 | 12 |
| `auto/reachability-coffin-trap-bounce` | play | expectedOutcome | 10 polls; t1: scene 1430, story 1, life 990 -> t9595: scene 3154, story 58, life 85, playerLife 85, pos | 12 |
| `auto/reachability-count-threshold-transition` | play | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t9208: scene 6231, story 88, life 39, playerLife 39, pos | 11 |
| `auto/reachability-dark-castle-purification-orb` | play | expectedOutcome | 7 polls; t1: scene 1430, story 1, life 990 -> t12871: scene 6195, story 172, life 321, playerLife 321, pos | 4 |
| `auto/reachability-flame-armor-contact` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t1886: scene 4579, playerLife 280, boss 2147483654 hp absent -> t2700: scene 4579, playerLife 256, boss 2147483654 hp 1335 | 0 |
| `auto/reachability-hresvelgr-collider-contact` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t1399: scene 3569, playerLife 220, boss 135932988 hp absent -> t6313: scene 3588, playerLife 215, boss 135932988 hp 1011 | 2 |
| `auto/reachability-item-shop-transactions` | play | outcome:solar-bank-v1 | solar-bank-v1 scene observer | 7 |
| `auto/reachability-monster-book-chain-wobble-blink` | play | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t3122: scene 2293, story 175, life 440, playerLife 440, pos | 0 |
| `auto/reachability-monster-book-palette` | play | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t2687: scene 2293, story 175, life 440, playerLife 440, pos | 9 |
| `auto/reachability-nidhoggr-cannon-contact` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t1399: scene 4906, playerLife 320, boss 135885900 hp absent -> t1795: scene 4906, playerLife 320, boss 135885900 hp 6318 | 0 |
| `auto/reachability-nidhoggr-duel-contact` | play | outcome:portcov-v3 | portcov-v3, 6 samples; t1399: scene 4915, playerLife 320, boss 134397832 hp absent -> t4781: scene 4915, playerLife 146, boss 134397832 hp 817 | 15 |
| `auto/reachability-nidhoggr-phase-two` | play | outcome:portcov-v3 | portcov-v3, 6 samples; t1399: scene 4906, playerLife 320, boss 135885900 hp absent -> t3773: scene 4906, playerLife 274, boss 135885900 hp 5154 | 0 |
| `auto/reachability-octopus-capture` | play | outcome:portcov-v3 | portcov-v3, 3 samples; t1309: scene 4855, roomActor 14 hp absent -> t2717: scene 4855, playerLife 127, roomActor 14 hp 266 | 0 |
| `auto/reachability-otenko-epilogue` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t5292: scene 6616, story 193, life 460 | 0 |
| `auto/reachability-otenko-sensor-time` | play | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t3913: scene 1480, story 1, life 990 | 0 |
| `auto/reachability-pause-accessory-transactions` | play | outcome:Page the pause menu to Accessory, move, sort and discard, then close it and walk | named checks: Page the pause menu to Accessory, move, sort and discard, then close it and walk | 20 |
| `auto/reachability-player-resource-dash-bright` | play | expectedOutcome | 3 polls; t1: scene 1430, story 1, life 990 -> t2492: scene 6165, story 187, life 460, playerLife 460, pos | 1 |
| `auto/reachability-ratatosk-first-threshold` | play | outcome:portcov-v3 | portcov-v3, 5 samples; t2112: scene 5952, playerLife 410, boss 136293748 hp absent -> t8397: scene 5965, playerLife 61, boss 136293748 hp 2731 | 0 |
| `auto/reachability-ratatosk-sun-orb` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t2112: scene 5952, playerLife 410, boss 136293748 hp absent -> t10015: scene 5965, playerLife 2, boss 136293748 hp 177 | 3 |
| `auto/reachability-sabata-projectile-alternate` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t1399: scene 4233, playerLife 280, boss 135789984 hp 1612 -> t3648: scene 4233, playerLife 102, boss 135789984 hp 1612 | 28 |
| `auto/reachability-sabata-summon-sequence` | play | outcome:portcov-v3 | portcov-v3, 4 samples; t1399: scene 4233, playerLife 280, boss 135789984 hp 1612 -> t10478: scene 4233, playerLife 115, boss 135789984 hp 402 | 107 |
| `auto/reachability-screamer-defeat` | play | expectedOutcome | 8 polls; t1: scene 1430, story 1, life 990 -> t3574: scene 4767, story 131, life 280, playerLife 280, pos | 20 |
| `auto/reachability-solarsmith-earth-modifier` | play | outcome:san-miguel-forge-v1 | san-miguel-forge-v1 scene observer | 3 |
| `auto/reachability-solarsmith-first-status` | play | outcome:san-miguel-forge-v1 | san-miguel-forge-v1 scene observer | 2 |
| `auto/reachability-solarsmith-flame-modifier` | play | outcome:san-miguel-forge-v1 | san-miguel-forge-v1 scene observer | 3 |
| `auto/reachability-solarsmith-forge-result` | play | outcome:san-miguel-forge-v1 | san-miguel-forge-v1 scene observer | 0 |
| `auto/reachability-solarsmith-second-status` | play | outcome:san-miguel-forge-v1 | san-miguel-forge-v1 scene observer | 2 |
| `auto/reachability-solarsmith-sol-modifier` | play | outcome:san-miguel-forge-v1 | san-miguel-forge-v1 scene observer | 3 |
| `auto/reachability-solarsmith-tutorial` | play | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t5653: scene 2126, story 64, life 49, playerLife 49, pos | 0 |
| `auto/reachability-storage-sword-deposit` | play | outcome:san-miguel-storage-equipment-v1 | san-miguel-storage-equipment-v1 scene observer | 4 |
| `auto/reachability-trinity-piledriver` | play | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t7753: scene 6231, story 87, life 200, playerLife 200, pos | 0 |
| `auto/reachability-vanargand-dark-grab` | play | outcome:portcov-v3 | portcov-v3, 3 samples; t1399: scene 6165, playerLife 460, boss 135978396 hp 8004 -> t2048: scene 6165, playerLife 384, boss 135978396 hp 7832 | 1 |
| `auto/reachability-vanargand-head-departure` | play | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t7978: scene 6587, story 191, life 460, playerLife 460, pos | 9 |
| `auto/reachability-vanargand-head-sprite-trail` | play | outcome:portcov-v3 | portcov-v3, 3 samples; t1309: scene 6322, boss 136256504 hp absent -> t7403: scene 6322, boss 136256504 hp 1000 | 0 |
| `auto/reachability-vanargand-part-contact` | play | outcome:portcov-v3 | portcov-v3, 3 samples; t1399: scene 6165, playerLife 460, boss 135978396 hp 8004 -> t1790: scene 6165, playerLife 384, boss 135978396 hp 7832 | 0 |
| `auto/reachability-vorn-hidden-recovery` | play | outcome:portcov-v3 | portcov-v3, 5 samples; t2522: scene 4136, playerLife 231, pos, roomActor 25 hp absent -> t4287: scene 4095, playerLife 231, pos, roomActor 25 hp 248 | 6 |
| `auto/reachability-warp-circle-ancient-tree` | play | expectedOutcome | 4 polls; t1: scene 1430, story 1, life 990 -> t2524: scene 3363, story 84, life 220, playerLife 220, pos | 16 |
| `auto/reachability-weapon-shop-transactions` | play | outcome:solar-bank-v1 | solar-bank-v1 scene observer | 2 |
| `auto/result-minigame-opening` | staged-on-both | stageWitness | close t1717; resultMenu [1, 11, 42] (control null) | 0 |
| `auto/result-minigame-transformation` | staged-on-both | stageWitness | close t5417; resultMenu [1, 11, 2] (control null) | 1 |
| `auto/sound-test-menu` | staged-on-both | stageWitness | close t1722; fadeLevels [2, 2] (control [64, 64]) | 14 |
| `auto/stage-result-panel` | staged-on-both | stageWitness | close t1745; scene 6360 (control 6595) | 26 |
| `auto/t77-erased-opening` | play | expectedOutcome | 6 polls; t1: scene 1430, story 1, life 990 -> t17766: scene 2698, story 2, life 50, playerLife 50, pos | 0 |
| `auto/v26` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t38436: scene 3452, story 85, life 163, playerLife 163, pos | 15 |
| `auto/v29` | play | expectedOutcome | 8 polls; t1: scene 1430, story 1, life 990 -> t95734: scene 1928, story 97, life 220, playerLife 220, pos | 4 |
| `auto/wireless-result-panel` | staged-on-both | stageWitness | close t1403; story 194 (control 192) | 12 |
| `auto/wireless-startup-and-exit` | staged-on-both | expectedOutcome | 5 polls; t1: scene 1430, story 1, life 990 -> t1711: scene 1486, story 194, life 460 | 95 |

## Left uncredited

| Recipe | Uncredited functions (not covered elsewhere) | Reason |
|---|---|---|
| `auto/pirate-island-sword` | 32 (32) | Staged. Closing projection and fade levels are the same as the command-omitted control. |
| `auto/time-result-panel` | 20 (20) | Staged. Fade the same as the control; stageIcon is null on both. |
| `auto/pirate-island-scheduled-effect-teardown` | 17 (17) | Staged. Fade and projection the same as the control. |
| `auto/pirate-island-scheduled-effect-setup` | 15 (15) | Staged. No projection or fade difference from the control. |
| `auto/password-menu-navigation` | 13 (13) | Staged. Fade 64,64 in both; no other difference. |
| `auto/link-connection-record-panel` | 50 (13) | Several commands. The panel state is not in any projection field. |
| `auto/pirate-island-actor-sequence` | 27 (13) | Staged. Position and fade the same as the control. |
| `auto/link-text-sequence` | 4 (4) | Staged. Fade the same as the control. |
| `auto/link-record-panel-no-session` | 4 (4) | Staged. Fade the same as the control. |
| `auto/native-projectile-effect` | 14 (3) | Staged. Fade the same as the control. |
| `auto/lane9-solar-exposure-timestamp` | 2 (2) | Ordinary play. The outcome is a solar exposure timestamp that no observer reads. Not attempted. |
| `auto/five-slot-spark-burst` | 19 (1) | Staged. Fade the same as the control. |
| `auto/serial-link-handshake-panel` | 26 (0) | The control's poll count differs (1834 vs 1806), so a witness fails. Covered elsewhere. |
| `auto/link-lobby-screen` | 6 (0) | Covered by other credited recipes. |
| `auto/forging-book-navigation` | 27 (27) | Staged. The only difference found was fade 8,8 against 9,9 in the control, which is too weak to count as an outcome. |
| `auto/ratatosk-arena-movement` | 1 (0) | No difference from the control. |
| `auto/reachability-player-resource-dash-rejected` | 1 (0) | Nothing changes by design: the dash is rejected. |
| `auto/lane9-clock-february-common`, `-february-leap`, `-region-cancel`, `-region-confirm`, `-year-bounds`, `auto/lane9-rtc-fixed-date`, `auto/lane9-solar-calibration-timeout` | 0 | Scene 0 throughout. The result lives in RTC and EEPROM fields that only `lane9_observe.mjs` checks. |
| `auto/reachability-octopus-evade`, `auto/pilot-hresvelgr-first-gust` | 0 | No change in boss HP, life or scene. |
| `auto/dark-loan-confirmation`, `options-menu-navigation`, `play-statistics-results`, `sabata-rider-command`, `tutorial-otenko-controller`, `nidhoggr-form-two-effects`, `pirate-island-screamer-setup`, `pirate-island-octopus-encounter` | 0 | Staged. No projection or fade difference from the control. |

## Next steps

- The recipes above with nonzero counts (164 functions not covered elsewhere) need either
  a new observer field that shows their effect (pirate-island sword or effect state, the
  password menu cursor, time-result panel contents, forging book page) or extended input that leaves a
  checkable state that differs from the control.
- `lane9-solar-exposure-timestamp` could take a scene observer reading the stored
  exposure timestamp.
