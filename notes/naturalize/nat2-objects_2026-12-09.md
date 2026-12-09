# nat2-objects, 2026-12-09

## Hand-off

Queue: every `done.py --list-target` row under `src/objects/`, `src/npc/` and `src/link/`
(precomputed list in the run's `target-list.txt`). All rows were attempted once in ROM order;
the NPC state-setter rows were then attacked again as a class.

* **Fixed (9 rows):** Otenko_StartProjectedMove; setOperation in Wireless_UpdateChildHandshake
  and Wireless_UpdatePeerHandshake (the inline lost its always-zero parameter);
  WirelessGameItems_QueueLocalItem (ends through the unit's own WirelessGameItem_SetCount and the
  header's WirelessGameItem_EnterState); StoryCharacter_CreateFromScriptEntry,
  SceneCharacter_PlaceFromScript, SceneCharacter_CommandFromScript, Otenko_CreateFromScript
  and SceneCharacter_WaitForState0EAndResume (state-setter helpers, below). Kuro_Create lost
  one of its two const-locals the same way.
* **Excused (2):** ClearMotion's CpuSet source word (LootDeposit_UpdateMemberFall.c),
  Actor_SetFrontBackAnimation's identical arms.
* **Residue (29 rows):** `notes/review/residue/nat2-objects.tsv`, one row per function with the
  blocking decision and what was tried. Drafts for two of them are in `nat2-objects/`.
* **Bug found:** docs/BUGS.md L8, SceneCharacter_CommandFromScript's case 2 falls into case 4.

### The class that worked: state setters as helpers

The `u8 one = 1` / `u32 ten` locals in the NPC create and command functions were the original's
state-setter calls inlined by hand. Two helpers reproduce the ROM without any steering local,
because an inline's arguments are evaluated at its top (the state constant is loaded before
the zero stores, and the callback before prevState):

* `SceneNpc_SetCommandState(npc, state)` and `SceneNpc_EnterUpdate(npc, update, state)` in
  `include/npc/story_character/scene_character.h` (argument order matters: update first);
  `OtenkoActor_SetCommandState` / `OtenkoActor_EnterUpdate` in `include/npc/otenko/otenko_actor.h`;
  `StateActor_SetCommandState` in `include/npc/story_character/state_actor.h` (also used by
  STATE_COMMAND_RESTART now, replacing its `u32 o = 1`). Kuro_Create and
  StoryCharacter_CreateFromScriptEntry still declare their own SceneNpc views, so they carry
  file-local copies.
* With the helpers in place the `mode` locals and `updates[2]` arrays ("an array keeps agbcc's
  allocation") were dead and went too.

The lint does not count the state arguments as literal-param. A mask helper does count:
OtenkoActor_TestCommandFlags/ClearCommandFlags matched Otenko_UpdateStopped but added two
literal-param warnings (group B), so they were backed out.

### Families left

1. **Random-table pointer** (most local-union rows): the ROM keeps `gRandomTable` inside a loop,
   at full priority, or in a stack slot; plain C hoists it or gives it the halved constant
   priority. The union initializer/halfword stores are the only lever found (scope README fact 21).
2. **Mask-first and/or** (Otenko_UpdateStopped, Otenko_UpdateScriptedAnimation4,
   WirelessObj_ApplyKnockback, ScenePool_StateDepartForward): README fact 33 needs the constant
   as operand 1, which needs a local; renaming it is group B.
3. **Early zero held across a call** (SceneCharacter_UpdatePaletteFade,
   StoryCharacter_RunEntryAnimSequence, KeyframeActor_InitAuxiliarySprite, Kuro_Create's zero,
   ScenePool_InitActorFromEntry): look for an existing helper whose inlined body puts the zero
   first, as the state setters did; none found yet.
4. **Allocation ties steered by do-while(0)** (TetherActor_BeginAuxiliaryState,
   PileDriverRig_TickRise, Otenko_EnterProjectedIdle, SceneActorTarget_UpdateWaitThenReturn).

Next step for a successor: try family 3 the way the state setters were found (read matched
siblings for a repeated statement block and make it a helper with real parameters), then
family 4 with `scope.py ... life` / `AGBCC_PRI` to find a use-count change a person would write.

Branch: `claude/wk-nat2-objects`.

## Tally

| outcome | rows |
|---|---|
| fixed | 9 |
| excused | 2 |
| residue | 29 |
