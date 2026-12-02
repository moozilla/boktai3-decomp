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
