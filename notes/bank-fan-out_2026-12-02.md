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
