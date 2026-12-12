# Change the arrival point in Vanargand's arena

To identify the active boss, follow scene 6165 through `spawn_vanargand_boss`
(13052). This is the battle reached at entrance 47. The dream has a separate
spawn script, 6557, and the arena's story scenes use 6160.

~~~sh
build/venv/bin/python -m tools.gclsubset extract 6161 6165 13052 --to build/arena
build/venv/bin/python -m tools.gclsubset locate 08E54968
~~~

In `build/arena/src/6161.gcl`, find the call to `@enter_at_position` with
`entrance: 47`. Set `x` to 880 and `z` to 1440. Leave the similar coordinates
of entrance 61 alone. Rebuild into a new image with

~~~sh
build/venv/bin/python -m tools.gclsubset build --from build/arena --layout redirect -o build/arena/arrival.gba
~~~

Load a checkpoint before the arena. The live test used the local save bank's
0070 replay. With matching input reads in the ROM and source port, the player
arrived at the new coordinates and the observed hit changed life from 460 to
384. The final position after knockback was 1375, 1440. A second experiment
removed just `@spawn_vanargand_boss();` from 6165. The boss, paired halves and
child pools disappeared while the player and HUD remained. Undo restored the
actors and image. Removing the boss can prevent the normal exit.

### Where the values go

* 6158 loads the arena, HP terrain and palette. 6161 selects an entrance.
  Procedure 914 places the player through 932, which gets Y from the floor.
  Procedure 928 starts the entrance motion, and 904 creates the player
  (F5EB) and camera (FF40). The live variables are `$player_x`, `$player_y`,
  `$player_z` and `$player_facing`.
* The VM executes the native command at `08E54968`, two bytes into the chara
  packet at `08E54966`. Its 7C56 registry key resolves to `Vanargand_Create`.
  The script computes the stats from enemy level, so the integer order
  matters. The compiler preserves multiplication and division as written.
* In [Vanargand_Init](../../src/bosses/vanargand/Vanargand_Init.c) the three
  `-health_limits` values are boss HP, half 1 HP and half 0 HP. The last two
  are deliberately reversed by `PairedSceneActor_SetResetValues`.
  `-attack_parameters` supplies six fields. The fifth is the attack passed
  to the projectile pool's colliders. The pool always has eight slots.
* `-part_thresholds` controls the breakable part. `-phase_thresholds` checks
  accumulated damage for the three transitions. The corresponding
  `-phase_scripts` call GCL 6167 through 6169, leading to director scenes
  130 through 132. The callbacks 6033 through 6035 record `$vanargand_phase`
  and reset the boss. The two `-defeat_scripts` entries handle the start of
  defeat and the transition to the petrification scene at entrance 61.

[Frame bindings](../names/frame.csv) give the consumer for every local in
13052. [Keyword bindings](../names/option.csv) explain the script letters.
For the dialogue side of an encounter see [the director](../../docs/CUTSCENES.md).
