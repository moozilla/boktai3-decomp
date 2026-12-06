# Frontier lane: functions near a save (2026-12-06)

Tags: #port #coverage #play

Lane: the 727 `near a save` functions of `coverage/FRONTIER.md` (frontier of `main` at
a16d6016bd). Each recipe below is ordinary play: a bank battery as pinned in
`tools/portcov/bank.json`, controller input only, no `solarBaseline`, no staging. Every
one was measured with the partial path

```sh
nice -n 15 build/venv/bin/python tools/portcov/rebuild.py -j2 --entry-only --only '^auto/NAME$'
```

and passed (`pass, ROM match`) with the strict `portcov-v3` comparison through its final poll
and credited through an `expectedOutcome` whose ticks and values were read from the ROM
projection of a first measurement and then confirmed on both engines by the second.

"Frontier entered" counts functions that had no port entry on `main`; "credited" counts
functions whose ROM agreement column was empty on `main` and is now set by the recipe.

## Method

Recipes were found with the ROM harness (`build/emu/harness`, `shot` screenshots) and
converted from the harness `wait`/`hold` script into `keyRuns`. The title boot prefix is the
bank smoke movie's (`wait 949`, A, `wait 144`, START, `wait 144`, A, `wait 144`, A). GCL
callers were found by rendering every procedure with `tools/assets/gclview.py` and searching
for `proc_N`.

## Recipes

| Recipe | Battery | Polls | Play | Frontier entered | Credited (new vs main) |
|---|---|---:|---|---:|---:|
| `password-rejected-new-game` | 0086 | 3,409 | Title, New game, "Enter password?" Yes, one kana, Up, Left, submit (rejected), erase, cancel, No, name entry Left + Select page, Start, confirm; new game intro | 11 | 23 |
| `bike-shop-solar-city-loop` | 0000 | 10,291 | Bike shop coach, Circuit, Solar City Loop, ride to the finish (rank C, 76.4 s), result, course list, B, decline save, back in 2201 | 4 | 60 |
| `bike-shop-custom-rename-race` | 0000 | 5,317 | Coach, Custom: equip Blaster I, L/R part pages, Option and Color tabs; Rename: name entry Left, Select, confirm; Circuit, race start with A+B/R/L | 7 | see below |

Closing outcomes:

* `password-rejected-new-game`: poll 1400 scene 6595 story 192 life 460 (the loaded save at
  Game Start); poll 3408 scene 6551 story 1 life 990 (the new game intro).
* `bike-shop-solar-city-loop`: poll 1400 in 2201 at (1280, 256, 1024); poll 5000 in the race
  scene 6269; poll 7000 in the result scene 6353; poll 10290 back in 2201 with the player present.
* `bike-shop-custom-rename-race`: poll 1400 in 2201; poll 5316 in race scene 6269.

## Near-save groups closed or advanced

| Group | Functions | Entered and credited | Recipe |
|---|---:|---:|---|
| Password menu / 648F | 5 | 5 | `password-rejected-new-game` |
| Name entry / 2687 | 2 | 2 | `password-rejected-new-game` |
| Selection panel / 3C9F | 5 | 2 (`RunSelectionScript`, `UpdateConfirmTransition`) | `bike-shop-solar-city-loop` |

Selection panel: `Close`, `CommitSelection` and `OnCloseRequested` run only when
`SelectionPanel_GetLinkModeFlag()` is set (the link Bike Battle course pick); they need a peer.

## Groups examined and not reachable by ordinary play from a bank save

* Message panel / 287D (6): proc 1451 is the title Link "data distribution" panel. The
  outcome callback `MessagePanel_RunOutcomeScript` and the notice/follow-up chain run only when
  the link layer delivers a transfer result; cancelling with B takes `ShowOutcome` directly.
  Needs a peer.
