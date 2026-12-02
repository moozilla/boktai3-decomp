# Paired GCL procedure staging

Tags: #port #coverage #tooling #scripts

## Sealed Prison story advance

[The recipe](../tools/portcov/recipes/sealed-prison-advance-story.json)
boots the checkpoint 0002 battery obtained with `tools/assets/saves.py bank --make`.
It uses the first four buttons of the bank smoke movie, a fixed UTC clock
of 2025-11-13 12:00:00 and raw solar 232. Its scene is Sealed Prison 2698,
entrance 1. In that scene's script tree, procedure 2607 calls
`advance_story(4)` (875), then restores the HUD. The replay stages only
the scalar call, using its original argument. This witnesses the
story-state change. It does not run the parent's remaining commands.

At the first `TaskSystem_RunFrame` (0821A054) entry after input poll 1710,
both engines read scene 2698 and the same loaded procedure table at
08D5A860 (16,992 entries). They resolved 875 to 08DDAD91, entered
`Script_Call` (0821AD08) once with the word 4, and returned 0 with the
interpreter stacks balanced. The engines observed story 2 before staging
and story 4 at the closing poll 1730. Fresh command-omitted runs both
observed story 2 at the same closing poll. The result repeated from clean
processes.

The ROM harness passes the argument block on the live system stack and
executes the original dispatcher. The port uses its own compiled
dispatcher and the testbench argument scratch. Both restore the
interpreter cursor and result after the call. The movie's fixed per-poll
projection and the loaded table, packet, observed argument block and
return all agree independently. The integration tests also reject a
wrong input, changed actor HP, missing final ROM observation and wrong
command-omitted expectation.

## Nidhoggr ship arrival

[The ship recipe](../tools/portcov/recipes/nidhoggr-ship-arrival.json)
uses checkpoint 0045 in scene 4906, entrance 48, story 143. Procedure 4907
registers the entrance callback 4910. That callback runs 4909, which creates
Nidhoggr via the native registry, and selects the fight HUD. In a longer
unstaged port replay the callback and creator ran after poll 1413. The
recipe stages the callback after poll 1400, once the game has entered the
scene and created the player, then closes at poll 1412.

Both engines resolved 4910 to 08E3938B, dispatched it once and returned 0.
The paired entry set includes `Nidhoggr_Create` (0819783C). The stored
energy gauge's current and maximum values, read by
`Hud_DrawStoredEnergyGauge` (08164C40), changed from 73/6609 to 6609/6609
at poll 1401. The recipe compares the two gauge words at every poll from
1400 through the close, alongside the normal per-poll projection. The
command-omitted controls kept the gauge at 73/6609 through the close.
The full check repeated from fresh processes.
