"""Reviewed dead-code groups: functions the ROM never runs although the port has entered them.

The frontier's per-function rule ("never called": no inbound branch, no pointer word, no known
creator) cannot see a group that only calls itself. Each group here names its functions and the
data tables that hold their pointers; `proven()` checks the claim against the ROM every time the
ledger is written, and fails loudly if it no longer holds:

* every `bl`/`b` and every code address load in `gen/code.s` that targets a group function sits
  inside a group function;
* every four-byte word in the ROM, at any byte offset, equal to a group function's address (with
  or without the Thumb bit) lies inside a group function's body (its literal pool) or inside one
  of the group's tables;
* every word in the ROM equal to an address inside a group table lies inside a group function,
  and no code address load names one from outside the group.

A group passes only as a whole, so a live caller anywhere makes the whole group fail the check.

Beside the reviewed groups, `unreachable()` computes the static closure: every function that no
root of the reference graph in tools/portcov/reach.py reaches (the entry, the RAM overlays, and
every function a data word anywhere in the ROM points at), once the groups below are removed and
the script command rows that no instruction of the script image selects (`unused_script_rows()`)
no longer count as roots. It is recomputed from the ROM, `gen/code.s` and the script image on every
ledger build; docs/BUGS.md describes the rules.

A group may also name guarded call sites: callers outside the group whose calls into it sit behind
a condition that a reviewed argument (docs/BUGS.md) shows never holds. The check then allows
exactly the listed number of references from each named caller and no other; the argument itself
is the review, so every guarded group cites its BUGS.md entry.

    build/venv/bin/python tools/portcov/dead_code.py      # print the groups and their proofs
"""
import csv
from pathlib import Path
import re
import struct
import sys

ROM = 0x08000000

# name: (functions, tables as (start, end) ROM ranges, note[, {guarded caller: reference count}
#        [, data check: a function of CHECKS, run on the ROM, that returns the failures]])
GROUPS = {
    'sliding doors clear selection': (
        ('SlidingDoors_ClearSelection',),
        ((0x084749AF, 0x084749B3),),
        'The sole address word overlaps four signed PCM samples. The three aligned words into '
        'that wave straddle adjacent GCX values and keywords at CoffinBike_CreateFromScript '
        'calls. The wave check verifies the word and its reader evidence.',
        {}, 'sliding_doors_clear_selection'),
    'scene particle pool': (
        ('LinearMote_CreateDefaultMode', 'LinearMote_CreateWithMode', 'LinearMote_Create',
         'SceneMovingParticle_AllocateEntry', 'LinearMote_UpdateAlternatingFrame', 'LinearMote_UpdateMotion',
         'LinearMote_Remove', 'ScriptedColliderPool_RunIdleHook', 'ParticleEffectPool_GetOrCreate',
         'ParticleEffectPool_Init', 'ParticleEffectPool_Update', 'ParticleEffectPool_DestroyTask'),
        ((0x08610808, 0x08610814),),
        'The two LinearMote_Create wrappers have no caller; the pool and its slot callbacks (the '
        'three-word table at 08610808) are reached only from LinearMote_Create. docs/BUGS.md D-entry.'),
    'RTC retry wait': (
        ('Clock_WaitCycles',),
        (),
        'Each caller retries an SIIRTC call up to five times and waits only after a failure. Every '
        'call follows Clock_BeginRtcAccess, whose Rtc_Initialize clears the software lock '
        'gRtcProtected, and the Rtc_* routines return 0 only when that lock is held, so the first '
        'try always succeeds and the wait never runs. docs/BUGS.md D5.',
        {'Clock_CheckRtcDate': 1, 'Clock_WriteDateTime': 1, 'Clock_ReadValidatedRtcDateTime': 1}),
    'status panel account selection': (
        ('StatusPanel_BeginAccountSelection', 'StatusPanel_BeginSelection', 'StatusPanel_BeginDetail',
         'StatusPanel_BeginAnimatedTransition', 'StatusPanel_ResetSelectionAnimations',
         'StatusPanel_DrawProjectedBalance', 'StatusPanel_UpdateGaugePosition', 'StatusPanel_GetDirectionAxis',
         'PauseMenu_RefreshPriceDigits', 'PauseMenu_UpdateQuantityInput', 'MenuPrompt_RampDisplay',
         'MenuPrompt_UpdateChoice', 'MenuPrompt_FadeChoice', 'MenuPrompt_UpdateDetail',
         'MenuPrompt_FinishDelayedChoice', 'Hud_UpdateFirstPostScriptWait'),
        (),
        'StatusPanel_BeginAccountSelection has no caller and no pointer word; the quantity-input, '
        'detail and prompt callbacks below it are installed only from inside the group. '
        'docs/BUGS.md D7.'),
    'item action kinds 10-14': (
        ('PauseMenu_BeginVitalRatioExchange', 'PauseDisplay_BeginRandomTransition',
         'PauseMenu_BeginTypeThirteenItemUse', 'PauseMenu_BeginTypeFourteenItemUse',
         'PlayerStatusPanel_RestoreStats', 'PauseMenu_RequestSecondaryEffectMode',
         'PauseMenu_ClearItemSlotValues', 'PauseMenu_ClearEquippedItemState',
         'SceneMenuPanel_FinishResultMotion', 'MenuTransition_AnimateMetersToTarget',
         'MenuTransition_UpdateWidgetFlicker', 'SceneHud_AnimateActionResult', 'SceneHud_TickActionResult',
         'SceneHud_RefillActionStatB', 'SceneHud_FinishStatBRefill', 'SceneMenuPanel_AdvanceAfterMotion',
         'SceneHud_ShowActionResultText', 'MotionSequence_AdvanceAfterDelay', 'SceneHud_UpdateTimedMessage',
         'Presentation_ApplyIndexedGraphicData',
         'HealthBurstEffect_Create', 'HealthBurstEffect_Init', 'HealthBurstEffect_InitCollider',
         'HealthBurstEffect_InitParticlePool', 'HealthBurstEffect_InitSprites', 'HealthBurstEffect_InitIcon',
         'SceneEffectGroup_Remove', 'HealthBurstEffect_OnUpdate', 'HealthBurstEffect_UpdateIconApproach',
         'HealthBurstEffect_UpdateIconShake', 'HealthBurstEffect_UpdateShockwave',
         'HealthBurstEffect_UpdateBursts', 'HealthBurstEffect_UpdateBurstSprites',
         'HealthBurstEffect_StartBurst', 'HealthBurstEffect_UpdateFadeOut', 'FlickerParticle_UpdatePool',
         'FlickerParticle_StartSecondaryBurst', 'FlickerParticle_UpdateSecondaryMotion'),
        # Entries 10 and 12-14 of the item-effect table at 08611BF0 (one word per action kind),
        # which PauseMenu_ApplyItemSlot indexes from its base by the item's kind.
        ((0x08611C18, 0x08611C1C), (0x08611C20, 0x08611C2C)),
        'SceneHud_DispatchSelectedAction and PauseMenu_ApplyItemSlot select these by the item '
        'definition\'s action kind (gItemActionDefinitions +2); no id a bag can hold has kind 10-14, and '
        'the Health burst is created only when the kind-12 request is set. docs/BUGS.md D8.',
        {'SceneHud_DispatchSelectedAction': 4, 'SceneHud_FinishPageExit': 1}),
    'collection book page refresh': (
        ('CollectionBook_RefreshPage',),
        (),
        'CollectionBook_UpdateMenu calls it only when its page-changed flag (r8) is nonzero, and r8 is '
        'set to 0 in the prologue and never written again before the epilogue. docs/BUGS.md D11.',
        {'CollectionBook_UpdateMenu': 1}, 'collection_book_page_flag'),
    'player charged burst sequence': (
        ('Player_UpdateChargedBurst', 'ChargedBurst_SetState', 'ChargedBurst_UpdateConvergingSparks',
         'ChargedBurst_EmitSpark', 'TimedDisplay_AdvanceIntro', 'ChargedBurst_EmitTerminalDebris',
         'ChargedBurst_OnTaskUpdate', 'ChargedBurst_OnTaskDestroy', 'ChargedBurst_InitCollider',
         'ChargedBurst_InitCoreEffect', 'ChargedBurst_InitParticles', 'ChargedBurst_Init', 'ChargedBurst_Create'),
        # Row 16 of the action-mode and link-mode sequence tables (row 16 of 08610C0C is null).
        ((0x08610B70 + 64, 0x08610B70 + 68), (0x08610D88 + 64, 0x08610D88 + 68)),
        'The movement updates call SEQUENCE_TABLE[player->tetherMode]; no writer of tetherMode '
        '(Player + 0x457) stores 16: every setter call passes constants (or a function returning '
        'constants or the field), every direct store a constant. docs/BUGS.md D13.',
        {}, 'player_sequence_16'),
    'camera-relative render list': (
        ('AnimSprite_RenderCameraRelativeListArm', 'Sprite_RenderCameraRelativeList',
         'SpriteOam_QueueCameraRelativeSprites'),
        (),
        'Terrain_LoadFromScript (`command 30AD`) and Terrain_SetRenderModeFromScript (`command 7539`) '
        'install this render set (with the asm veneer sub_0821964C, outside the inventory, which runs '
        'the IWRAM copy of the ARM list at 03000CE8) only for a nonzero `-v`; no script passes `-v` '
        'to 30AD and every 7539 passes `-v 0`. docs/BUGS.md D14.',
        {'Terrain_LoadFromScript': 2, 'Terrain_SetRenderModeFromScript': 2}, 'terrain_render_mode'),
    'puzzle block flash': (
        ('PuzzleBlock_UpdateObjectFlash',),
        (),
        'PuzzleBlock_CreateObject installs it only for flag bit 2, and the flags are the `-f` of '
        '`command E02A` (PuzzleBlock_CreateFromScript, its only caller), never with bit 2. '
        'docs/BUGS.md D15.',
        {'PuzzleBlock_CreateObject': 1}, 'puzzle_block_flags'),
    'puzzle block type-1 splash': (
        ('PuzzleBlock_PlayObjectSplashEffect',),
        # Entry 1 of the five-word per-type table at 086049B4 (PuzzleBlock_Update loads its base).
        ((0x086049B8, 0x086049BC),),
        'PuzzleBlock_Update calls entry `type` only in mode 3, and the two writers of mode 3 '
        '(PuzzleBlock_StopSelectedObject, PuzzleBlock_UpdateObjectIdle) skip type 1, which '
        'disappears instead; the type is set only at creation. Code-only argument. docs/BUGS.md D16.'),
    'falling object hit collider': (
        ('FallingObject_ReceiveHit',),
        (),
        'FallingObject_Create (called only by FallingObject_CreateFromScript, `command 2B8C`) '
        'allocates the collider and sets this callback only for `-f` bit 0, which no 2B8C passes. '
        'docs/BUGS.md D18.',
        {'FallingObject_Create': 1}, 'falling_object_flags'),
    'falling object manager clear': (
        ('FallingObjectManager_ClearGlobal',),
        (),
        'No call, branch or code address load names it. FallingObjectManager_Destroy clears the '
        'global itself. The resource rule verifies its only address window lies in LZ77 map input '
        'and checks the decoded resources separately. docs/BUGS.md D19.'),
    'animated hazard state 0': (
        ('AnimatedHazard_Noop',),
        # Entry 0 of the six-word state table at 08604B6C; AnimatedHazard_Update loads its base.
        ((0x08604B6C, 0x08604B70),),
        'AnimatedHazardManager_Update calls AnimatedHazard_Update only for active hazards, which '
        'calls entry `state`. State 0 is set only by AnimatedHazard_Deactivate, which clears '
        '`active` in the same call; both creators set state 2 or 1 before `active = 1`, and every '
        'other writer (the state functions, AnimatedHazardManager_RetractAll) sets 3, 4 or 5. '
        'Code-only argument. docs/BUGS.md D20.',
        {'AnimatedHazard_Update': 1}),
    'sliding door messages 2, 3 and 5': (
        ('SlidingDoors_SetActive', 'SlidingDoors_SetInactive', 'SlidingDoors_Unlock'),
        (),
        'SlidingDoors_UpdateController calls them for a queued message to its chara name whose first '
        'value is 2, 3 or 5. Both controllers (`chara 6D69`) are named 0x6D69, the queue\'s posters are '
        '`mesg` (command 22FF) and the scene effect queue (id 0x382F), and every `mesg 0x6d69` sends 0 '
        'or 1 first. docs/BUGS.md D22.',
        {'SlidingDoors_UpdateController': 3}, 'sliding_door_messages'),
    # ledger14 (notes/ledger14_2026-12-09.md), proposed by play16.
    'nidhoggr duel minion state 0': (
        ('NidhoggrDuelMinion_UpdateInactive',),
        # Entry 0 of sNidhoggrDuelMinionStateHandlers (086059A4); NidhoggrDuelMinion_Update loads its base.
        ((0x086059A4, 0x086059A8),),
        'NidhoggrDuelMinionPool_Update calls NidhoggrDuelMinion_Update (entry `state`) only for '
        'active minions. State 0 is set only by NidhoggrDuelMinion_Deactivate, which clears `active` '
        'in the same call; the task memory starts cleared, and SpawnActor sets state 1 with '
        '`active = 1`. docs/BUGS.md D28.',
        {'NidhoggrDuelMinion_Update': 1}, 'nidhoggr_minion_states'),
    # ledger14, proposed by play16.
    'staged effect script wait': (
        ('StagedEffect_WaitForScript', 'StagedEffect_CheckScriptCompletion'),
        # Entry 0 of sStagedEffectStateHandlers (08605A58); StagedEffect_Tick loads its base.
        ((0x08605A58, 0x08605A5C),),
        'StagedEffect_Initialize enters state 0 only for a nonzero `-O`; StagedEffect is created only '
        'by `chara 28CB`, and no 28CB passes `-O`. Every other state change moves forward from 1. '
        'docs/BUGS.md D29.',
        {'StagedEffect_Tick': 1}, 'staged_effect_script'),
    # ledger14, proposed by play17 (with BeginKindFourStateNine, which is entered: refuted, and
    # GetConfiguredKind, its own group below).
    'coffin kind-4 display states': (
        ('TetherActor_BeginKindFourStateTen', 'TetherActor_UpdateDisplayDeparture',
         'TetherActor_UpdateDisplayReturn'),
        # Entries 9 and 10 of sTetherActorStateHandlers (08605A10, whose base TetherActor_Tick loads).
        ((0x08605A34, 0x08605A3C),),
        'Only a kind-4 coffin enters states 9 and 10 (BeginKindFourStateNine/Ten return 0 for any '
        'other kind), and WarpCircle_Initialize calls BeginKindFourStateTen only for a nonzero `-w`. '
        'The coffin\'s kind is set only from its `chara 0B50` `-k` (8 or 9), its state from `-a` '
        '(0 or absent) or constants other than 9 and 10, and no `chara A8F1` passes `-w`. '
        'docs/BUGS.md D30.',
        {'WarpCircle_Initialize': 1}, 'coffin_kind_four'),
    # ledger14, proposed by play17.
    'coffin configured kind': (
        ('TetherActor_GetConfiguredKind',),
        (),
        'TetherActor_InitKindFromScript calls it only when the creating `chara 0B50` gives no `-k`, '
        'and both do. docs/BUGS.md D30.',
        {'TetherActor_InitKindFromScript': 1}, 'coffin_kind_four'),
    'warp circle disabled': (
        ('WarpCircle_TickDisabled',),
        (),
        'WarpCircle_Initialize installs it only under the `D` keyword. The only `chara A8F1` '
        'sites (both in procedure 960) pass no -D, and the circle has no other creator. '
        'docs/BUGS.md D42.',
        {'WarpCircle_Initialize': 1}, 'warp_circle_no_disabled'),
    'warp circle retract segments': (
        ('WarpCircle_RetractSegments',),
        (),
        'No branch, literal or ROM word (any offset, Thumb bit or not) names 08052E04, and the '
        'function before it returns (bx r0) without falling through. docs/BUGS.md D42.'),
    'hit switch bobbing': (
        ('HitSwitch_UpdateBobbing', 'HitSwitch_AnimateBobbingCompletion', 'HitSwitch_UpdateCompletedBobbing'),
        (),
        'HitSwitch_InitEntryFromScript installs UpdateBobbing (or UpdateCompletedBobbing for a '
        'completed switch) only when the entry kind (`-t`) is nonzero. The only `command 1E98` '
        '(procedure 1089) passes -t 0. The other two states follow only from UpdateBobbing. '
        'docs/BUGS.md D43.',
        {'HitSwitch_InitEntryFromScript': 2}, 'hit_switch_static'),
    # ledger22, proposed by play29 (notes/ledger22_2026-12-10.md section 4).
    'armor kinds 10, 14 and 15': (
        ('Armor_UpdateAlignedStrikeDecision', 'Armor_UpdatePrimaryBehaviorByInverseFlag',
         'Armor_UpdateSecondaryBehaviorByInverseFlag'),
        # Entries 10 and 14-15 of sArmorTypeUpdateCallbacks (0824F0CC); Armor_DispatchTypeUpdate
        # loads the base and indexes it by SceneCombatActor.kind (+0xB38).
        ((0x0824F0F4, 0x0824F0F8), (0x0824F104, 0x0824F10C)),
        'The kind is stored only by Armor_InitFromScript (zero, then the spawn\'s `-t`), entered only '
        'from Armor_Create, which only `chara E043` (registry row) creates. Every E043 in the script '
        'image passes a constant -t of 0-9, 11, 12 or 13, procedure arguments included; nothing saves '
        'or restores the kind. docs/BUGS.md D44.',
        {}, 'armor_kinds'),
    # ledger22, proposed by play28.
    'nidhoggr behavior 7': (
        ('Nidhoggr_UpdateRetreat',),
        # Entry 7 of gNidhoggrBehaviorCallbacks (0824F5C0), indexed by the behavior byte (+0x7249).
        ((0x0824F5DC, 0x0824F5E0),),
        'The behavior byte is stored only by Nidhoggr_SetBehavior, and every call passes a constant '
        '(0-6, 10-18), never 7. docs/BUGS.md D45.',
        {}, 'nidhoggr_behavior_7'),
    # ledger22, proposed by play27/play28.
    'nidhoggr part states 0x28-0x31': (
        ('Nidhoggr_UpdatePartAnimation1E', 'Nidhoggr_UpdatePartAnimation1F',
         'Nidhoggr_UpdatePartAnimation26', 'Nidhoggr_UpdatePartAnimation27'),
        # Entries 0x28-0x29 and 0x30-0x31 of gNidhoggrPartStateCallbacks (0824F364).
        ((0x0824F404, 0x0824F40C), (0x0824F424, 0x0824F42C)),
        'A part state is stored only by Nidhoggr_ChangeCompletedPartState and '
        'SceneAnimation_SetSlotState. Their calls pass constants, the initial table '
        '(sNidhoggrInitialSlotStates: 0, 0x10-0x12, 0x14) or a selector\'s counter (flags[7]/[8], '
        'reset above 5, so 0-5) plus 0x16, 0x1c, 0x22, 0x2a, 0x39 or 0x3f; none reaches 0x28, 0x29, '
        '0x30 or 0x31. docs/BUGS.md D46.',
        {}, 'nidhoggr_part_states'),
}

# DECISIONS row 22 (ledger 19): a data check that walks the cutscene starts (cutscene_starts,
# directly or through scene_message_failures) inherits the open start-variable hole r700[0x2b0]
# (see 'player cues 41 and 42' below), so its group stays a candidate until that hole is closed.
START_VARIABLE_HOLE = ('scene_message_failures', 'cutscene_starts')

# Groups whose data check passes but whose functions' addresses also occur as four-byte words in
# data the resource rule does not exclude. They are checked and printed, never counted; one becomes
# a group when a rule that a tool can check shows those words are not read as code pointers.
CANDIDATES = {
    # rereview10 (notes/rereview10_2026-12-09.md): no code path or script value reaches these,
    # but LightFixture_UpdateRouteMotion's address occurs at 08761A47, 08DD6425 and in three
    # windows of decompressed entry 087AC560. Those windows remain in the graph until their
    # readers are bounded. FallingObjectManager_ClearGlobal has its own proven map rule.
    'light fixture motion': (
        ('LightFixture_UpdateRouteMotion', 'LightFixture_UpdateFollowMotion'),
        (),
        'LightFixture_UpdateAll calls them for motion 1 and 2, which only LightFixture_ScriptCreate '
        '(`command 2E1C`) sets, for `-r` and `-t`; no 2E1C in the script image passes either. '
        'docs/BUGS.md D17.',
        {'LightFixture_UpdateAll': 2}, 'light_fixture_motion'),
    # ledger10 (notes/ledger10_2026-12-09.md), proposed by play11: no code reference; its address
    # 0800A800 occurs once, unaligned, at 08C62BEB in a run of halfword pairs the resource rule keeps.
    'homing effect global clear': (
        ('EffectManager_ClearGlobal',),
        (),
        'No call, branch or code address load names it; EffectManager_DestroyManager clears the '
        'global itself. docs/BUGS.md D21.'),
    # ledger11 (notes/ledger11_2026-12-09.md), proposed by play12. The same argument as the
    # group 'sliding door messages 2, 3 and 5'; 0801E700 occurs at 08686467 in map 4CC3's
    # compressed bytes. 0801E701 occurs at +0x1647 in decompressed map EDD6 (entry 0879ED00).
    'sliding door lock message': (
        ('SlidingDoors_Lock',),
        (),
        'SlidingDoors_UpdateController calls it for message value 4, which no `mesg 0x6d69` sends. '
        'docs/BUGS.md D22.',
        {'SlidingDoors_UpdateController': 1}, 'sliding_door_messages'),
    # ledger11, proposed by play12. The data check passes, with the hole of 'player cues 41 and
    # 42': cutscene starts from the variable r700[0x2b0] are walked only from the values their own
    # procedures assign (an out-of-range start would read past a step list).
    'screen commands 2 and 4': (
        ('SceneCommands_CreateOrbitingParticles', 'SceneCommands_FadePalette'),
        (),
        'SceneCommands_Dispatch (the only receiver of kind 7) calls them for commands 2 and 4; no '
        'cutscene step, `command DDD0` packet or C sender sends either to kind 7. docs/BUGS.md D24.',
        {'SceneCommands_Dispatch': 2}, 'screen_commands_2_4'),
    # ledger11, proposed by play12 (weak, code only): FloatingEffect_Wait enters state 5 for a
    # mode-0 effect whose player slot is empty. Single-player play never empties gPlayers[0] while
    # the manager runs (both tasks die in the same scene-change pass). The proposed link writer
    # Player_OnDestroy is installed by LinkPlayer_CreateTask, which has no ROM entry reference.
    # Independent teardown of an ordinary Player_Create task in link play remains open.
    'floating effect rise and shrink': (
        ('FloatingEffect_RiseAndShrink',),
        # Entry 5 of sFloatingEffectStateCallbacks (08604C64); FloatingEffectManager_Update loads its base.
        ((0x08604C78, 0x08604C7C),),
        'Entered only when a mode-0 floating item effect outlives its player\'s slot: single-player '
        'play cannot, link play is not ruled out. docs/BUGS.md D25.'),
    # ledger11, proposed by play13. ImpactParticleManager_Update is the update of a list-10 task,
    # and TaskSystem_RunFrame skips list 10 while any of the low four pause bits is set; every
    # store to gEnginePauseFlags sets one or clears. A same-list task can set a pause bit at
    # once (`command 6206`, ScriptUtility_SetControlFlagFromScript) while ahead of the manager.
    # The audited runner paths have no such synchronous call. Light fixtures defer the pause
    # to list 3/5, the route and fragment callbacks are zero, and LootDeposit uses its own
    # item and bee callbacks. Closure across other list-10 callback edges is still open.
    # notes/cx-step_2026-12-10.md records the reviewed tables.
    'impact particles frozen update': (
        ('ImpactParticleGroup_UpdateFrozen',),
        (),
        'ImpactParticleManager_Update calls it only while gEnginePauseFlags is nonzero, and its '
        'task list (10, pause mask 0xF) is skipped whenever a pause bit is set at the start of the '
        'list. docs/BUGS.md D26.',
        {'ImpactParticleManager_Update': 1}),
    # ledger13 (notes/ledger13_2026-12-09.md), proposed by play15. The data check passes and is
    # stronger than the two above (the receiver is kind 4, so a message must also carry the id, and
    # no ROM bytes at any offset form a message to 0x917F with one of the commands), but it keeps
    # their hole: a cutscene started from r700[0x2b0] with a value the scripts' unbounded indexed
    # writes may leave there reads its step and message pointers from arbitrary words, some of them
    # RAM addresses, which no ROM scan bounds.
    'nidhoggr duel unselected handlers': (
        ('NidhoggrDuel_UpdateIdleState', 'NidhoggrDuel_UpdateAnimationNineState',
         'NidhoggrDuel_UpdateRandomAnimationState', 'NidhoggrDuel_UpdateAnimationThreeState',
         'NidhoggrDuel_UpdateFastAnimationThreeState', 'NidhoggrDuel_UpdateIdleAction',
         'NidhoggrDuel_UpdateStateElevenAction', 'NidhoggrDuel_UpdateAnimationFourteen',
         'NidhoggrDuel_UpdateAnimationFifteen', 'NidhoggrDuel_UpdateAnimationSixteen'),
        # Entries 10-11 and 14-16 of sNidhoggrDuelRequestedStateHandlers (08604FA8) and 1-2 and
        # 5-7 of sNidhoggrDuelSpecialAnimationHandlers (08604FF0); the dispatchers load the bases.
        ((0x08604FD0, 0x08604FD8), (0x08604FE0, 0x08604FEC), (0x08604FF4, 0x08604FFC),
         (0x08605004, 0x08605010)),
        'NidhoggrDuel_ProcessMessages starts special actions 1, 2, 5, 6 and 7 only for scene '
        'commands 1, 10, 30, 31 and 32, and only those actions request states 11 and 14-16; '
        'NidhoggrDuel_Initialize starts action 1 and state 10 only for a locked actor with `-D 0`. '
        'Every `chara 917F` is named 0x917F and locked ones pass -D 2 or 3; every packet, C sender '
        'and walked cutscene message to (0x917F, kind 4) sends 0, 17 or 18. docs/BUGS.md D27.',
        {'NidhoggrDuel_Initialize': 1}, 'nidhoggr_duel_commands'),
    # Demoted from a group (notes/audit-reach-2_2026-12-07.md): the data check holds, but the
    # address of UpdateForcedDirection occurs as windows the checked resource rule no longer
    # excludes (spans some word points into stay data) and as 6 windows in decompressed terrain
    # entries (byte grids), which the closure counts as roots. wk-dead4: terrain_data_failures()
    # shows the nav-mesh section those 6 windows lie in has no reader that uses a word as code;
    # still missing (docs/BUGS.md D12): a bound that no grid, box or path reader runs into the nav
    # section, and a rule for the 19 raw windows in PCM bodies the checked rule keeps as data.
    'cell gate forced and conditional updates': (
        ('PassageBarrier_UpdateForcedDirection', 'PassageBarrier_UpdateConditionalBarrier',
         'PassageBarrier_TestForcedPassage', 'PassageBarrier_ClampPlayerEdge', 'PassageBarrier_TestTraversalMode'),
        (),
        'PassageBarrier_InitializeFromScript installs UpdatePassageBarrier when bit 0 of the gate\'s '
        '`-t` value is set (default 9) and these only otherwise; every cell gate the scripts place '
        '(`chara 71BA`) takes `-t` from its procedure\'s argument, and every call passes 17 or 9. '
        'docs/BUGS.md D12.',
        {'PassageBarrier_InitializeFromScript': 2}, 'cell_gate_flags'),
    # Data check passes; not counted because one input is not bounded yet: ten cutscene starts
    # (`command 7348`) take their first step from the script local r700[0x2b0]:t1. Every plain
    # assignment to it is a constant, and the check walks each such start from the values its own
    # procedure and the next slot assign (and 0). Missing: (1) that nothing else writes
    # gScriptLocalVariables + 0x2B0 (indexed r700 writes with a variable index, reference
    # outputs of commands, C writers), and (2) that the value live at each start is one of those
    # (it is a shared local: from the global set, cutscene 239 walks off its step list).
    # wk-dead4: cue_variable_writes() now lists every operand that may write those two bytes: 20
    # constant assignments (3-28), the 10 starts, and 31 indexed operands in 7 procedures (964,
    # 1802, 1804, 2195-2197, 2477, 6362) whose index is a variable the decoder cannot bound; C
    # touches the region only through script descriptors (LOCALS_USERS, checked). Walked from the
    # whole assigned set (no liveness), no start sends cue 41 or 42, but cutscene 239 from 14, 15,
    # 17, 18 or 28 runs off its step list. Missing: bounds for those 31 indices (a value-set
    # analysis of the index variables), and liveness that keeps 14-28 away from 239's start.
    # ledger14 (notes/ledger14_2026-12-09.md section 2b): all 31 are bounded by reading (964: the
    # `7636 -d` list, bytes to 0x55; 2195-2197 and 2477: index zeroed in the procedure, at most
    # 7 and 25 synchronous increments, bytes to 0x1e9 and 0x26b; 1802, 1804, 6362: reads). Still
    # open: (a) indexed writes in the regions below the locals (gs, backup, r708 in one block,
    # struct GameStateRamRegions), which reach locals+0x2b0 only with a large index: r708[0xe3.0]
    # indexed by the C-written s16 gs[0x5ac] (slot 962), local1 of slots 1212 and 1246, and
    # the writers indexed by an argument that some caller passes unbounded or that is also reached
    # through `-p`/`call` (call form: proc_907, 1085, 1086, 1088, 1120, 1122, 1170, 1171, 1175,
    # 1185, 1186, 1210, 1247, 1641, 3678, 4944, 4945, 10421); (b) liveness, as above.
    # cutscene_steps.py now lists the 38 open stores, including indices from the decoded
    # callback frames. See notes/cx-step_2026-12-10.md for the remaining entry and liveness gaps.
    'player cues 41 and 42': (
        ('PlayerCue_Motion17', 'PlayerCue_Motion17Variant2', 'Player_UpdateThreePhaseBaseAnimationAction'),
        (),
        'PlayerCue_Dispatch calls the two only for message commands 41 and 42; no cutscene message, '
        '`command DDD0` packet or C sender of SceneMessages_Send sends either to the player (kind 2). '
        'The animation action is installed only by the two.',
        {'PlayerCue_Dispatch': 2}, 'player_cue_motion17'),
    # ledger18 (notes/ledger18_2026-12-10.md section 2), proposed by play22. The same evidence and
    # the same hole as 'player cues 41 and 42' (the start variable r700[0x2b0]); the packet part
    # needed pairing: three packets carry `-a 25`, all to kind 5 (1844, 1977, 2482), and
    # proc_1679's two calls pass kind 5. An all-steps scan of the 240 cutscenes (every step, not
    # only the walked starts) finds no kind-2 message with command 25 (23 and 24 occur).
    'player cue aim hold': (
        ('PlayerCue_AimHold',),
        (),
        'PlayerCue_Dispatch calls it only for message command 25; no cutscene message, `command '
        'DDD0` packet (paired -k/-a) or C sender of SceneMessages_Send sends 25 to the player (kind 2).',
        {'PlayerCue_Dispatch': 1}, 'player_cue_aim_hold'),
    # ledger17, proposed by play20 (notes/ledger17_2026-12-10.md section 2); counted there. Demoted
    # in ledger 19 (DECISIONS row 22): its data check rests on scene_message_failures, whose cutscene
    # part has the start-variable hole of 'player cues 41 and 42' (an all-steps scan covers every
    # step list, not a walk off one from an unbounded r700[0x2b0]). The same rule keeps the three
    # message groups above and the Nidhoggr duel group candidates; it is enforced by test_message_groups_wait_for_the_start_variable.
    'warp circle lift': (
        ('WarpCircle_RaiseLift', 'WarpCircle_HoldLift'),
        (),
        'WarpCircle_ConsumeTriggers installs RaiseLift only for scene message command 5, and warp '
        'circles register receiver kind 10. No C sender of SceneMessages_Send, `command DDD0` packet '
        '(-k is 2, 4 or 5, procedure 1678\'s argument included) or cutscene step sends command 5 to '
        'kind 10. HoldLift is installed only by RaiseLift. docs/BUGS.md D42.',
        {'WarpCircle_ConsumeTriggers': 1}, 'warp_circle_no_raise'),
    # ledger22, proposed by play28: a candidate. Its one reference is the registration in
    # Nidhoggr_InitParts; the argument is about a runtime flag (bit 0 set at registration, never
    # cleared, skipped by every finder whose target reaches PlayerGrab_Hit), and no ROM check yet
    # bounds the indirect calls through the interworking veneer that could reach `onTarget`.
    'nidhoggr part grab callback': (
        ('Nidhoggr_ApplyPartDamage',),
        (),
        'Nidhoggr_InitParts registers it as each part\'s `onTarget` and sets target flag bit 0, which '
        'no write clears; Player_FindNearestVisibleTarget (the grab), Player_SelectNearestMotionTarget '
        'and TargetRegistry_FindById skip bit 0, and TargetRegistry_FindNearestInCone has no caller. '
        'docs/BUGS.md D47.',
        {'Nidhoggr_InitParts': 1}),
}

BRANCH = re.compile(r'^\s*(?:blx?|b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?)\s+(\w+)(?:\s|$)')
POOL = re.compile(r'^\s*ldr\s+\w+,\s*_([0-9A-F]{8})\s+@ =')
LITERAL = re.compile(r'@ =(0x[0-9A-Fa-f]+|\w+)')


def _bodies(functions):
    """Each function's [start, end) in ROM: to the next function symbol."""
    starts = sorted(a for a in functions if ROM <= a < 0x0A000000)
    return {a: (a, b) for a, b in zip(starts, starts[1:] + [starts[-1] + 4])}


def _words(rom, value):
    needle, hits, i = struct.pack('<I', value), [], -1
    while (i := rom.find(needle, i + 1)) >= 0:
        hits.append(ROM + i)
    return hits


def function_lines(name, path=Path('gen/code.s')):
    """The instruction lines of one function in the generated disassembly."""
    lines, inside = [], False
    for line in path.read_text().splitlines():
        if re.match(r'\s*(?:thumb|arm|non_word_aligned_thumb)_func_start\s', line):
            if inside:
                break
            inside = line.split()[-1] == name
        elif inside and line.startswith('\t') and not line.strip().startswith('.'):
            lines.append(line.strip())
    return lines


def option_values(rom, key, option):
    """(values, failures): every value the `option` keyword of `chara KEY` / `command KEY` takes in
    the script image. A constant counts as itself, a missing option as None, and `argN` as the
    N-th argument of every call of the holding procedure, each of which must be a constant; the
    procedure's id may appear nowhere else in the image (no `-p`, no variable call)."""
    # Procedure slots, and the main block (pid None), whose calls count like any other.
    lines = [(int(label.split()[-1]) if label.startswith('proc') else None, text)
             for label, block in script_blocks(rom) for _, text in block]
    values, failures, holders = [], [], {}
    for pid, text in lines:
        for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(9906|B745) (0x[0-9a-f]+)([^;}]*)', text):
            if int(match[2], 16) != key:
                continue
            tokens = match[3].split()
            if f'{option}:' not in tokens:
                values.append(None)
                continue
            value = tokens[tokens.index(f'{option}:') + 1]
            if re.fullmatch(r'-?\d+|0x[0-9a-f]+', value):
                values.append(int(value, 0))
            elif re.fullmatch(r'arg\d+', value) and pid is not None:
                holders.setdefault(pid + 1, set()).add(int(value[3:]))   # calls use slot + 1
            else:
                failures.append(f'proc slot {pid}: {text.strip()}')
    for proc, arguments in holders.items():
        for pid, text in lines:
            for call in re.finditer(rf'\bproc_{proc} ([^;}}]*)', text):
                tokens = call[1].split()
                for n in arguments:
                    token = tokens[n - 1] if n <= len(tokens) else '<end>'
                    if re.fullmatch(r'-?\d+|0x[0-9a-f]+', token):
                        values.append(int(token, 0))
                    else:
                        failures.append(f'slot {pid} passes {token} as arg{n} of proc_{proc}')
            rest = re.sub(rf'\bproc_{proc}\b', '', text)
            if re.search(rf'(?<![\w#]){proc}(?!\w)|(?<!\w){proc:#x}(?!\w)', rest):
                failures.append(f'procedure {proc} named outside a call in slot {pid}: {text.strip()}')
    return values, failures


def _cell_gate_flags(rom):
    values, failures = option_values(rom, 0x71BA, 't')
    if not values:
        failures.append('no cell gate found in the script image')
    failures += [f'cell gate with -t {v}' for v in values if v is not None and not v & 1]
    return failures


def _collection_book_page_flag(rom, path=Path('gen/code.s')):
    lines = function_lines('CollectionBook_UpdateMenu', path)
    failures = []
    writes = [i for i, line in enumerate(lines) if re.match(r'\w+\s+r8,', line)]
    for i in writes:
        source = lines[i].split(',')[1].strip()
        if lines[i - 1] not in (f'movs {source}, #0', f'pop {{{source}}}'):
            failures.append(f'r8 written by {lines[i]} after {lines[i - 1]}')
        if lines[i - 1].startswith('pop') and not any(line.startswith('pop') and 'pc' in line or line.startswith('bx')
                                                       for line in lines[i + 1:i + 4]):
            failures.append(f'r8 restored before the end: {lines[i]}')
    calls = [i for i, line in enumerate(lines) if line == 'bl CollectionBook_RefreshPage']
    for i in calls:
        if lines[i - 4:i - 1] != ['mov r5, r8', 'cmp r5, #0', lines[i - 2]] or not lines[i - 2].startswith('beq'):
            failures.append(f'RefreshPage call not behind r8: {lines[i - 4:i]}')
    if len(calls) != 1 or len(writes) != 2:
        failures.append(f'{len(calls)} calls and {len(writes)} writes of r8, expected 1 and 2')
    return failures


# --- Player cues 41 and 42 (PlayerCue_Dispatch's cases for PlayerCue_Motion17 and its variant) ---
#
# A player cue is a scene message (`u16 receiver, u8 receiver kind, u8 trigger, u16 0, u8 command,
# u8 count, s16 args[]`) of receiver kind 2. Messages reach a receiver's queue only through
# SceneMessages_Enqueue, called by SceneMessages_Update (the cutscene table gEventBytecodePtrs,
# scene `d` and first step `c` of `command 7348`) and SceneMessages_Send. The C senders of
# SceneMessages_Send are reviewed below; Packet_QueueFromScript is `command DDD0` (`-a` command).

CUE_COMMANDS = (41, 42)
CUTSCENE_TABLE = 0x08E8755C
CUTSCENE_START, PACKET_COMMAND = 0x7348, 0xDDD0
# Every caller of SceneMessages_Send, and what it sends. 'r1': the command is the r1 argument of
# each call of that function, a constant at every call site; 'kind': the receiver-kind byte
# (packet + 2) it stores is a constant other than 2; 'script': `command DDD0`; 'uncalled': no
# reference to it anywhere.
CUE_SENDERS = {'ResultMenu_SendCommand': 'r1', 'NidhoggrDuel_RequestLinkedActorState': 'kind',
               'NidhoggrDuel_NotifyLinkedActorLatePhase': 'kind', 'CoffinBike_StopWithMessage': 'kind',
               'Packet_QueueFromScript': 'script', 'Player_SendSceneMessage': 'uncalled'}


def _code_functions(path):
    """{function: [instruction or label lines]} of gen/code.s, labels kept (`_0801C1E8:`)."""
    out, current = {}, None
    for line in path.read_text().splitlines() if path.exists() else ():
        if match := re.match(r'^(\w+): @ 0x', line):
            if not line.startswith('_'):
                current = match[1]
                out[current] = []
                continue
        if current is None:
            continue
        if re.fullmatch(r'_[0-9A-F]{8}:\s*', line):     # a code label (pool words and tables are data)
            out[current].append(line.split()[0])
        elif line.startswith('\t') and not line.strip().startswith('.'):
            out[current].append(line.strip())
    return out


def _constant_in(lines, i, register):
    """The constant `movs REG, #K` that last sets REG before line i in the same block, or None."""
    for line in reversed(lines[:i]):
        if line.endswith(':') or line.startswith(('b ', 'bl ', 'bx ', 'pop')):
            return None
        if re.match(rf'\w+\s+{register},', line):
            match = re.fullmatch(rf'movs {register}, #(0x[0-9a-f]+|\d+)', line)
            return int(match[1], 0) if match else None
    return None


def cutscene_messages(rom, table, scene, first):
    """(messages [(address, kind, command)], failures) of one cutscene from step `first` on: steps
    until a null step pointer, each a null-terminated list of message pointers (any other word fails)."""
    def word(address):
        return struct.unpack_from('<I', rom, address - ROM)[0] if ROM <= address <= ROM + len(rom) - 4 else None

    def pointer(value):
        return value is not None and ROM <= value < ROM + len(rom) - 8

    steps = word(table + 4 * scene)
    if steps == 0:
        return [], []
    if not pointer(steps):
        return [], [f'cutscene {scene}: entry {steps} is not a ROM pointer']
    messages, failures, step = [], [], first
    while (list_ := word(steps + 4 * step)) != 0:
        if not pointer(list_):
            return messages, failures + [f'cutscene {scene} step {step}: {list_} is not a message list']
        k = 0
        while (message := word(list_ + 4 * k)) != 0:
            if not pointer(message):
                return messages, failures + [f'cutscene {scene} step {step}: message {message} is not a pointer']
            messages.append((message, rom[message - ROM + 2], rom[message - ROM + 6]))
            k += 1
        step += 1
    return messages, failures


def _script_assignments(rom, variable):
    """({block label: [constants]}, failures): every value a script line `VARIABLE = K` assigns, by
    procedure; any other use of the variable but a cutscene start's `c:` fails (an unbounded write)."""
    values, failures = {}, []
    for label, lines in script_blocks(rom):
        for _, text in lines:
            if variable not in text:
                continue
            match = re.fullmatch(rf'\s*{re.escape(variable)} = (-?\d+|0x[0-9a-f]+)\s*', text)
            if match:
                values.setdefault(label, []).append(int(match[1], 0))
            elif not re.search(rf'cmd_B745 0x{CUTSCENE_START:x} d: \d+ c: {re.escape(variable)} ', text):
                failures.append(f'{label}: {text.strip()}')
    return values, failures


# --- Writes to the cutscene start variable r700[0x2b0] (wk-dead4) ---------------------------------
#
# Script variables live in three regions; `r700[OFF]:tT` is byte OFF of the local region
# (gScriptLocalVariables, the pointer at 0x02000700). Types (Script_WriteTypedVariable): 1 and 6
# are s16, 2 and 3 bytes, 4 one bit (bit number in the descriptor), 8 three bytes, 9 a word; an
# indexed operand `r700[OFF]:tT(COUNT,INDEX)` writes element INDEX (the VM does not check COUNT).

CUE_VARIABLE = (0x2B0, 0x2B2)       # r700[0x2b0]:t1, an s16
LOCALS_POINTER = 0x02000700
_TYPE_SIZE = {'1': 2, '6': 2, '2': 1, '3': 1, '8': 3, '9': 4}
# Functions that load gScriptLocalVariables: each writes only through a script descriptor, or
# clears the region (read by hand from src/script/script_virtual_machine.c).
LOCALS_USERS = {
    'GameState_SelectRamBase': 'sets the pointer',
    'Script_ClearLocalVariables': 'Memory_Clear of the region: zero',
    'Script_DecodeVariableValue': 'reads a script operand',
    'Script_AssignVariableOperand': 'writes a script operand (its descriptor and index)',
    'Script_WriteReferenceValue': 'writes a script reference operand',
    'Script_ReadReferenceValue': 'reads a script reference operand',
}


def _operands(text):
    """(start, operand text) of every r700 operand in a script line, indexed ones with their
    (count, index) part (nested parentheses allowed)."""
    out = []
    for m in re.finditer(r'r700\[(0x[0-9a-f]+)(?:\.(\d+))?\]:t(\d+)', text):
        end = m.end()
        if end < len(text) and text[end] == '(':
            depth = 0
            for k in range(end, len(text)):
                depth += {'(': 1, ')': -1}.get(text[k], 0)
                if depth == 0:
                    end = k + 1
                    break
        out.append((m.start(), text[m.start():end], int(m[1], 16), m[2], m[3], text[m.end():end]))
    return out


def _covers(offset, bit, kind, index, lo=CUE_VARIABLE[0], hi=CUE_VARIABLE[1]):
    """True if a write to this operand may change a byte in [lo, hi)."""
    if kind == '4':
        first = offset + int(bit or 0) // 8
        size, stride = 1, 0
    else:
        first, size = offset, _TYPE_SIZE.get(kind, 4)
        stride = size
    if not index:
        return first < hi and first + size > lo
    parts = index[1:-1].split(',', 1)
    value = parts[1].strip() if len(parts) == 2 else ''
    if re.fullmatch(r'-?\d+', value):
        if kind == '4':
            first = offset + (int(bit or 0) + int(value)) // 8
        else:
            first = offset + int(value) * stride
        return first < hi and first + size > lo
    return True     # an index the decoder cannot bound: any element


def cue_variable_writes(rom, path=Path('gen/code.s')):
    """({'assign': [(block, value)], 'start': n, 'other': [(block, text)]}, failures): every script
    line that may write a byte of r700[0x2b0..0x2b1], and the C users of the local region.
    An operand counts as written wherever it appears outside a parenthesized expression (a
    command may take it as a reference output), or as the target of `=` anywhere."""
    found = {'assign': [], 'start': 0, 'other': []}
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for start, operand, offset, bit, kind, index in _operands(text):
                if not _covers(offset, bit, kind, index):
                    continue
                before, after = text[:start], text[start + len(operand):]
                statement = re.split(r'[{;]', before)[-1]       # this statement, up to the operand
                depth = statement.count('(') - statement.count(')')
                assigned = re.match(r'\s*=(?!=)', after) is not None
                if operand == 'r700[0x2b0]:t1' and assigned and depth == 0 and \
                        (m := re.fullmatch(r'\s*= (-?\d+|0x[0-9a-f]+)\s*', after)):
                    found['assign'].append((label, int(m[1], 0)))
                elif operand == 'r700[0x2b0]:t1' and re.search(rf'cmd_B745 0x{CUTSCENE_START:x} d: \d+ c: $', before):
                    found['start'] += 1
                elif assigned or (depth == 0 and not re.search(r'(?<![=!<>])=(?!=)', statement)):
                    found['other'].append((label, text.strip()))
    failures = []
    if not path.exists():
        return found, failures
    code = _code_functions(path)
    users = {f for f, lines in code.items() if any(f'@ =0x{LOCALS_POINTER:08X}' in line for line in lines)}
    failures += [f'{f} loads gScriptLocalVariables (not reviewed)' for f in sorted(users - set(LOCALS_USERS))]
    failures += [f'{f} no longer loads gScriptLocalVariables' for f in sorted(set(LOCALS_USERS) - users) if f in code]
    return found, failures


def cue_global_walk(rom, values):
    """[(scene, first step, problems, cue messages)] for every cutscene started from the variable,
    walked from every value in `values` (the global write set): no liveness assumed."""
    out = []
    scenes = set()
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for m in re.finditer(rf'cmd_(?:9906|B745) 0x{CUTSCENE_START:x} d: (\d+) c: r700\[0x2b0\]:t1', text):
                scenes.add(int(m[1]))
    for scene in sorted(scenes):
        for first in sorted(values):
            messages, problems = cutscene_messages(rom, CUTSCENE_TABLE, scene, first)
            cues = [(a, c) for a, kind, c in messages if kind == 2 and c in CUE_COMMANDS]
            if problems or cues:
                out.append((scene, first, problems, cues))
    return sorted(scenes), out


def _callers(code, name):
    return {f for f, lines in code.items() for line in lines
            if re.fullmatch(rf'(?:b|bl)\s+{name}', line) or re.search(rf'@ ={name}\b', line)}


def scene_message_failures(rom, receiver, commands, code, noun='command'):
    """Failures unless no scene message to receiver kind `receiver` carries a command in
    `commands`: (1) the reviewed C senders (CUE_SENDERS) are the only paths into
    SceneMessages_Enqueue besides the cutscene steps of SceneMessages_Update; (2) no `command DDD0`
    packet can go to that kind with one of the commands; (3) no cutscene step a `command 7348`
    starts from (the variable r700[0x2b0] walked from the values its own procedure and the next
    slot assign, and 0: CANDIDATES notes why that is not yet a proof) sends one."""
    failures = []
    # 1. The only enqueuers: SceneMessages_Update and SceneMessages_Send; Send's callers are reviewed.
    if (found := _callers(code, 'SceneMessages_Enqueue')) != {'SceneMessages_Update', 'SceneMessages_Send'}:
        failures.append(f'SceneMessages_Enqueue referenced by {sorted(found)}')
    if (found := _callers(code, 'SceneMessages_Send')) != set(CUE_SENDERS) - {'Player_SendSceneMessage'} | (
            {'Player_SendSceneMessage'} & set(code)):
        failures.append(f'SceneMessages_Send referenced by {sorted(found)}')
    for sender, rule in CUE_SENDERS.items():
        lines = code.get(sender, [])
        if rule == 'r1':
            calls = [(f, i) for f, ls in code.items() for i, line in enumerate(ls) if line == f'bl {sender}']
            if _callers(code, sender) != {f for f, _ in calls} or not calls:
                failures.append(f'{sender} referenced other than by bl: {sorted(_callers(code, sender))}')
            for f, i in calls:
                value = _constant_in(code[f], i, 'r1')
                if value is None or value in commands:
                    failures.append(f'{f} calls {sender} with command {value}')
        elif rule == 'kind':
            stores = [i for i, line in enumerate(lines) if re.fullmatch(r'strb (r\d), \[r\d, #2\]', line)]
            if len(stores) != 1:
                failures.append(f'{sender}: {len(stores)} receiver-kind stores, expected 1')
            for i in stores:
                value = _constant_in(lines, i, lines[i].split()[1].rstrip(','))
                if value is None or value == receiver:
                    failures.append(f'{sender} sends to receiver kind {value}')
        elif rule == 'uncalled' and sender in code:
            if _callers(code, sender):
                failures.append(f'{sender} referenced by {sorted(_callers(code, sender))}')
    # 2. `command DDD0` (Packet_QueueFromScript): it fails only if one packet may go to this
    # receiver kind (`-k` equal to it, or absent) with one of the commands (ledger18: paired per
    # packet, an `argN` operand per call of its procedure; a procedure that holds both takes
    # them from the same call).
    pairs, problems = packet_pairs(rom)
    failures += [f'command DDD0: {p}' for p in dict.fromkeys(problems)]
    failures += [f'command DDD0 sends command {a} to kind {k}' for k, a in pairs
                 if (k is None or k == receiver) and a in commands]
    # 3. Cutscenes.
    pairs, problems = cutscene_starts(rom)
    failures += problems
    for scene, first in sorted(pairs):
        messages, problems = cutscene_messages(rom, CUTSCENE_TABLE, scene, first)
        failures += [f'{p} (from step {first})' for p in problems]
        failures += [f'cutscene {scene} message {a:08X} sends {noun} {c}'
                     for a, kind, c in messages if kind == receiver and c in commands]
    return failures


def packet_pairs(rom, key=PACKET_COMMAND, options=('k', 'a')):
    """(pairs, failures): the (`-k`, `-a`) values of every `command DDD0` in the script image, one
    pair per packet site, or per call of the holding procedure when an operand is `argN` (each
    call must pass constants; the procedure's id may appear nowhere but in calls). A missing
    option is None."""
    lines = [(int(label.split()[-1]) if label.startswith('proc') else None, text)
             for label, block in script_blocks(rom) for _, text in block]
    pairs, failures = [], []
    constant = re.compile(r'-?\d+|0x[0-9a-f]+')
    for pid, text in lines:
        for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(9906|B745) (0x[0-9a-f]+)([^;}]*)', text):
            if int(match[2], 16) != key:
                continue
            tokens = match[3].split()
            operands = [tokens[tokens.index(f'{o}:') + 1] if f'{o}:' in tokens else None for o in options]
            if all(v is None or constant.fullmatch(v) for v in operands):
                pairs.append(tuple(None if v is None else int(v, 0) for v in operands))
                continue
            if pid is None or not all(v is None or constant.fullmatch(v) or re.fullmatch(r'arg\d+', v)
                                      for v in operands):
                failures.append(f'proc slot {pid}: {text.strip()}')
                continue
            proc = pid + 1                     # calls use slot + 1
            for caller, other in lines:
                for call in re.finditer(rf'\bproc_{proc} ([^;}}]*)', other):
                    arguments = call[1].split()
                    values = []
                    for v in operands:
                        if v is not None and v.startswith('arg'):
                            n = int(v[3:])
                            v = arguments[n - 1] if n <= len(arguments) else '<end>'
                            if not constant.fullmatch(v):
                                failures.append(f'slot {caller} passes {v} to proc_{proc}')
                                break
                        values.append(None if v is None else int(v, 0))
                    else:
                        pairs.append(tuple(values))
                rest = re.sub(rf'\bproc_{proc}\b', '', other)
                if re.search(rf'(?<![\w#]){proc}(?!\w)|(?<!\w){proc:#x}(?!\w)', rest):
                    failures.append(f'procedure {proc} named outside a call in slot {caller}: {other.strip()}')
    return pairs, failures


def cutscene_starts(rom):
    """({(scene, first step)}, failures): every `command 7348` names a constant scene `d` and a
    constant first step `c`, or the variable r700[0x2b0], walked from every value the starting
    procedure and the next slot assign it and 0 (cleared); CANDIDATES notes why that is not yet a
    proof."""
    failures = []
    variable = 'r700[0x2b0]:t1'
    assigned, problems = _script_assignments(rom, variable)
    failures += [f'{variable}: {p}' for p in problems]
    pairs = set()
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(?:9906|B745) 0x7348([^;}]*)', text):
                tokens = match[1].split()
                scene, first = (tokens[tokens.index(f'{o}:') + 1] if f'{o}:' in tokens else None for o in 'dc')
                if not (scene and scene.isdigit()) or not (first and first.isdigit() or first == variable):
                    failures.append(f'{label}: cutscene start not constant: {text.strip()}')
                    continue
                # The variable: 0, or a value the starting procedure or the next slot assigns
                # (each such start's case procedure); CANDIDATES notes why this is not yet a proof.
                after = f'proc slot {int(label.split()[-1]) + 1}' if label.startswith('proc') else label
                local = set(assigned.get(label, [])) | set(assigned.get(after, [])) | {0}
                for start in ([int(first)] if first.isdigit() else sorted(local)):
                    pairs.add((int(scene), start))
    if not pairs:
        failures.append('no cutscene start found in the script image')
    return pairs, failures


def switch_case_failures(rom, code, dispatcher, cases):
    """Failures unless each callee of `cases` ({callee: case}) is called once in `dispatcher`, in a
    block that only its own entry of the jump table on the command byte (message + 6) names (no
    fallthrough into it, no other case sharing it)."""
    failures = []
    lines = code.get(dispatcher, [])
    # The outer switch: the command byte (message + 6) bounded, then the first jump table.
    switch = [i for i in range(1, len(lines)) if re.fullmatch(r'ldrb r0, \[r\d, #6\]', lines[i - 1])
              and re.fullmatch(r'cmp r0, #(0x[0-9a-f]+|\d+)', lines[i])]
    tables = [(i, int(m[1], 16)) for i, line in enumerate(lines) if (m := re.search(r'@ =_([0-9A-F]{8})$', line))]
    if len(switch) != 1 or not tables or tables[0][0] < switch[0]:
        return [f'{dispatcher}: no switch on the command byte found']
    bound = int(lines[switch[0]].split('#')[1], 0)
    entries = struct.unpack_from(f'<{bound + 1}I', rom, tables[0][1] - ROM)
    for callee, case in cases.items():
        if case > bound:
            failures.append(f'{dispatcher}: case {case} past the bound {bound}')
            continue
        calls = [i for i, line in enumerate(lines) if line == f'bl {callee}']
        label = f'_{entries[case]:08X}:'
        start = lines.index(label) if label in lines else None
        others = [k for k, c in enumerate(entries) if c == entries[case] and k != case]
        named = [line for line in lines if line.split()[-1] == label[:-1] and not line.endswith(':')]
        if len(calls) != 1 or start is None or others or named or \
                any(line.endswith(':') for line in lines[start + 1:calls[0]]) or \
                not re.match(r'(?:b|pop|bx|mov pc)\b', lines[start - 1]):
            failures.append(f'{dispatcher}: {callee} not only behind case {case}')
    return failures


def _player_cue_motion17(rom, path=Path('gen/code.s')):
    code = _code_functions(path)
    # PlayerCue_Dispatch reaches the two calls only through jump-table cases 41 and 42.
    return (scene_message_failures(rom, 2, CUE_COMMANDS, code, 'player cue') +
            switch_case_failures(rom, code, 'PlayerCue_Dispatch',
                                 dict(zip(('PlayerCue_Motion17', 'PlayerCue_Motion17Variant2'), CUE_COMMANDS))))


# Screen commands 2 and 4 of SceneCommands_Dispatch (the receiver kind 7 task, ledger11).
SCREEN_COMMANDS = {'SceneCommands_CreateOrbitingParticles': 2, 'SceneCommands_FadePalette': 4}


def _screen_commands_2_4(rom, path=Path('gen/code.s')):
    code = _code_functions(path)
    # Only SceneCommands_TaskInit registers a receiver of kind 7 (r2 of each registration).
    registrations = sorted(f for f, ls in code.items() for i, line in enumerate(ls)
                           if line == 'bl SceneMessages_RegisterReceiver' and _constant_in(ls, i, 'r2') in (None, 7))
    failures = [] if registrations == ['SceneCommands_TaskInit'] else [f'kind-7 registrations: {registrations}']
    return (failures + scene_message_failures(rom, 7, tuple(SCREEN_COMMANDS.values()), code, 'screen command') +
            switch_case_failures(rom, code, 'SceneCommands_Dispatch', SCREEN_COMMANDS))


# Sliding doors controller messages (ledger11): SlidingDoors_UpdateController reads the queued
# messages to its chara name (SlidingDoors_Init stores the creator's first argument, which
# Script_CreateActorFromRegistry passes as the `chara` name); value 0 or 1 first selects
# BeginActivation or BeginDeactivation, 2-5 SetActive, SetInactive, Lock and Unlock.
SLIDING_DOORS_KEY = 0x6D69
SLIDING_DOORS_MESSAGES = (0, 1)
SEND_MESSAGE_COMMAND = 0x22FF        # `mesg`: Script_SendMessage
SCENE_EFFECT_MESSAGE = 0x382F        # the id scene_effect_queue.c posts


def _sliding_door_messages(rom, path=Path('gen/code.s')):
    code = _code_functions(path)
    failures, names, sends = [], set(), []
    constant = re.compile(r'0x[0-9a-f]+|\d+')
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(9906|B745|22FF) ([^\s;}]+)([^;}]*)', text):
                if match[1] == '22FF':
                    sends.append((label, match[2], match[3].split()))
                elif constant.fullmatch(match[2]) and int(match[2], 0) == SLIDING_DOORS_KEY:
                    name = match[3].split()[0] if match[1] == '9906' and match[3].split() else ''
                    if constant.fullmatch(name):
                        names.add(int(name, 0))
                    else:
                        failures.append(f'{label}: controller without a constant name: {text.strip()}')
    if not names:
        failures.append('no sliding doors controller in the script image')
    if SCENE_EFFECT_MESSAGE in names:
        failures.append('a controller is named 0x382F, the scene effect queue message id')
    for label, target, values in sends:
        if not constant.fullmatch(target):
            failures.append(f'{label}: mesg target not constant: {target}')
        elif int(target, 0) in names:
            first = values[0] if values else '<none>'
            if not constant.fullmatch(first) or int(first, 0) not in SLIDING_DOORS_MESSAGES:
                failures.append(f'{label}: mesg {target} sends {first}')
    # The message queue's posters: the `mesg` command and the scene effect queue (id 0x382F).
    posters = _callers(code, 'MessageQueue_PostMessage')
    expected = {'Script_SendMessage', 'SceneEffectQueue_PostTypeZeroMessage',
                'SceneEffectQueue_PostTypeOneMessage', 'SceneEffectQueue_PostTypeThreeMessage'}
    if posters != expected:
        failures.append(f'MessageQueue_PostMessage referenced by {sorted(posters)}')
    rows = [base + 8 * k for base, count in COMMAND_TABLES for k in range(count)
            if struct.unpack_from('<I', rom, base + 8 * k - ROM)[0] == SEND_MESSAGE_COMMAND]
    if len(rows) != 1:
        failures.append(f'command {SEND_MESSAGE_COMMAND:04X} rows: {[f"{r:08X}" for r in rows]}')
    send = [f for f in _entry_failures(rom, 'Script_SendMessage')
            if not any(f.endswith(f'at {row + 4:08X} outside the script registry') for row in rows)]
    return failures + send + _entry_failures(rom, 'SlidingDoors_CreateController', key=SLIDING_DOORS_KEY)


# NidhoggrDuel scene commands (ledger13, proposed by play15). NidhoggrDuel_Initialize registers the
# actor's message receiver through SceneActors_Initialize: id = the `chara` name, kind 4 (shared by
# every scene actor, so a message must also carry the id). NidhoggrDuel_ProcessMessages starts
# special actions 1, 2, 5, 6 and 7 (IdleAction, StateElevenAction, AnimationFourteen, Fifteen and
# Sixteen) only for message commands 1, 10, 30, 31 and 32; for a locked actor (`-i` nonzero)
# NidhoggrDuel_Initialize starts action 1 and state 10 (IdleState) only for `-D 0`.
NIDHOGGR_DUEL_KEY = 0x917F
NIDHOGGR_DUEL_COMMANDS = (1, 10, 30, 31, 32)
SCENE_ACTOR_RECEIVER = 4
SCENE_ID_SLOT = 1153                 # proc_1154: a character number -> its scene id (`return (local1)`)
# Senders of SceneMessages_Send whose receiver kind is not a constant store in the sender itself,
# reviewed: {sender: why it never reaches a kind-4 receiver}.
NIDHOGGR_REVIEWED_SENDERS = {
    'ResultMenu_SendCommand': 'sends to (menu->receiverId, menu->receiverKind); ResultMenu_ReadScript, '
                              'the only writer of receiverKind, stores 5',
}
_CONSTANT = re.compile(r'-?\d+|0x[0-9a-f]+')


def _scene_id_values(blocks):
    """(values, failures): every scene id proc_1154 can return: its slot must be one switch on arg1
    (`cmd_4A6F`, cases `c:` and default `d:`) whose cases each assign a constant to local1, then
    `return (local1)` (`cmd_CD3A`)."""
    lines = dict(blocks).get(f'proc slot {SCENE_ID_SLOT}', [])
    values, failures = set(), []
    for _, text in lines:
        text = text.strip()
        if m := re.fullmatch(r'local1 = (0x[0-9a-f]+|\d+)', text):
            values.add(int(m[1], 0))
        elif not re.fullmatch(r'cmd_4A6F \(arg1\)|c: -?\d+ \{|d: \{|\}|cmd_CD3A \(local1\)', text):
            failures.append(f'proc slot {SCENE_ID_SLOT}: {text}')
    if not values:
        failures.append(f'proc slot {SCENE_ID_SLOT}: no scene id found')
    return values, failures


def _packet_values(blocks, label, lines, token, scene_ids):
    """The set of values a DDD0 operand may take, or None if not bounded: a constant; an absent
    option (0); `argN` from every call of the holding procedure (constants only, and the
    procedure named nowhere else); `localN` assigned only from `{ proc_1154 ... }` (a scene id)."""
    if token is None:
        return {0}
    if _CONSTANT.fullmatch(token):
        return {int(token, 0)}
    if m := re.fullmatch(r'arg(\d+)', token):
        if not label.startswith('proc slot '):
            return None
        proc, n, values = int(label.split()[-1]) + 1, int(m[1]), set()
        for _, block in blocks:
            for _, text in block:
                for call in re.finditer(rf'\bproc_{proc} ([^;}}]*)', text):
                    args = call[1].split()
                    if n > len(args) or not _CONSTANT.fullmatch(args[n - 1]):
                        return None
                    values.add(int(args[n - 1], 0))
                rest = re.sub(rf'\bproc_{proc}\b', '', text)
                if re.search(rf'(?<![\w#]){proc}(?!\w)|(?<!\w){proc:#x}(?!\w)', rest):
                    return None
        return values
    if re.fullmatch(r'local\d+', token):
        writes = [text.strip() for _, text in lines if re.match(rf'\s*{token} =', text)]
        if writes and all(re.fullmatch(rf'{token} = \{{ proc_{SCENE_ID_SLOT + 1} [^}}]*\}}', w) for w in writes):
            return scene_ids
    return None


def _nidhoggr_duel_commands(rom, path=Path('gen/code.s')):
    code = _code_functions(path)
    commands = set(NIDHOGGR_DUEL_COMMANDS)
    blocks = script_blocks(rom)
    failures, names = [], set()
    # The actors: every `chara`/`command 917F` names a constant receiver id, and a locked one
    # (`-i` not 0) a constant `-D` other than 0.
    for label, lines in blocks:
        for _, text in lines:
            for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(9906|B745) (0x[0-9a-f]+)([^;}]*)', text):
                if int(match[2], 16) != NIDHOGGR_DUEL_KEY:
                    continue
                tokens = match[3].split()
                option = {o: tokens[tokens.index(f'{o}:') + 1] if f'{o}:' in tokens else None for o in 'iD'}
                name = tokens[0] if match[1] == '9906' and tokens else None
                if name is None or not _CONSTANT.fullmatch(name):
                    failures.append(f'{label}: NidhoggrDuel without a constant name: {text.strip()}')
                    continue
                names.add(int(name, 0))
                locked = option['i']
                if locked is not None and (not _CONSTANT.fullmatch(locked) or int(locked, 0)):
                    if option['D'] is None or not _CONSTANT.fullmatch(option['D']) or not int(option['D'], 0):
                        failures.append(f'{label}: locked NidhoggrDuel with -D {option["D"]}: {text.strip()}')
    if not names:
        failures.append('no NidhoggrDuel in the script image')
    # `command DDD0` (Packet_QueueFromScript: -n id, -k kind, -a command), line by line.
    scene_ids, problems = _scene_id_values(blocks)
    failures += problems
    if scene_ids & names:
        failures.append(f'proc_{SCENE_ID_SLOT + 1} returns a NidhoggrDuel id')
    for label, lines in blocks:
        for _, text in lines:
            for match in re.finditer(r'(?:^|(?<=\{ )|(?<=; ))cmd_(?:9906|B745) 0xddd0([^;}]*)', text):
                tokens = match[1].split()
                value = {o: _packet_values(blocks, label, lines,
                                           tokens[tokens.index(f'{o}:') + 1] if f'{o}:' in tokens else None,
                                           scene_ids) for o in 'nka'}
                if (value['k'] is None or SCENE_ACTOR_RECEIVER in value['k']) and \
                        (value['n'] is None or value['n'] & names) and \
                        (value['a'] is None or value['a'] & commands):
                    failures.append(f'{label}: DDD0 may send a NidhoggrDuel command: {text.strip()}')
    # C senders: SceneMessages_Enqueue only from SceneMessages_Update and Send; each caller of Send
    # stores a constant receiver kind other than 4 or a constant command outside the set, or is reviewed.
    if (found := _callers(code, 'SceneMessages_Enqueue')) != {'SceneMessages_Update', 'SceneMessages_Send'}:
        failures.append(f'SceneMessages_Enqueue referenced by {sorted(found)}')
    for sender in sorted(_callers(code, 'SceneMessages_Send')):
        if sender in NIDHOGGR_REVIEWED_SENDERS or sender == 'Packet_QueueFromScript':
            continue
        lines = code[sender]
        kinds = [_constant_in(lines, i, line.split()[1].rstrip(',')) for i, line in enumerate(lines)
                 if re.fullmatch(r'strb (r\d), \[r\d, #2\]', line)]
        sent = [_constant_in(lines, i, line.split()[1].rstrip(',')) for i, line in enumerate(lines)
                if re.fullmatch(r'strb (r\d), \[r\d, #6\]', line)]
        if len(kinds) == 1 and kinds[0] is not None and kinds[0] != SCENE_ACTOR_RECEIVER:
            continue
        if len(sent) == 1 and sent[0] is not None and sent[0] not in commands:
            continue
        failures.append(f'{sender} may send a NidhoggrDuel command (kinds {kinds}, commands {sent})')
    for sender in sorted(set(NIDHOGGR_REVIEWED_SENDERS) - _callers(code, 'SceneMessages_Send')):
        failures.append(f'{sender} no longer calls SceneMessages_Send (review stale)')
    # Cutscenes: the walked starts, and every ROM byte offset that could be such a message at all.
    pairs, problems = cutscene_starts(rom)
    failures += problems
    for scene, first in sorted(pairs):
        messages, problems = cutscene_messages(rom, CUTSCENE_TABLE, scene, first)
        failures += [f'{p} (from step {first})' for p in problems]
        failures += [f'cutscene {scene} message {a:08X} sends NidhoggrDuel command {c}'
                     for a, kind, c in messages if kind == SCENE_ACTOR_RECEIVER and c in commands and
                     struct.unpack_from('<H', rom, a - ROM)[0] in names]
    for name in names:
        needle, i = struct.pack('<HB', name, SCENE_ACTOR_RECEIVER), -1
        while (i := rom.find(needle, i + 1)) >= 0:
            if i + 6 < len(rom) and rom[i + 6] in commands:
                failures.append(f'ROM bytes at {ROM + i:08X} form a message to {name:04X} with command {rom[i + 6]}')
    return failures + _entry_failures(rom, 'NidhoggrDuel_Create', key=NIDHOGGR_DUEL_KEY)


# --- Field accesses by offset ---------------------------------------------------------------------
#
# `field_accesses()` lists every load and store in gen/code.s whose address a block-local tracker
# resolves to (some base register) + an offset in a given range: constants from movs/lsls/adds/subs
# and literal pools, added to a base register, then the access's own immediate or index register.
# Knowledge is dropped at every label (a join) and r0-r3 after a call, so an address computed in
# another block or passed in is not seen: the scan finds the accesses agbcc emits for a field of a
# local struct pointer, not every alias. It is evidence for a reviewed argument, not a proof alone.

_ACCESS = re.compile(r'(ldr|ldrb|ldrh|ldrsb|ldrsh|str|strb|strh) (r\d+), \[(r\d+|sp|pc)(?:, (#0x[0-9a-f]+|#\d+|r\d+))?\]$')
_WIDTH = {'ldr': 4, 'str': 4, 'ldrh': 2, 'strh': 2, 'ldrsh': 2, 'ldrb': 1, 'strb': 1, 'ldrsb': 1}


def _values(state):
    """The constants a tracked register may hold (a frozenset), or None if not only constants."""
    return frozenset([state[1]]) if state[0] == 'const' else state[1] if state[0] == 'consts' else None


def _identity(state):
    """'self' for the entry r0 (plus any offset), else None."""
    return 'self' if state and state[0] == 'base' and state[1] == 'self' else None


def field_accesses(code, lo, hi, callees=(), returns=None, exits=False, argument='r1', selves=False):
    """[(function, line, 'load' | 'store', offset, width, stored constants or None)] of every access
    in `code` ({function: lines}, as _code_functions gives) that overlaps [lo, hi) from a base;
    also ('call', None, None, the constants r1 may hold or None) for every `bl` to one of `callees`, and
    ('escape', offset, None, None) for a call made while r0-r3 hold a base + an offset in range
    (the field's address handed to another function) or stored as a value. `returns` gives the
    constants r0 holds after a call to each named function; with `exits`, ('exit', None, None, the
    constants r0 may hold) at every return. A byte loaded from the range counts as no new value.

    With `selves` (tools/portcov/kind_writers.py), r0 at entry is the base 'self' (the function's
    first argument), every store and escape tuple gets a seventh element, the base's identity at
    that access ('self', or None for any other or unknown base), and two more kinds are listed:
    ('invoke', target, None, True if r0 holds 'self') for every `bl` or `b` to a function of
    `code`, and ('literal', name, None, None) for every literal-pool load of a function's address."""
    returns = returns or {}
    out = []
    for function, lines in code.items():
        regs = {'r0': ('base', 'self', 0)} if selves else {}
        # A label's state is the agreement of every way in: the fallthrough and each earlier
        # branch to it. A label some later instruction branches back to, or only a jump table
        # names, starts with nothing known.
        position = {line[:-1]: i for i, line in enumerate(lines) if line.endswith(':')}
        backward = {target for i, line in enumerate(lines) if line.startswith('b')
                    for target in line.split()[1:2] if position.get(target, len(lines)) < i}
        incoming, live, compared = {}, True, None

        def get(r):
            if r not in regs:
                regs[r] = ('base', 0, 0)    # an unknown value: a base pointer at offset 0
            return regs[r] if regs[r][0] != 'consts' else ('base', 0, 0)

        def unknown(r):
            regs.pop(r, None)

        for line in lines:
            if line.endswith(':'):
                label = line[:-1]
                ways = incoming.pop(label, []) + ([dict(regs)] if live else [])
                if label in backward or not ways:
                    regs = {}
                else:
                    regs = {r: v for r, v in ways[0].items() if all(w.get(r) == v for w in ways[1:])}
                    for r in ways[0]:      # constants that differ by path: the set of them
                        if r not in regs and all(w.get(r, ('',))[0] in ('const', 'consts') for w in ways):
                            regs[r] = ('consts', frozenset().union(*(_values(w[r]) for w in ways)))
                live, compared = True, None
                continue
            if not live:
                continue
            parts = line.replace(',', ' ').split()
            op, args = parts[0], parts[1:]
            if re.fullmatch(r'b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?', op) and args:
                if selves and args[0] in code:      # a tail call
                    out.append((function, line, 'invoke', args[0], None, regs.get('r0') == ('base', 'self', 0)))
                taken = dict(regs)
                if compared and op in ('beq', 'bne'):    # `cmp rX, #K`: rX is K on the equal side
                    (taken if op == 'beq' else regs)[compared[0]] = ('const', compared[1])
                incoming.setdefault(args[0], []).append(taken)
                live = op != 'b'
                continue
            compared = None
            if match := re.fullmatch(r'cmp (r\d+), #(0x[0-9a-f]+|\d+)', line):
                compared = (match[1], int(match[2], 0))
                continue
            if op == 'bx' or op == 'pop' and 'pc}' in line or line.startswith('mov pc'):
                if exits and not line.startswith('mov pc'):
                    value = regs.get('r0')
                    out.append((function, line, 'exit', None, None, _values(value) if value else None))
                live = False
                continue
            if op in ('bl', 'blx', 'bx'):
                if selves and op == 'bl' and args and args[0] in code:
                    out.append((function, line, 'invoke', args[0], None, regs.get('r0') == ('base', 'self', 0)))
                if op == 'bl' and args and args[0] in callees:
                    value = regs.get(argument)
                    out.append((function, line, 'call', None, None,
                                _values(value) if value else None))
                for r in ('r0', 'r1', 'r2', 'r3'):
                    value = regs.get(r)
                    if value and value[0] == 'base' and lo <= value[2] < hi:
                        out.append((function, line, 'escape', value[2], None, None) + ((_identity(value),) if selves else ()))
                    unknown(r)
                if op == 'bl' and args and returns.get(args[0]) is not None:
                    regs['r0'] = ('consts', returns[args[0]])
                continue
            if literal := re.fullmatch(r'ldr (r\d+), _[0-9A-F]{8} @ =(0x[0-9A-Fa-f]+|\w+)', line):
                if selves and literal[2] in code:
                    out.append((function, line, 'literal', literal[2], None, None))
                if literal[2].startswith('0x'):
                    regs[literal[1]] = ('const', int(literal[2], 16))
                else:
                    unknown(literal[1])
                continue
            if op in ('pop', 'ldm', 'ldmia'):
                for a in args[1:] if op != 'pop' else args:
                    unknown(a.strip('{}!'))
                if op != 'pop':
                    unknown(args[0].rstrip('!'))
                continue
            if match := _ACCESS.match(line):
                kind, value, base, index = match[1], match[2], match[3], match[4]
                if base in ('sp', 'pc'):
                    if kind.startswith('ldr'):
                        literal = re.search(r'@ =(0x[0-9A-Fa-f]+)', line)
                        regs[value] = ('const', int(literal[1], 16)) if literal else None
                        if regs[value] is None:
                            unknown(value)
                    continue
                b = get(base)
                ident = _identity(b)
                if index is None:
                    offsets = [b[-1] if b[0] == 'base' else None]
                elif index.startswith('#'):
                    offsets = [(b[-1] if b[0] == 'base' else None), int(index[1:], 0)]
                    offsets = [offsets[0] + offsets[1]] if offsets[0] is not None else [None]
                else:
                    i = get(index)
                    if b[0] == 'base' and i[0] == 'const':
                        offsets = [b[2] + i[1]]
                    elif i[0] == 'base' and b[0] == 'const':
                        offsets, ident = [i[2] + b[1]], _identity(i)
                    elif b[0] == 'base' and i[0] == 'base':
                        offsets, ident = [b[2] + i[2]], None     # pointer + unknown index: base offset only
                    else:
                        offsets = [None]
                width = _WIDTH[kind]
                for offset in offsets:
                    if offset is not None and offset < hi and offset + width > lo:
                        stored = regs.get(value) if kind.startswith('str') else None
                        out.append((function, line, 'store' if kind.startswith('str') else 'load', offset, width,
                                    _values(stored) if stored else None) + ((ident,) if selves else ()))
                stored = regs.get(value)
                if kind.startswith('str') and stored and stored[0] == 'base' and lo <= stored[2] < hi:
                    out.append((function, line, 'escape', stored[2], None, None) + ((_identity(stored),) if selves else ()))
                if kind.startswith('ldr'):
                    unknown(value)
                    if width == 1 and any(o is not None and lo <= o < hi for o in offsets):
                        regs[value] = ('consts', frozenset())     # the field's own value
                continue
            if not args or not re.fullmatch(r'r\d+|sl|sb|fp|ip|lr', args[0]):
                continue
            dest = args[0]
            if '[' in line or any(a.startswith('#') and not re.fullmatch(r'#-?(?:0x[0-9a-f]+|\d+)', a)
                                  for a in args[1:]):
                unknown(dest)       # an access or form the tracker does not model (ARM code)
                continue
            imm = [int(a[1:], 0) for a in args[1:] if a.startswith('#')]
            srcs = [a for a in args[1:] if re.fullmatch(r'r\d+|sl|sb|fp|ip|lr|sp', a)]
            if op == 'movs' and imm:
                regs[dest] = ('const', imm[0])
            elif op in ('mov', 'adds', 'subs') and len(srcs) == 1 and (op == 'mov' or imm == [0]) and len(args) >= 2:
                if srcs[0] == 'sp':
                    unknown(dest)
                else:
                    get(srcs[0])
                    regs[dest] = regs[srcs[0]]      # a copy keeps a set of constants too
            elif op in ('adds', 'subs', 'add', 'sub') and imm and srcs[:1] in ([], [dest]) or \
                    op in ('adds', 'subs') and imm and len(srcs) == 1:
                s = get(srcs[0]) if srcs else get(dest)
                k = imm[0] if op.startswith('add') else -imm[0]
                regs[dest] = ('const', s[1] + k) if s[0] == 'const' else ('base', s[1], s[2] + k)
            elif op in ('adds', 'add') and len(srcs) >= 1 and not imm:
                a, b = (get(srcs[0]), get(srcs[1])) if len(srcs) == 2 else (get(dest), get(srcs[0]))
                if a[0] == 'const' and b[0] == 'const':
                    regs[dest] = ('const', a[1] + b[1])
                elif a[0] == 'const':
                    regs[dest] = ('base', b[1], b[2] + a[1])
                elif b[0] == 'const':
                    regs[dest] = ('base', a[1], a[2] + b[1])
                else:
                    unknown(dest)
            elif op == 'lsls' and imm and srcs and get(srcs[0])[0] == 'const':
                regs[dest] = ('const', (get(srcs[0])[1] << imm[0]) & 0xFFFFFFFF)
            elif op in ('push', 'cmp', 'tst', 'cmn', 'stm', 'stmia') or op.startswith('b'):
                pass
            else:
                unknown(dest)
    return out


# --- Player sequence 16 (the charged burst) -------------------------------------------------------
#
# The three movement updates call `TABLE[player->tetherMode]` (byte at Player + 0x457) from the
# sequence tables 08610B70 (action mode), 08610C0C (interaction) and 08610D88 (link mode). Row 16
# is Player_UpdateChargedBurst in the first and third, null in the second. tetherMode is written by
# Player_SetTetherMode and ActorSequence_Begin (from their second argument) and by direct stores;
# `field_accesses()` lists every store the tracker resolves to offset 0x457.

SEQUENCE_FIELD = 0x457
SEQUENCE_TABLES = (0x08610B70, 0x08610C0C, 0x08610D88)
SEQUENCE_SETTERS = ('Player_SetTetherMode', 'ActorSequence_Begin')
# Functions whose return value a setter call passes on: each returns constants or tetherMode itself.
SEQUENCE_SOURCES = ('Player_SelectRequestedActionMode',)
# Stores that overlap the byte but are made to other structures (matched C, by type):
SEQUENCE_OTHER_STRUCTS = {
    'MessageMenu_LoadBackground': 'struct MessageMenu: m->map (word at 0x454)',
    'Bee_ApproachSavedPlayerPosition': 'struct Bee: body->curveSubject.position (word at 0x454)',
    'PlayStats_SetState': 'struct PlayStatsScreen: screen->callback (word at 0x454)',
}


def _return_values(lines):
    """The constants r0 may hold at every exit of a function, or None if one exit is not only
    constants or a reload of the sequence field (which adds no value)."""
    values = set()
    for function, line, kind, offset, _, value in field_accesses({'f': lines}, SEQUENCE_FIELD, SEQUENCE_FIELD + 1, exits=True):
        if kind == 'exit':
            if value is None:
                return None
            values |= value
    return frozenset(values)


def _player_sequence_16(rom, path=Path('gen/code.s'), row=16):
    failures = []
    code = _code_functions(path)
    returns = {}
    for name in SEQUENCE_SOURCES:
        returns[name] = _return_values(code.get(name, []))
        if returns[name] is None:
            failures.append(f'{name} returns a value that is not a constant or the sequence field')
    accesses = field_accesses(code, SEQUENCE_FIELD, SEQUENCE_FIELD + 1, set(SEQUENCE_SETTERS), returns=returns)
    for function, line, kind, offset, width, value in accesses:
        if kind == 'escape':
            failures.append(f'{function}: the address of the sequence field escapes: {line}')
        elif kind == 'call':
            if value is None or row in value:
                failures.append(f'{function}: {line} with sequence {sorted(value) if value else value}')
        elif kind == 'store':
            if function in SEQUENCE_SETTERS and width == 1:
                continue
            if function in SEQUENCE_OTHER_STRUCTS:
                continue
            byte = None if value is None else {(v >> 8 * (SEQUENCE_FIELD - offset)) & 0xFF for v in value}
            if byte is None or row in byte:
                failures.append(f'{function}: {line} stores {sorted(byte) if byte else byte} into the sequence field')
    stores = {f for f, _, kind, *_ in accesses if kind == 'store'}
    failures += [f'{f}: reviewed as another structure but no longer stores there'
                 for f in SEQUENCE_OTHER_STRUCTS if f not in stores]
    # The setters are reached only by calls, so every value they store is one of the calls'.
    for setter in SEQUENCE_SETTERS:
        refs = {f for f, lines in code.items() for line in lines
                if re.search(rf'@ ={setter}\b', line) or re.fullmatch(rf'b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?\s+{setter}', line)}
        if refs:
            failures.append(f'{setter} referenced other than by bl from {sorted(refs)}')
    # The tables are read only as TABLE[tetherMode]: the literal load is followed by a byte load
    # of the field, scaled by four and added to the table.
    loads = {(f, line) for f, line, kind, offset, *_ in field_accesses(code, SEQUENCE_FIELD, SEQUENCE_FIELD + 1)
             if kind == 'load'}
    for table in SEQUENCE_TABLES:
        sites = [(f, i) for f, lines in code.items() for i, line in enumerate(lines)
                 if re.search(rf'@ =(?:0x{table:08X}|gUnk_{table:08X})$', line)]
        if not sites:
            failures.append(f'sequence table {table:08X} is never loaded')
        for f, i in sites:
            lines = code[f]
            register = lines[i].split()[1].rstrip(',')
            window = lines[i + 1:i + 7]
            index = next((k for k, line in enumerate(window) if re.fullmatch(r'ldrb r\d, \[r\d(?:, #\w+)?\]', line)), None)
            between = window[:index] if index is not None else window
            if index is None or (f, window[index]) not in loads or any(
                    line.endswith(':') or re.match(rf'\w+ {register},', line) for line in between):
                failures.append(f'{f}: sequence table {table:08X} not indexed by the field: {lines[i:i + 7]}')
                continue
            value = window[index].split()[1].rstrip(',')
            if window[index + 1:index + 3] != [f'lsls {value}, {value}, #2', f'adds {value}, {value}, {register}']:
                failures.append(f'{f}: sequence table {table:08X} not indexed by the field: {lines[i:i + 7]}')
        for word in _words(rom, table):
            owner = [f for f, _ in sites]
            if not any(_pool_of(code, f, word) for f in owner):
                failures.append(f'word {table:08X} at {word:08X} outside the reviewed loads')
    return failures


def _pool_of(code, function, location):
    """True if `location` is a literal-pool word that `function` loads."""
    return any(re.search(rf'ldr r\d+, _{location:08X} @', line) for line in code.get(function, []))


# Script lines where option_values() sees a procedure's number used as a plain value, reviewed as
# not a reference to that procedure: {line: why}. Any other such line stays a failure.
REVIEWED_NUMBERS = {
    'proc_1677 27 1060 640 7 0 <end>': 'procedure 1677 uses its second argument as an x coordinate '
                                        '(`command 0CD4` and the `-p` of `command 8EA3`)',
    'cmd_B745 0xe7ca i: 1232': '`command E7CA` is Sound_PlayTrackedSongFromScriptAlternate: 1232 is a '
                               'song id',
}


def _options(rom, key, option):
    """option_values() with the reviewed plain-number lines removed from the failures."""
    values, failures = option_values(rom, key, option)
    failures = [f for f in failures if not (' named outside a call in slot ' in f and
                                            f.split(': ', 1)[1] in REVIEWED_NUMBERS)]
    if not values:
        failures.append(f'no `{key:04X}` found in the script image')
    return values, failures


def _option_failures(rom, key, option, bad):
    values, failures = _options(rom, key, option)
    return failures + [f'`{key:04X}` with -{option} {v}' for v in values if bad(v)]


def _entry_failures(rom, name, callers=(), key=None, path=Path('gen/code.s'),
                    table=Path('symbols/functions.csv')):
    """Failures unless `name` is entered only from `callers` (a branch, a code address load or a
    literal pool word of theirs) and, if `key` is given, through the script registry row of that
    key; no other ROM word may hold its address. A `sub_XXXXXXXX` outside the table is found by
    its name."""
    address = None
    with open(table) as stream:
        for line in stream:
            fields = line.split(',')
            if len(fields) > 1 and fields[1] == name:
                address = int(fields[0], 16)
    if address is None and (match := re.fullmatch(r'sub_([0-9A-F]{8})', name)):
        address = int(match[1], 16)
    if address is None:
        return [f'{name}: not in {table}']
    failures, current, pools = [], None, set()
    for line in path.read_text().splitlines():
        if match := re.match(r'\s*(?:thumb|arm|non_word_aligned_thumb)_func_start\s+(\w+)', line):
            current = match[1]
        elif re.search(rf'(?:\b(?:bl|b\w*)\s+|@ =|\.4byte\s+){name}\b', line):
            if current not in callers:
                failures.append(f'{name} referenced in {current}: {line.strip()}')
            elif pool := re.match(rf'_([0-9A-F]{{8}}): \.4byte {name}\b', line.strip()):
                pools.add(int(pool[1], 16))
    rows = {row for row, k, callback in registry_rows(rom) if k == key and callback & ~1 == address}
    for value in (address, address | 1):
        for word in _words(rom, value):
            if word - 4 not in rows and word not in pools:
                failures.append(f'{name}: pointer word at {word:08X} outside the script registry')
    if key is not None and not rows:
        failures.append(f'{name}: no registry row for key {key:04X}')
    return failures


CAMERA_LIST_IWRAM = 0x03000CE8        # AnimSprite_RenderCameraRelativeListArm's copy (08001038)
CAMERA_LIST_VENEER_POOL = 0x08219668  # sub_0821964C's ARM half: ldr r1, =0x03000CE8


def _terrain_render_mode(rom):
    return (_option_failures(rom, 0x30AD, 'v', lambda v: v not in (None, 0)) +
            _option_failures(rom, 0x7539, 'v', lambda v: v not in (None, 0)) +
            _entry_failures(rom, 'Terrain_LoadFromScript', key=0x30AD) +
            _entry_failures(rom, 'Terrain_SetRenderModeFromScript', key=0x7539) +
            # The asm veneer (not in the inventory) is loaded only by the two installers, and its
            # literal pool holds the only word naming the IWRAM copy of the ARM list.
            _entry_failures(rom, 'sub_0821964C', ('Terrain_LoadFromScript', 'Terrain_SetRenderModeFromScript')) +
            [f'IWRAM ARM list named at {w:08X}' for v in (CAMERA_LIST_IWRAM, CAMERA_LIST_IWRAM | 1)
             for w in _words(rom, v) if w != CAMERA_LIST_VENEER_POOL])


def _puzzle_block_flags(rom):
    return (_option_failures(rom, 0xE02A, 'f', lambda v: v is not None and v & 4) +
            _entry_failures(rom, 'PuzzleBlock_CreateObject', ('PuzzleBlock_CreateFromScript',)) +
            _entry_failures(rom, 'PuzzleBlock_CreateFromScript', key=0xE02A))


def _light_fixture_motion(rom):
    return (_option_failures(rom, 0x2E1C, 'r', lambda v: v is not None) +
            _option_failures(rom, 0x2E1C, 't', lambda v: v is not None) +
            _entry_failures(rom, 'LightFixture_ScriptCreate', key=0x2E1C))


def _falling_object_flags(rom):
    return (_option_failures(rom, 0x2B8C, 'f', lambda v: v is not None and v & 1) +
            _entry_failures(rom, 'FallingObject_Create', ('FallingObject_CreateFromScript',)) +
            _entry_failures(rom, 'FallingObject_CreateFromScript', key=0x2B8C))


# NidhoggrDuelMinion_SetState: (caller, the constant state it passes). Deactivate is the only
# caller that sets 0, and it clears `active` in the same call; it is called only from UpdateDying.
MINION_STATE_CALLS = {('NidhoggrDuelMinionPool_SpawnActor', 1), ('NidhoggrDuelMinion_UpdateAppearing', 2),
                      ('NidhoggrDuelMinion_ApplyHealthContact', 3), ('NidhoggrDuelMinionPool_BeginAllDeaths', 3),
                      ('NidhoggrDuelMinion_Deactivate', 0)}


def _nidhoggr_minion_states(rom, path=Path('gen/code.s')):
    code = _code_functions(path)
    calls = {(f, _constant_in(lines, i, 'r1')) for f, lines in code.items()
             for i, line in enumerate(lines) if line == 'bl NidhoggrDuelMinion_SetState'}
    failures = [f'NidhoggrDuelMinion_SetState called by {f} with {v}' for f, v in sorted(calls - MINION_STATE_CALLS, key=str)]
    failures += [f'{f} no longer sets minion state {v}' for f, v in sorted(MINION_STATE_CALLS - calls)]
    if (found := _callers(code, 'NidhoggrDuelMinion_SetState')) != {f for f, _ in MINION_STATE_CALLS}:
        failures.append(f'NidhoggrDuelMinion_SetState referenced by {sorted(found)}')
    if (found := _callers(code, 'NidhoggrDuelMinion_Deactivate')) != {'NidhoggrDuelMinion_UpdateDying'}:
        failures.append(f'NidhoggrDuelMinion_Deactivate referenced by {sorted(found)}')
    return failures


def _staged_effect_script(rom):
    return (_option_failures(rom, 0x28CB, 'O', lambda v: v not in (None, 0)) +
            _entry_failures(rom, 'StagedEffect_Initialize', ('StagedEffect_CreateFromScript',)) +
            _entry_failures(rom, 'StagedEffect_CreateFromScript', key=0x28CB))


def _coffin_kind_four(rom):
    return (_option_failures(rom, 0x0B50, 'k', lambda v: v is None or v == 4) +
            _option_failures(rom, 0x0B50, 'a', lambda v: v not in (None, 0)) +
            _option_failures(rom, 0xA8F1, 'w', lambda v: v not in (None, 0)) +
            _entry_failures(rom, 'TetherActor_InitKindFromScript', ('TetherActor_InitializeFromScript',)) +
            _entry_failures(rom, 'TetherActor_InitializeFromScript', ('TetherActor_CreateFromScript',)) +
            _entry_failures(rom, 'TetherActor_CreateFromScript', key=0x0B50) +
            _entry_failures(rom, 'WarpCircle_Initialize', ('WarpCircle_CreateFromScript',)) +
            _entry_failures(rom, 'WarpCircle_CreateFromScript', key=0xA8F1))


def _coffin_bike_option_words(rom):
    """Aligned windows that cross into the G keyword's u16 callback operand in E881."""
    from cutscene_steps import Decoder, gcx

    def visit(block):
        for ins in block:
            if ins.kind == 6 and ins.code == COMMAND and ins.args and ins.args[0].kind == 'int' and \
                    ins.args[0].value == 0xE881:
                payload, size = gcx.length(rom, ins.address - ROM)
                args, length = gcx.arglist(rom, payload + 2)
                cursor = args + length
                while cursor < payload + size and rom[cursor] >> 4 == 5:
                    option, length = gcx.length(rom, cursor)
                    if length == 4 and rom[option:option + 2] == b'G\x08' and (cursor - 1) % 4 == 0:
                        yield ROM + cursor - 1
                    cursor = option + length
            pending = list(ins.args) + [arg for _, args in ins.options for arg in args]
            while pending:
                operand = pending.pop()
                if operand.kind == 'block':
                    yield from visit(operand.parts)
                else:
                    pending.extend(operand.parts)

    return {word for block in Decoder(rom).image().values() for word in visit(block)}


def _sliding_doors_clear_selection(rom):
    """Check the PCM exclusion for the one word the group owns."""
    import numpy as np

    window = 0x084749AF
    waves = [(start, end) for start, end in sample_bodies(rom) if start <= window and window + 4 <= end]
    if len(waves) != 1:
        return [f'{window:08X} is not inside one DirectSound wave body']
    start, end = waves[0]
    words = np.frombuffer(rom[:len(rom) // 4 * 4], dtype='<u4')
    refs = {ROM + 4 * int(i) for i in np.flatnonzero((start <= words) & (words < end))
            if not start <= ROM + 4 * int(i) < end}
    failures = [f'aligned reference into the wave at {address:08X}'
                for address in sorted(refs - _coffin_bike_option_words(rom))]
    for address in pointer_facts():
        if start <= address < end:
            failures.append(f'pointer fact at {address:08X} in the wave')
        elif ROM <= address <= ROM + len(rom) - 4:
            value, = struct.unpack_from('<I', rom, address - ROM)
            if start <= value < end and address not in refs:
                failures.append(f'pointer fact at {address:08X} into the wave')
    for _, lines in script_blocks(rom):
        for _, line in lines:
            for value in re.findall(r'\b0x[0-9a-f]{7,8}\b', line):
                if start <= int(value, 16) < end:
                    failures.append(f'GCX operand {value} points into the wave')
    for _, _, address, _, data, _ in lz77_entries(rom):
        if data is None:
            continue
        for phase in range(4):
            count = (len(data) - phase) // 4
            if count <= 0:
                continue
            words = np.frombuffer(data, dtype='<u4', count=count, offset=phase)
            if np.any((start <= words) & (words < end)):
                failures.append(f'decompressed entry {address:08X} refers into the wave')
    return failures


def _player_cue_aim_hold(rom, path=Path('gen/code.s')):
    """PlayerCue_Dispatch calls PlayerCue_AimHold only in jump-table case 25; no scene message to
    the player (kind 2) carries command 25."""
    code = _code_functions(path)
    return (scene_message_failures(rom, 2, (25,), code, 'player cue') +
            switch_case_failures(rom, code, 'PlayerCue_Dispatch', {'PlayerCue_AimHold': 25}))


def _warp_circle_no_raise(rom, path=Path('gen/code.s')):
    """WarpCircle_ConsumeTriggers selects RaiseLift only for scene message command 5. Warp circles
    register receiver kind 10. No C sender, `command DDD0` packet or cutscene step sends command
    5 to kind 10; the circle is created only through `chara A8F1`."""
    return (scene_message_failures(rom, 10, {5}, _code_functions(path)) +
            _entry_failures(rom, 'WarpCircle_ConsumeTriggers', ('WarpCircle_Tick',)) +
            _entry_failures(rom, 'WarpCircle_Tick', ('WarpCircle_CreateFromScript',)) +
            _entry_failures(rom, 'WarpCircle_Initialize', ('WarpCircle_CreateFromScript',)) +
            _entry_failures(rom, 'WarpCircle_CreateFromScript', key=0xA8F1))


def _warp_circle_no_disabled(rom):
    """WarpCircle_Initialize installs TickDisabled only under the `D` keyword; no `chara A8F1`
    passes one (a missing option counts as None)."""
    values, failures = option_values(rom, 0xA8F1, 'D')
    if not values:
        failures.append('no `A8F1` found in the script image')
    return (failures + [f'`A8F1` with -D {v}' for v in values if v is not None] +
            _entry_failures(rom, 'WarpCircle_Initialize', ('WarpCircle_CreateFromScript',)) +
            _entry_failures(rom, 'WarpCircle_CreateFromScript', key=0xA8F1))


def _hit_switch_static(rom):
    """HitSwitch_InitEntryFromScript selects the bobbing updates only for a nonzero `t` (entry
    kind); every `command 1E98` passes `-t 0` (a missing `t` is 0 too)."""
    return (_option_failures(rom, 0x1E98, 't', lambda v: v not in (None, 0)) +
            _entry_failures(rom, 'HitSwitch_InitEntryFromScript', ('HitSwitch_AddFromScript',)) +
            _entry_failures(rom, 'HitSwitch_AddFromScript', key=0x1E98))


ARMOR_KIND = 0xB38                    # SceneCombatActor.kind, sArmorTypeUpdateCallbacks' index
ARMOR_UNUSED_KINDS = (10, 14, 15)
# Stores at +0xB38 on another struct: ScriptActor_SetActionFlagsFromScript writes struct Player's
# completionProcedure (gPlayers[n], a word), not an Armor.
ARMOR_KIND_OTHER_STORES = {('ScriptActor_SetActionFlagsFromScript', 4)}


def _armor_kinds(rom, path=Path('gen/code.s')):
    """Armor kinds 10, 14 and 15 never occur: the kind is stored only by Armor_InitFromScript (zero,
    then `-t`), reached only through Armor_Create and `chara E043`'s registry row, and no E043 in the
    script image passes 10, 14 or 15 (procedure arguments included, option_values)."""
    failures = _option_failures(rom, 0xE043, 't', lambda v: v in ARMOR_UNUSED_KINDS)
    failures += _entry_failures(rom, 'Armor_Create', key=0xE043, path=path)
    failures += _entry_failures(rom, 'Armor_InitFromScript', ('Armor_Create',), path=path)
    for function, line, kind, offset, width, values, *_ in field_accesses(_code_functions(path), ARMOR_KIND, ARMOR_KIND + 1):
        if kind == 'load' or (function, width) in ARMOR_KIND_OTHER_STORES:
            continue
        if kind == 'store' and function == 'Armor_InitFromScript' and width == 1:
            continue
        failures.append(f'Armor kind (+0xB38) {kind} in {function}: {line} {values}')
    return failures


NIDHOGGR_BEHAVIOR = 0x7249            # struct Nidhoggr.mode, gNidhoggrBehaviorCallbacks' index
NIDHOGGR_UNUSED_BEHAVIOR = 7


def _nidhoggr_behavior_7(rom, path=Path('gen/code.s')):
    """Behavior 7 never occurs: the behavior byte is stored only by Nidhoggr_SetBehavior, and every
    call of it passes a constant other than 7."""
    code = _code_functions(path)
    failures, setters = [], set()
    for function, line, kind, offset, width, values, *_ in field_accesses(
            code, NIDHOGGR_BEHAVIOR, NIDHOGGR_BEHAVIOR + 1, {'Nidhoggr_SetBehavior'}):
        if kind == 'load' or (kind == 'store' and function == 'Nidhoggr_SetBehavior'):
            continue
        if kind == 'call' and values and NIDHOGGR_UNUSED_BEHAVIOR not in values:
            setters.add(function)
            continue
        failures.append(f'Nidhoggr behavior {kind} in {function}: {line} {values}')
    if (found := _callers(code, 'Nidhoggr_SetBehavior')) != setters:
        failures.append(f'Nidhoggr_SetBehavior referenced by {sorted(found - setters)} with no constant')
    return failures + _entry_failures(rom, 'Nidhoggr_SetBehavior', tuple(setters), path=path)


NIDHOGGR_PART_STATE = (0x71C2, 0x71DC)  # struct Nidhoggr.partState[26]
NIDHOGGR_PART_COUNTERS = (0x7253, 0x7255)  # flags[7], flags[8]: the selectors' counters
NIDHOGGR_UNUSED_PART_STATES = (0x28, 0x29, 0x30, 0x31)
NIDHOGGR_PART_SETTERS = ('Nidhoggr_ChangeCompletedPartState', 'SceneAnimation_SetSlotState')
NIDHOGGR_PART_SELECTORS = ('Nidhoggr_SelectRandomPart22Animation', 'Nidhoggr_SelectRandomPart23Animation',
                           'Nidhoggr_SelectRandomPart22AlternateAnimation',
                           'Nidhoggr_SelectRandomPart23AlternateAnimation')
NIDHOGGR_INITIAL_SLOT_STATES = (0x0824F490, 26)  # sNidhoggrInitialSlotStates (Nidhoggr_InitParts)


def _nidhoggr_part_states(rom, path=Path('gen/code.s')):
    """Part states 0x28, 0x29, 0x30 and 0x31 never occur. A part state is stored only by the two
    setters (indexed stores, not field accesses: each must have no other caller kind than these),
    whose third argument is a constant, the initial table, or a selector's counter (0..5: stored only
    by the selectors, which reset it above 5, and by Nidhoggr_Init, 0) plus the selector's constant."""
    code = _code_functions(path)
    failures, reachable = [], set()
    base, count = NIDHOGGR_INITIAL_SLOT_STATES
    reachable |= set(rom[base - ROM:base - ROM + count])
    for function, line, kind, offset, width, values, *_ in field_accesses(
            code, *NIDHOGGR_PART_STATE, set(NIDHOGGR_PART_SETTERS), argument='r2'):
        if kind == 'load':
            continue
        if kind == 'call' and values:
            reachable |= set(values)
        elif kind == 'call' and function in NIDHOGGR_PART_SELECTORS + ('Nidhoggr_InitParts',):
            pass
        else:
            failures.append(f'Nidhoggr part state {kind} in {function}: {line} {values}')
    for selector in NIDHOGGR_PART_SELECTORS:
        lines = code.get(selector, [])
        if 'cmp r0, #5' not in lines:
            failures.append(f'{selector}: no counter bound `cmp r0, #5`')
        for i, line in enumerate(lines):
            if line == 'bl Nidhoggr_ChangeCompletedPartState':
                add = next((m for m in (re.fullmatch(r'adds r2, #(0x[0-9a-f]+|\d+)', l) for l in lines[max(0, i - 4):i]) if m), None)
                if not add:
                    failures.append(f'{selector}: no counter + constant before the call')
                    continue
                reachable |= set(range(int(add[1], 0), int(add[1], 0) + 6))
    if f'@ =0x{NIDHOGGR_INITIAL_SLOT_STATES[0]:08X}' not in ' '.join(code.get('Nidhoggr_InitParts', [])):
        failures.append('Nidhoggr_InitParts no longer loads the initial table')
    for function, line, kind, offset, width, values, *_ in field_accesses(code, *NIDHOGGR_PART_COUNTERS):
        if kind == 'load':
            continue
        if kind == 'store' and (function in NIDHOGGR_PART_SELECTORS or (function == 'Nidhoggr_Init' and values == {0})):
            continue
        failures.append(f'Nidhoggr part counter {kind} in {function}: {line} {values}')
    if hit := sorted(reachable & set(NIDHOGGR_UNUSED_PART_STATES)):
        failures.append(f'part states {[hex(v) for v in hit]} reachable')
    return failures + [f for setter in NIDHOGGR_PART_SETTERS
                       for f in _entry_failures(rom, setter, tuple(sorted(_callers(code, setter))), path=path)]


CHECKS = {'cell_gate_flags': _cell_gate_flags, 'collection_book_page_flag': _collection_book_page_flag,
          'nidhoggr_minion_states': _nidhoggr_minion_states, 'staged_effect_script': _staged_effect_script,
          'coffin_kind_four': _coffin_kind_four,
          'player_cue_motion17': _player_cue_motion17, 'player_sequence_16': _player_sequence_16,
          'terrain_render_mode': _terrain_render_mode, 'puzzle_block_flags': _puzzle_block_flags,
          'light_fixture_motion': _light_fixture_motion, 'falling_object_flags': _falling_object_flags,
          'screen_commands_2_4': _screen_commands_2_4, 'sliding_door_messages': _sliding_door_messages,
          'nidhoggr_duel_commands': _nidhoggr_duel_commands,
          'sliding_doors_clear_selection': _sliding_doors_clear_selection,
          'warp_circle_no_raise': _warp_circle_no_raise, 'warp_circle_no_disabled': _warp_circle_no_disabled,
          'hit_switch_static': _hit_switch_static, 'player_cue_aim_hold': _player_cue_aim_hold,
          'armor_kinds': _armor_kinds, 'nidhoggr_behavior_7': _nidhoggr_behavior_7,
          'nidhoggr_part_states': _nidhoggr_part_states}


def check(functions, names, code, rom, candidates=None, excluded=(), blobs=()):
    """Yield (group, addresses, failures) for every group. A pointer word wholly inside an
    `excluded` (start, end, ...) range of the resource rule is not a reference. A window of
    decompressed resource data (`blobs`, (entry address, bytes)) equal to a member's address is
    one, as it is a root for the closure (notes/audit-reach-2_2026-12-07.md)."""
    spans_excluded = sorted((s, e) for s, e, *_ in excluded)

    def resource(location):
        import bisect
        i = bisect.bisect_right(spans_excluded, (location, 1 << 40)) - 1
        return i >= 0 and spans_excluded[i][0] <= location and location + 4 <= spans_excluded[i][1]

    by_name = {f.name: a for a, f in functions.items()}
    bodies = _bodies(functions)
    for group, (members, tables, _, *rest) in {**GROUPS, **(candidates or {})}.items():
        guards = rest[0] if rest else {}
        failures = [f'unknown function {n}' for n in members + tuple(guards) if n not in by_name]
        if len(rest) > 1:
            failures += [f'data check {rest[1]}: {f}' for f in CHECKS[rest[1]](rom)]
        guarded = {by_name[n]: count for n, count in guards.items() if n in by_name}
        seen = dict.fromkeys(guarded, 0)
        pools = set()
        addresses = {by_name[n] for n in members if n in by_name}
        spans = [bodies[a] for a in addresses] + list(tables)

        def inside(location):
            return any(start <= location < end for start, end in spans)

        def in_group_code(location):
            return any(bodies[a][0] <= location < bodies[a][1] for a in addresses)

        for caller, lines in code.items():
            for line in lines:
                target = None
                if match := BRANCH.match(line):
                    target = names.get(match[1])
                elif match := LITERAL.search(line):
                    label = match[1]
                    target = int(label, 16) if label.startswith('0x') else names.get(label)
                if target is None:
                    continue
                hit = target & ~1 in addresses or any(s <= target < e for s, e in tables)
                if hit and caller in guarded:
                    seen[caller] += 1
                    if pool := POOL.search(line):     # the reviewed load's literal pool word
                        pools.add(int(pool[1], 16))
                elif hit and caller not in addresses:
                    failures.append(f'{caller:08X} {functions[caller].name if caller in functions else ""}: {line.strip()}')
        failures += [f'{functions[c].name}: {n} references into the group, {guarded[c]} reviewed'
                     for c, n in seen.items() if n != guarded[c]]
        for address in sorted(addresses):
            for value in (address, address | 1):
                failures += [f'pointer word to {functions[address].name} at {w:08X}'
                             for w in _words(rom, value) if not inside(w) and w not in pools and not resource(w)]
                for entry, data in blobs:
                    failures += [f'decompressed word to {functions[address].name} in entry {entry:08X} at +{w - ROM:X}'
                                 for w in _words(data, value)]
        for start, end in tables:
            for value in range(start, end):
                failures += [f'pointer word to table {value:08X} at {w:08X}'
                             for w in _words(rom, value) if not in_group_code(w) and w not in pools]
        yield group, addresses, failures


# The script VM's command tables: the built-in and engine tables of {u32 command id, handler}
# (Script_RegisterBuiltinCommands, Script_RegisterEngineCommands; the only two
# Script_RegisterCommandTable calls), and the registry of {u32 key, callback} that `chara` and
# `command` search by key (Script_GetActorFactory, its only reader), ending at a null callback.
COMMAND_TABLES = ((0x0861418C, 6), (0x08E8791C, 8))
REGISTRY = 0x08603300
CHARA, COMMAND = 0x9906, 0xB745


def main_block(gcx, image):
    """(start, end) file offsets of the payload of the image's main block, which Script_RunMainBlock runs:
    Script_LoadScript sets mainBlock = body + body size + 8 (body = the section's size word)."""
    packet = image.body - 4 + image.body_size + 8
    start, n = gcx.length(image.rom, packet)
    return start, start + n


def script_blocks(rom):
    """[(label, [(depth, text)])]: every procedure of the script image and its main block,
    disassembled with every instruction printed as cmd_ID."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import gcx
    image = gcx.Image(rom)
    with gcx._lock:
        saved, gcx.COMMANDS = gcx.COMMANDS, {}     # every instruction prints as cmd_ID
        try:
            blocks = [(f'proc slot {pid}', gcx.disassemble(image, pid)) for pid in range(len(image.procs))]
            blocks.append(('main block', gcx.instructions(rom, *main_block(gcx, image))))
        finally:
            gcx.COMMANDS = saved
    return blocks


def script_usage(rom):
    """(command ids, registry keys, problems) used by the compiled script image (tools/assets/gcx.py).

    Every instruction of every procedure and of the main block (Script_RunMainBlock), nested
    blocks included, is decoded; a `chara` or `command` whose key operand is not a constant is a
    problem (it could name any key)."""
    commands, keys, problems = set(), set(), []
    # An instruction starts a line or an operand block ({ a; b }), possibly inside an expression.
    instruction = re.compile(r'(?:^|(?<=\{ )|(?<=; ))cmd_([0-9A-F]{4})(?: ([^\s;}]+))?')
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for match in instruction.finditer(text):
                cid = int(match[1], 16)
                commands.add(cid)
                if cid in (CHARA, COMMAND):
                    key = match[2] or ''
                    if re.fullmatch(r'0x[0-9a-f]+|\d+', key):
                        keys.add(int(key, 0))
                    else:
                        problems.append(f'{label}: {text.strip()}')
    return commands, keys, problems


def registry_rows(rom):
    """[(row address, key, callback)] of the script command registry."""
    rows, address = [], REGISTRY
    while True:
        key, callback = struct.unpack_from('<II', rom, address - ROM)
        if not callback:
            return rows
        rows.append((address, key, callback))
        address += 8


def unused_script_rows(rom):
    """[(start, end, reason)] of command-table and registry rows no script instruction can select.

    Raises if a `chara` or `command` key is not a constant (then any row could be selected)."""
    commands, keys, problems = script_usage(rom)
    if problems:
        raise SystemExit('dead_code.py: script keys that are not constants:\n  ' + '\n  '.join(problems[:20]))
    dead = []
    for base, count in COMMAND_TABLES:
        for row in range(base, base + 8 * count, 8):
            cid, = struct.unpack_from('<I', rom, row - ROM)
            if cid not in commands:
                dead.append((row, row + 8, f'command {cid:04X} unused'))
    dead += [(row, row + 8, f'registry key {key:04X} unused') for row, key, _ in registry_rows(rom) if key not in keys]
    return dead


def unreachable(functions, rom, dead, graph=None, resources=None, rows_as_roots=False):
    """Functions no root reaches (tools/portcov/reach.py) once the proven groups `dead` are removed,
    the script rows no instruction selects are not counted as roots, and the resource rule
    (`resource_rules()`) is applied: words wholly inside PCM sample bodies and terrain LZ77 streams
    are not pointers, and the decompressed output of every LZ77 archive entry is data."""
    import reach
    graph = graph or reach.Graph(functions, rom_path=None, rom=rom)
    excluded, blobs, failures = resources if resources is not None else resource_rules(rom)
    excluded, problems = checked_exclusions(rom, excluded)     # whoever built the list
    failures = list(failures) + problems
    if failures:
        raise SystemExit('dead_code.py: the resource rule no longer holds:\n  ' + '\n  '.join(failures[:20]))
    graph.apply_resources(excluded, blobs)
    rows = [] if rows_as_roots else [(start, end) for start, end, _ in unused_script_rows(rom)]
    live = graph.search(graph.roots(rows) - dead, dead)
    return {a for a in functions if graph.owner(a) == a and a not in live} - dead


# --- Resource rule (notes/audit-reach_2026-12-07.md, D12) ----------------------------------------
#
# A four-byte window counts as a possible pointer everywhere in the ROM, which keeps a function
# alive when its address happens to occur inside sound samples or compressed data. Two kinds of
# bytes are excluded, each only when all four bytes of the window lie inside:
#
# * the body of a DirectSound sample that tools/m4a.py enumerates from the song table (wave
#   header + 16 to + 16 + size): the m4a mixer (SoundMainRAM) reads it as signed 8-bit PCM;
# * the compressed stream of an entry of the terrain archive (type AE6C): its only reader is
#   Terrain_LoadHP, which hands the entry to Terrain_UnpackHPResource; that returns it as is only
#   when it starts with "HP" and otherwise LZ77-decompresses it to EWRAM and uses the copy. Every
#   AE6C entry is a valid LZ77 stream (so never "HP"), and the type and archive key occur only in
#   ScriptProc_Start and Terrain_LoadHP.
#
# Checked here on every build: the entries decode, nothing else names the type or archive key,
# the reader calls are as described, and no aligned word anywhere in the ROM points into an
# excluded body (the bytes are reached only through the sample header or the archive lookup).
# Two map streams have a separate reader check in map_payloads.py. Some other entries of the
# map archive (C091) reach Bg_SetupLayers without decompression.
# The decompressed output of every LZ77 archive entry (all types) is scanned as data.

TERRAIN_TYPE, TERRAIN_KEY = 0xAE6C, 0xAF05
POINTER_MAPS = (Path('symbols/pointers.txt'), Path('gen/pointers.txt'))


def sample_bodies(rom):
    """[(start, end)] of every DirectSound sample body tools/m4a.py enumerates."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    import m4a
    bodies = []
    for header, end in sorted(m4a.walk(rom).samples.items()):
        if end == header + 16:
            continue    # a 4-bit programmable wave: 16 bytes, no header
        size, = struct.unpack_from('<I', rom, header + 12 - ROM)
        bodies.append((header + 16, header + 16 + size))
    return bodies


def lz77_entries(rom):
    """[(type, hash, address, size, decompressed or None, compressed length)] of every archive
    entry that starts with the LZ77 tag."""
    sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import archive
    import lz77
    out = []
    for _, kind, _, entries in archive.archives(rom):
        for name, address, size in entries:
            if rom[address - ROM] == 0x10:
                result = lz77.decompress(rom, address - ROM)
                data, used = result if result else (None, 0)
                out.append((kind, name, address, size, data, used))
    return out


def _terrain_reader_failures(rom, path=Path('gen/code.s')):
    failures = []
    text = path.read_text() if path.exists() else ''
    owners = {}
    current = None
    for line in text.splitlines():
        if match := re.match(r'^(\w+): @ 0x', line):
            if not line.startswith('_'):
                current = match[1]
        for value, label in ((TERRAIN_TYPE, 'type'), (TERRAIN_KEY, 'key')):
            if re.search(rf'@ =0x0000{value:04X}\b', line):
                owners.setdefault(label, set()).add(current)
    if owners.get('type') != {'ScriptProc_Start', 'Terrain_LoadHP'}:
        failures.append(f'terrain type AE6C loaded by {sorted(owners.get("type", ()))}')
    if owners.get('key') != {'ScriptProc_Start'}:
        failures.append(f'terrain archive key AF05 loaded by {sorted(owners.get("key", ()))}')
    calls = [line for line in function_lines('Terrain_LoadHP', path) if line.startswith('bl ')]
    if calls[:2] != ['bl ScriptProc_Start', 'bl Terrain_UnpackHPResource'] or calls.count('bl ScriptProc_Start') != 1:
        failures.append(f'Terrain_LoadHP calls {calls}')
    # Every archive lookup names its type with a constant (r0 of ScriptProc_Start), so only the
    # two loads above can fetch terrain entries. (That Terrain_LoadHP uses only the unpacked copy
    # is read by hand: notes/audit-reach-2_2026-12-07.md.)
    code = _code_functions(path)
    calls = [a for a in field_accesses(code, 0, 0, {'ScriptProc_Start'}, argument='r0') if a[2] == 'call']
    failures += [f'{f}: {line} with a type that is not a constant' for f, line, *_, value in calls if not value]
    if path.exists() and not calls:
        failures.append('no ScriptProc_Start call found')
    if 'bl LZ77UnCompWram' not in function_lines('Terrain_UnpackHPResource', path):
        failures.append('Terrain_UnpackHPResource does not decompress')
    # The archive directory is searched only by Script_LookupArchive, called only by ScriptProc_Start.
    for pattern, expected in ((r'\bScript_LookupArchive\b', {'ScriptProc_Start'}), (r'08614D6C', {'ScriptProc_Start'})):
        callers = {owner for owner, line in _code_refs(text) if re.search(pattern, line)}
        if callers != expected:
            failures.append(f'{pattern} referenced by {sorted(callers)}')
    return failures


# --- Decompressed terrain is read only as data (wk-dead4, D12) -------------------------------------
#
# Terrain_UnpackHPResource decompresses an AE6C entry to EWRAM 0x02030400; Terrain_LoadHP adds the
# header's offsets to the copy and hands the grid, boxes, paths and nav meshes to Terrain_SetGrid,
# Terrain_SetBoxes, Terrain_SetPaths and Terrain_SetNavMeshes, which store them in the terrain map
# (*gTerrainMap, 0x030052F4) at +4, +0xC, +0x10 and +0x14. `terrain_data_failures()` follows every
# value derived from that copy through gen/code.s and fails if one could become a code pointer:
#
# * tags: G the address of gTerrainMap, M the map, D a pointer into terrain data (the unpacked
#   result, the Set* arguments, a word loaded from M + 4/0xC/0x10/0x14, D plus anything), W a word
#   loaded from D (or a register derived from one), S a byte or halfword loaded from D (S shifted
#   left by 8 or more becomes W: a word assembled from pieces);
# * a register's tags are the union over every way into a label, iterated to a fixpoint (loops
#   included); stack slots are tracked by sp offset; tags passed in r0-r3 to a `bl` seed the
#   callee's arguments and a function returning a tag gives it to r0 after each call to it, both
#   to a whole-program fixpoint;
# * failures: W, D or M as the target of `bx`/`blx`/`mov pc` or of a call veneer (a function that
#   is only `bx rN`); W, D or M stored to memory other than the stack, except D stored to M at the
#   four field offsets (the setters); G or M stored anywhere; a `b` (tail call) out of a function
#   while a tag is live in r0-r3; an instruction that writes a tagged register in a way the tracker
#   does not model (reported, so a new form cannot hide a flow).
#
# By hand (stated in docs/BUGS.md D12): the map is reached only through gTerrainMap (no code loads
# the EngineMap's own address), and nothing reads 0x02030400 except through this result (the
# buffer's address is computed only in Terrain_UnpackHPResource; checked: no literal 0x0203040x).

TERRAIN_MAP = 0x030052F4
TERRAIN_FIELDS = (4, 0xC, 0x10, 0x14)
TERRAIN_SETTERS = ('Terrain_SetGrid', 'Terrain_SetBoxes', 'Terrain_SetPaths', 'Terrain_SetNavMeshes')
_REG = r'(?:r\d+|sl|sb|fp|ip|lr|sp|pc)'
_HIGH = {'sb': 'r9', 'sl': 'r10', 'fp': 'r11', 'ip': 'r12'}


TERRAIN_SECTIONS = {4: 'grid', 0xC: 'boxes', 0x10: 'paths', 0x14: 'nav'}
# Failures read by hand from the matched C types (each must still occur, or the review is stale).
# The tracker gives a load through the map plus a register index every section, since the index
# is not bounded; these sites index an array past the four pointer fields.
TERRAIN_REVIEWED = {
    'Trap_UpdateProbeContacts: str r1, [r0]':
        'by hand (C types): stores trap->serial, where trap = &gTerrainMap->traps[i] (EngineMap + 0x224 + '
        '0x2C * i, src/scene/terrain/path/Trap_UpdateProbeContacts.c); the word is the counter '
        'Trap_Register writes, not a terrain field',
}


def _reg(name):
    return _HIGH.get(name, name)


def _sections(t, kinds='DWS'):
    """The terrain sections the tags `t` carry ('all' for the whole copy; G or M: 'all')."""
    out = {x[2:] for x in t if isinstance(x, str) and x[0] in kinds and x[1:2] == ':'}
    return out | ({'all'} if any(isinstance(x, str) and x[0] in 'GM' for x in t) else set())


def _data(t, kinds):
    """The sections of the D, W or S tags in `t` (G and M not counted)."""
    return {x[2:] for x in t if isinstance(x, str) and x[0] in kinds and x[1:2] == ':'}


def _map_offsets(t):
    """Offsets from the terrain map that tags `t` hold ('M' is offset 0, 'M+k' offset k)."""
    return {int(x[2:]) if x != 'M' else 0 for x in t if isinstance(x, str) and x[0] == 'M' and x != 'M?'}


def _tag(kind, sections):
    return {f'{kind}:{s}' for s in sections}


def _terrain_function(function, lines, entry, call, veneers, failures):
    """Run one function from `entry` ({reg: tags}); `call(callee, {reg: tags})` gives the tags r0
    holds after a call. Return the tags r0 holds at an exit."""
    position = {line[:-1]: i for i, line in enumerate(lines) if line.endswith(':')}
    at_label = {}
    exits = set()
    incoming_stack = set(entry.get('stack', ()))
    entry = {r: t for r, t in entry.items() if r != 'stack'}
    for passes in range(200):
        changed = False
        state = ({r: set(t) for r, t in entry.items()}, {})
        live, compared = True, None
        for i, line in enumerate(lines):
            if line.endswith(':'):
                old = at_label.get(line[:-1], ({}, {}))
                regs = {r: set(t) for r, t in old[0].items()}
                slots = {k: set(t) for k, t in old[1].items()}
                if live:
                    for r, t in state[0].items():
                        regs.setdefault(r, set()).update(t)
                    for k, t in state[1].items():
                        slots.setdefault(k, set()).update(t)
                if (regs, slots) != old:
                    at_label[line[:-1]] = ({r: set(t) for r, t in regs.items()}, {k: set(t) for k, t in slots.items()})
                    changed = True
                state, live, compared = (regs, slots), True, None
                continue
            if not live:
                continue
            regs, slots = state

            def tags(r):
                return set(regs.get(_reg(r), ()))

            def named(r):
                return {t for t in tags(r) if isinstance(t, str)}

            def flow(label, current):
                old = at_label.setdefault(label, ({}, {}))
                grew = False
                for r, t in current[0].items():
                    if not t <= old[0].get(r, set()):
                        old[0].setdefault(r, set()).update(t)
                        grew = True
                for k, t in current[1].items():
                    if not t <= old[1].get(k, set()):
                        old[1].setdefault(k, set()).update(t)
                        grew = True
                return grew

            parts = line.replace(',', ' ').replace('{', ' ').replace('}', ' ').split()
            op, args = parts[0], [_reg(a) if not a.startswith('#') else a for a in parts[1:]]
            def fail(message, t):
                failures.append((frozenset(_sections(t)), f'{function}: {line}: {message}'))

            zero, compared = compared, None
            if op == 'cmp' and args[1:] == ['#0']:
                # `cmp rX, #0; beq`: rX is 0 on the equal side, no tag (and so is the stack slot
                # it was just loaded from)
                before = re.fullmatch(rf'ldr {args[0]}, \[sp(?:, #(0x[0-9a-f]+|\d+))?\]', lines[i - 1]) if i else None
                compared = (args[0], int(before[1] or '0', 0) if before else None)
                continue
            if re.fullmatch(r'b(?:eq|ne|cs|cc|hs|lo|mi|pl|vs|vc|hi|ls|ge|lt|gt|le|al)?', op) and args:
                if args[0] in position:
                    taken = state
                    if zero and op in ('beq', 'bne'):
                        cleared = ({**regs, zero[0]: set()},
                                   {**slots, **({zero[1]: set()} if zero[1] is not None else {})})
                        taken, state = (cleared, state) if op == 'beq' else (state, cleared)
                        regs = state[0]
                    changed |= flow(args[0], taken)
                elif any(named(r) for r in ('r0', 'r1', 'r2', 'r3')):
                    fail('leaves the function with a terrain value in r0-r3',
                         set().union(*(named(r) for r in ('r0', 'r1', 'r2', 'r3'))))
                live = op != 'b'
                continue
            if op in ('bx', 'blx') or line.startswith('mov pc'):
                target = args[-1]
                if target != 'lr' and not (op == 'bx' and i > 0 and lines[i - 1].startswith('pop')
                                           and target in lines[i - 1]):
                    if _sections(named(target)):
                        fail('branches to a terrain value', named(target))
                if op == 'bx' and (target == 'lr' or lines[i - 1].startswith('pop')):
                    exits.update(named("r0"))
                live = op == 'blx'
                continue
            if op == 'pop':
                if 'pc' in args:
                    exits.update(named("r0"))
                    live = False
                for a in args:
                    regs.pop(a, None)
                continue
            if op == 'bl' and args[0] in position:     # a long branch inside the function
                changed |= flow(args[0], state)
                live = False
                continue
            if op == 'bl':
                callee = args[0]
                if callee in veneers and _sections(named(veneers[callee])):
                    fail(f'calls a terrain value through {veneers[callee]}', named(veneers[callee]))
                if callee in veneers:
                    passed = set().union(*(named(r) for r in ('r0', 'r1', 'r2', 'r3') if r != veneers[callee]),
                                         *(t for t in slots.values()))
                    if passed - {'G'}:
                        fail('passes a terrain value to an indirect call', passed)
                passed = {r: named(r) for r in ('r0', 'r1', 'r2', 'r3') if named(r)}
                if stacked := set().union(*slots.values()) - {'G'} if slots else set():
                    passed['stack'] = stacked       # arguments past the fourth go on the stack
                for r in ('r0', 'r1', 'r2', 'r3', 'lr'):
                    regs.pop(r, None)
                if callee not in veneers:
                    result = call(callee, passed)
                    if result is None:
                        fail(f'calls {callee} (not in gen/code.s) with a terrain value',
                             set().union(*passed.values()))
                    elif result:
                        regs['r0'] = set(result)
                continue
            if op == 'push' or op in ('cmp', 'cmn', 'tst', 'nop'):
                continue
            if match := re.fullmatch(r'ldr (r\d+), _[0-9A-F]{8} @ =(0x[0-9A-Fa-f]+|\w+)', line):
                regs[match[1]] = {'G'} if match[2] == f'0x{TERRAIN_MAP:08X}' else set()
                continue
            if op in ('ldm', 'ldmia', 'stm', 'stmia'):
                base = args[0].rstrip('!')
                if op.startswith('ldm'):
                    loaded = _tag('W', _sections(named(base), 'D'))
                    for a in args[1:]:
                        regs[a] = set(loaded)
                else:
                    stored = set().union(*(named(a) for a in args[1:]))
                    offset = _sp_offset(regs, base)
                    if offset is not None:
                        for n, a in enumerate(args[1:]):
                            slots[offset + 4 * n] = named(a)
                        regs[base] = {('SP', offset + 4 * (len(args) - 1))}
                    elif _sections(stored, 'DW'):
                        fail(f'stores a terrain value {sorted(stored)}', stored - {t for t in stored if t[0] == 'S'})
                continue
            if match := _ACCESS.match(re.sub(r'\bsb\b', 'r9', re.sub(r'\bsl\b', 'r10', line))):
                kind, value, base, index = match[1], match[2], match[3], match[4]
                width = _WIDTH[kind]
                if base == 'pc':
                    regs[value] = set()
                    continue
                at = 0 if base == 'sp' else _sp_offset(regs, base)
                if at is not None:
                    k = None if index and not index.startswith('#') else \
                        at + (int(index[1:], 0) if index else 0)
                    if kind.startswith('ldr'):
                        # (a caller's stack slots may hold this function's fifth or later argument)
                        regs[value] = (set(slots.get(k, ())) if k is not None else
                                       set().union(*slots.values()) if slots else set()) | incoming_stack
                    elif k is not None:
                        slots[k] = named(value)
                    else:
                        for s in slots:
                            slots[s] |= named(value)
                    continue
                t = named(base) | (named(index) if index and not index.startswith('#') else set())
                offset = int(index[1:], 0) if index and index.startswith('#') else 0 if not index else None
                if kind.startswith('ldr'):
                    new = set()
                    if 'G' in t and width == 4 and offset == 0:
                        new.add('M')
                    if 'M?' in t and width == 4:
                        new |= _tag('D', TERRAIN_SECTIONS.values())
                    for base_offset in _map_offsets(t):
                        if width == 4 and offset is None:
                            new |= _tag('D', TERRAIN_SECTIONS.values())
                        elif width == 4 and base_offset + offset in TERRAIN_SECTIONS:
                            new |= _tag('D', [TERRAIN_SECTIONS[base_offset + offset]])
                    new |= _tag('W' if width == 4 else 'S', _data(t, 'D'))
                    regs[value] = new
                else:
                    stored = named(value)
                    if 'M' in t and offset in TERRAIN_SECTIONS and width == 4 and function in TERRAIN_SETTERS \
                            and stored <= _tag('D', ['all', TERRAIN_SECTIONS[offset]]):
                        continue
                    if _sections(stored, 'GMD') or (width == 4 and _sections(stored, 'W')):
                        fail(f'stores a terrain value {sorted(stored)}', stored - {x for x in stored if x[0] == 'S'})
                continue
            if not args or not re.fullmatch(r'r\d+|lr', args[0]):
                involved = set().union(*(named(a) for a in args if re.fullmatch(r'r\d+|lr', a))) - {'G'}
                if involved:
                    fail('form not modeled with a terrain value', involved)
                continue
            dest = args[0]
            sources = [a for a in args[1:] if re.fullmatch(r'r\d+|lr', a)]
            if 'sp' in args[1:]:
                imm = [int(a[1:], 0) for a in args[1:] if a.startswith('#')]
                regs[dest] = {('SP', imm[0] if imm else 0)} if op in ('mov', 'add', 'adds') else set()
                continue
            if '[' in line or 'pc' in args[1:]:
                regs[dest] = set()      # adr / add rX, pc: a code address, no terrain tag
                continue
            two = op in ('adds', 'subs', 'add', 'sub', 'ands', 'orrs', 'eors', 'bics', 'muls', 'adcs',
                         'sbcs', 'lsls', 'lsrs', 'asrs', 'rors') and len(args) == 2 and not args[1].startswith('#')
            t = set().union(*(named(s) for s in sources)) | (named(dest) if two else set())
            arithmetic = op in ('adds', 'add', 'subs', 'sub', 'mov', 'movs')
            new = set()
            if arithmetic:
                new |= _tag('D', _data(t, 'D'))
            else:
                new |= _tag('W', _data(t, 'D'))
            if 'G' in t and (op in ('mov', 'movs') or args[-1] == '#0'):
                new.add('G')
            if _map_offsets(t) and arithmetic:
                # the map moved, or offset by a constant: a field address
                imm = [int(a[1:], 0) for a in args[1:] if a.startswith('#')]
                if op.startswith('mov') or imm and len(sources) <= 1:
                    k = (imm[0] if imm else 0) * (-1 if op.startswith('sub') else 1)
                    new |= {f'M+{o + k}' if o + k else 'M' for o in _map_offsets(t)}
                else:
                    new.add('M?')       # map + a register: any field
            operands = [named(s) for s in sources] + ([named(dest)] if two else [])
            if not (arithmetic and len(operands) == 2 and any(_data(o, 'D') and not _data(o, 'W') for o in operands)):
                new |= _tag('W', _data(t, 'W'))     # (a pointer plus a loaded offset is a pointer)
            if small := _data(t, 'S'):
                shift = [int(a[1:], 0) for a in args[1:] if a.startswith('#')]
                # a byte or halfword grows to a word only by a shift or a multiply
                assembled = op == 'lsls' and (not shift or shift[0] >= 8) or op == 'muls'
                new |= _tag('W' if assembled else 'S', small)
            regs[dest] = new
        if not changed:
            break
    else:
        failures.append((frozenset({'all'}), f'{function}: the tracker did not converge'))
    return exits


def _sp_offset(regs, register):
    """The offset from sp a register holds (`mov rX, sp`, `add rX, sp, #k`), if it is one known
    value on every path."""
    values = regs.get(register, set())
    offsets = {t[1] for t in values if isinstance(t, tuple)}
    return offsets.pop() if len(offsets) == 1 and len(values) == 1 else None


def _merge_continuations(code):
    """gen/code.s splits a few long functions at a label reached only by `bl` long branches from
    the function before it (sub_08124240 is the tail of SpreadShot_ResolveTerrain). Such a
    `sub_` piece, referenced by nothing else, is appended to the function before it as a label."""
    names = list(code)
    refs = {}
    for f, lines in code.items():
        for line in lines:
            if line.endswith('_func_start ' + line.split()[-1]):
                continue
            for token in re.findall(r'\bsub_[0-9A-F]{8}\b', line):
                refs.setdefault(token, set()).add(f if line.startswith('bl ') else None)
    out = {}
    previous = None
    for name in names:
        if name.startswith('sub_') and previous is not None and refs.get(name) == {previous}:
            out[previous] = out[previous] + [f'{name}:'] + code[name]
            continue
        out[name] = list(code[name])
        previous = name
    return out


def terrain_data_failures(code, entry=('Terrain_LoadHP',), unpack='Terrain_UnpackHPResource',
                          reviewed_only=TERRAIN_REVIEWED):
    """Failures of the claim that the unpacked AE6C copy is read only as data (see above)."""
    code = _merge_continuations(code)
    veneers ={f: _reg(lines[0].split()[1]) for f, lines in code.items()
               if lines and re.fullmatch(r'bx (r\d+|sl|sb|fp|ip)', lines[0]) and lines[0] != 'bx lr'}
    failures = []
    failures += [(frozenset({'all'}), f'{f}: a literal 0x0203040x names the terrain buffer directly')
                 for f, lines in code.items() if f != unpack
                 and any(re.search(r'@ =0x0203040[0-9A-F]\b', line) for line in lines)]
    # Context-sensitive: each (function, tags of r0-r3 at entry) is analyzed on its own, so a
    # shared helper called once with terrain data does not taint every other caller's result.
    sources = {f for f, lines in code.items() if any(f'@ =0x{TERRAIN_MAP:08X}' in l for l in lines)}
    callers = {}
    for f, lines in code.items():
        for line in lines:
            if line.startswith('bl '):
                callers.setdefault(line[3:], set()).add(f)
    producers, frontier = set(sources) | {unpack}, list(sources) + [unpack]
    while frontier:         # functions from which a source is reachable: may return a tag unprompted
        for caller in callers.get(frontier.pop(), ()):
            if caller not in producers:
                producers.add(caller)
                frontier.append(caller)
    summary, users, found_in = {(unpack, frozenset()): {'D:all'}}, {}, {}
    work = [(f, frozenset()) for f in sorted((sources | set(entry)) & set(code))]
    queued = set(work)

    def run(context):
        function, key = context
        entry_tags = {r: set(t) for r, t in key}

        def call(callee, passed):
            if callee.startswith('__'):     # libgcc arithmetic (division): a value of its inputs
                t = set().union(*passed.values()) if passed else set()
                return _tag('W', _data(t, 'DW')) | _tag('S', _data(t, 'S'))
            if callee not in code:
                return None if any(t - {'G'} for t in passed.values()) else set()
            if not passed and callee not in producers:
                return set()
            if callee == unpack:
                return {'D:all'}
            key = (callee, frozenset((r, frozenset(t)) for r, t in passed.items()))
            users.setdefault(key, set()).add(context)
            if key not in summary and key not in queued:
                queued.add(key)
                work.append(key)
            return summary.get(key, set())

        found = []
        exits = _terrain_function(function, code[function], entry_tags, call, veneers, found)
        found_in[context] = found
        if not exits <= summary.get(context, set()):
            summary.setdefault(context, set()).update(exits)
            for user in users.get(context, ()):
                if user not in queued:
                    queued.add(user)
                    work.append(user)
        summary.setdefault(context, set())

    for _ in range(200000):
        if not work:
            break
        context = work.pop()
        queued.discard(context)
        run(context)
    else:
        failures.append((frozenset({'all'}), 'terrain data analysis did not converge'))
    for found in found_in.values():
        failures += found
    if unpack not in code:
        failures.append((frozenset({'all'}), f'{unpack} missing'))
    reviewed = {f for f in failures if f[1].rsplit(': ', 1)[0] in reviewed_only}
    if reviewed_only:
        failures += [(frozenset({'all'}), f'reviewed terrain failure no longer occurs: {site}')
                     for site in reviewed_only if site not in {f[1].rsplit(': ', 1)[0] for f in reviewed}]
    failures = [f for f in failures if f not in reviewed]
    return sorted(set(failures), key=lambda f: f[1]), sorted({f for f, _ in found_in})


def terrain_windows(rom, values, entries=None):
    """[(entry address, offset in the unpacked copy, section)] of every four-byte window in an
    unpacked AE6C entry equal to one of `values`; the section comes from the HP header's offsets."""
    out = []
    for kind, _, address, size, data, used in entries if entries is not None else lz77_entries(rom):
        if kind != TERRAIN_TYPE or data is None:
            continue
        hp = data.find(b'HP\0\0')
        offsets = struct.unpack_from('<4I', data, hp + 4) if hp >= 0 else ()
        starts = sorted((hp + o, name) for o, name in zip(offsets, TERRAIN_SECTIONS.values()) if o)
        for value in values:
            for w in _words(data, value):
                at = w - ROM
                section = 'header' if at < (starts[0][0] if starts else len(data)) else \
                    [name for start, name in starts if start <= at][-1]
                if any(at < start < at + 4 for start, _ in starts):
                    section = 'straddles a section boundary'
                out.append((address, at, section))
    return out


def _code_refs(text):
    """(function, line) for every branch or literal line of gen/code.s text, labels excluded."""
    current = None
    for line in text.splitlines():
        if match := re.match(r'^(\w+): @ 0x', line):
            if not line.startswith('_'):
                current = match[1]
            continue
        if line.startswith('\t') and (BRANCH.match(line) or '@ =' in line):
            yield current, line


def pointer_facts():
    """Locations the project's pointer maps mark as holding a pointer."""
    facts = set()
    for pointers in POINTER_MAPS:
        if pointers.exists():
            facts |= {int(t, 16) for t in pointers.read_text().split() if re.fullmatch(r'[0-9A-Fa-f]{8}', t)}
    return facts


def checked_exclusions(rom, excluded, facts=None):
    """(kept, failures) of the resource rule's excluded spans (notes/audit-reach-2_2026-12-07.md).

    A span is excluded only if no aligned word anywhere in the ROM outside the kept spans (code
    literal pools and data alike) equals an address inside it or its start; a span some word
    points into is kept as ordinary data (a coincidental constant costs only that span). It is a
    failure if a span holds a location the pointer facts mark as a pointer. Repeated until no span
    is dropped, since a dropped span's words count as data."""
    import numpy as np
    facts = pointer_facts() if facts is None else facts
    spans = sorted((s, e, r) for s, e, r in excluded)
    failures = []
    for fact in sorted(facts):
        s, e, r = spans[bisect_index(spans, fact)] if spans else (0, 0, '')
        if s <= fact and fact + 4 <= e:
            failures.append(f'pointer fact {fact:08X} inside {r} {s:08X}-{e:08X}')
    words = np.frombuffer(rom[:len(rom) // 4 * 4], dtype='<u4').astype(np.int64)
    locations = ROM + 4 * np.arange(len(words), dtype=np.int64)
    while spans:
        starts = np.array([s for s, _, _ in spans], dtype=np.int64)
        ends = np.array([e for _, e, _ in spans], dtype=np.int64)
        i = np.clip(np.searchsorted(starts, locations, side='right') - 1, 0, None)
        inside = (locations >= starts[i]) & (locations + 4 <= ends[i])
        k = np.searchsorted(starts, words, side='right') - 1
        into = (k >= 0) & (words >= starts[np.clip(k, 0, None)]) & (words < ends[np.clip(k, 0, None)])
        hit = set(int(t) for t in k[into & ~inside])
        if not hit:
            break
        spans = [span for n, span in enumerate(spans) if n not in hit]
    return spans, failures


def bisect_index(spans, location):
    import bisect
    return max(bisect.bisect_right(spans, (location, 1 << 40)) - 1, 0)


def resource_rules(rom, path=Path('gen/code.s')):
    """(excluded [(start, end, reason)], blobs [(entry address, decompressed bytes)], failures)."""
    import bisect
    failures = []
    excluded = [(s, e, 'PCM sample body') for s, e in sample_bodies(rom)]
    entries = lz77_entries(rom)
    terrain = [e for e in entries if e[0] == TERRAIN_TYPE]
    if len(terrain) != 528:
        failures.append(f'{len(terrain)} LZ77 terrain entries, expected 528')
    for kind, name, address, size, data, used in terrain:
        if data is None or used > size:
            failures.append(f'terrain entry {name:04X} at {address:08X} is not a whole LZ77 stream')
        else:
            excluded.append((address, address + used, f'terrain entry {name:04X} (LZ77)'))
    failures += _terrain_reader_failures(rom, path)
    import map_payloads
    with Path('symbols/functions.csv').open(newline='') as stream:
        names = {r['name']: int(r['addr'], 16) for r in csv.DictReader(stream)}
    map_spans, map_failures = map_payloads.exclusions(rom, entries, _code_functions(path), names)
    excluded += map_spans
    failures += map_failures
    # The only BIOS decompression the code uses is LZ77 to WRAM (svc 0x11): no Huffman (0x13), RLE
    # (0x14, 0x15) or VRAM LZ77 (0x12) data can hide pointers that the LZ77 scan below misses.
    other = sorted(set(re.findall(r'\bsvc #(0x1[2-8])\b', path.read_text() if path.exists() else '')))
    if other:
        failures.append(f'BIOS decompression calls {other}: their inputs are not scanned decompressed')
    # No pointer of the project's pointer maps points into an excluded body: its bytes are reached
    # only through the sample header or the archive lookup. The maps are symbols/pointers.txt
    # (words the emulator saw loaded as pointers) and gen/pointers.txt (the relocatable build's
    # pointer scan) outside the script image; inside the image the scan's hits are bytecode, whose
    # real 32-bit operands are decoded and checked instead. (A scan of every aligned word is no
    # use: flag constants such as 0x08808850 in literal pools land in the 3.6 MB by chance.)
    spans = sorted(excluded)

    def into(value):
        i = bisect.bisect_right(spans, (value, 1 << 40)) - 1
        return spans[i][2] if i >= 0 and spans[i][0] < value < spans[i][1] else None

    sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
    import gcx
    image = (gcx.IMAGE, ROM + main_block(gcx, gcx.Image(rom))[1])     # main_block gives file offsets
    for pointers in POINTER_MAPS:
        if not pointers.exists():
            failures.append(f'{pointers} missing: cannot check pointers into excluded bytes')
            continue
        for line in pointers.read_text().split():
            if not re.fullmatch(r'[0-9A-Fa-f]{8}', line):
                continue
            location = int(line, 16)
            if not ROM <= location < ROM + len(rom) - 3 or image[0] <= location < image[1]:
                continue
            value, = struct.unpack_from('<I', rom, location - ROM)
            if body := into(value):
                failures.append(f'pointer {value:08X} at {location:08X} ({pointers}) points into {body}')
    for label, lines in script_blocks(rom):
        for _, text in lines:
            for token in re.findall(r'\b0x[0-9a-f]{7,8}\b', text):
                if body := into(int(token, 16)):
                    failures.append(f'script constant {token} in {label} points into {body}')
    blobs = [(address, data) for _, _, address, size, data, used in entries if data is not None and used <= size]
    excluded, problems = checked_exclusions(rom, excluded)
    return excluded, blobs, failures + problems


# --- Independent rechecks of the closure (notes/audit-reach_2026-12-07.md) -----------------------
#
# The closure trusts gen/code.s for the instruction edges. Two cheap checks do not:
# `call_audit` decodes the ROM bytes of every live body at every halfword (Thumb) or word (ARM)
# and fails if a branch, call or pc-relative address lands on a dead function; `mode_audit` fails
# if a function's functions.csv mode disagrees with the `// COMPILER:` line of the C file that
# defines it, or if a dead Thumb-labelled function starts with ARM code (the 2026-12-07 audit
# found six ARM RFU functions labelled thumb, whose calls gen/code.s could not show). A third,
# `play_audit`, fails if the game ran a dead function in ordinary play.

ARM_START = ((0xFFFFFFFF, 0xE1A0C00D),    # mov ip, sp: the APCS frame agbcc -marm emits
             (0xFFFF0000, 0xE92D0000),    # stmfd sp!, {...}
             (0xFFFFFFF0, 0xE12FFF10))    # bx rN: an ARM trampoline


HEADER = (0x08000004, 0x080000C0)


def guess_modes(graph, rom, modes, path=Path('gen/code.s')):
    """modes plus, for every start functions.csv does not list, 'arm' if gen/code.s declares it
    with arm_func_start, begins with an ARM prologue (ARM_START) or its first two words have the
    'always' condition, and 'thumb' otherwise (sub_0822F1B8 is ARM and unlisted)."""
    out = dict(modes)
    text = path.read_text() if path.exists() else ''
    for match in re.finditer(r'arm_func_start (\w+)\n\1: @ 0x([0-9A-F]{8})', text):
        out.setdefault(int(match[2], 16), 'arm')
    for start in graph.starts:
        if start not in out and ROM <= start < graph.code_end - 3:
            words = struct.unpack_from('<4I', rom, start - ROM)
            # In Thumb code two such words need two unconditional branches in a row at odd halfwords.
            arm = any(words[0] & m == v for m, v in ARM_START) or all(w >> 28 == 0xE for w in words[:2])
            out[start] = 'arm' if start % 4 == 0 and arm else 'thumb'
    return out


def symbol_modes(path=Path('symbols/functions.csv')):
    """{address: 'arm' | 'thumb'} from symbols/functions.csv."""
    import csv
    with path.open(newline='') as source:
        return {int(r['addr'], 16): r['mode'] for r in csv.DictReader(source)}


DEFINITION = re.compile(r'^[A-Za-z_][^;{}()=#/]*?\b(\w+)\s*\([^;{}]*\)\s*\{', re.M)


def source_modes(root=Path('src')):
    """{function name: (mode, file)} for every function a C file under root defines (or includes
    with INCLUDE_ASM), the mode being that file's `// COMPILER:` line (agbcc_arm is ARM)."""
    found = {}
    for path in sorted(root.rglob('*.c')):
        text = path.read_text(errors='replace')
        mode = 'arm' if re.search(r'^//\s*COMPILER:\s*\w*_arm\b', text, re.M) else 'thumb'
        names = {m[1] for m in DEFINITION.finditer(text)} - {'if', 'while', 'for', 'switch', 'return'}
        names |= set(re.findall(r'INCLUDE_ASM\("[^"]*", (\w+)\)', text))
        for name in names:
            found.setdefault(name, (mode, str(path)))
    return found


def _sext(value, bits):
    sign = 1 << (bits - 1)
    return (value & (sign - 1)) - (value & sign)


def decoded_targets(rom, start, end, mode):
    """[(location, target, kind)] of every branch, call and pc-relative address in rom[start:end)
    decoded at every halfword (thumb) or word (arm), whether or not it is an instruction."""
    import numpy as np
    out = []
    if mode == 'thumb':
        start += start & 1
        h = np.frombuffer(rom[start - ROM:end - ROM + 2], dtype='<u2').astype(np.int64)
        n = (end - start) // 2
        h, nxt = h[:n], h[1:n + 1] if len(h) > n else np.append(h[1:n], 0)
        pc = start + 2 * np.arange(n, dtype=np.int64) + 4
        bl = np.nonzero(((h & 0xF800) == 0xF000) & ((nxt & 0xF800) == 0xF800))[0]
        hi = h[bl] & 0x7FF
        hi = hi - ((hi & 0x400) << 1)
        out += [(int(pc[i] - 4), int(pc[i] + (int(o) << 12) + (int(l) << 1)), 'bl')
                for i, o, l in zip(bl, hi, nxt[bl] & 0x7FF)]
        b = np.nonzero((h & 0xF800) == 0xE000)[0]
        out += [(int(pc[i] - 4), int(pc[i]) + 2 * _sext(int(h[i]) & 0x7FF, 11), 'b') for i in b]
        bc = np.nonzero(((h & 0xF000) == 0xD000) & ((h & 0x0F00) < 0x0E00))[0]
        out += [(int(pc[i] - 4), int(pc[i]) + 2 * _sext(int(h[i]) & 0xFF, 8), 'bcc') for i in bc]
        add = np.nonzero((h & 0xF800) == 0xA000)[0]
        out += [(int(pc[i] - 4), (int(pc[i]) & ~3) + 4 * (int(h[i]) & 0xFF), 'add pc') for i in add]
    else:
        start = (start + 3) & ~3
        n = (end - start) // 4
        w = np.frombuffer(rom[start - ROM:start - ROM + 4 * n], dtype='<u4').astype(np.int64)
        pc = start + 4 * np.arange(n, dtype=np.int64) + 8
        br = np.nonzero(((w >> 25) & 7 == 5) & ((w >> 28) != 0xF))[0]
        out += [(int(pc[i] - 8), int(pc[i]) + 4 * _sext(int(w[i]) & 0xFFFFFF, 24), 'arm b') for i in br]
        add = np.nonzero((w & 0x0FFF0000) == 0x028F0000)[0]
        for i in add:
            rot, imm = (int(w[i]) >> 8 & 0xF) * 2, int(w[i]) & 0xFF
            out.append((int(pc[i] - 8), int(pc[i]) + ((imm >> rot | imm << (32 - rot)) & 0xFFFFFFFF), 'arm add pc'))
    return out


def guarded_pairs(functions):
    """{(caller, callee)}: references the reviewed groups allow from their guarded callers."""
    by_name = {f.name: a for a, f in functions.items()}
    pairs = set()
    for members, _, _, *rest in GROUPS.values():
        for caller in (rest[0] if rest else {}):
            pairs |= {(by_name.get(caller), by_name.get(m)) for m in members}
    return pairs


def call_audit(graph, rom, dead, modes, allowed=frozenset()):
    """Failures: a branch, call or pc-relative address decoded anywhere in a live body that lands
    on a dead function (bl/arm b anywhere in it; b, bcc and add pc on its first byte)."""
    import reach
    failures = []
    starts = graph.starts
    for i, start in enumerate(starts):
        if start in dead:
            continue
        end = starts[i + 1] if i + 1 < len(starts) else graph.code_end
        overlay = next(((s, e) for s, e in reach.OVERLAYS if s <= start < e), None)
        for location, target, kind in decoded_targets(rom, start, end, modes.get(start, 'thumb')):
            if start == ROM and HEADER[0] <= location < HEADER[1]:
                continue    # the entry's body holds the cartridge header (logo, title, checksums)
            if overlay and not overlay[0] <= target < overlay[1]:
                continue    # copied to RAM: a relative branch out of the overlay is not into ROM code
            owner = graph.owner(target)
            if owner not in dead or (start, owner) in allowed:
                continue
            word, = struct.unpack_from('<I', rom, (location & ~3) - ROM)
            if kind in ('b', 'bcc', 'add pc') and start <= word & ~1 < end:
                continue    # a jump-table word (an address in its own body) is data, not an instruction
            if kind in ('bl', 'arm b') or target & ~1 == owner:
                failures.append(f'{kind} at {location:08X} in live {start:08X} {graph.names.get(start, "")} '
                                f'-> {target:08X} in dead {owner:08X} {graph.names.get(owner, "")}')
    return failures


def mode_audit(graph, rom, dead, modes, sources):
    """Failures: a functions.csv mode that disagrees with its C file's COMPILER line, or a dead
    function labelled thumb that starts with an ARM prologue."""
    failures = []
    for address, mode in modes.items():
        name = graph.names.get(address, '')
        if name in sources and sources[name][0] != mode:
            failures.append(f'{address:08X} {name} is {mode} in symbols/functions.csv, '
                            f'{sources[name][0]} by {sources[name][1]}')
    for address in sorted(dead):
        if modes.get(address, 'thumb') != 'thumb' or not ROM <= address < graph.code_end:
            continue
        word, = struct.unpack_from('<I', rom, address - ROM)
        if any(word & mask == value for mask, value in ARM_START):
            failures.append(f'dead {address:08X} {graph.names.get(address, "")} is labelled thumb '
                            f'but starts with ARM code {word:08X}')
    return failures


def staged_audit(functions, closure, staged):
    """Failures: a function the ROM entered in a staged recipe that no root reaches even with every
    script row a root (only a missing edge explains it)."""
    return [f'{a:08X} {functions[a].name if a in functions else ""} entered by the ROM in a staged recipe'
            for a in sorted(set(staged) & set(closure))]


def play_audit(functions, dead, ran):
    """Failures: a function proven dead that the game ran in ordinary play."""
    return [f'{a:08X} {functions[a].name if a in functions else ""} ran in ordinary play'
            for a in sorted(set(ran) & set(dead))]


def proven(functions, names, code, rom, ran=frozenset(), graph=None, modes=None, sources=None,
           resources=None, staged=frozenset()):
    """Addresses of every function proven dead: the reviewed groups, each of which must pass its
    check, and the static closure `unreachable()`. Raises if a group fails, or if the closure
    fails a recheck: `call_audit`, `mode_audit`, and `play_audit` against `ran`, the functions
    with an ordinary-play ROM agreement (the ledger build passes them), and `staged_audit` against
    `staged`, every other function the ROM entered in a recipe."""
    import reach
    resources = resource_rules(rom) if resources is None else resources
    resources = (checked_exclusions(rom, resources[0])[0],) + tuple(resources[1:])
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom, excluded=resources[0],
                                            blobs=resources[1]):
        if failures:
            raise SystemExit(f'dead-code group {group!r} no longer proven:\n  ' + '\n  '.join(failures[:20]))
        dead |= addresses
    graph = graph or reach.Graph(functions, rom_path=None, rom=rom)
    groups = set(dead)
    dead |= unreachable(functions, rom, dead, graph, resources)
    # Staged recipes call script commands directly, so a function they entered may be dead only by
    # the unused-row rule (D10); it must not be dead with every script row counted as a root.
    staged = set(staged) - set(ran)
    without_rows = unreachable(functions, rom, groups, graph, resources, rows_as_roots=True) if staged else set()
    modes = symbol_modes() if modes is None else modes
    decoding = guess_modes(graph, rom, modes)      # unlisted functions: mode by declaration or bytes
    sources = source_modes() if sources is None else sources
    failures = (play_audit(functions, dead, ran) + staged_audit(functions, without_rows, staged)
                + mode_audit(graph, rom, dead, modes, sources)
                + call_audit(graph, rom, dead, decoding, guarded_pairs(functions)))
    if failures:
        raise SystemExit('dead_code.py: the closure fails a recheck (an edge is missing; see '
                         'notes/audit-reach_2026-12-07.md):\n  ' + '\n  '.join(failures[:20]))
    return dead


def main():
    sys.path.insert(0, str(Path(__file__).resolve().parent))
    from rebuild import inventory
    import frontier
    functions = inventory()
    names, code = frontier.disassembly(Path('gen/code.s'))
    names.update((f.name, a) for a, f in functions.items())
    rom = Path('baserom.gba').read_bytes()
    resources = resource_rules(rom)
    excluded, blobs, problems = resources
    print(f'resource rule: {len(excluded)} excluded bodies ({sum(e - s for s, e, _ in excluded)} bytes), '
          f'{len(blobs)} LZ77 entries scanned decompressed; {"HOLDS" if not problems else "FAILS"}')
    for problem in problems:
        print('  !', problem)
    dead = set()
    for group, addresses, failures in check(functions, names, code, rom, excluded=excluded, blobs=blobs):
        print(f'{group}: {len(addresses)} functions, {"PROVEN" if not failures else "FAILED"}')
        print('  ' + GROUPS[group][2])
        for a in sorted(addresses):
            print(f'  {a:08X} {functions[a].name}')
        for failure in failures:
            print('  !', failure)
        dead |= addresses
    for group, addresses, failures in check(functions, names, code, rom, CANDIDATES, excluded, blobs):
        if group not in CANDIDATES:
            continue
        print(f'candidate {group}: {len(addresses)} functions, not counted')
        print('  ' + CANDIDATES[group][2])
        data = [f for f in failures if f.startswith('data check')]
        words = [f for f in failures if f.startswith('pointer word') and int(f.split()[-1], 16) >= 0x0824DAFC]
        other = [f for f in failures if f not in data and f not in words]
        print(f'  data check {"passes" if not data else "FAILS"}; {len(words)} words in data outside the code; '
              f'{len(other)} other references')
        for failure in data + other:
            print('  !', failure)
    # The decompressed terrain words (wk-dead4): which section each window lies in, and whether
    # the tracker finds a reader of that section that could use a word as code.
    terrain, analyzed = terrain_data_failures(_code_functions(Path('gen/code.s')))
    dirty = set().union(*(s for s, _ in terrain)) if terrain else set()
    print(f'terrain data readers: {len(analyzed)} functions followed; sections with a use the tracker '
          f'cannot clear: {sorted(dirty) or "none"} ({len(terrain)} sites); reviewed by hand: {len(TERRAIN_REVIEWED)}')
    members = [a for group in CANDIDATES.values() for a in (names.get(n) for n in group[0]) if a]
    for entry, at, section in terrain_windows(rom, [v for a in members for v in (a, a | 1)]):
        state = 'clean' if section not in dirty and 'all' not in dirty and section in TERRAIN_SECTIONS.values() \
            else 'not cleared'
        print(f'  window in terrain entry {entry:08X} at +{at:X}: {section} section, {state}')
    # The player-cue candidate's start variable (wk-dead4).
    writes, problems = cue_variable_writes(rom)
    values = {v for _, v in writes['assign']} | {0}
    scenes, walks = cue_global_walk(rom, values)
    print(f'cue variable r700[0x2b0]: {len(writes["assign"])} constant assignments {sorted(values - {0})}, '
          f'{writes["start"]} cutscene starts read it, {len(writes["other"])} other operands may write it '
          f'(indices not bounded); C: {"reviewed users only" if not problems else problems}')
    print(f'  walked from every assigned value and 0 (no liveness): scenes {scenes}; '
          f'{sum(len(c) for *_, c in walks)} cue 41/42 messages; walks that fail: '
          f'{[(s, f) for s, f, p, _ in walks if p]}')
    # The monster state tables indexed by actor +0x2AA (wk-dead5): per-kind writer sets.
    import kind_writers
    print('\n'.join(kind_writers.summary(_code_functions(Path('gen/code.s')), rom,
                                         {f.name: a for a, f in functions.items()})))
    rows = unused_script_rows(rom)
    closure = unreachable(functions, rom, dead, resources=resources)
    print(f'static closure: {len(closure)} functions no root reaches (tools/portcov/reach.py); '
          f'{len(rows)} script table rows no instruction selects')


if __name__ == '__main__':
    main()
