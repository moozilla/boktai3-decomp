"""Specs for tools/portcov/stage_recipe.py: staged-on-both recipes for the coverage frontier.

Each spec: `checkpoint` (bank save), `settle` (polls after the player appears in the saved
room before the first block), `steps` (each `{'after': polls, 'block': [statements]}`,
statements built with tools/showcase/gclasm.py), optional `input` (controller runs after the
last block) and `tail` (idle frames before the close). Every block stores its observable
result in a `staged-results-v1` word (`store`, `store_nonzero`), so the closing outcome names
what the staged functions computed or changed, and the stage-omitted control leaves it 0.
"""
import gclasm as g


def _slot(n):
    return g.r700(0x3E0 + 4 * n, t=9)


def store(n, *stmts, offset=0x100):
    """result{n} = offset + the value of { stmts } (the last command's result)."""
    return g.Set(_slot(n), g.Block(list(stmts)), offset, '+')


def gs(offset, t=9):
    """gs[offset]:t, a field of gGameState as GCL reads it (t9 a word, t2 a byte)."""
    return g.Var(0x10000000 | t << 24 | 0x800000 | offset)


def changed(n, var, *stmts):
    """result{n} = the bits of var that { stmts } changed (var before XOR var after)."""
    return [g.Set(_slot(n), var), *stmts, g.Set(_slot(n), var, _slot(n), '^')]


def cmd(key, **kw):
    """`command KEY -k v ...`: a registry routine on existing game state."""
    return g.command(key, **kw)


def cmdp(key, *args, **kw):
    """`command KEY arg... -k v ...`: positional operands after the key (ids, coordinates,
    or a variable reference such as `slot(n)` for commands that write through one)."""
    return g.Cmd('command', [g.Hash(key), *args],
                 [(k, v if isinstance(v, (list, tuple)) else [v]) for k, v in kw.items()])


slot = _slot


def bitmask(n, query, count=32):
    """result{n} = OR of (query(k) != 0) << k for k < count: one query command per bit."""
    stmts = [g.Set(_slot(n), 0)]
    for k in range(count):
        stmts.append(g.Set(_slot(n), _slot(n), g.Block([query(k)]), 0, '!=', k, '<<', '|'))
    return stmts


# Dark Castle after Dual Armor (scene 5846, story 169): no enemy or boss acts while the blocks run.
QUIET = '0063'

SPECS = {
    # Script queries of the saved game: equipment, inventory, books, save header.
    'save-queries': {
        'checkpoint': QUIET,
        'steps': [
            {'block': [store(0, cmd(0x83E7, m=1)),            # GameState_HasEquipmentFromScript
                       store(1, cmd(0xEBF1)),                 # ForgingBook_HasDiscoveredAllItems
                       store(2, cmd(0x2572)),                 # GameState_CountCollectedConsumableTypes
                       store(3, cmd(0xED2E)),                 # SaveData_IsHeaderValid
                       store(4, cmd(0x3E93)),                 # SaveData_GetUnusedStatus
                       store(5, cmd(0x3C48)),                 # SaveData_GetSaveRequest
                       store(6, cmd(0xF11C, w=1))]},          # Inventory_ContainsFromScript
        ],
    },
    # Script setters of saved game-state flags, each read back through gs[...].
    'game-state-setters': {
        'checkpoint': QUIET,
        'steps': [
            {'block': [*changed(0, gs(0x5BC), cmd(0xDA19, i=30)),          # GameState_SetWorldMapFlagFromScript
                       *changed(1, gs(0x72C), cmd(0x194A, i=30)),          # ForgingBook_RecordWeaponDiscoveryFromScript
                       *changed(2, gs(0x724), cmd(0xB0CE, i=47)),          # ForgingBook_RecordItemDiscoveryFromScript
                       store(3, cmd(0x7CE7, s=0)),                         # Script_GetSelectedStateSlot
                       *changed(4, gs(0x5C0), cmd(0x0BFD, s=0, i=0))]},    # GameState_ClearAreaFlagFromScript
        ],
    },
}

# Player script cues (src/player/cutscene/player_script_cues.c), one block every 40 polls,
# each checked one and twenty polls later: the -d facing, the -e parameter, the completion flag.
_CUES = [  # key, function, keywords
    (0xCAFE, 'ScriptActor_StartAimSequenceFromScript', 'de'),
    (0xAF43, 'ScriptActor_StartAimSequenceVariant2FromScript', 'de'),
    (0xDDEE, 'ScriptActor_StartAimHoldAFromScript', 'de'),
    (0xC233, 'ScriptActor_StartAimHoldAVariant2FromScript', 'de'),
    (0xB683, 'ScriptActor_StartAimHoldBFromScript', 'de'),
    (0x9AC8, 'ScriptActor_StartAimHoldBVariant2FromScript', 'de'),
    (0xD40E, 'ScriptActor_AimFromScript', 'de'),
    (0x1F3B, 'ScriptActor_ShootFromScript', 'le'),
    (0xEA96, 'ScriptActor_StartMotion7Variant3FromScript', 'de'),
    (0x7A25, 'ScriptActor_PlayMotion29FromScript', 'de'),
    (0x1343, 'ScriptActor_StartMotion29BFromScript', 'de'),
    (0x172D, 'ScriptActor_PlayMotion30FromScript', 'de'),
    (0x4127, 'ScriptActor_EndMotion30FromScript', 'e'),
    (0x490F, 'ScriptActor_StartFormMotionFromScript', 'e'),
    (0x58D7, 'ScriptActor_FaceFromScript', 'de'),
    (0x827A, 'ScriptActor_FaceSideFromScript', 'r'),
    (0xE4A3, 'ScriptActor_KneelGaspFromScript', 'd'),
    (0x8FA3, 'ScriptActor_RequestFromScript', 'p'),
]


def _cue(n, key, letters):
    values = {'d': (n * 3 + 1) % 8, 'e': 0x20 + n, 'l': 0x20 + n, 'r': 1, 'p': 2}
    return {'after': 40, 'observe': [1, 20], 'block': [cmd(key, **{k: values[k] for k in letters})]}


SPECS['player-cues'] = {
    'checkpoint': QUIET,
    'observer': 'staged-player-cue-v1',
    'steps': [
        # Queries before any cue: script status s0 (Player_TestScriptStatus) and the
        # bit-20 status flag (ScriptActor_TestFlagBit20FromScript).
        {'block': [store(0, cmd(0xDD0E, s=0)), store(1, cmd(0x70C6))]},
        *[_cue(n, key, letters) for n, (key, _, letters) in enumerate(_CUES)],
        # Slot, field and timed-event commands, then the life/energy maximum (projection life).
        {'after': 40, 'observe': [1], 'block': [cmd(0x650B, s=0, t=3), cmd(0x89C6, s=0), cmd(0xE9E2),
                                               store(0, cmd(0x4A8D)), store(1, cmd(0xDD0E, s=1))]},
        {'after': 20, 'observe': [1], 'block': [cmd(0xC3A7, l=200, e=150)]},
    ],
    'tail': 60,
}

# Scene and field queries with no object of their kind in the room: each returns its
# "absent" answer (0 or -1), which the ROM and port must agree on.
SPECS['scene-queries'] = {
    'checkpoint': QUIET,
    'steps': [
        {'block': [store(0, cmd(0x3062)),                 # OrbitBackground_QueryEnabledFromScript
                   store(1, cmd(0x7A75)),                 # MovingPlatform_GetSelectedMemberId
                   store(2, cmdp(0xE019, 1)),             # SceneActorRegistry_TestScriptActorLiving
                   store(3, cmdp(0x6790, 1)),             # SceneActorRegistry_TestScriptActorPresent
                   store(4, cmd(0xDFAB, n=1)),            # WoodenCrate_GetFlagsFromScript
                   store(5, cmd(0x3215, i=0)),            # FloorTrapPool_IsReadyFromScript
                   store(6, cmd(0xC46E, i=0)),            # HitSwitch_GetCompletionFromScript
                   store(7, cmd(0xB6CE, n=0))]},          # RepeatedEffect_GetStateFromScript
    ],
}

# Commands that write through a variable reference, the play-time counter, and the
# equipment inventory read back as a bitmask of held IDs 0-31.
SPECS['reference-queries'] = {
    'checkpoint': QUIET,
    'steps': [
        {'block': [store(0, cmdp(0x78EE, slot(0))),       # StrikeTrap_ScriptGetActiveCount
                   cmd(0xA7CE, k=5),                      # Script_ConsumeOptionalKeywordValue: void, so no store (see notes)
                   cmdp(0x1722, slot(2)),                 # PileDriver_WriteScriptStatus: void; writes result2 itself
                   store(3, cmdp(0xA39F, 0, 0, slot(3))),  # Terrain_GetFloorKindFromScript
                   store(4, cmdp(0x4B41, 0, 0, slot(4))),  # Terrain_GetCellWordFromScript
                   cmdp(0x81C4, slot(5)),                 # SaveData_WritePlayFramesToScript
                   cmd(0xEAAC),                           # SceneLifecycle_DisablePlayTimeCounter
                   *bitmask(7, lambda k: cmd(0xF11C, w=k))]},  # Inventory_ContainsFromScript
        # 30 polls later: result6 = 0x100 + the play frames counted since (the probe shows 30).
        {'after': 30, 'block': [cmdp(0x81C4, slot(6)), g.Set(slot(6), slot(6), slot(5), '-', 0x100, '+')]},
    ],
}

# A save request through the script, read back through the save-request query.
SPECS['save-request'] = {
    'checkpoint': QUIET,
    'steps': [
        {'block': [store(0, cmd(0x3C48)), cmd(0xAE4E), store(1, cmd(0x3C48))]},  # SaveData_RequestSave
    ],
    'tail': 300,
}

# The scripted Otenko controller in the field: the first command creates it
# (TutorialOtenko_EnsureController), each later one sets its mode and phase, checked
# one and fifteen polls later through staged-otenko-v1.
_OTENKO = [  # key, function, positional operands, keywords
    (0xB50D, 'TutorialOtenko_GetFacingDirection', (), {}),
    (0x69CD, 'TutorialOtenko_SetFacingAndIdle', (0xBB34,), {'d': 3}),
    (0x225B, 'TutorialOtenko_BeginAnimationPhaseFour', (), {}),
    (0x3E17, 'TutorialOtenko_BeginAnimationPhaseEight', (), {}),
    (0xAB9C, 'TutorialOtenko_BeginScriptedAnimationPhaseNine', (), {'s': 1}),
    (0x48B3, 'TutorialOtenko_SetSpritePriorityFromScript', (), {'p': 1}),
    (0x3D17, 'TutorialOtenko_BeginCurveToPosition', (0xBB34,), {'t': [100, 0, 100]}),
    (0xD0CE, 'TutorialOtenko_BeginCurveToRest', (0xBB34,), {}),
    (0x7F67, 'TutorialOtenko_BeginFadeAnimation', (0xBB34,), {}),
    (0x7F44, 'TutorialOtenko_BeginReverseFadeAnimation', (0xBB34,), {}),
    (0x5276, 'TutorialOtenko_BeginPositionedEffect', (), {}),
    (0xD169, 'TutorialOtenko_BeginRadialBurst', (), {}),
    (0xA3B3, 'TutorialOtenko_BeginHide', (), {}),
]

SPECS['otenko-controller'] = {
    'checkpoint': QUIET,
    'observer': 'staged-otenko-v1',
    'steps': [
        {'after': 0 if n == 0 else 40, 'observe': [1, 15],
         'block': [store(0, cmdp(key, *args, **kw))] if n == 0 else [cmdp(key, *args, **kw)]}
        for n, (key, _, args, kw) in enumerate(_OTENKO)
    ],
    'tail': 60,
}

# Field HUD script commands, each checked one poll after its block.
SPECS['hud-commands'] = {
    'checkpoint': QUIET,
    'observer': 'staged-hud-v1',
    'steps': [
        {'block': [cmd(0xDF85)], 'observe': [1]},                  # Hud_SaveModeFromScript
        {'after': 20, 'block': [cmd(0xEFD1, i=2)], 'observe': [1]},  # Hud_SetPanelIndexFromScript
        {'after': 20, 'block': [cmd(0x99F8, f=0)], 'observe': [1]},  # Hud_SetField13F1FromScript
        {'after': 20, 'block': [cmd(0xCCD9)], 'observe': [1]},       # Hud_RestoreModeFromScript
        {'after': 20, 'block': [store(0, cmd(0x3062))], 'observe': [1]},
    ],
    'tail': 60,
}

# Message window setters on the field's message window, each checked one poll later
# through staged-message-window-v1 (bounds, page delay, palette) and the returned values.
# MessageWindow_SetBounds falls off its end (UBFIX in the port), so its result is not stored.
SPECS['message-window-setters'] = {
    'checkpoint': QUIET,
    'observer': 'staged-message-window-v1',
    'steps': [
        {'block': [cmdp(0x930F, 1, 2, 20, 4)], 'observe': [1]},              # MessageWindow_SetBoundsFromScript
        {'after': 10, 'block': [store(0, cmdp(0x7974, 8))], 'observe': [1]},  # ..._SetPageAdvanceDelayFromScript
        {'after': 10, 'block': [store(1, cmdp(0x8F41, 3))], 'observe': [1]},  # MessageWindow_SetPaletteFromScript
        {"after": 10, "block": [cmdp(0xFEA2, 5),  # MessageWindow_SetArgumentFromScript: leftover result (UBFIX)
                                store(3, cmd(0x75AF, p=[1, 2])),             # MessageWindow_SetChoicesFromScript
                                cmdp(0x9B3E, 0)], 'observe': [1]},           # MessageWindow_SetStringFromPc
    ],
}

# Commands on named field objects this room does not have (name 1, type 99): each
# returns its not-found answer.
SPECS['absent-object-commands'] = {
    'checkpoint': QUIET,
    'steps': [
        {'block': [store(0, cmd(0xF0CC, n=1)),                    # TerrainModifiers_ActivateFromScript
                   store(1, cmd(0x8153, n=1)),                    # TerrainModifiers_DeactivateFromScript
                   cmd(0x90B4, t=99),                             # TriggerManager_DestroyAllOfTypeFromScript (leftover result, UBFIX)
                   cmd(0xFD86, k=1, i=1, p=[0, 0, 0]),            # Trigger_MoveDropsByItemFromScript (leftover result, UBFIX)
                   store(4, cmd(0x435E, n=1)),                    # ShadowRegistry_RemoveFromScript
                   store(5, cmd(0x86F3, n=1, m=1)),               # ShadowRegistry_SetModeFromScript
                   store(6, cmd(0xDB6C, n=1, p=[0, 0, 0])),       # ShadowRegistry_SetPositionFromScript
                   store(7, cmd(0x0E76, n=1))]},                  # PuzzleBlock_DestroyObjectsByScriptId
    ],
}

SPECS['absent-object-commands-b'] = {
    'checkpoint': QUIET,
    'steps': [
        {'block': [store(0, cmd(0x612E, n=1)),                    # SlidingDoors_ScriptRaise
                   store(1, cmd(0x5A36, n=1)),                    # SlidingDoors_ScriptLower
                   store(2, cmd(0x1F65, n=1, p=[0, 0, 0])),       # InteractionPrompt_ScriptMove
                   store(3, cmd(0x2C04, n=1)),                    # WindCannonSlot_ResetFromScript
                   store(4, cmd(0x4235))]},                       # Weather_Start
    ],
}

# An Otenko interaction child (A3AA) placed in front of the player (probed at
# 1664, 256, 3206 in scene 5846): the controller enters mode 1 phase 1 (modePhase 0x11) and
# runs the child each frame. A presses in front of it did not pass TutorialOtenko_TryInteraction.
_PLAYER = (1664, 256, 3206)
SPECS['otenko-interaction'] = {
    'checkpoint': QUIET,
    'observer': 'staged-otenko-v1',
    'steps': [
        {"block": [cmd(0xA3AA, t=0, r=0, p=[_PLAYER[0], _PLAYER[1] + 64, _PLAYER[2] - 128])],  # void: no store
         'observe': [1, 30]},
    ],
    'input': [],
    'tail': 60,
}

# The same child with input after the player takes input (settle 800): a one-frame tap of each
# direction (the facing TutorialOtenko_TryInteraction compares with gGameState+0x85E), then A.
SPECS['otenko-interaction-input'] = {
    **SPECS['otenko-interaction'], 'settle': 800,
    'steps': [{**SPECS['otenko-interaction']['steps'][0], 'observe': [1, 30, 100, 200, 300]}],
    'input': [r for d in (64, 16, 128, 32, 80, 144, 96, 160) for r in ([d, 1], [0, 5], [1, 2], [0, 30])],
}

# Not staged: Engine_SoftResetFromScript (138E). On the port the block traps
# ('unreachable') inside System_ShutdownAndSoftReset; see notes/staged-frontier_2026-12-06.md.


def chara(key, name=0x7000, **kw):
    """`chara KEY NAME -k v ...`: create a registry actor (name hash 0x7000, as the testbench)."""
    return g.Cmd('chara', [g.Hash(key), g.Hash(name)],
                 [(k, v if isinstance(v, (list, tuple)) else [v]) for k, v in kw.items()])


# Sword combos at an actor 100 units east of the player: face east, then east+B.
_STRIKES = [[16, 4], [18, 2], [0, 40]] * 4


def _actor_spec(key, strikes=_STRIKES, **kw):
    return {'checkpoint': QUIET, 'expect': 'actors',
            'steps': [{'block': [chara(key, p=[_PLAYER[0] + 100, _PLAYER[1], _PLAYER[2]], **kw)], 'observe': [1]}],
            'input': strikes, 'tail': 120}


# Correction (2026-12-06, second pass): the player in bank 0063's room does move on input,
# but only from about 700 polls after it appears (input before that is ignored; the earlier
# strikes came at 120). Specs with input use 'settle': 800. Objects the projection does not
# list are observed through task and pointer-chain observer fields (scene_observers.mjs).

# Engine command E43C (Script_RestartScene): reloads the room, which kills every task.
RESTART = 0xE43C


# Pad masks: the pilot's direction table (tools/pilot/pilot.mjs): +x is down+right, -x up+left.
DOWN_RIGHT, UP_LEFT, B = 128 | 16, 64 | 32, 2


def sword_at(direction, count):
    """Face `direction` for one frame, then B for two, then rest 40 frames; `count` times."""
    return [[direction, 1], [B, 2], [0, 40]] * count


def restart_spec(observer, create, strikes, restart_after, observe=(1, 30, 60, 90, 120, 150, 180, 210)):
    """Blocks `create` beside the player, controller input `strikes` after them, then a
    scene restart (Script_RestartScene) that kills every task (the objects' destroy
    callbacks). The close is the restarted room (scene 5931) with the objects gone."""
    return {
        'checkpoint': QUIET, 'observer': observer, 'inputAfter': 0, 'settle': 800,
        'steps': [
            {'block': create, 'observe': list(observe)},
            {'after': restart_after, 'block': [g.Cmd(RESTART)], 'observe': [1]},
        ],
        'input': strikes, 'tail': 200,
    }


_PX, _PY, _PZ = _PLAYER
# The pooled actor controller (2D87, Actor_CreateControllerFromScript) 100 units east of the
# player with 40 HP: it tracks the player and fires motion-pool shots; four sword strikes.
SPECS['pooled-actor'] = restart_spec('staged-actor-pool-v1', [
    cmd(0x2D87, n=0x7003, p=[_PX + 100, _PY, _PZ], l=1000)], sword_at(DOWN_RIGHT, 4), 300)

# Field objects beside the player, then a scene restart that runs their destroy callbacks:
# a bat flock (E534), interaction and saved-position markers at the player (an A press
# starts their interaction), a ship wheel, a plasma cannon west of the player facing east
# (it fires when the player is east of it within 128 in z), a damage controller where the
# sword lands (f=1: killed when its health falls below 0), a Sword monster, a scene palette
# fade and both Roaming Objects. Observed as live task counts (staged-tasks-v1).
SPECS['field-object-destroys'] = restart_spec('staged-tasks-v1', [
    chara(0xE534, 0x7010),
    chara(0x7C62, 0x7011, p=[_PX, _PY, _PZ], s=0),
    chara(0x4759, 0x7012, p=[_PX, _PY, _PZ], R=0),
    chara(0x9066, 0x7013, p=[_PX, _PY, _PZ + 400]),
    chara(0x01A2, 0x7014, p=[_PX - 400, _PY, _PZ], d=0, g=2, z=[256, 0]),
    chara(0x55C2, 0x7015, p=[_PX + 100, _PY, _PZ], s=[32, 128, 32], l=50, f=1),
    chara(0xDB8D, 0x7016, p=[_PX, _PY, _PZ - 500], K=6, M=512, P=[45, 2, 100, 1], t=0),
    chara(0xE00D, 0x7017, f=0, s=0),
    chara(0xF41A, 0x7018, p=[_PX - 200, _PY, _PZ + 200]),
    chara(0x80E2, 0x7019, p=[_PX + 200, _PY, _PZ + 200]),
], sword_at(DOWN_RIGHT, 2) + [[0, 30], [1, 2], [0, 120]], 360)

# Effect and monster tasks, then a scene restart: numeric overlay, clock events (window 60,
# no procedure), palette frames, a scene effect queue, a scene message sprite, an Ooze and a
# Poison Hand away from the player, a scrolling background and the shadow registry.
def catalog_options(key):
    """The keyword options of the first shipped `chara` call of KEY in tools/testbench/catalog.json,
    as gclasm operands (procedure, hash and text references kept)."""
    import json
    from pathlib import Path
    entries = json.loads((Path(__file__).resolve().parent.parent / 'testbench/catalog.json').read_text())['entries']
    entry = next(e for e in entries if e['key'] == f'{key:04X}')
    options = (entry['recipes'] or [{}])[0].get('options') or {}

    def operand(v):
        if isinstance(v, dict):
            kind, value = next(iter(v.items()))
            return {'proc': g.Proc, 'hash': g.Hash, 'text': g.Text}[kind](value)
        return v
    return {k: [operand(v) for v in vs] for k, vs in options.items()}


def monster_spec(key, strikes, at=(150, 0), restart_after=None, observe=(1, 60, 120, 180, 240, 300), **extra):
    """A monster (room actor, listed with HP by the projection) created with its first shipped
    options east of the player, then sword strikes; the close is the projection's actor list
    (HP, position, removal). With restart_after, a scene restart ends the room after the fight."""
    kw = {**catalog_options(key), **extra, 'p': [_PX + at[0], _PY, _PZ + at[1]]}
    steps = [{'block': [chara(key, 0x7030, **kw)], 'observe': list(observe)}]
    if restart_after:
        steps.append({'after': restart_after, 'block': [g.Cmd(RESTART)], 'observe': [1]})
    return {'checkpoint': QUIET, 'expect': 'actors', 'inputAfter': 0, 'settle': 800,
            'steps': steps, 'input': strikes, 'tail': 120}


def defeat_spec(key, strikes=4, at=100):
    """A script combat task (its first shipped options, -D procedure 1210) `at` east of the
    player, then sword strikes: the hit that kills it runs its defeat function (RecordDefeat /
    HandleDefeat), which raises the defeat counters gGameState +0x87C and +0x538
    (staged-combat-defeats-v1), and its defeat effect, after which the task is gone."""
    kw = {**catalog_options(key), 'p': [_PX + at, _PY, _PZ]}
    return {'checkpoint': QUIET, 'observer': 'staged-combat-defeats-v1', 'inputAfter': 0, 'settle': 800,
            'steps': [{'block': [chara(key, 0x7070, **kw)], 'observe': [1, 60, 100, 140, 180, 220]}],
            'input': sword_at(DOWN_RIGHT, strikes), 'tail': 60}


for _key, _name in [(0x01A2, 'plasma-cannon'), (0x3D38, 'dragon-puppy'), (0x4CD8, 'garmr-statue'),
                    (0x5153, 'muspell-head'), (0xFE92, 'poison-hand'), (0xF083, 'vulcan-cannon'),
                    (0xF426, 'statue')]:
    SPECS[f'defeat-{_name}'] = defeat_spec(_key)

# The same for the Screamer (84CF: its scream phases, collider contact and defeat), the Ooze
# (DA0E) and the loot deposit pool (F1F9: a struck member is removed, its script runs),
# observed by staged-field-combat-v1.
for _key, _name in [(0x84CF, 'screamer'), (0xDA0E, 'ooze'), (0xF1F9, 'loot-deposit')]:
    SPECS[f'fight-{_name}'] = {**defeat_spec(_key, strikes=6), 'observer': 'staged-field-combat-v1'}

# The bat flock (E534, `chara E534 NAME`: the name is its kind-10 receiver id) and its commands
# as kind-10 scene messages from DDD0 (Packet_QueueFromScript; BatFlockBats_DispatchCommands
# handles types 0, 1, 2 and 11, which no shipped message or C sender uses, so this is staged
# only): -p origin x y z, duration, start radius, target radius, direction, spread. Type 2 chases
# a body by id (originX): a Roaming Object (F41A; its body id is its chara name).
FLOCK, FLOCK_TARGET = 0x7095, 0x7096


def flock_message(kind, *args):
    return cmd(0xDDD0, n=FLOCK, k=10, f=0, a=kind, p=list(args))


SPECS['bat-flock-commands'] = {
    'checkpoint': QUIET, 'observer': 'staged-bat-flock-v1', 'tail': 200,
    'steps': [
        {'block': [chara(0x286F, 0x286F), chara(0xE534, FLOCK),
                   chara(0xF41A, FLOCK_TARGET, p=[_PX - 200, _PY, _PZ + 200])], 'observe': [1, 30]},
        {'after': 60, 'block': [flock_message(0, _PX, _PY, _PZ, 60, 100, 400, 0, 64)], 'observe': [1, 30, 60, 120]},
        {'after': 180, 'block': [flock_message(1, _PX, _PY + 100, _PZ, 60, 400, 100, 128, 0)], 'observe': [1, 30, 60, 120]},
        {'after': 180, 'block': [flock_message(11, _PX + 200, _PY + 100, _PZ, 90, 300, 50, 0, 0)], 'observe': [1, 30, 60, 120]},
        {'after': 180, 'block': [flock_message(2, FLOCK_TARGET, 120, 0, 0, 0, 0, 0, 0)], 'observe': [1, 30, 60, 120]},
    ]}

# The pop-in sprite (F3E4 with procedure 1732's options: -c 6 -i 1, hidden) beside the player,
# then Show (166E: grows over 8 frames to the idle update) and Hide (62EB: shrinks, then hidden).
SPECS['pop-in-sprite'] = {
    'checkpoint': QUIET, 'observer': 'staged-pop-in-sprite-v1', 'tail': 120,
    'steps': [{'block': [chara(0xF3E4, 0xF3E4, c=6, i=1, p=[_PX + 60, _PY + 100, _PZ])], 'observe': [1, 30]},
              {'after': 60, 'block': [cmd(0x166E)], 'observe': [1, 4, 8, 20, 40]},
              {'after': 60, 'block': [cmd(0x62EB)], 'observe': [1, 4, 8, 20, 40]}]}

# The scene stimulus table (794C, procedure 1164's `chara 794C NAME`), a stimulus posted beside
# the player (1693 -p x z -r id -f 1), the exclusion boxes of procedures 5753/5775 (1422 -a
# 42617 42618), one removed by id (ADB6), then all cleared (79EC).
SPECS['scene-stimulus'] = {
    'checkpoint': QUIET, 'observer': 'staged-scene-stimulus-v1', 'tail': 120,
    'steps': [{'block': [chara(0x794C, 0xE75F)], 'observe': [1]},
              {'after': 30, 'block': [cmd(0x1693, p=[_PX + 50, _PZ], r=7, f=1)], 'observe': [1, 2, 30]},
              {'after': 40, 'block': [cmd(0x1422, a=[42617, 42618])], 'observe': [1, 30]},
              {'after': 40, 'block': [cmd(0xADB6, a=42617)], 'observe': [1, 30]},
              {'after': 40, 'block': [cmd(0x79EC)], 'observe': [1, 30]}]}

# The wireless peer panel (9284 with procedure 1652's options: -r procedure 1653, -s text 9797),
# no adapter: staged-peer-panel-v1 (state and its frame timer).
SPECS['peer-panel'] = {
    'checkpoint': QUIET, 'observer': 'staged-peer-panel-v1', 'tail': 120,
    'steps': [{'block': [chara(0x9284, 0x7782, r=g.Proc(1653), s=g.Text(9797))], 'observe': [1, 2, 10, 20, 30, 60]}]}

# The name entry screen (2687 -b 1, as procedure 1775 opens it), then Down and Right presses
# (NameEntry_MoveCursorDown / _MoveCursorRight change the selected key; staged-name-entry-v1).
SPECS['name-entry-cursor'] = {
    'checkpoint': QUIET, 'observer': 'staged-name-entry-v1', 'inputAfter': 0, 'settle': 800,
    'steps': [{'block': [chara(0x2687, 0x7781, b=1)], 'observe': [1, 60, 100, 140, 180, 220]}],
    'input': [[0, 60], [128, 2], [0, 40], [16, 2], [0, 40], [128, 2], [0, 40], [16, 2], [0, 40]],
    'tail': 60}

# A story character of StoryCharacter_CreateFromScript (BD3D, no shipped caller) 100 east of the
# player after the scene actor manager (286F), then sword strikes beside it; staged-route-npc-v1
# follows the manager's newest actor: command state 10 and animation state 10 -> 9 at its first
# update; with the strikes, state 2, animation state 3 and another animation callback (without
# input it stays in state 10).
SPECS['story-character-bd3d'] = {
    'checkpoint': QUIET, 'observer': 'staged-route-npc-v1', 'inputAfter': 0, 'settle': 800,
    'steps': [{'block': [chara(0x286F, 0x286F), chara(0xBD3D, 0x7090, p=[_PX + 100, _PY, _PZ])],
               'observe': [1, 2, 3, 30, 60, 100]}],
    'input': sword_at(DOWN_RIGHT, 4), 'tail': 120}


SPECS['effect-object-destroys'] =restart_spec('staged-tasks-b-v1', [
    chara(0x95F8, 0x7020, f=0, p=0),
    chara(0xACE3, 0x7021, d=60, p=0),
    chara(0xD9D3, 0x7022),
    chara(0x382F, 0x7023, b=[10, 1], r=[40, 5], s=[60, 10]),
    chara(0x1909, 0x7024, p=[_PX, _PY + 200, _PZ + 300]),
    chara(0xDA0E, 0x7025, p=[_PX - 400, _PY, _PZ + 300]),
    chara(0xFE92, 0x7026, p=[_PX + 400, _PY, _PZ + 300], d=0, g=2, z=[256, 0]),
    chara(0x9053, 0x7027),
    chara(0x73FE, 0x7028, n=5, m=1, p=[_PX, _PY, _PZ + 100]),
], sword_at(DOWN_RIGHT, 1), 300)

# Not recipes: Mummy, Ghoul and Skeleton created with their first shipped options 150 east of
# the player stay idle (projection room:1/4/5, the player's life unchanged) through ten sword
# strikes and enter no frontier function; monster fights need their room's route and scene
# setup (the frontier lists them as "near a save").

# Sound, palette, solar and camera commands, each checked 1 and 20 polls later through the
# IWRAM state they change (staged-sound-camera-v1). The camera commands track and pan to a
# Roaming Object (body id = its chara name) 300 east of the player.
SPECS['sound-camera-commands'] = {
    'checkpoint': QUIET,
    'observer': 'staged-sound-camera-v1',
    'steps': [
        {'block': [cmd(0x4B57), cmd(0x6487, t=30)], 'observe': [1, 20]},      # Solar_EnableControlFlag, grayscale 30
        {'after': 30, 'block': [cmd(0x4B39), cmd(0x686E)], 'observe': [1, 20]},  # Solar_DisableControlFlag, Palette_ClearGrayscale
        {'after': 30, 'block': [cmd(0x3ED0, v=32)], 'observe': [1, 20]},      # Sound_SetPlayer10VolumeFromScript
        {'after': 30, 'block': [cmd(0x4CBB, f=8)], 'observe': [1, 20]},       # Sound_PauseChannel12FromScript
        {'after': 30, 'block': [cmd(0x4ED4, f=4), cmd(0x3EA2, f=4)], 'observe': [1, 20]},  # fade in channels 10, 12
        {'after': 30, 'block': [cmd(0xE6CA)], 'observe': [1, 20]},            # Sound_ResumePersistentSongsFromScript
        {'after': 30, 'block': [chara(0xF41A, 0x7040, p=[_PX + 300, _PY, _PZ]),
                                cmd(0x619C, n=0x7040, o=[0, 0, 0])], 'observe': [1, 20]},  # track the object
        {'after': 30, 'block': [cmd(0xC15E, f=30, n=0x7040, o=[0, 0, 0])], 'observe': [1, 20]},  # pan to it
        {'after': 40, 'block': [cmd(0x75B7)], 'observe': [1, 20]},            # Camera_ClearSwayCounter
    ],
    'tail': 60,
}

# The debug script selector (8D5C, ScriptSelector_CreateTask): `-s` lists (value, procedure)
# pairs; Down moves the selection, A calls the selected procedure and kills the task. The
# block first sets the script-local flags r700[0xf0]:t2 and r700[0x2ad]:t2; entry 1 is
# procedure 3047 (clears r700[0xf0]), entry 0 procedure 3048 (clears r700[0x2ad]). Down, then
# A; a later block reads both flags back: result1 = 0x100 + flag 0xf0, result2 = 0x100 + flag 0x2ad.
SPECS['script-selector'] = {
    'checkpoint': QUIET,
    'observer': 'staged-selector-v1',
    'settle': 800,
    'inputAfter': 0,
    'steps': [
        {'block': [g.Set(g.r700(0xF0), 1), g.Set(g.r700(0x2AD), 1), g.Set(slot(0), 0x55),
                   cmd(0x8D5C, s=[0x11, g.Proc(3048), 0x22, g.Proc(3047)])], 'observe': [1, 20, 40]},
        {'after': 90, 'block': [g.Set(slot(1), g.r700(0xF0), 0x100, '+'),
                                g.Set(slot(2), g.r700(0x2AD), 0x100, '+')], 'observe': [1]},
    ],
    'input': [[0, 10], [128, 2], [0, 20], [1, 2], [0, 30]],
    'tail': 60,
}

# Not a recipe: Password_DecodeWordList (C673) takes `-c` the glyph table and `-n` the name
# table as text references (the shipped password menu passes text 9513 and 9514 to
# PasswordMenu_SetParametersFromScript as -P/-N) and `-d` a first text; it decodes texts
# d..d+7753 (0x1E49) and writes gGameState->playerName only for one that decodes. With d = 1
# (port probe) no text passes the 24-glyph length check, so nothing observable changes and
# only the wrapper is entered; a recipe needs a valid password text, which no shipped text is.


# Scene actor registry messages (engine command 22FF `mesg`, Script_SendMessage): the registry
# manager (EC2A, created by shipped scripts with name 0x3C77, its message id) delivers
# [target, category, id, handler, args...] each tick (SceneActorRegistry_DispatchMessages);
# target 3 calls the onMessage of the actor with that category and body id (its chara name),
# which indexes the actor's command table (gMonsterBaseScriptCommands; Skeleton gSkeletonScriptCommands adds 6-8).
REGISTRY = 0x3C77
MESG = 0x22FF


def actor_message(category, name, handler, *args):
    """mesg 0x3C77 3 CATEGORY NAME HANDLER ARGS...: one command to one registry actor."""
    return g.Cmd(MESG, [REGISTRY, 3, category, name, handler, *args])


SCENE_ACTOR_RESET = 0x7659     # SceneActorRegistry_ResetCategoryControl (no shipped caller)
SCENE_ACTOR_IDLE = 0x286B      # SceneActorRegistry_ResetEligibleCategoryState


def actor_messages(actors, handler, *args):
    return [actor_message(category, name, handler, *args) for category, name in actors]


def registry_steps(actors, extra=(), restore=True, movement=True):
    """Registry messages and commands on live room monsters [(category, body id)], each checked
    1 and 30 polls later through staged-room-actors-v1: hide (1), resume reset control (3,
    the actor's onHidden recovery), target reset modes 1 and 0 (5), show (2), restore inactive
    defaults (0), ResetCategoryControl (7659: Ghoul/Mummy/Golem routePhaseCallback, the
    family's dying state) and ResetEligibleCategoryState (286B), the id queries and movement
    mode setters, then hide and DefeatActorsFromScript (C12A -k category): health to 0."""
    a = actors[0][1]
    b = actors[-1][1]
    category = actors[0][0]
    msg = lambda h, *x: actor_messages(actors, h, *x)
    return [
        {'block': msg(1, 0), 'observe': [1]},
        {'after': 40, 'block': msg(3, 0), 'observe': [1, 30]},
        {'after': 150, 'block': msg(5, 1), 'observe': [1, 30]},
        {'after': 150, 'block': msg(1, 0), 'observe': [1]},
        {'after': 20, 'block': msg(5, 0), 'observe': [1, 30]},
        {'after': 150, 'block': msg(1, 0), 'observe': [1]},
        {'after': 20, 'block': msg(2, 0), 'observe': [1]},
        {'after': 40, 'block': msg(1, 0) + (msg(0) if restore else []), 'observe': [1]},
        # The class's own command handlers (6 and up), each `extra` entry (handler, args...).
        *({'after': 60, 'block': msg(*e), 'observe': [1, 30]} for e in extra),
        {'after': 60, 'block': [cmd(SCENE_ACTOR_RESET)], 'observe': [1, 30, 60]},
        {'after': 90, 'block': [cmd(SCENE_ACTOR_IDLE)], 'observe': [1, 30, 60]},
        {'after': 90, 'block': [store(0, cmdp(0xE019, a)), store(1, cmdp(0x6790, b)),   # TestScriptActorLiving/Present
                                *([cmd(0x60FB, n=a, d=int(movement)), cmd(0x4E22, d=int(movement))] if movement is not False else []),
                                cmd(0xC1F2, n=b)],
         'observe': [1, 30, 60]},
        {'after': 90, 'block': msg(1, 0), 'observe': [1]},
        {'after': 10, 'block': [cmd(0xC12A, k=category), store(2, cmdp(0xE019, a))], 'observe': [1, 30, 60, 120]},
    ]


# Two Mummies (category 1, ids 13220 and 13219, 120 HP) in Lifeless Town 3112, reached by the
# ordinary play of reachability-coffin-trap-bounce from bank 0015 (cut at poll 1760).
SPECS['registry-mummies'] = {
    'checkpoint': '0015', 'prefix': {'recipe': 'reachability-coffin-trap-bounce', 'poll': 1760},
    'observer': 'staged-room-actors-v1', 'steps': registry_steps([(1, 13220), (1, 13219)]), 'tail': 300,
}
# The same play, later: a Ghoul (category 4, id 1387, 110 HP) in 3141 (cut at poll 5960) and two
# Ghosts (category 0x17, ids 40675 and 40674, 56 HP) in 3148 (cut at 6440; the Ghost command
# table gGhostScriptCommands adds 6 SceneActor_BeginLinkedIdleReaction and 7 Ghost_RequestVisibility).
SPECS['registry-ghoul'] = {
    'checkpoint': '0015', 'prefix': {'recipe': 'reachability-coffin-trap-bounce', 'poll': 5960},
    'observer': 'staged-room-actors-v1', 'steps': registry_steps([(4, 1387)]), 'tail': 300,
}
SPECS['registry-ghosts'] = {
    'checkpoint': '0015', 'prefix': {'recipe': 'reachability-coffin-trap-bounce', 'poll': 6440},
    'observer': 'staged-room-actors-v1',
    'steps': registry_steps([(0x17, 40675), (0x17, 40674)], extra=[(6, 0), (7, 0), (7, 1)]),
    'tail': 300,
}
# Handler 0 on the Ghosts (RestoreActorDefaults -> ResetRouteAndColliders) calls
# Path_GetPointPositionById with route ids 248 and 104 (never set by their init) in a room with
# 5 routes: Path_GetDefinition returns NULL and Path_GetPointData reads NULL->pointOffset, the
# BIOS open-bus halfword E55E on the GBA, so both Ghosts read their position at routes + E55E
# (0203EC66). The port reads the same since the BIOS open-bus model (notes/port-differences-3).


def registry_spec(checkpoint, actors, prefix=None, poll=None, extra=(), restore=True, settle=120, movement=True):
    """registry_steps on the room monsters of a bank save (after `settle` polls in the saved
    room) or of an existing recipe's ordinary play cut at `poll`."""
    spec = {'checkpoint': checkpoint, 'observer': 'staged-room-actors-v1',
            'steps': registry_steps(actors, extra, restore, movement), 'tail': 300}
    if prefix:
        spec['prefix'] = {'recipe': prefix, 'poll': poll}
    else:
        spec['settle'] = settle
    return spec


# Room monsters found by scanning committed ordinary play for registry actors (category, id):
SPECS['registry-skeletons'] = registry_spec(       # Lifeless Town 3232, two Skeletons
    '0013', [(5, 4685), (5, 4684)], 'skeleton-3232-revival', 2960, extra=[(6,), (7,), (8, 0), (8, 1)])
SPECS['registry-slimes'] = registry_spec('0047', [(22, 29334), (22, 29333), (22, 29332)])  # saved room 4587
SPECS['registry-luns'] = registry_spec('0039', [(17, 40676), (17, 40666), (17, 40656)], extra=[(6, 0)])
SPECS['registry-octopuses'] = registry_spec('0044', [(14, 56492), (14, 56482), (14, 56472)])
# The Bat without the movement-mode setters (60FB/4E22). Both put a non-chase actor in a chase
# state whose callback index is past the Bat's table: SceneActorBehavior_DispatchPrimaryOrEnterState2
# calls 0000000C (mode 1) or 00000004 (mode 0), the BIOS's exception vectors. The ROM never polls
# input again (mGBA's HLE BIOS reboots the cartridge some 25 times a frame); the port stops with
# "call into the BIOS region" (tools/portcov/tests/bat_movement_crash.mjs).
SPECS['registry-bat'] = registry_spec('0019', [(18, 64990)], extra=[(6, 0), (7, 0)], movement=False)
SPECS['registry-bat-movement'] = registry_spec('0019', [(18, 64990)], extra=[(6, 0), (7, 0)])  # the crash
# The Crows of Pirate Island 4683 (category 19, ids 15497/15495/15494, prefix
# pirate-island-guarded-skeleton-outcome at 3875). Their target reset (handler 5) runs
# SceneActorRegistry_ResetRoute -> ProximityVolume_TranslateBounds on group.route, which a Crow
# does not have: FFFFFFFF, 003DAB64 and 00113024 (the same on both engines). The GBA drops the
# stores (BIOS, unmapped); the port trapped on the halfword store at FFFFFFFF until accesses
# were GBA-aligned and member offsets wrapped (port/core/align.py, notes/port-differences-3).
_CROWS = [(19, 15497), (19, 15495), (19, 15494)]
SPECS['registry-crows'] = registry_spec('0042', _CROWS, 'pirate-island-guarded-skeleton-outcome', 3875,
                                        extra=[(6, 0)])  # 6: Crow_BeginScriptedAction
SPECS['registry-skeleton-variants'] = registry_spec(  # Pirate Island 4695: armed (7) and guard (6)
    '0042', [(7, 38642), (6, 43762)], 'pirate-island-guarded-skeleton-outcome', 4195, extra=[(6,), (7,), (8, 0), (8, 1)])
SPECS['registry-vorn'] = registry_spec(           # White Forest 4095: Vorn and two Mummies
    '0032', [(25, 57418), (1, 33086), (1, 33085)], 'reachability-vorn-hidden-recovery', 4105)
SPECS['registry-tentacle'] = registry_spec('0024', [(9, 7761)], 'pilot-ancient-tree-coffin', 2020)
SPECS['registry-mimic'] = registry_spec('0042', [(10, 26411)], 'reachability-screamer-defeat', 2560)


# Script menus and panels with the settings a shipped script passes (tools/assets/gcx.py dis;
# procedure numbers are call ids): TimeResult (proc 1214: -A category, -l left, -r right,
# -e proc 7720), OptionMenu (F86E, proc 1434's chara without callbacks), the results screen
# (proc 1468: 6A0F -e proc 1432, then 1C82), TextSequence (proc 6598: -t text 9968 -c text 9969) and the Dark Generator panel
# (-r 100 -a 10800,1000,proc 1004 -p 0 -e proc 1006, as shipped). The script prompt (A67B,
# settings CC8D) and the password display (2C8A, settings 6E11) have no shipped caller; they
# get synthesized text settings (without them they read a NULL script pc and spin). One object
# per block, 40 polls apart, then a scene restart that runs every destroy callback.
_MENUS = {
    'time-result': [chara(0x0F87, 0x7040, A=0, l=1000, r=2000, e=g.Proc(0x1E28))],
    'option-menu': [chara(0xF86E, 0x7041)],
    'result-screen': [cmd(0x6A0F, e=g.Proc(0x598)), chara(0x1C82, 0x7042)],
    'text-sequence': [chara(0x4DDF, 0x7043, t=g.Text(9968), c=g.Text(9969))],
    'dark-generator': [chara(0xB3D1, 0x7044, r=100, a=[10800, 1000, g.Proc(0x3EC)], p=0, e=g.Proc(0x3EE))],
    # p=0: with the description shown, ScriptPrompt_ResetDisplay copies the -t title into a
    # 32-byte stack buffer without a bound; the long text 9969 overruns it and the ROM returns
    # to 7802BE02 (the port's wasm stack survives it).
    'script-prompt': [cmd(0xCC8D, m=g.Text(9968), t=g.Text(9969), p=0), chara(0xA67B, 0x7045)],
    'password-display': [cmd(0x6E11, c=g.Text(9968), d=g.Text(9969), e=0), chara(0x2C8A, 0x7046)],
}


def menu_spec(names, restart_after=60):
    steps = [{'after': 0 if i == 0 else 40, 'block': _MENUS[n], 'observe': [1, 20]} for i, n in enumerate(names)]
    steps.append({'after': restart_after, 'block': [g.Cmd(RESTART)], 'observe': [1]})
    return {'checkpoint': QUIET, 'observer': 'staged-menu-destroys-v1', 'steps': steps, 'tail': 200}


for _name in _MENUS:
    SPECS[f'menu-{_name}'] = menu_spec([_name])
# TextSequence registers TextSequence_ReturnZero as its destroy callback; TextSequence_OnDestroy
# is phase 4 of its phase table (gTextSequenceCallbacks) and no code sets phase 4, so it cannot run.
# The script prompt has its own recipe (menu-script-prompt).
SPECS['menu-destroys'] = menu_spec([n for n in _MENUS if n not in ('text-sequence', 'script-prompt')])

# The scene effect schedule (778B, as procs 39725/41924 create it), one entry added with the
# options procedure 1240 passes to FD6B (id hash ECFA), then removed by id (9700, no shipped
# caller): the occupied mask goes 0 -> 1 -> 0; a scene restart then destroys schedule and pool.
SPECS['effect-schedule-remove'] = {
    'checkpoint': QUIET, 'observer': 'staged-panels-v1', 'tail': 120, 'steps': [
        {'block': [chara(0x778B, 0x7050),
                   cmd(0xFD6B, p=[_PX, _PY, _PZ + 200], n=g.Hash(0xECFA), d=1, a=[40, 128, 60],
                       f=[2, 70, 70], t=120)], 'observe': [1, 30]},
        {'after': 60, 'block': [cmd(0x9700, n=g.Hash(0xECFA))], 'observe': [1]},
        {'after': 60, 'block': [g.Cmd(RESTART)], 'observe': [1]},   # destroys schedule and pool
    ]}

# The revive path: item 0x26 added (305A), life and its maximum set to 1 (C3A7; the player's
# own update puts the maximum back to 410 a few polls later), then a plasma cannon west of the
# player and the pooled actor controller (2D87) east of it. The cannon alone did not hit in 400
# polls; the controller's shots bring life to 0 near poll 1990, and with item 0x26 held
# PlayerContact_ApplyTerrainDamage removes it and creates the Health Restore effect, which
# refills life to 410 (close at 2240 with the effect still live).
SPECS['revive'] = {
    'checkpoint': QUIET, 'observer': 'staged-revive-v1', 'tail': 700, 'steps': [
        {'block': [cmd(0x305A, i=0x26), cmd(0xC3A7, l=1, e=150)], 'observe': [1]},
        {'after': 20, 'block': [chara(0x01A2, 0x7060, p=[_PX - 400, _PY, _PZ], d=0, g=2, z=[256, 0]),
                                cmd(0x2D87, n=0x7003, p=[_PX + 100, _PY, _PZ], l=1000)],
         'observe': [1, 100, 200, 300, 400, 500, 600]},
    ]}


# Scene NPC states selected by kind-5 scene messages. Packet_QueueFromScript (DDD0: -n receiver
# name, -k kind, -f reserved, -a command, -p args) queues one message the way shipped procedures
# do (procedures 1843-1845 to Otenko 9CFE, procedure 1789's caller to Kuro 51E2);
# Otenko_DispatchCommands / Kuro_DispatchCutsceneCommands turn the command byte into a command
# state, whose handler selects an animation state (nextState). staged-scene-npc-v1 follows
# gSceneNpc, the last scene NPC that BB34 created.
def npc_message(name, command, *args):
    kw = {'n': name, 'k': 5, 'f': 0, 'a': command}
    if args:
        kw['p'] = list(args)
    return cmd(0xDDD0, **kw)


OTENKO, KURO = 0x9CFE, 0x51E2


def npc_spec(checkpoint, messages, prefix=None, poll=None, spacing=90, settle=120, tail=120,
             observe=(1, 30, 60), create=None):
    """One message every `spacing` polls; result{n % 2} = 0x100 * (n + 1) + the DDD0 result (0 when
    queued). `create`: statements of a first block (an NPC to send the messages to)."""
    steps = [{'after': 0 if n == 0 else spacing, 'observe': list(observe),
              'block': [store(n % 2, npc_message(name, command, *args), offset=0x100 * (n + 1))]}
             for n, (name, command, *args) in enumerate(messages)]
    if create:
        steps = [{'block': create, 'observe': [1, 30]}, {**steps[0], 'after': 60}, *steps[1:]]
    spec = {'checkpoint': checkpoint, 'observer': 'staged-scene-npc-v1', 'settle': settle, 'tail': tail,
            'steps': steps}
    if prefix:
        spec['prefix'] = {'recipe': prefix, 'poll': poll}
    return spec



# Otenko (9CFE, following the player in bank 0000, scene 2201) through the command states no
# shipped cutscene selects for it (cutscenes send it 0, 3, 4, 8, 9, 11, 12, 14, 18-21, 25, 36,
# 64 and 66): 10 TransitionFade (state 0x13 -> animation 0x11), 17 DashSlide (0x17 -> 0x14),
# 22 (0x1C -> 0x19), 23 TurnInPlace (0x1D -> 0x1A), 21 RisingToTerrain (0x1B -> 0x18, shipped
# only in cutscene 107), 65 BlinkWithCallback (0x1F -> 0x1C), 67 BlinkOut (0x21 -> 0x1E). The
# blink-out hides Otenko (display flag 0x100), after which no animation state changes, so it
# goes last; ParticleDisappearance (20, shipped in cutscenes 141 and 143) also ends hidden and
# has its own recipe.
SPECS['npc-otenko-states'] = npc_spec('0000', [
    (OTENKO, 10), (OTENKO, 17, 2, 10), (OTENKO, 22), (OTENKO, 23, 4), (OTENKO, 21), (OTENKO, 65),
    (OTENKO, 67)], observe=(1, 30, 60))
# The transition fade (command 10) left to finish (between 150 and 200 polls: the effect is
# destroyed and Otenko returns to command state 0, hidden idle), then the generic one-shot
# commands 6 (command state 4) and 7 (state 5), which no shipped cutscene sends to Otenko.
SPECS['npc-otenko-fade'] = npc_spec('0000', [(OTENKO, 10), (OTENKO, 6), (OTENKO, 7)], spacing=250,
                                    observe=(1, 100, 200))
SPECS['npc-otenko-disappearance'] =npc_spec('0000', [(OTENKO, 20)], observe=(1, 60, 130, 200, 300, 400),
                                             tail=500)


# The projected Otenko (0xBB34, created with -K 1 by procedure 6316 in the best ending's Coffin
# Bike scene 6323, where the scrolling tilemap panel is gSceneCamera; effect.attached set):
# command 1 to an attached Otenko selects command state 0x23 (Otenko_UpdateState32 ->
# animation 0x20, Otenko_UpdateProjectedIdle), command 0 state 0x22 (Otenko_UpdateState31); no
# shipped cutscene sends 0 or 1 to 0xBB34. Ordinary play to the scene first
# (vanargand-head-ending-outcome, Otenko created at poll 2459). Created in bank 0000 instead,
# EnterProjectedIdle reads a NULL gSceneCamera (ROM x 25922, port 1344: the BIOS-read class).
SPECS['npc-otenko-projected'] = npc_spec('0084', [(0xBB34, 1, 2), (0xBB34, 0), (0xBB34, 1, 6)],
                                         prefix='vanargand-head-ending-outcome', poll=2600)

# Kuro (D774, Kuro_CreateTagZeroFromScript, as procedure 1789 creates 51E2) next to the player
# in bank 0000, then the Kuro commands no shipped script sends (the Kuro procedure sends 0, 3,
# 4 and 40): 37 (state 18 -> animation 0x0F), 39 (19 -> 0x10), 42 jump to a lower target (22 -> 0x13;
# a level target makes Kuro_UpdateJumpToTarget divide by a zero duration, see the stage-6 note),
# 43 arc move from a start to a target over a duration (23 -> 0x14), 44 palette oscillation
# (24 -> 0x15) and 45 (25 -> 0x16); then 36, a walk to a position (state 2 -> animation 3,
# Kuro_UpdateWalkToTarget), which shipped scripts send only to other NPCs. The newest actor (head*) is Kuro.
SPECS['npc-kuro-states'] = npc_spec('0000', [
    (KURO, 37), (KURO, 39), (KURO, 42, 1344, 192, 1100), (KURO, 43, 1344, 256, 1100, 1400, 256, 1000, 40),
    (KURO, 44), (KURO, 45), (KURO, 36, 1300, 256, 1000)], create=[cmd(0xD774, n=KURO, p=[1376, 256, 1024], d=64, i=0)])

# The scripted Otenko controller's motion phases (TutorialOtenko_UpdateMotionPhase, table
# 08613CF4, mode 2) that the 'otenko-controller' recipe did not reach:
# TutorialOtenko_ConfigureFromScript (5B01, the boot tutorial's settings: resource 9D13,
# -p 60,140,0) with -s 1, 2, 3 and 4 selects phases 1 (appearance), 2 (compact entry),
# 3 (projected entry) and 5 (shadowed rest); a reverse fade (7F44) left to finish its fifty
# updates moves to phase 13 (notifying).
SPECS['otenko-motion-phases'] = {
    'checkpoint': QUIET,
    'observer': 'staged-otenko-v1',
    'steps': [
        {'block': [store(0, cmdp(0xB50D))], 'observe': [1]},
        *[{'after': 20 if n == 1 else 90, 'observe': [1, 30, 60],
           'block': [cmdp(0x5B01, 0x9D13, p=[60, 140, 0], A=0, s=n)]} for n in (1, 2, 3, 4)],
        {'after': 90, 'block': [cmdp(0x7F44, 0xBB34)], 'observe': [1, 30, 60, 90, 120]},
    ],
    'tail': 200,
}

# A story character (8EA3 SceneCharacter_PlaceFromScript, kind -k) next to the player in bank
# 0000, then the kind-5 commands SceneNpc_DispatchCutsceneCommands maps to one command state each
# whose handler or animation (tables 08612344 and 086121C4) no recipe enters. The manager's
# newest actor (head*) is the character.
STORY = 0x7111
_STORY_COMMANDS = [6, 7, 29, 32, 33, 35, 38, 50, 51, 59, 61, 65, 85, 86, 87, 88, 89, 90, 91, 93, 94, 95,
                   102, 105]
SPECS['npc-story-states'] = npc_spec('0000', [(STORY, c) for c in _STORY_COMMANDS], spacing=60,
                                     observe=(1, 30), create=[cmd(0x8EA3, n=STORY, k=9, p=[1376, 256, 1024], d=64, i=0)])

# The kind-dependent commands: a story character of each kind is placed (head* follows the
# newest), then the commands whose command state depends on the kind: kind 28: 26 (state 80),
# 83 (81), 74 (82); kind 29: 27 (88); kind 5: 31 (39); kind 15: 40 (46); kind 27: 74 (59).
_KINDS = [(28, [26, 83, (74, 2, 10)]), (29, [27]), (5, [31]), (15, [40]), (27, [(74, 2, 10)])]
SPECS['npc-story-kinds'] = {
    'checkpoint': '0000', 'observer': 'staged-scene-npc-v1', 'tail': 120, 'steps': [
        step for n, (kind, commands) in enumerate(_KINDS) for step in [
            {'after': 0 if n == 0 else 60, 'observe': [1, 30],
             'block': [cmd(0x8EA3, n=0x7120 + kind, k=kind, p=[1376, 256, 1024 + 32 * n], d=64, i=0)]},
            *[{'after': 60, 'observe': [1, 30],
               'block': [store(0, npc_message(0x7120 + kind, *(c if isinstance(c, tuple) else (c,))),
                               offset=0x100 * (n + 1))]} for c in commands]]]}

# The same characters restarted by SceneCharacter_CommandFromScript (F9D7 -n NAME -i behavior,
# shipped twice): -i 5 StoryCharacter_SimpleStep (kind 28), -i 6 StoryCharacter_UpdateTargetTurn
# (kind 29 only), -i 8 StoryCharacter_StartKind5Animation9AndAttach (kind 5) and
# StoryCharacter_StartAndMaybeFinishAnim (kind 27), -i 4 Actor_OnConfiguredAnimationUpdate (kind 15).
SPECS['npc-story-restarts'] = {
    **SPECS['npc-story-kinds'],
    'steps': SPECS['npc-story-kinds']['steps'] + [
        {'after': 60, 'observe': [1, 30], 'block': [store(1, cmd(0xF9D7, n=0x7120 + kind, i=behavior))]}
        for kind, behavior in ((28, 5), (29, 6), (5, 8), (27, 8), (15, 4))],
}

# Route-following story characters (generic states 7-9 and 12-15 of table 08612344, animations
# 8 and 11-13 of 086121C4). SceneCharacter_PlaceFromScript -i 2 with a terrain route (-r id mode
# point, Actor_InitBehaviorFromScript) starts the character at the route point in the state
# SceneCharacter_GetPathNodeState picks: 7 (wait the point's node count), 8 (turn to the point's
# facing, point kind 1) or 9 (walk to a distant point, animation 8). No shipped script places a
# scene character on a route (8EA3 and 5517 never pass -r), so this is staged only. Pirate Island
# 4587 (bank 0047) has route 0: five kind-1 points (1152,1664) (1920,1664) (1920,2176)
# (1152,2176) (1152,1664), node count 180 each. -w 256,8,8 keeps the player-proximity interrupt
# (state 10) out of the way.
#   Character A, created with the manager (4587 has none until 286F): -T 12,0,12,0 (schedule at
#   hour 12, minute >= 0; window from 12:00). The harness clock does not run (hour 12, minute 5
#   throughout with time 12:05:00), so the manager's minuteChanged is set once, at its first
#   update, when A's tick count is 0: path wait (7) -> schedule (13, animation 12
#   Actor_UpdateNavigationStep) -> window wait (14) -> path resume (15, animation 13
#   SceneActorAnimation_UpdateRouteWalk) -> 7.
#   Character B, 60 polls later, facing away from the first point's facing (8, turn) and with a
#   destination (-h): the coffin (TetherActor_GetPosition) is within 400 units, so the path
#   state goes to 12 (animation 11 Actor_UpdateNavigationWalk to the destination), then 14 with
#   a 1800-poll cooldown (default window 9:00-21:00), then 15, a route walk back, and on along
#   the route (9, 7). State 11 (SceneCharacter_UpdateTetherReactionState, animation 10
#   Actor_OnTimedIdleUpdate) has no setter.
ROUTE_NPC = 0x7140


def armor_spec(checkpoint, procedure, args, tail=1500, observe=(1, 300, 600, 900, 1200), **extra):
    """A shipped Armor procedure called with shipped arguments (the boss-rush list of procedure
    6464 calls the second-loop variants directly), in the room of the bank save, then `tail`
    polls of the fight; the outcome is the projection's actor list (the Armor's HP)."""
    return {'checkpoint': checkpoint, 'expect': 'actors', 'tail': tail, **extra,
            'steps': [{'block': [g.Call(procedure, *args)], 'observe': [1]},
                      # The room's fight start (procedures 4784 and 4785 for the Cloud Armor): mesg
                      # NAME 2 (the intro pose), then mesg NAME 0 (clears the scripted flag 0x8000;
                      # the kind's decision runs from then on, Armor_Update).
                      {'after': 30, 'block': [g.Cmd(MESG, [args[0], 2])], 'observe': [1]},
                      {'after': 60, 'block': [g.Cmd(MESG, [args[0], 0])], 'observe': list(observe)}],
            'inputAfter': 0}


# Controller input during a staged fight: walk `lead` frames toward the Armor, then sword swings
# while stepping round the eight directions (pad bits: right 16, left 32, up 64, down 128; the
# pilot's table: down+left is +z, down+right +x).
_EIGHT = [128 | 16, 128, 128 | 32, 32, 64 | 32, 64, 64 | 16, 16]


def swing_circle(toward, lead=40, rounds=6, step=6, rest=20):
    return [[toward, lead]] + [run for _ in range(rounds) for d in _EIGHT
                               for run in ([d, step], [B, 2], [0, rest])]


# The second-loop Armor variants (proc 7698: playthrough count odd) and the Black Knight, each
# called directly as the boss-rush list (procedure 6464) does, with that list's arguments, in the
# room of the first-loop Armor's after-fight bank save (the placement recipes' rooms).
def first_frames(runs, frames):
    out, left = [], frames
    for key, count in runs:
        if left > 0:
            out.append([key, min(count, left)])
        left -= count
    return out


# t5 and t11 run the whole fight since the port gives variable shifts the ARM result
# (port/core/armops.py): ActorController_UpdateDecayingVelocity's `20 >> (actionCounter >> 1)`
# shifts by 32 and more, 0 on the ARM (before, the port differed by 20 in x: t5 at poll 2604, t11
# at poll 3016; notes/port-differences-4_2026-12-06.md).
SPECS['armor-t5-cloud'] = armor_spec('0043', 1633, (0x666F, 1664, 2176, 64, 0x35C, 0x47C), tail=2600,
                                     settle=800, input=swing_circle(128 | 32))
SPECS['armor-t3-earth'] = armor_spec('0021', 1631, (0xAE1D, 2176, 2176, 64, 0x35C, 0x47C), tail=2600,
                                     settle=800, input=swing_circle(128 | 32))
SPECS['armor-t7-flame'] = armor_spec('0040', 1635, (0xD407, 1664, 1920, 64, 0x35C, 0x47C), tail=2600,
                                     settle=800, input=swing_circle(128 | 32))
SPECS['armor-t9-frost'] = armor_spec('0031', 1637, (0xCC5B, 1792, 1280, 64, 0x35C, 0x47C), tail=2600,
                                     settle=800, input=swing_circle(128 | 32))
def armor_message(name, command, *args):
    """A scene message to an Armor (SceneMessages_RegisterReceiver kind 3), queued by DDD0."""
    kw = {'n': name, 'k': 3, 'f': 0, 'a': command}
    if args:
        kw['p'] = list(args)
    return cmd(0xDDD0, **kw)


# The scripted Armor's scene commands (Armor_ApplySceneCommands, while flag 0x8000 holds, before
# mesg NAME 0): the first-loop Frost Armor placed by its shipped call in bank 0031, intro pose
# (mesg 2), then 1 (turn to a facing: behavior 0x2A Armor_UpdateTurnTriggerCompletion), 13
# (behavior 0x2B DirectionalActor_UpdateVisibilityDelay, hidden for m[5] updates; m[4] 0 and 1),
# 14 (0x2D), 12 (the 0x400 flag on and off), 3 (attachments 4, 8, 1, 2, 0) and 15 (offset). DDD0
# needs the scene actor manager (286F), which room 4017 does not have.
_FROST = (0x9A85, 1792, 1280, 64, 0x35C, 0x47C)
SPECS['armor-scene-commands'] = {
    'checkpoint': '0031', 'expect': 'actors', 'tail': 200,
    'steps': [{'block': [chara(0x286F, 0x286F), g.Call(1636, *_FROST)], 'observe': [1]},
              {'after': 30, 'block': [g.Cmd(MESG, [_FROST[0], 2])], 'observe': [1, 60]},
              *[{'after': 90, 'observe': [1, 30, 60],
                 'block': [store(n % 2, armor_message(_FROST[0], *m), offset=0x100 * (n + 1))]}
                for n, m in enumerate([(1, 2), (13, 0, 40), (1, 6), (13, 1, 40), (14,), (12, 1), (12, 0),
                                       (3, 4, 5, 0), (3, 8), (3, 1), (3, 8), (3, 2), (3, 8), (3, 0), (3, 8),
                                       (15, 0, 16, 0)])]]}

SPECS['armor-t13-dual'] = armor_spec('0063', 7698,(0x39E9, 1792, 1280, 64, 0x35C, 0x47C), tail=2600,
                                     settle=800, input=swing_circle(128 | 32))
SPECS['armor-t11-knight'] = armor_spec('0063', 1639, (0xE5DC, 1792, 1280, 64, 0x35C, 0x47C), tail=2600,
                                       settle=800, input=swing_circle(128 | 32))
SPECS['npc-story-route'] = {
    'checkpoint': '0047', 'observer': 'staged-route-npc-v1', 'time': '2025-11-13T12:05:00Z', 'tail': 2400,
    'steps': [
        {'block': [chara(0x286F, 0x286F),
                   cmd(0x8EA3, n=ROUTE_NPC, k=9, d=0, i=2, r=[0, 0, 0], w=[256, 8, 8], T=[12, 0, 12, 0])],
         'observe': list(range(1, 12))},
        {'after': 60, 'block': [cmd(0x8EA3, n=ROUTE_NPC + 1, k=9, d=128, i=2, r=[0, 0, 0], w=[256, 8, 8],
                                    h=[1536, 256, 1920])],
         'observe': [1, 2, 3, 30, 60, 120, 240, 600, 1200, 1800, 1900, 2000, 2100, 2200, 2300]},
    ]}

# The same route characters with the RTC running from 12:05:00 and the ROM's lag VBlanks replayed
# (notes/port-differences-5_2026-12-06.md): the second character, given the route schedule (-T)
# 65 polls after the first (a scan of 40-78: 49 and 65 work), has a tick count that is a multiple
# of 16 when the minute turns 6 (poll 3605), so it enters the route schedule states 13-15.
# Without the recorded VBlanks the engines changed the minute at different polls (ROM 3605, port
# 3650; tools/portcov/tests/route_running_clock.json).
SPECS['npc-story-route-clock'] = {
    **SPECS['npc-story-route'], 'clock': 'running', 'vblanks': True,
    'steps': [SPECS['npc-story-route']['steps'][0],
              {**SPECS['npc-story-route']['steps'][1], 'after': 65,
               'block': [cmd(0x8EA3, n=ROUTE_NPC + 1, k=9, d=128, i=2, r=[0, 0, 0], w=[256, 8, 8],
                             T=[12, 0, 12, 0])],
               'observe': [1, 2, 3, 30, 60, 120, 240, 600, 1200, 1800, 2000, 2016, 2020, 2021, 2022, 2023,
                           2024, 2026, 2030, 2040, 2060, 2100, 2200, 2300]}]}

# The cutscene Ratatosk (procedure 1686's `chara 1E93 NAME -i 1 -D intro -d facing -p x y z`,
# locked) and its scene-actor commands (receiver kind 4, Ratatosk_DispatchSceneCommands), one per
# 60 polls from DDD0, in the quiet bank 0063 room beside the player (the scene actor manager 286F
# first, which DDD0 needs).
RATATOSK_CUT = 0x7150
_RATATOSK_COMMANDS = [(0,), (1,), (3,), (4,), (10,), (11,), (12,), (19,), (37,), (38,), (39,), (40,),
                      (41, 30), (42,), (43, 0), (43, 1), (44,), (45,), (46,), (7,), (8,), (50,),
                      (15, 1, 0), (15, 1, 1), (15, 0), (16, 0), (16, 1, 0), (16, 1, 1), (9, 1),
                      (49, 1664, 256, 3206), (47, 2), (48, 3), (2, 1600, 256, 2800), (5, 2)]
SPECS['ratatosk-scene-commands'] = {
    'checkpoint': QUIET, 'expect': 'actors', 'tail': 200,
    'steps': [{'block': [chara(0x286F, 0x286F),
                         g.Cmd('chara', [g.Hash(0x1E93), g.Hash(RATATOSK_CUT)],
                               [('i', [1]), ('D', [0]), ('d', [0]), ('p', [1664, 256, 2800])])],
               'observe': [1, 30]},
              *[{'after': 60, 'observe': [1, 30],
                 'block': [cmd(0xDDD0, n=RATATOSK_CUT, k=4, f=0, a=c[0], **({'p': list(c[1:])} if c[1:] else {}))]}
                for c in _RATATOSK_COMMANDS]]}


def scene_actor_commands(checkpoint, create, name, commands, spacing=120, tail=300, prefix=None, poll=None):
    """`create` (statements), then one kind-4 scene-actor command to `name` per `spacing` polls."""
    spec = {'checkpoint': checkpoint, 'expect': 'actors', 'tail': tail,
            'steps': [{'block': create, 'observe': [1, 30]},
                      *[{'after': spacing, 'observe': [1, spacing // 2],
                         'block': [cmd(0xDDD0, n=name, k=4, f=0, a=c[0], **({'p': list(c[1:])} if c[1:] else {}))]}
                        for c in commands]]}
    if prefix:
        spec['prefix'] = {'recipe': prefix, 'poll': poll}
    return spec


# The cutscene Nidhoggr (24E1 Nidhoggr_CreateCutscene, procedure 1685) and its commands
# (Nidhoggr_UpdateCutscene: 0, 33, 34, 35, 36 select behaviors 0x0D, 0x0E, 0x0F, 0x10, 0x12).
NIDHOGGR_CUT = 0x7160
SPECS['nidhoggr-cutscene-commands'] = scene_actor_commands(
    QUIET, [chara(0x286F, 0x286F), chara(0x24E1, NIDHOGGR_CUT)], NIDHOGGR_CUT,
    [(33,), (34,), (35,), (36,), (0,), (36,), (35,), (34,), (33,)], spacing=240)

# The Vanargand head of the best ending's Coffin Bike scene (bank 0084, ordinary play to poll 2600
# of vanargand-head-ending-outcome; created with -i 1 there) switched by D826
# (VanargandHead_SetMotionModeFromScript, no shipped caller) to motion mode 0 and back to 1.
SPECS['vanargand-head-modes'] = {
    'checkpoint': '0084', 'expect': 'actors', 'tail': 300,
    'prefix': {'recipe': 'vanargand-head-ending-outcome', 'poll': 2600},
    'steps': [{'block': [store(0, chara(0xD826, 0xD826, i=0))], 'observe': [1, 60, 120, 180, 240]},
              {'after': 300, 'block': [store(1, chara(0xD826, 0xD826, i=1))], 'observe': [1, 60, 120, 180, 240]},
              {'after': 300, 'block': [store(0, chara(0xD826, 0xD826, i=0), offset=0x200)],
               'observe': [1, 60, 120, 180, 240]}]}

# The numeric overlay (95F8, with the title palette 2075, the catalog default; with -p 0 its creator finds no palette and kills it) in the
# quiet room: its task update redraws the sun clock into BG0 row 15 every frame
# (staged-numeric-overlay-v1).
SPECS['numeric-overlay'] = {
    'checkpoint': QUIET, 'observer': 'staged-numeric-overlay-v1', 'tail': 120,
    'steps': [{'block': [chara(0x95F8, 0x7080, f=0, p=2075)], 'observe': [1, 2, 3, 30]}]}

# Script commands on saved game state and engine queries (wk-stage9): the challenge records
# (gs +0x7C8 best time per challenge, +0x800 rank halfwords; GameRecords_UpdateMinimum and
# sub_0811D600), the coffin's saved kind (gs +0x5AA), an equipment swap, the link block value
# (no link block: 0, written over a preset 7), a discarded zero operand, the selected item.
SPECS['script-records'] = {
    'checkpoint': QUIET,
    'steps': [
        {'block': [store(0, cmd(0x7A0A)),                                  # TetherActor_GetSavedKind
                   *changed(1, gs(0x7C8), cmd(0x5234, c=0, t=1)),          # GameState_RecordChallengeScoreFromScript
                   *changed(2, gs(0x800), cmd(0xC272, c=0, r=0)),          # GameState_RecordChallengeRankFromScript
                   store(3, cmd(0xD916, f=1, t=0)),                       # Inventory_SetEntryFromScript (no id 1: 0)
                   g.Set(_slot(4), 7), cmdp(0x1022, _slot(4)),            # LinkPanel_GetValueFromScript
                   g.Set(_slot(4), _slot(4), 0x100, '+')]},
    ],
}

# A terrain cell's coordinates written through three references (Script_TeleportToCell, which
# moves nothing itself: cell 5 gives x and z of that cell's center and y its height) and the
# field HUD's special map markers switched off (MapScreen_SuppressSpecialMarkers), checked one
# poll after the block through staged-map-markers-v1.
SPECS['cell-and-map-markers'] = {
    'checkpoint': QUIET,
    'observer': 'staged-map-markers-v1',
    'steps': [
        {'block': [cmdp(0xAB41, 5, slot(0), slot(1), slot(2)),     # Script_TeleportToCell
                   cmd(0x29EE)],                                    # MapScreen_SuppressSpecialMarkers
         'observe': [1]},
    ],
    'tail': 30,
}
