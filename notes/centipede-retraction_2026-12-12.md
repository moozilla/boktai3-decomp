# What survives the retraction calculation

Tags: #monsters #centipede #matching #compiler #scope 080AB968

At `080AB9D6` the game reads the signed X component of secondary motion
into r1, copies it to r3 and negates the copy if negative. It does the
same for Z in r0 and r2. The next instructions set up a call with the
actor, 4 and 0x6400. Neither magnitude contributes to a game decision.
The segment update always runs once. Oscillation follows with a limit of
430 and a step of 40. A completed step selects the next wander route.

**What we could recover.** Both reads and both absolute values are real.
Both signed inputs and their magnitudes occupy distinct registers. The
ROM has no four-way dispatch to the segment routine. The old source used
four repeated calls, an array with a single threshold, and tests for a
negative byte of a pointer. None of that is needed.

**What we cannot recover.** The last use of those values was optimized
away. The new source explicitly discards a cardinal projection. Axis
selection also occurs in `Actor_StepTowardTargetAxis`, and
`Centipede_SelectWanderRoute` works in four cardinal directions. That
makes it a reasonable reconstruction. The projection, unit length, and
choice of Z on a tie are not claims about original gameplay. Do not
propagate this result to a live object or rely on the tie rule in a mod.

## Controls

From the tree after `443b8c2652`, copy the translation unit to
`build/scope/drafts/Centipede_UpdateRetraction.c`. Run the following after
each change with the diagnostic compiler built.

```sh
build/venv/bin/python -m tools.scope.scope build/scope/drafts/Centipede_UpdateRetraction.c
```

* Remove the discarded call. That gives 288 bytes and omits all 18 motion
  instructions.
* Instead of the call, read X and Z in the caller, take their magnitudes
  as above and keep the larger with `if (speedX < speedZ) speedX = speedZ`.
  The comparisons of magnitudes survive long enough, but the signs are
  no longer needed. Both copies disappear, leaving 320 bytes.
* Keep the discarded projection. Inspect `u.i.cse2`, `u.i.flow`,
  `u.i.greg` and `u.i.jump2` in `build/scope/Centipede_UpdateRetraction`.
  Common subexpression elimination still sees uses of X and Z when
  counting references. Liveness drops the stores of the unused result.
  During allocation the branches comparing the magnitudes and signs
  still need the four values. In the later jump pass the branches with
  no work left disappear. The two copies and the two negations stay.
  The only segment call was already present before this pass. No merging
  of identical calls is required.

`tools/check.py src/monsters/centipede/Centipede_UpdateRetraction.c
--match-only` matches all 324 bytes on the stock compiler.
`tools/concessions.py` and `tools/deadcode.py` report no issues in this
file. The intentionally discarded reconstruction still warrants review.
