# Bank fan-out

Tags: #port #coverage #tooling #scripts

The port coverage quick checkpoints come from the translation savestate bank.
Generate the 8 KB batteries with `tools/assets/saves.py bank --make`. That
derivation stamps the game-state header and sets the normal Continue flag.
The fan-out recipes use the resulting digest-pinned batteries and controller
input from power-on. The pinned manifest is
[bank.json](../tools/portcov/bank.json).

To inventory the runtime starts from the repository root, use the private game
and harness builds for this worktree:

```sh
build/venv/bin/python tools/assets/saves.py bank --make
node tools/portcov/bank-inventory.mjs > build/bank-inventory.jsonl
node tools/portcov/bank-inventory.mjs 0005 0022 0045
```

The inventory uses the first nine runs of the committed smoke movie, through
300 neutral frames after the last Continue press. It samples the zero-based
input poll 1688 with the fixed RTC and solar settings in the replay library.
The saved and booted scene, story and entrance appear separately. The boot
also reports whether player slot 0 exists, the selected inventory slot, the
sword ID or zero-based gun frame ID, and the selected lens ID, if present.
Use `--engine=port` or `--engine=rom` to run just one observer, for example
to inventory the ROM while the port builds. The inventory is a routing aid.
Coverage evidence comes from paired replay of the committed movies.

A save named “after” a boss can preserve a departure scene whose story flag
bypasses the combat. The paths to Hresvelgr and Ratatosk start from 0022 and
0064 respectively. For Armor, 0004 approaches room 2803 before the defeat
flag and 0005 starts there after it. The first priority is 0045, which starts
in Nidhoggr's form 2 scene 4906 at entrance 48 and story 143.

## First combat witnesses

| Recipe | Reviewed outcome |
| --- | --- |
| [Nidhoggr form 2](../tools/portcov/recipes/bank0045-nidhoggr-contact.json) | In scene 4906, story 143, take 46 damage at poll 1933. Saved and player life remain at 274 at poll 1994. The paired trace includes `Nidhoggr_UpdateDetachedAttackEffect` (0818FC00) and `Nidhoggr_ChangeCompletedPartState` (08190C98). |
| [Vanargand paired attack](../tools/portcov/recipes/bank0070-vanargand-contact.json) | In scene 6165, story 187, take damage at polls 1734, 2150 and 2243. Saved and player life fall from 460 to 314 at poll 2267. The paired trace includes `Vanargand_UpdateFacingPairAttack` (081A9BB4), `Vanargand_UpdatePartGroundStrike` (081B28D8) and `Vanargand_UpdateSweepingProjectileAttack` (081AA788). |

Replay the recipes independently, then check their declared outcomes against
both input-poll logs in the completed run directory:

```sh
build/venv/bin/python tools/portcov/rebuild.py -j1 --entry-only --fresh --only '^auto/bank(0045|0070)-'
name=bank0045-nidhoggr-contact
node tools/portcov/bank-outcome.mjs "tools/portcov/recipes/$name.json" "build/portcov/runs/auto/$name"
```

The closing neutral poll records the gameplay state after the damage.
These recipes are ordinary play. The batteries have no additional edits.
The authoring probes read the running game and only the recorded controller
input is replayed. The lane outcome checker independently checks explicit
pre- and postconditions against both logs after the ledger's full comparison.
