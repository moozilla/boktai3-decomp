# nat2-monsters-b (2026-12-09)

## Hand-off

Branch `claude/wk-nat2-monsters-b`. Queue done: 34 functions; fixed 7, excused 5, residue 22 (five fixes reverted as dodges per the reviewer, natreview-a)
(`notes/review/residue/nat2-monsters-b.tsv`). Nothing new added; literal-local/literal-param did not rise in any
touched file (several const-local and literal-local counts fell).

Residue classes (attacked as classes, see the rows):
* gRandomTable constant equivalence (Centipede_SpawnSparkBurst, Ivy/Vorn/Skeleton defeat, Spider_UpdateWanderGoal):
  every form that leaves the table pointer a set-once constant halves its allocation priority; the byte-built union
  is used in about 20 units repo-wide. A fix is a project-wide decision (or a tool finding), not a per-function edit.
* Constant before the field address (TickActionCooldown, ReturnToRouteEntry, Spider_UpdateIdleWander, Slime_FollowPlayer,
  SinkThenDefeat, SelectPursuit, BeginTimedMotion): the constant is born before the address, as a mask argument of
  an inline helper would be; the same files use And/OrWordFlags-style helpers, so the original likely did, but that
  raises literal-param. Needs a ruling on whether calling an existing mask helper is allowed.
* do { } while (0) loop depth (Polar, Lun_HandlePlayerContact): the macro's loop doubles the ref weight that the
  allocation needs; no loop-free form found.
* Centipede_UpdateRetraction: the ROM keeps two dead abs() computations but no arms; identical arms ending in a call
  never cross-jump (best natural draft 3 insns off).

Next step: rule on existing mask helpers (would likely turn about 7 rows into fixes), then a tool pass on the
constant-equivalence priority (scope probe for which natural source gives the table pointer no REG_EQUIV).

Tally: fixed 7 / excused 5 / residue 22

| function | kind | outcome | note |
|---|---|---|---|
| ActorTrail_RestoreSavedState | const-local | residue | reviewer dodge, reverted |
| SceneActor_ConfigureSecondaryProfileEntry | const-local | residue | reviewer dodge, reverted |
| Ghost_BeginContactReaction | const-local | residue | reviewer dodge, reverted |
| SceneActorControl_ResetTargetFlags | const-local | fixed | tracking pointer and ~8 mask |
| RouteActor_ReflectAtRaisedTerrain | const-local | fixed | negated x/z locals |
| SceneActor_BeginReactionAnimation | const-local | fixed | OctopusDrawable mode byte |
| Octopus_ReleaseCapturedTarget | const-local | fixed | SceneActorDamage_Flash |
| SceneActorTarget_ResolvePendingObjectSkeleton | addr-deref | residue | reviewer dodge, reverted |= flags; flags = mask |
| Vorn_QueueDelayedResponse | const-local | fixed | direct calls and compare |
| Vorn_UpdateDescriptorPursuit | addr-deref | residue | reviewer dodge, reverted |= flags6D4 |
| SceneActor_TrySoloAction | const-local | fixed | if (timer) timer-- |
| Vorn_UpdateContactResponse | const-local | fixed | flag test and NULL slot clear |
| Centipede_Init | const-local | excused | ROM: one zero stack word (sp+0x10) is the source of both CpuSet clears |
| Skeleton_Init | const-local | excused | same ROM evidence in this function (sp+0x10 for both CpuSet calls) |
| Vorn_Init | const-local | excused | same ROM evidence in this function (sp+0x10 for both CpuSet calls) |
| Slime_UpdateRandomWait | dead-code | excused | general profile-animation routine called with no flags |
| Vorn_SelectRetreatRoute | duplicate-branches | excused | ROM keeps two full copies of the arms (merged: 1044 vs 1684 bytes) |
| Centipede_InterpolateSegmentPositions | const-local | residue | see residue row |
| SceneActorControl_TickActionCooldown | const-local | residue | see residue row |
| Ghost_MakeRetreatOffset | const-local | residue | see residue row |
| Ivy_UpdateDefeat | local-union | residue | see residue row |
| Lun_HandlePlayerContact | single-use-macro | residue | see residue row |
| Skeleton_UpdateDefeat | dead-code, local-union, proved-zero | residue | see residue row |
| Polar (skeleton_main.c, inlined into Skeleton_BeginKnockedFlight) | single-use-macro | residue | see residue row |
| SceneActorReaction_ReturnToRouteEntry | const-local | residue | see residue row |
| SceneActorReaction_SinkThenDefeat | const-local | residue | see residue row |
| Slime_FollowPlayer | const-local | residue | see residue row |
| Spider_UpdateIdleWander | const-local | residue | see residue row |
| Spider_UpdateWanderGoal | proved-zero | residue | see residue row |
| Vorn_UpdateDefeat | local-union | residue | see residue row |
| SelectPursuit (vorn_main.c, inlined into Vorn_SelectPursuitAfterAction) | const-local | residue | see residue row |
| SceneActorPhase_BeginTimedMotion | const-local | residue | see residue row |
| Centipede_SpawnSparkBurst | local-union | residue | see residue row |
| Centipede_UpdateRetraction | duplicate-branches, local-union | residue | see residue row |
