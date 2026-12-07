# Audit 6 fixes (2026-12-07, wk-fix7)

1. `tools/portcov/rebuild.py` `timing_only_change`: a change is timing-only only when
   each of `solarIrqs` and `vblanks` is present on both sides or absent on both.
   Adding or deleting one switches the ROM-schedule comparison in measure.mjs, so it
   now needs re-review. Test: `test_adding_or_removing_a_timing_field_is_not_timing_only`;
   two older tests now judge recipes that already carried both timing keys.
2. `tools/pilot/observe.mjs` `activeColliders`: `Collision_ProcessPairs`
   (src/scene/collision/collider.c) skips flag 4 only on the list-B collider
   (`other->flags & 4`), never on list A. The pilot now reads the attack list with
   `{ listA: true }` and keeps flag-4 attack colliders; the target list keeps the skip.
   Power filter left as is: `Collision_ProcessPairs` has no power condition, but
   whether a zero-power collider deals damage depends on its callback, which was not
   checked. Test: `tools/pilot/observe.test.mjs` (pure, no built base).
