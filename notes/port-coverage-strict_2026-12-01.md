# Strict source port coverage

Tags: #port #coverage #tooling #scripts #actors

The build emits a SHA-256-bound map from coverage ID to source unit,
definition, debugger address, ROM mode, and provenance. This caught two
definitions using debugger address 08248930. The original EEPROM body and
the port shim now have independent coverage IDs. Only original bodies
contribute to the two headline counts.

Each recipe has one strict interval from boot to its closing input poll.
The ROM harness compares the projection online and stops at the first
difference or closing observation. The verified union intersects original
entry addresses and execution modes before that observation. The report picks
the shortest passing witness by poll count for each contribution. Identical
movie inputs and batteries share one replay.

The `portcov-v3` projection covers scene, story, saved life, player-slot-0
life and position, and controller bits. It records live room enemies,
linked script NPCs and reviewed boss and Armor tasks in oldest surviving
spawn order within each family. The records include type, ID, position
and HP where the actor layout has HP. Large Nidhoggr records include total,
part and group HP. Task classes and pools outside those three sources
remain outside this projection.

The room registry's destroy callback frees the linked list and clears the
manager. It leaves the old list head in RAM. The projection treats the
list as absent once the manager is gone. The long story movie exposed
the stale head during the transition into scene 6274.

Bank checkpoints 0072, 0076 and 0084 expose a different actor layout.
`VanargandHead_InitFromScript` gives the generic scene body an uninitialized
vector. Movement and collision use the three 32-bit fixed-point coordinates
at task offset 0x268. The verifier now compares those coordinates in full.
All three checkpoint replays complete with that correction.

The movie recipe format preserves the existing input, save and solar fields.
The optional declarative command invokes an original GCL procedure at the
next scheduler entry after the named poll. Both executors must apply the
command and complete the sampled interval. Testbench host game calls and
port-only state changes provide original-entry evidence.

## Verification

Short play and staged probes compared equal through poll 1,841 with three
live room actors in bank 0044, a scene actor in 0013, Vanargand and Ratatosk
tasks in 0001 and the large Nidhoggr task in 0045. The integration test
runs staged play with the provenance wasm and rejects an absent closing
poll, a changed key mask and an HP change. Unit tests also exercise
duplicate movie and witness handling and the shared debugger address.
The staged smoke probe fell from 5.83 to 3.54 seconds after moving the
comparison into the traced ROM pass. The final packed samples take
108,000 bytes for that replay, down from the original 552,600-byte file.

The block-instrumented wasm manifest contains 11,805 original trace IDs
and 61 replacement IDs. The rebuild verifies the manifest's SHA-256
against the measured wasm. Thirty ledger addresses lack an original
body in the current port. The frontier keeps their static evidence
and leaves them out of the recipe ranking.

The initial v3 sweep completed all 320 recipes. 121 matched, 198 provided
port-only evidence, and `auto/t77` differed at poll 1,632. On one
worker it took 43 minutes 35 seconds, including report generation.
A cached rebuild took 6.4 seconds.

## Tutorial Otenko example

Bank 0086 enters the credits scene at poll 1,309. The staged recipe
calls GCL procedure 1482 at the following scheduler entry on both
engines. That procedure creates and configures the Tutorial Otenko
controller. The next four observations cover its first updates and
the rotating animation callback. This recipe adds eleven original
bodies to both coverage unions.

The 321-recipe sweep took 23 minutes 58 seconds with four workers at
niceness 15. It first measured the longer form of the Otenko recipe.
An incremental replay verified the shortened recording through poll
1,313 with the same eleven contributions. The scoped rebuild took
7.6 seconds. A fully cached refresh took 9.2 seconds.

## Explicit EEPROM opening replay

The implicit-battery `t77` archive differs in story at poll 1,632.
An explicit erased 8 KiB EEPROM gives both engines the same initial
bytes. The opening replay passes through poll 17,766 and qualifies
125 previously unverified C bodies. A longer prefix through poll
20,000 added the same witnesses. The continuous archive remains a
separate recipe.

The new recipe took 28.7 seconds to replay. The subsequent cache-only
rebuild took 6.3 seconds. The prepared build cache now fingerprints
the selected tools. Recreating the old build took 14.1 seconds and
reproduced its artifacts byte for byte. Adding an unrelated search
path entry then reused the complete earlier 321-recipe cache in
5.8 seconds.

The continuous `t77` recipe now uses the same erased battery as the
opening. The explicit-battery probe measured the same port function
entry ticks, block flags and scenes as the implicit-battery run.
The committed replay completed 732,878 polls with identical projection
streams, crediting 5,104 originals on both engines. It took 18 minutes
57 seconds. Relative to the 321-recipe ledger, the opening and
continuous replays add 1,162 C strict witnesses. The opening remains
the shorter witness for the 125 C functions it first contributed.

## Forging Book and Collection Book

The Forging Book unit had 44 functions with port entries and no strict
witnesses. The two staged recipes recover all 44 from bank 0086. They
invoke the original GCL procedures 2295 and 2539 on the shared scheduler
boundary, use controller input to navigate, and close the menu with B.
The Forging Book recording closes at poll 1,414. The Collection Book
recording closes at poll 1,458. Together they add five C port entries
and 50 C strict witnesses. The two-recipe rebuild took 6.6 seconds.
The cached 324-recipe refresh took 5.7 seconds.

The bank matters for the Collection Book setup. Staging procedure 2539
from the world map produced a player-height difference at the next poll.
The credits checkpoint gave both engines equal observations through
the menu exit.

## Scene and menu witnesses

The frontier now ranks units whose original bodies already have port
entries and still need a strict witness. It names the existing recipe
that reaches the most gaps in each listed unit. The unentered frontier
retains all its rows and routing evidence.

Six native GCL calls add four port entries and 142 strict C witnesses.
The Pirate Island recipes use bank 0048. The four menu recipes use
bank 0086. Each executes the original procedure on both engines at
the next scheduler entry after poll 1,400 and closes after its last
new port entry.

| Replay | Procedure | Closing poll |
|---|---:|---:|
| Cannon departure | 4928 | 1,695 |
| Scene actor sequence | 4929 | 1,718 |
| Time result panel | 1214 | 1,558 |
| Password menu | 1454 | 1,713 |
| Stage result panel | 6353 | 1,745 |
| Course selection panel | 6357 | 1,746 |

Procedure 6344 also passed. Its new entries are a subset of those
from the retained 6357 recipe. Replaying the six committed recipes
took 20.3 seconds, and the cached 330-recipe refresh took 6.3 seconds.

## Axe room and ship wheel

Nine additional staged recordings add 18 original C port entries and
151 C strict witnesses. They qualify all 40 previous Axe gaps, all 29
Ship wheel gaps and all 13 Sound-test menu gaps. The Sword encounter
qualifies 14 of the 18 previous Ivy gaps.

For Axe, the native room setup calls 3996 and 3997. Later White Forest
checkpoints enter the script without spawning the actor. A world map
probe disagrees on the spawned Axe's height. The intro and early White
Forest checkpoints both pass and exercise different paths. The intro
recipe adds procedure 1440 after poll 1,644. The original scene load
then runs the four remaining Axe teardown functions before the closing
observation at poll 1,647.

The Pirate Island departure setup calls 4922 to start the ship wheel.
The scene message sprite uses procedure 4334 and closes the unit's
remaining six gaps. The other passing recipes stage the Sword,
Lost Paradise movement, Sabata Rider, Sound Test and link lobby from
their declared checkpoints. The committed replays took 27.6 seconds,
and the cached 339-recipe refresh took 5.7 seconds.

## Link panels, catalogs and Octopus teardown

Nine staged recipes add five original C port entries and 132 C
strict witnesses. Each calls the original GCL procedure on both engines
at the scheduler boundary after poll 1,400. The link records panel enters
its setup and timed display callbacks when procedure 6339 starts the link
session before procedure 6345 runs. Calling 6345 alone leaves the session
inactive and exercises the panel's immediate teardown. Procedure 6343
similarly covers the disconnected link panel's teardown.

| Replay | Bank | Procedure | Closing poll |
|---|---:|---:|---:|
| Link score panel | 0086 | 6342 | 1,404 |
| Link record panel with no session | 0086 | 6345 | 1,403 |
| Link connection and record panels | 0086 | 6339, 6345 | 1,462 |
| Disconnected link connection panel | 0086 | 6343 | 1,404 |
| Dark Loan confirmation | 0086 | 2148 | 1,712 |
| Play statistics results | 0086 | 6621 | 1,709 |
| Catalog collection menu | 0086 | 2296 | 1,729 |
| Monster Book bestiary | 0086 | 2294 | 1,713 |
| Pirate Island Octopus teardown | 0038 | 4590, 4591 | 1,819 |

The link-session setup changes how many video frames elapse between
polls. The shorter recording uses its own observed input count. The
verifier still compares every projected field and the input bits across
the full interval. Two native Octopus room setups yielded the same new
witnesses, so the corpus keeps one. The Sealed Prison Mimic setup passed
without adding coverage at its recorded story state. Its original spawn
path requires mode 2 and a free location at (1280, 256).

The nine committed replays took 28.4 seconds. The cached 348-recipe
rebuild took 6.2 seconds. The audit confirmed that the earlier port and
agreement unions are subsets of the new ones and that each new function
uses the shortest passing committed witness.

## Wireless startup and boss effects

Five staged recipes add 65 C port entries and 157 C strict witnesses
relative to the 348-recipe ledger. The wireless startup and exit replay
adds 51 port entries and 95 strict witnesses, including RFU SDK
initialization, RFU manager setup, wireless menus, and local teardown.
It runs on one local engine at a time. Paired wireless transfer remains
a separate coverage gap.

| Replay | Bank | Procedure | Closing poll | New C witnesses |
|---|---:|---:|---:|---:|
| Wireless startup and exit | 0086 | 1652 | 1,711 | 95 |
| Link session record menu | 0086 | 6339, 6347 | 1,799 | 25 |
| Serial link handshake panel | 0086 | 1451 | 1,805 | 20 |
| Nidhoggr form two effects | 0045 | 4909 | 1,656 | 13 |
| Ratatosk arena movement | 0065 | 6431 | 1,718 | 4 |

The three link procedures change the input-poll schedule. We captured
poll frames and masks during a port rehearsal with the commands active,
then replayed each prefix on both engines against the recorded schedule.
The mode menu's standalone probes contributed subsets of the retained
link record menu recipe. A second Nidhoggr setup also contributed the
same entries. The retained recipe covers the falling attack trail and
its sprite effect lifecycle. The Ratatosk arena adds one movement
selection function and three stage icon display functions.

The direct Control Panel probe from the credits save diverged on player
height at poll 1,743, when its new panel entries first appeared.
The Hresvelgr arena probe trapped at the port scheduler's indirect
call. The native Octopus helper from bank 0047 differed at the first
post-staging poll on the Octopus actors' coordinates. Those intervals
failed strict verification.

The five committed replays took 17.6 seconds and the cached 353-recipe
rebuild took 6.5 seconds. The audit confirmed each new entry and shortest
witness against the captured probes.

## Creator witnesses and native effects

The frontier lists the shortest strict replay for an attributed creator
when the creator has a witness in the ledger. A replay of that interval
reproduces the creator entry on both engines. The frontier still shows
the static save route for exploring the missing paths. On the 353-recipe
baseline, this field links 1,114 unentered functions to creator replays,
including the Nidhoggr and Ratatosk groups. The ledger, summary, and trace
reports reproduced byte for byte with the new frontier code.

Ten staged recipes add 19 C port entries and 102 C strict witnesses.
The Dark Generator control panel enters all 15 of its previous gaps
from Lifeless Town, bank 0010. That checkpoint gives the original
procedure a starting state with equal player height. The earlier
credits probe differed as the panel opened.

| Replay | Bank | Procedure | Closing poll |
|---|---:|---:|---:|
| Dark Generator control panel | 0010 | 1003 | 1,838 |
| Five-slot spark burst | 0086 | 1043 | 1,445 |
| Native projectile effect | 0086 | 1277 | 1,805 |
| Encoded record message menu | 0086 | 6624 | 1,739 |
| Wireless result panel | 0086 | 1657 | 1,403 |
| Cannon battery configuration | 0086 | 1486 | 1,731 |
| Link text sequence | 0086 | 1434 | 1,403 |
| Options menu navigation | 0086 | 1443 | 1,722 |
| Pirate Island scheduled effect teardown | 0038 | 4504 | 1,819 |
| Pirate Island scheduled effect setup | 0042 | 4752 | 1,403 |

The shorter Pirate Island setup is the first witness for the 15 shared
entries. The longer recipe reaches the animated body pool and scheduled
effect teardown. The cannon battery configuration recipe passes 66 polls
earlier than the wireless probe with the same new entries. When called
without arguments, the spark and projectile procedures exercise their
native initialization and update paths in the credits checkpoint.

The 363-recipe frontier contains 1,126 rows with strict creator witnesses. The ten
committed replays took 31.6 seconds, and the cached rebuild took 6.5
seconds. The audit compared each new entry and witness against the
original probes and checked the creator address for every frontier row.

## Native encounters and result minigame

Seven staged recipes add 47 C port entries and 81 C strict witnesses.
The Octopus recipe stages the original pre-Nidhoggr room setup from bank
0044 and approaches the actors with controller inputs. It qualifies six
prior Octopus gaps and all 15 Scene actor 14 gaps. The alternate approach
entered a subset of the same bodies. The eastern room setup agrees, and
its trial movement adds no strict entries.

| Replay | Bank | Procedure | Closing poll |
|---|---:|---:|---:|
| Pirate Island Octopus encounter | 0044 | 4853, 4854 | 1,723 |
| Nidhoggr form two movement effects | 0045 | 4909 | 1,902 |
| Result minigame opening | 0086 | 2123 | 1,717 |
| Result minigame transformation | 0086 | 2123 | 5,417 |
| Dark Castle Armor combat palette | 0065 | 6500 | 1,676 |
| Pirate Island Screamer setup | 0042 | 4713, 4714 | 1,403 |
| Pirate Island Poison Hand setup | 0040 | 4621, 4623 | 1,403 |

The longer result minigame recipe uses one A press at video frame 2,986,
which reaches `ResultGame_ShowPressMarker`. The neutral trial reaches
37 of its 38 new witnesses. The full recipe continues through the charge
and transformation reveal. The opening recipe keeps the shorter cutoff
for the first 24 witnesses. The Dark Castle Armor replay adds palette
blending, a layered actor update, and two Armor combat decisions. The
Nidhoggr movement replay adds three effect setup and cleanup entries.

Three Mimic setup probes and the Ratatosk movement probe pass without
adding witnesses. The Screamer and Poison Hand recipes use the original
room resource setup alongside the spawn procedure.

The scoped seven-recipe rebuild took 30.0 seconds and the cached
370-recipe rebuild took 7.1 seconds. The audit confirmed every new
address and its shortest witness.

[Coverage summary](../coverage/SUMMARY.md) · [Recipe documentation](../tools/portcov/README.md)
