#!/usr/bin/env python3
"""Audit first-step operands in the shipped GCX image.

Decode VM packets directly. Track finite values and the storage-width fallback
ranges, with branch guards and synchronous repeat frames. Unknown procedure
entry arguments, cross-procedure scheduling, and native stores without a model
are evidence gaps. The CLI reports them and exits nonzero.
"""

import argparse
from collections import defaultdict, deque
import csv
from dataclasses import dataclass, field
from functools import lru_cache
import json
import operator
from pathlib import Path
import re
import struct
import sys

import dead_code

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / 'assets'))
import gcx

ROM = gcx.ROM_BASE
S32 = (-(1 << 31), (1 << 31) - 1)
# The 0x02 address region repeats the 256 KiB physical EWRAM bank.
EWRAM_BANK_SIZE, EWRAM_MIRRORS = 0x40000, 64
# Offsets in GameStateRamRegions, not the addresses of its jittered pointers.
GS, BACKUP_GS, RUN, BACKUP_RUN, LOCAL = 0, 0xB00, 0x1600, 0x1A00, 0x1E00
STEP = LOCAL + 0x2B0
AREA = 0x5AC
SAVED_ENTRY = GS + 0x5A4
STORAGE = {1: (-32768, 32767), 2: (0, 255), 3: (0, 255), 4: (0, 1),
           6: (-32768, 32767), 8: (0, 65535), 9: S32}
# Type 8 has a four-byte stride but writes only three bytes.
LAYOUT = {1: (2, 2), 2: (1, 1), 3: (1, 1), 6: (2, 2), 8: (4, 3), 9: (4, 4)}
STORE_ALIGNMENT = {1: 2, 6: 2, 9: 4}
IF, SWITCH, RETURN, CALL = 0x0D86, 0x4A6F, 0xCD3A, 0x121F
PRINT = 0xB96E
REPEAT, START, BACKUP, WRITE, RESTORE = 0x7636, 0x7348, 0x5C9E, 0x7935, 0x3C8D
TRAP, FLOOR_SWITCH, LIGHT_FIXTURE = 0xD4CB, 0xAB8E, 0x2E1C
SLIDING_DOOR = 0xD4E3
LOOT_DEPOSIT = 0xF1F9
DELAY_ONCE, DELAY_REPEAT = 0x430D, 0x8B1E
ACTOR_PROPERTIES = 0xF200
LOAD_SCENE, SAVE_SCENE = 0xC8BB, 0x5CC4
CHOICE_MENU, CHOICE_RELOAD = 0x9531, 0x71E7
MESSAGE_CLEAR, HUD_MODE = 0xC556, 0xC6AA
MESSAGE_WINDOW_CREATE, MESSAGE_WINDOW_OPEN, MESSAGE_WINDOW_CHOICES = 0x0E37, 0xDD91, 0x75AF
MESSAGE_PROCEDURE_TABLES = {MESSAGE_WINDOW_CREATE, MESSAGE_WINDOW_OPEN, MESSAGE_WINDOW_CHOICES}


def signed(value, bits=32):
    mask = (1 << bits) - 1
    return ((value & mask) ^ (1 << (bits - 1))) - (1 << (bits - 1))


@dataclass(frozen=True)
class Operand:
    kind: str
    value: int | tuple | None = None
    parts: tuple = ()


STEP_OPERAND = Operand('var', (LOCAL, 0x2B0, 1, 0))


@dataclass(frozen=True)
class Instruction:
    address: int
    kind: int
    code: int = 0
    args: tuple = ()
    options: tuple = ()

    def option(self, key):
        return next((args for name, args in self.options if name == key), ())


class Decoder:
    def __init__(self, rom):
        self.rom = rom

    def image(self):
        image = gcx.Image(self.rom)
        # The runtime reads table word zero as offset zero. Shipped scripts
        # use call 1 to enter that block at the beginning of the body.
        procedures = {}
        for slot in range(len(image.procs)):
            address = image.proc_address(slot)
            if slot == 0 or address is not None:
                address = image.body if address is None else address
                start, length = gcx.length(self.rom, address)
                procedures[slot + 1] = self.block(start, start + length)
        procedures[0] = self.block(*dead_code.main_block(gcx, image))
        return procedures

    def operands(self, pos, end):
        args = []
        while pos < end and self.rom[pos]:
            arg, pos = self.operand(pos)
            args.append(arg)
        if pos > end or any(self.rom[pos:end]):
            raise ValueError(f'{ROM + pos:08X}: invalid operand packet ending at {ROM + end:08X}')
        return tuple(args)

    def operand(self, pos):
        b = self.rom
        op = b[pos]
        family = op & 0xF0
        if op >= 0xC0:
            return Operand('int', (op & 63) - 1), pos + 1
        if op in (1, 6, 8):
            value, = struct.unpack_from('<H', b, pos + 1)
            return Operand('proc' if op == 8 else 'int', signed(value, 16) if op == 1 else value), pos + 3
        if op in (9, 10, 13):
            return Operand('int', struct.unpack_from('<i', b, pos + 1)[0]), pos + 5
        if op in (2, 3, 4):
            return Operand('int', b[pos + 1]), pos + 2
        if op == 7:
            return Operand('opaque', ROM + pos + 2), pos + 2 + b[pos + 1]
        if op == 14:
            return Operand('opaque'), pos + 3
        if family in (0x10, 0x20):
            desc = int.from_bytes(b[pos:pos + 4], 'big')
            kind = op & 15
            if kind not in STORAGE:
                raise ValueError(f'{ROM + pos:08X}: unsupported variable type {kind}')
            region = {0x800000: GS, 0x100000: LOCAL}.get(desc & 0xF00000, RUN)
            bit = (desc >> 16) & 15 if kind == 4 else 0
            var = region, desc & 0xFFFF, kind, bit
            pos += 4
            if family == 0x10:
                return Operand('var', var), pos
            count, pos = self.operand(pos)
            index, pos = self.operand(pos)
            return Operand('var', var, (count, index)), pos
        if family == 0x40:
            n = op & 15
            return (Operand('arg', n), pos + 1) if n < 15 else (Operand('arg', b[pos + 1] + 15), pos + 2)
        if family == 0x90:
            return Operand('local', op & 15), pos + 1
        start, length = gcx.length(b, pos)
        end = start + length
        if family == 0x30:
            return self.expression(start, end), end
        if family == 0x80:
            return Operand('block', ROM + pos, self.block(start, end)), end
        raise ValueError(f'{ROM + pos:08X}: unsupported operand {op:02X}')

    def expression(self, pos, end):
        stack = []
        while pos < end:
            op = self.rom[pos]
            if op == 0xA0:
                if len(stack) != 1 or pos + 1 != end:
                    raise ValueError(f'{ROM + pos:08X}: invalid expression ending')
                return stack[0]
            if op & 0xE0 == 0xA0:
                if not 1 <= (op & 31) <= 23 or len(stack) < 2:
                    raise ValueError(f'{ROM + pos:08X}: invalid expression opcode {op:02X}')
                rhs, lhs = stack.pop(), stack.pop()
                stack.append(Operand('expr', op & 31, (lhs, rhs)))
                pos += 1
            else:
                operand, pos = self.operand(pos)
                stack.append(operand)
        raise ValueError(f'{ROM + end:08X}: unterminated expression')

    def block(self, pos, end):
        b = self.rom
        instructions = []
        while pos < end and b[pos]:
            start, length = gcx.length(b, pos)
            stop = start + length
            if stop > end:
                raise ValueError(f'{ROM + pos:08X}: instruction extends past block')
            kind = b[pos] >> 4
            if kind == 3:
                ins = Instruction(ROM + pos, kind, args=(self.expression(start, stop),))
            elif kind == 7:
                call = struct.unpack_from('<h', b, start)[0] & 0x7FFFFFFF
                ins = Instruction(ROM + pos, kind, call, self.operands(start + 2, stop))
            elif kind == 6:
                code, = struct.unpack_from('<H', b, start)
                first, size = gcx.arglist(b, start + 2)
                cursor = first + size
                args, options = self.operands(first, cursor), []
                while cursor < stop and b[cursor]:
                    if b[cursor] >> 4 != 5:
                        raise ValueError(f'{ROM + cursor:08X}: expected a keyword packet')
                    key, size = gcx.length(b, cursor)
                    cursor = key + size
                    options.append((chr(b[key]), self.operands(key + 1, cursor)))
                if cursor > stop or any(b[cursor:stop]):
                    raise ValueError(f'{ROM + pos:08X}: keyword extends past instruction')
                ins = Instruction(ROM + pos, kind, code, args, tuple(options))
            else:
                raise ValueError(f'{ROM + pos:08X}: unsupported instruction {b[pos]:02X}')
            instructions.append(ins)
            pos = stop
        if any(b[pos:end]):
            raise ValueError(f'{ROM + pos:08X}: nonzero bytes after block terminator')
        return tuple(instructions)


@dataclass(frozen=True)
class Values:
    lo: int
    hi: int
    exact: frozenset | None = None

    @classmethod
    def of(cls, items):
        items = frozenset(items)
        return cls(min(items), max(items), items)

    def within(self, lo, hi):
        lo, hi = max(lo, self.lo), min(hi, self.hi)
        if lo > hi:
            return None
        if self.exact is not None:
            values = {n for n in self.exact if lo <= n <= hi}
            return Values.of(values) if values else None
        return Values.of([lo]) if lo == hi else Values(lo, hi)

    def without(self, number):
        if self.exact is not None:
            values = self.exact - {number}
            return Values.of(values) if values else None
        if number == self.lo:
            return self.within(number + 1, self.hi)
        if number == self.hi:
            return self.within(self.lo, number - 1)
        return self


@dataclass(frozen=True)
class HalfwordWrite:
    index: Values
    overlapping_indices: tuple
    result: Values
    operand_value: Values
    source: Operand | None


UNKNOWN = Values(*S32)


def constant(value):
    return Values.of([value])


def cast(value, bits, unsigned=False):
    lo, hi = (0, (1 << bits) - 1) if unsigned else (-(1 << (bits - 1)), (1 << (bits - 1)) - 1)
    if value.exact is not None:
        return Values.of(n & hi if unsigned else signed(n, bits) for n in value.exact)
    return value if lo <= value.lo and value.hi <= hi else Values(lo, hi)


def values_text(value):
    return sorted(value.exact) if value.exact is not None else {'min': value.lo, 'max': value.hi}


@lru_cache(maxsize=4096)
def overlapping_indices(var, index, target, width=2):
    """Indices that hit the target through 32-bit arithmetic and EWRAM mirroring."""
    region, offset, kind, bit = var
    base = (region + offset) & -STORE_ALIGNMENT.get(kind, 1)
    stride, size = LAYOUT.get(kind, (1, 1))
    found = set()

    def include_mirrors(first, spacing):
        lo = max(0, (index.lo - first + spacing - 1) // spacing)
        hi = min(EWRAM_MIRRORS - 1, (index.hi - first) // spacing)
        found.update(value for value in range(first + lo * spacing, first + (hi + 1) * spacing, spacing)
                     if index.exact is None or value in index.exact)

    for byte in range(target - size + 1, target + width):
        delta = byte - base
        if kind == 4:
            # The signed shift is performed after adding the descriptor bit.
            for bit_index in range(8):
                include_mirrors(8 * delta + bit_index - bit, 8 * EWRAM_BANK_SIZE)
        elif delta % stride == 0:
            first = delta // stride
            interval = (1 << 32) // stride
            spacing = EWRAM_BANK_SIZE // stride
            last = first + (EWRAM_MIRRORS - 1) * spacing
            lo = (index.lo - last + interval - 1) // interval
            hi = (index.hi - first) // interval
            for wrap in range(lo, hi + 1):
                include_mirrors(first + wrap * interval, spacing)
    return frozenset(found)


def step_write_mask(var, indices):
    """Bits of the step halfword any of these overlapping indices can change."""
    index = Values.of(indices)
    kind, bit = var[2:]
    mask = 0
    for lane in range(2):
        hits = overlapping_indices(var, index, STEP + lane, 1)
        if kind == 4:
            for hit in hits:
                mask |= 1 << (lane * 8 + ((hit + bit) & 7))
        elif hits:
            mask |= 0xFF << (lane * 8)
    return mask


def join(values):
    if all(value.exact is not None for value in values):
        exact = frozenset().union(*(value.exact for value in values))
        if len(exact) <= 256:
            return Values.of(exact)
    return Values(min(value.lo for value in values), max(value.hi for value in values))


COMPARE = {11: operator.eq, 12: operator.ne, 13: operator.lt, 14: operator.le,
           15: operator.gt, 16: operator.ge}
NEGATE = {11: 12, 12: 11, 13: 16, 14: 15, 15: 14, 16: 13}


def truth_values(value):
    return Values.of(int(truth) for truth, part in (
        (False, value.within(0, 0)), (True, value.without(0))) if part is not None)


def op_values(op, left, right):
    if op == 2:
        return Values.of(1 - n for n in truth_values(right).exact)
    if op in (20, 21):
        combine = operator.or_ if op == 20 else operator.and_
        return Values.of(combine(a, b) for a in truth_values(left).exact for b in truth_values(right).exact)
    if op in COMPARE:
        compare = COMPARE[op]
        if left.exact is not None and right.exact is not None and len(left.exact) * len(right.exact) <= 256:
            return Values.of(int(compare(a, b)) for a in left.exact for b in right.exact)
        if op in (11, 12):
            if left.hi < right.lo or right.hi < left.lo:
                return constant(int(op == 12))
            return Values.of([0, 1])
        return Values.of(int(compare(a, b)) for a in (left.lo, left.hi) for b in (right.lo, right.hi))
    if op == 23:
        return right
    if (op in (17, 18, 19) and left.exact is not None and right.exact is not None
            and len(left.exact) * len(right.exact) <= 256):
        combine = {17: operator.or_, 18: operator.and_, 19: operator.xor}[op]
        return Values.of(signed(combine(a, b)) for a in left.exact for b in right.exact)
    if op == 18 and right.exact is not None and right.lo >= 0:
        return Values(0, right.hi)
    if op in (4, 5, 6):
        operation = {4: int.__add__, 5: int.__sub__, 6: int.__mul__}[op]
        if left.exact is not None and right.exact is not None and len(left.exact) * len(right.exact) <= 256:
            return Values.of(signed(operation(a, b)) for a in left.exact for b in right.exact)
        bounds = [operation(a, b) for a in (left.lo, left.hi) for b in (right.lo, right.hi)]
        if S32[0] <= min(bounds) and max(bounds) <= S32[1]:
            return Values(min(bounds), max(bounds))
    return UNKNOWN


# Scalar writers consume individual positional references at index zero.
# Treat all their top-level variable operands as possible destinations.
REFERENCE_WRITERS = {
    'GameFlag_TestFromScript', 'ScriptUtility_WritePauseLatchToReference',
    'LinkSession_GetLocalPlayerFromScript', 'SceneBody_ReadPositionFromScript',
    'StrikeTrap_ScriptGetActiveCount', 'LinkSession_CountPlayerKindFromScript',
    'SlidingDoors_ScriptReadPosition', 'PileDriver_WriteFullScriptStatus', 'PileDriver_WriteScriptStatus',
    'TetherActor_WriteTransformToScript', 'LinkPanel_GetValueFromScript',
    'SunClock_GetSunsetSpanFromScript', 'SunClock_GetLightPhaseFromScript',
    'Clock_GetWeekdayFromScript', 'SunClock_GetDateTimeFromScript',
    'SunClock_GetSunriseSpanFromScript', 'Clock_GetDateDifferenceFromScript',
    'Path_GetPointFromScript', 'SaveData_WritePlayFramesToScript',
    'Terrain_GetFloorHeightFromScript', 'Terrain_ExportBoxBoundsFromScript',
    'Script_TeleportToCell', 'Terrain_GetCellWordFromScript',
    'SaveData_WritePlayTimeToScript', 'Terrain_GetFloorKindFromScript',
}
NATIVE_KEYS = {
    CALL: 'Script_CallFromOperands',
    WRITE: 'ScriptUtility_WriteValuesToReference',
    BACKUP: 'Script_SaveVariables',
    RESTORE: 'SavedVariables_RunFromScript',
    REPEAT: 'ScriptUtility_CallRepeatedFromScript',
    START: 'SceneMessages_ScriptStart',
    0x1E6E: 'GameFlag_TestFromScript',
    0x82B3: 'GameState_SetAreaFromScript',
    0x0BFD: 'GameState_ClearAreaFlagFromScript',
    0x0C1B: 'GameState_SetAreaFlagFromScript',
    FLOOR_SWITCH: 'FloorSwitch_Create',
    TRAP: 'Trap_CreateFromScript',
    LIGHT_FIXTURE: 'LightFixture_ScriptCreate',
    SLIDING_DOOR: 'SlidingDoors_ScriptAppend',
    LOOT_DEPOSIT: 'LootDeposit_CreateFromScript',
    DELAY_ONCE: 'Script_ScheduleOnceFromScript',
    DELAY_REPEAT: 'Script_ScheduleRepeatingFromScript',
    ACTOR_PROPERTIES: 'SceneActorScript_SetPropertiesFromScript',
    LOAD_SCENE: 'SceneLifecycle_LoadFromScript',
    SAVE_SCENE: 'GameState_SetSavedSceneFromScript',
    CHOICE_MENU: 'ChoiceMenu_CreateFromScript',
    CHOICE_RELOAD: 'ChoiceMenu_ReloadFromScript',
    MESSAGE_CLEAR: 'MessageWindow_ClearFromScript',
    HUD_MODE: 'Hud_SetModeFromScript',
    MESSAGE_WINDOW_CREATE: 'MessageWindow_Create',
    MESSAGE_WINDOW_OPEN: 'MessageWindow_OpenFromScript',
    MESSAGE_WINDOW_CHOICES: 'MessageWindow_SetChoicesFromScript',
}
# For these placements the defeat runner passes the third -G field as arg6.
# This inventories the initial frames. F200 can change the procedure on an
# existing actor and needs a separate proof of the selected actor's lifetime.
DEFEAT_FACTORIES = {
    0x01A2: ('PlasmaCannon_Create', 'PlasmaCannon_RecordDefeat'),
    0x056E: ('WindCannon_CreateFromScript', 'CombatActor_RecordDefeat'),
    0x05A5: ('Ghoul_Create', 'Ghoul_UpdateDefeat'),
    0x3D38: ('DragonPuppy_Create', 'DragonPuppy_HandleDefeat'),
    0x4CD8: ('GarmrStatue_Create', 'GarmrStatue_HandleDefeat'),
    0x5153: ('MuspellHead_CreateFromScript', 'MuspellHead_RecordDefeat'),
    0x6913: ('Mummy_Create', 'Mummy_UpdateDefeat'),
    0x84CF: ('Screamer_Create', 'Screamer_HandleDefeat'),
    0x98EC: ('Golem_Create', 'Golem_UpdateDefeat'),
    0xAD03: ('Skeleton_Create', 'Skeleton_UpdateDefeat'),
    0xD459: ('AxeArmor_Create', 'AxeArmor_RecordDefeat'),
    0xDFDC: ('Vorn_Create', 'Vorn_UpdateDefeat'),
    0xF083: ('VulcanCannon_Create', 'VulcanCannon_RecordDefeat'),
    0xF426: ('Statue_Create', 'Statue_RecordDefeat'),
    0xF639: ('Popbud_Create', 'Popbud_RecordDefeat'),
    0xF836: ('Dog_Create', 'Dog_UpdateDefeatBlink'),
    0xFE92: ('PoisonHand_Create', 'PoisonHand_RecordDefeat'),
}
NATIVE_CALLERS = {
    'Script_WriteTypedVariable': {
        'Script_AssignVariableOperand', 'Script_WriteReferenceValue', 'Script_BackupVariableOperand',
    },
    'Script_WriteReferenceValue': REFERENCE_WRITERS | {
        'ScriptUtility_WriteValuesToReference', 'SavedVariables_RestoreVariableValues',
    },
    'Script_AssignVariableOperand': {'Script_EvalExpression'},
    'Script_BackupVariableOperand': {'Script_SaveVariables'},
    'SavedVariables_RestoreVariableValues': {'SavedVariables_RunFromScript'},
    'Script_ClearLocalVariables': {'Script_ResetLocalVariables'},
    'Script_ResetLocalVariables': {'SceneLifecycle_UpdateTask', 'SceneLifecycle_RunEntryScript'},
    'Script_GetProcedure': {'Script_Call'},
    'Script_LoadScript': {'Script_InitRuntime'},
    'Script_RestoreContext': set(),
    'FloorSwitch_RunStateScript': {'FloorSwitch_SetOccupant', 'FloorSwitch_Release'},
    'Trap_DispatchEvent': {'Trap_UpdateProbeContacts'},
    'LightFixture_RunScript': {'LightFixture_React', 'LightFixture_Activate'},
    'SlidingDoors_Append': {'SlidingDoors_ScriptAppend'},
    'Script_CreateDeferredTaskFromScript': {'Script_ScheduleOnceFromScript', 'Script_ScheduleRepeatingFromScript'},
    'DelayedScript_Update': {'DelayedScript_Create'},
    'SceneMessages_RunScript': {'SceneMessages_Dispatch'},
    'SceneMessages_Dispatch': {'SceneMessages_Update'},
    'SceneMessages_Update': {'SceneMessages_Create'},
    'SceneMessages_GetEventMessage': {'SceneMessages_Update'},
    # The generated disassembly splits out the NPC dispatch arm that spawns a drop.
    'SceneMessages_FindScript': {'SceneMessages_RunScript', 'sub_081CD4B0'},
    'ChoiceMenu_DispatchSelection': {'ChoiceMenu_HandleInput'},
    'ChoiceMenu_HandleInput': {'ChoiceMenu_Update'},
    'ChoiceMenu_Update': {'ChoiceMenu_Create', 'ChoiceMenu_CreateFromScript'},
    'MessageWindow_Initialize': {'MessageWindow_Create'},
    'TextState_RunSelectedProcedures': {'MessageWindow_Update', 'TextWindowManager_OnUpdate',
                                        'ScrollingDialogue_OnTaskUpdate'},
    'TextState_SetChoiceProcedures': set(),
    'ScrollingDialogue_SetChoicesFromScript': set(),
    'Script_SetEntryProcedure': {
        'SceneLifecycle_LoadFromScript', 'SceneLifecycle_UpdateTask', 'GameStart_Update',
        'Script_InitRuntime',
    },
}


def native_bindings(rom, names):
    bindings = {key: names.get(callback & ~1, f'{callback:08X}')
                for _, key, callback in dead_code.registry_rows(rom)}
    # These commands are dispatched outside the actor registry.
    for base, count in dead_code.COMMAND_TABLES:
        for key, callback in struct.iter_unpack('<II', rom[base - ROM:base - ROM + 8 * count]):
            if key in (CALL, TRAP, LOAD_SCENE):
                bindings[key] = names.get(callback & ~1, f'{callback:08X}')
    return bindings


def audit_native(audit, code, bindings):
    """Check the C entry points underlying the bytecode transfer rules."""
    expected_bindings = NATIVE_KEYS | {key: factory for key, (factory, _) in DEFEAT_FACTORIES.items()}
    for key, expected in expected_bindings.items():
        if bindings.get(key) != expected:
            audit.problems.add(f'native {key:04X}: expected {expected}, got {bindings.get(key)}')
    runtime_refs = re.compile(r'(?:^(?:bl?|blx) |@ =)(\w+)\b')
    incoming = defaultdict(set)
    pointer_users = set()
    for caller, lines in code.items():
        for line in lines:
            if any(token in line for token in ('@ =0x02000700', '@ =gScriptLocalVariables')):
                pointer_users.add(caller)
            if match := runtime_refs.search(line):
                incoming[match[1]].add(caller)
    for name, expected in NATIVE_CALLERS.items():
        found = incoming[name]
        if found != expected:
            audit.problems.add(f'{name}: added callers {sorted(found - expected)}, '
                               f'missing callers {sorted(expected - found)}')
        audit.c_writers[name] = sorted(found)
    if pointer_users != set(dead_code.LOCALS_USERS):
        audit.problems.add(f'gScriptLocalVariables: added users {sorted(pointer_users - set(dead_code.LOCALS_USERS))}, '
                           f'missing users {sorted(set(dead_code.LOCALS_USERS) - pointer_users)}')
    audit.c_writers['gScriptLocalVariables'] = sorted(pointer_users)
    for name in ('Script_Call', 'Script_CallProcedureWrapper', 'Script_ExecuteBlock',
                 'Script_RunBlock', 'Script_ExecuteBlockWrapper'):
        audit.native_entries[name] = sorted(incoming[name])
    for _, runner in DEFEAT_FACTORIES.values():
        if runner not in audit.native_entries['Script_Call']:
            audit.problems.add(f'{runner}: missing Script_Call in defeat handler')
    return incoming


@dataclass
class Audit:
    references: dict = field(default_factory=dict)
    writes: dict = field(default_factory=dict)
    starts: dict = field(default_factory=dict)
    calls: dict = field(default_factory=dict)
    indexed: dict = field(default_factory=dict)
    problems: set = field(default_factory=set)
    # Finite procedure returns are used only when every exit is an explicit return
    # of a constant, or falls off the end (Script_RunProcedureBlock returns zero).
    procedure_returns: dict = field(default_factory=dict)
    c_writers: dict = field(default_factory=dict)
    scene_owners: dict = field(default_factory=dict)
    native_entries: dict = field(default_factory=dict)
    # These fields describe observed routes into otherwise unrestricted frames.
    # They do not restrict the main audit until the other entries are closed.
    modeled_indices: dict = field(default_factory=dict)
    callback_literals: dict = field(default_factory=dict)
    computed_targets: dict = field(default_factory=dict)
    actor_parameter_sources: dict = field(default_factory=dict)
    callback_slots: set = field(default_factory=set)
    callback_slot_writes: dict = field(default_factory=dict)
    modeled_callback_writes: dict = field(default_factory=dict)
    modeled_call_targets: dict = field(default_factory=dict)
    unmapped_call_targets: dict = field(default_factory=dict)
    scene_entries: dict = field(default_factory=dict)
    scene_entry_writes: dict = field(default_factory=dict)
    modeled_scene_entries: dict = field(default_factory=dict)
    cutscene_callbacks: dict = field(default_factory=dict)
    choice_callbacks: dict = field(default_factory=dict)
    modeled_choice_callbacks: dict = field(default_factory=dict)
    text_callback_tables: dict = field(default_factory=dict)
    step_preserving_calls: frozenset = frozenset()
    step_handoffs: dict | None = None
    choice_step_routes: set = field(default_factory=set)
    watched_operands: dict = field(default_factory=dict)
    operand_ranges: dict = field(default_factory=dict)
    modeled_operands: dict = field(default_factory=dict)
    modeled_starts: dict = field(default_factory=dict)
    modeled_step_writes: dict = field(default_factory=dict)

    def call(self, proc, site, target, arguments, via, operand=None):
        targets = sorted({n & 0x7FFFFFFF for n in target.exact}) if target.exact is not None else (None,)
        if target.exact is None:
            self.computed_targets.setdefault((proc, site, via), set()).add((target, operand))
        for number in targets:
            self.calls.setdefault((proc, site, number, via), set()).add(arguments)

    def value(self, arg, env, proc, site, execute=True):
        if arg.kind in ('int', 'proc'):
            return constant(arg.value)
        if arg in env:
            return env[arg]
        if arg.kind == 'var':
            for part in arg.parts:
                self.value(part, env, proc, site, execute)
            return Values(*STORAGE[arg.value[2]])
        if arg.kind == 'block' and execute:
            self.block(arg.parts, env, proc)
            if len(arg.parts) == 1 and arg.parts[0].kind == 7 and arg.parts[0].code:
                return self.procedure_returns.get(arg.parts[0].code, UNKNOWN)
        if arg.kind == 'expr':
            left, right = arg.parts
            lhs = self.value(left, env, proc, site, execute)
            rhs = self.value(right, env, proc, site, execute)
            if arg.value == 22:
                if execute:
                    self.store(left, rhs, env, proc, site, 'assignment', source=right)
                return rhs
            return op_values(arg.value, lhs, rhs)
        return UNKNOWN

    def guard(self, arg, env, proc, site, truth):
        """Constrain a stable operand after a simple scalar comparison."""
        if arg.kind != 'expr':
            return True
        left, right = arg.parts
        if arg.value == (21 if truth else 20) and all(
                part.kind == 'expr' and part.value in COMPARE
                and all(item.kind in ('local', 'arg', 'int', 'proc', 'var') and not item.parts
                        for item in part.parts) for part in arg.parts):
            return self.guard(left, env, proc, site, truth) and self.guard(right, env, proc, site, truth)
        if (arg.value not in COMPARE or left.kind not in ('arg', 'local', 'var')
                or left.parts or right.kind not in ('int', 'proc')):
            return True
        op = arg.value if truth else NEGATE[arg.value]
        n = right.value
        current = self.value(left, env, proc, site, False)
        if op == 12:
            value = current.without(n)
        else:
            lo, hi = {11: (n, n), 13: (S32[0], n - 1), 14: (S32[0], n),
                      15: (n + 1, S32[1]), 16: (n, S32[1])}[op]
            value = current.within(lo, hi)
        if value is None:
            return False
        env[left] = value
        return True

    def conditional_arms(self, ins, env, proc):
        """Yield the VM's first matching branch, for each feasible outcome."""
        pending = env.copy()
        selector = ins.args[0]
        branches = ins.options
        if ins.code == IF:
            branches = (('i', ins.args), *branches)
        else:
            selected = self.value(selector, pending, proc, ins.address)
            literal_cases = all(args[0].kind in ('int', 'proc') for key, args in branches if key == 'c')
        for key, args in branches:
            if key in ('d', 'e'):
                yield args[-1].parts, pending
                return
            if key == 'i':
                condition = args[0]
                result = self.value(condition, pending, proc, ins.address)
            elif key == 'c':
                case = self.value(args[0], pending, proc, ins.address)
                result = op_values(11, selected, case)
                # The VM compares against the saved selector, even when a case
                # operand changes live memory. Refine the live operand only
                # when the case list cannot modify it.
                condition = Operand('expr', 11, (selector, args[0])) if literal_cases else None
            else:
                continue
            possible = truth_values(result).exact
            branch = pending.copy()
            if 1 in possible and (condition is None or self.guard(condition, branch, proc, ins.address, True)):
                yield args[-1].parts, branch
            if 0 not in possible or (condition is not None and not self.guard(condition, pending, proc, ins.address, False)):
                return
            if key == 'c' and case.exact is not None and len(case.exact) == 1:
                selected = selected.without(case.lo)
        yield (), pending

    def store(self, operand, value, env, proc, site, writer, extra=None, backup=False, reference=False, source=None):
        if operand.kind == 'local' and not reference and not backup:
            env[operand] = value
            return
        if operand.kind != 'var':
            self.problems.add(f'{location(proc, site)}: {writer} has a nonvariable destination')
            return
        region, offset, kind, bit = operand.value
        index = self.value(operand.parts[1], env, proc, site) if operand.parts else constant(0)
        if backup or reference:
            index = cast(index, 16, unsigned=True)
        if backup:
            region = BACKUP_GS if region == GS else BACKUP_RUN
        if extra is not None:
            index = op_values(4, index, extra)
        var = (region, offset, kind, bit)
        key = (proc, site, writer, region, offset, kind, bit)
        if operand.parts:
            self.indexed.setdefault(key, set()).add((index, operand.parts[1]))
        for target, width in self.callback_slots:
            if indices := overlapping_indices(var, index, target, width):
                self.callback_slot_writes.setdefault((target, width, key), set()).add(
                    (index, value, source, tuple(sorted(indices))))
        for target in (SAVED_ENTRY, BACKUP_GS + SAVED_ENTRY):
            if hits := overlapping_indices(var, index, target):
                full = region + offset == target and LAYOUT.get(kind, (1, 1))[1] >= 2 and index == constant(0)
                result = cast(value, 16, unsigned=True) if full else Values(0, 65535)
                write = HalfwordWrite(index, tuple(sorted(hits)), result, value, source)
                self.scene_entry_writes.setdefault((target, key), set()).add(write)
        for target in (STEP, AREA):
            hits = overlapping_indices(var, index, target)
            if not hits:
                continue
            full = (region + offset, kind, index.exact) == (target, 1, frozenset({0}))
            result = cast(value, 16) if full else Values(*STORAGE[1])
            label = key if target == STEP else (proc, site, f'{writer} (map area)', region, offset, kind, bit)
            write = HalfwordWrite(index, tuple(sorted(hits)), result, value, source)
            self.writes.setdefault(label, set()).add(write)
            if target == STEP and result.exact is None:
                hit_summary = f'index {sorted(hits)}' if len(hits) <= 32 else f'{len(hits)} indices listed in writes'
                self.problems.add(f'{location(proc, site)}: {writer} at base+0x{region + offset:X} '
                                  f'type {kind}, index {values_text(index)}, may write the step '
                                  f'with {hit_summary}')
        # A store may alias any previously narrowed variable. Keep frame locals
        # and arguments, which are separate, and the exact destination if known.
        for arg in tuple(env):
            if arg.kind == 'var' and (arg.parts or overlapping_indices(var, index,
                    arg.value[0] + arg.value[1], LAYOUT.get(arg.value[2], (1, 1))[1])):
                del env[arg]
        if (not operand.parts and not backup and (extra is None or extra.exact == frozenset({0}))
                and kind != 4 and offset % STORE_ALIGNMENT.get(kind, 1) == 0):
            env[operand] = cast(value, {1: 16, 2: 8, 3: 8, 6: 16, 8: 16, 9: 32}[kind],
                                unsigned=kind in {2, 3, 8})

    def block(self, block, env, proc):
        for ins in block:
            if ins.kind == 3:
                self.value(ins.args[0], env, proc, ins.address)
                continue
            if ins.kind == 7:
                args = tuple(self.value(arg, env, proc, ins.address) for arg in ins.args)
                self.call(proc, ins.address, constant(ins.code), args, 'inline')
                step = env.get(STEP_OPERAND)
                if step is not None and self.step_handoffs is not None:
                    self.step_handoffs.setdefault((ins.address, ins.code), set()).add((args, step))
                forget_variables(env)
                if step is not None and ins.code in self.step_preserving_calls:
                    env[STEP_OPERAND] = step
                continue
            self.command(ins, env, proc)
            if ins.code == RETURN:
                break

    def command(self, ins, env, proc):
        def evaluate(arg, execute=True):
            return self.value(arg, env, proc, ins.address, execute)

        def option(key, default):
            args = ins.option(key)
            return evaluate(args[0]) if args else constant(default)

        if ins.code in (IF, SWITCH):
            joined = []
            for body, branch in self.conditional_arms(ins, env, proc):
                self.block(body, branch, proc)
                joined.append(branch)
            env.clear()
            if joined:
                for arg in set.intersection(*(set(branch) for branch in joined)):
                    env[arg] = join([branch[arg] for branch in joined])
            return
        if ins.code == CALL and ins.args:
            args = tuple(evaluate(arg, execute=arg.kind != 'block') for arg in ins.args)
            self.call(proc, ins.address, args[0], args[1:], 'call command', ins.args[0])
            for arg in ins.args:
                if arg.kind == 'block':
                    self.block(arg.parts, {}, proc)
            forget_variables(env)
            return
        self.observe_operands(ins, env, proc)
        for arg in ins.args:
            evaluate(arg, execute=arg.kind != 'block')
        for _, args in ins.options:
            for arg in args:
                evaluate(arg, execute=arg.kind != 'block' and not (target_key(ins) == REPEAT))
        target = target_key(ins)
        if ins.code == LOAD_SCENE or target == SAVE_SCENE:
            args = ins.args if ins.code == LOAD_SCENE else ins.args[1:]
            source = args[0] if args else None
            value = evaluate(source, False) if source is not None else UNKNOWN
            route = NATIVE_KEYS[LOAD_SCENE if ins.code == LOAD_SCENE else SAVE_SCENE]
            entry = cast(value, 16, unsigned=True)
            self.scene_entries.setdefault((proc, ins.address, route), set()).add(
                (entry, source))
            saved = entry if ins.code == LOAD_SCENE else value
            self.store(Operand('var', (GS, SAVED_ENTRY, 9, 0)), saved, env, proc, ins.address,
                       route, source=source)
        if ins.code in (dead_code.COMMAND, dead_code.CHARA) and target is None:
            self.problems.add(f'{location(proc, ins.address)}: variable registry key')
        if target == START:
            # Both fields in SceneEventDispatchState are s16. The first update advances from
            # the stored (c - 1), so it reads the sign-extended low halfword of c.
            scene, step = cast(option('d', -1), 16), cast(option('c', -1), 16)
            step_arg = ins.option('c')
            shared = bool(step_arg and step_arg[0] == STEP_OPERAND and STEP_OPERAND not in env)
            self.starts.setdefault((proc, ins.address), set()).add((scene, step, shared))
            self.cutscene_scripts(ins, env, proc)
        if target == REPEAT:
            args, code = ins.option('d'), ins.option('e')
            n, repeats = option('a', 0).exact, option('r', 0).exact
            if code and code[0].kind == 'block' and n is not None and repeats is not None and len(n) == len(repeats) == 1:
                count, repeat = next(iter(n)), next(iter(repeats))
                if 0 <= count <= 16 and 0 <= repeat <= 256 and (not args or len(args) >= count * repeat):
                    frame = {arg: value for arg, value in env.items() if arg.kind == 'var'}
                    for i in range(repeat):
                        argument_env = env.copy()
                        forget_variables(argument_env)
                        argument_env.update({arg: value for arg, value in frame.items() if arg.kind == 'var'})
                        for j in range(count):
                            frame[Operand('arg', j + 1)] = (
                                self.value(args[i * count + j], argument_env, proc, ins.address)
                                if args else UNKNOWN)
                        self.block(code[0].parts, frame, proc)
                    forget_variables(env)
                    env.update({arg: value for arg, value in frame.items() if arg.kind == 'var'})
                    return
        if target in self.references:
            handler = self.references[target]
            args = ins.args[1:]
            if handler == 'ScriptUtility_WriteValuesToReference' and args:
                for i, value in enumerate(args[1:]):
                    self.store(args[0], evaluate(value, False), env, proc, ins.address,
                               handler, extra=constant(i), reference=True, source=value)
            else:
                for arg in args:
                    if arg.kind != 'var':
                        continue
                    count = 1
                    if handler == 'SavedVariables_RunFromScript' and arg.parts:
                        count = min(cast(evaluate(arg.parts[0], False), 16, unsigned=True).hi, 512)
                    if count:
                        backup_value = evaluate(arg, False) if handler == 'Script_SaveVariables' and not arg.parts else UNKNOWN
                        self.store(arg, backup_value, env, proc, ins.address, handler,
                                   extra=Values(0, count - 1) if count > 1 else None,
                                   backup=handler == 'Script_SaveVariables', reference=True,
                                   source=arg if handler == 'Script_SaveVariables' else None)
        if target == 0x82B3 and ins.option('s'):
            self.store(Operand('var', (GS, AREA, 1, 0)), option('s', 0), env, proc, ins.address,
                       'GameState_SetAreaFromScript', source=ins.option('s')[0])
        if target in (0x0BFD, 0x0C1B) and ins.option('i'):
            area = option('s', 0) if ins.option('s') else Values(-32768, 32767)
            if overlapping_indices((GS, 0x5C0, 9, 0), area, STEP):
                self.problems.add(f'{location(proc, ins.address)}: map marker flags, area {values_text(area)}, '
                                  'may write the step (area 1724)')
        if target == FLOOR_SWITCH:
            self.floor_switch(ins, env, proc)
        if target == CHOICE_MENU and ins.option('p'):
            self.choice_menu(ins, env, proc)
        if target in MESSAGE_PROCEDURE_TABLES:
            text_callbacks = ins.option('p')
            values = self.callback_options(ins, env, proc, {'p': len(text_callbacks)})['p']
            self.text_callback_tables.setdefault((proc, ins.address, target), set()).add(values)
            for operand, callback in zip(text_callbacks, values):
                # A matching PROC tag can select this slot without consulting choiceCount.
                self.call(proc, ins.address, callback, (), 'TextState_RunSelectedProcedures', operand)
        if target == LIGHT_FIXTURE:
            fields = self.callback_options(ins, env, proc, {'n': 1, 'a': 1, 'p': 1})
            callback = cast(fields['p'][0], 16, unsigned=True)
            if callback != constant(0):
                args = (cast(fields['n'][0], 16, unsigned=True), Values(0, 1), fields['a'][0])
                self.call(proc, ins.address, callback, args, 'LightFixture_RunScript', ins.option('p')[0])
        if target == SLIDING_DOOR and ins.option('k'):
            frame = env.copy()
            forget_variables(frame)
            fields = tuple(self.value(arg, frame, proc, ins.address, False) for arg in ins.option('k')[:6])
            callback, auto_activate, *args = fields + (UNKNOWN,) * (6 - len(fields))
            # The controller only uses the -k procedure with auto-activation off.
            if auto_activate.within(0, 0) and callback != constant(0):
                self.call(proc, ins.address, callback, tuple(args), 'SlidingDoors_UpdateController',
                          ins.option('k')[0])
        if target == LOOT_DEPOSIT:
            fields = self.callback_options(ins, env, proc, {'P': 1, 'I': 1, 'G': 3})
            if not ins.option('P'):
                # The creator only replaces spawnScript when -P is supplied.
                fields['P'] = (UNKNOWN,)
            for keyword, runner, args in (
                ('P', 'LootDepositFeedback_SetState', (UNKNOWN,) * 3 + (Values(0, 255),)),
                ('I', 'LootDeposit_CallMemberScript',
                 (UNKNOWN,) * 3 + fields['G'] + tuple(map(constant, (-1, 0, 0, 0, 0, -1)))),
            ):
                if active := fields[keyword][0].without(0):
                    source = next(iter(ins.option(keyword)), None)
                    self.call(proc, ins.address, active, args, runner, source)
        if ins.code == TRAP:
            self.trap(ins, env, proc)
        if target in (DELAY_ONCE, DELAY_REPEAT):
            self.deferred(ins, env, proc)
        if target in DEFEAT_FACTORIES and ins.option('D'):
            self.defeat_placement(ins, env, proc, DEFEAT_FACTORIES[target][1])
        if target == ACTOR_PROPERTIES and ins.option('D'):
            # F200 changes the procedure on a live actor selected by -N.
            # The installed procedure's inputs depend on that actor's state.
            operand = ins.option('D')[0]
            callback = self.callback_options(ins, env, proc, {'D': 1})['D'][0]
            self.call(proc, ins.address, cast(callback, 16, unsigned=True), (UNKNOWN,) * 8,
                      'F200 actor lookup', operand)
        # Native keyword and positional blocks are not evaluated by DecodeOperand.
        # Scan them separately with unknown globals because many run later under C.
        modeled_block = ins.code == TRAP or target in (DELAY_ONCE, DELAY_REPEAT)
        options = (args for key, args in ins.options if not (modeled_block and key == 'e'))
        for arg in (*ins.args, *(arg for args in options for arg in args)):
            if arg.kind == 'block':
                self.block(arg.parts, {}, proc)
        # These native commands have no game-variable effects beyond the explicit stores modeled
        # above, and do not run scripts. Preserve disjoint values across them in counted loops.
        if ins.code != PRINT and target not in (WRITE, BACKUP, 0x1E6E):
            forget_variables(env)

    def observe_operands(self, ins, env, proc):
        key = target_key(ins)
        selectors = self.watched_operands.get((ins.code, key))
        if selectors is None:
            return
        positional = ins.args if key is None else ins.args[1:]
        keywords = {}
        for name, args in ins.options:
            keywords.setdefault(name, args[0] if args else Operand('opaque'))
        sources = tuple(keywords.get(selector) if isinstance(selector, str)
                        else positional[selector] if selector < len(positional) else None
                        for selector in selectors)
        # Native handlers can read operands in their own order. Drop frame
        # facts if another operand can change them before the selected read.
        def has_effect(operand):
            return (operand.kind == 'block' or (operand.kind == 'expr' and operand.value == 22)
                    or any(has_effect(part) for part in operand.parts))

        if any(has_effect(arg) for arg in (*ins.args, *(a for _, args in ins.options for a in args))):
            env = {}
        values = tuple(self.value(source, env, proc, ins.address, False) if source is not None else None
                       for source in sources)
        self.operand_ranges.setdefault((proc, ins.address, ins.code, key), set()).add((sources, values))

    def cutscene_scripts(self, ins, env, proc):
        ids, scripts, finish = ins.option('p')[:16], ins.option('P')[:16], ins.option('e')[:1]
        options = self.callback_options(ins, env, proc, {'p': len(ids), 'P': len(scripts), 'e': 1})
        callback = cast(options['e'][0], 16, unsigned=True)
        if active := callback.without(0):
            self.call(proc, ins.address, active, (), 'SceneMessages_Update (on finish)', finish[0] if finish else None)
        mapping = []
        seen = set()
        for i, value in enumerate(options['p']):
            message_id = cast(value, 16, unsigned=True)
            if message_id.exact is not None and message_id.exact <= seen:
                continue
            if message_id.exact is not None and len(message_id.exact) == 1:
                seen.update(message_id.exact)
            # FindScript searches idCount slots. ScriptStart does not reset
            # a slot left over when the new -P list is shorter than -p.
            target = cast(options['P'][i], 16, unsigned=True) if i < len(scripts) else Values(0, 65535)
            mapping.append((i, message_id, target))
            if active := target.without(0):
                # Script messages and NPC drops can reach the same table.
                # This model bounds the selected procedure independently of its arguments.
                self.call(proc, ins.address, active, (UNKNOWN,) * 8, 'SceneMessages_FindScript',
                          scripts[i] if i < len(scripts) else None)
        key = proc, ins.address
        self.cutscene_callbacks.setdefault(key, set()).add((tuple(mapping), callback))

    def choice_menu(self, ins, env, proc):
        fields = self.callback_options(ins, env, proc, {'p': 1, 'c': 1, 'A': 4})
        target = fields['p'][0]
        if (active := target.without(0)) is None:
            return
        allow_cancel = cast(fields['c'][0], 8, unsigned=True)
        # The signed selected byte is nonnegative for A. B passes -1 only
        # with cancellation enabled. Text layout may narrow selection further.
        selection = Values(-1 if allow_cancel.without(0) is not None else 0, 127)
        args = (selection, *fields['A'])
        key = proc, ins.address
        self.choice_callbacks.setdefault(key, set()).add((active, args))
        self.call(proc, ins.address, active, args, 'ChoiceMenu_DispatchSelection', ins.option('p')[0])

    def floor_switch(self, ins, env, proc):
        # FloorSwitch_Create fills optional S/W fields in order, and
        # FloorSwitch_RunStateScript passes them after the switch's name. A
        # missing keyword leaves that field unchanged in a reused switch slot.
        fields = self.callback_options(ins, env, proc, {'n': 1, 'S': 4, 'W': 4, 'R': 2})
        args = (fields['n'] + (fields['S'] if ins.option('S') else (UNKNOWN,) * 4)
                + (fields['W'] if ins.option('W') else (UNKNOWN,) * 4) + (Values(0, 65535),))
        for i, target in enumerate(fields['R'] if ins.option('R') else (UNKNOWN,)):
            if target != constant(0):
                operand = ins.option('R')[i] if ins.option('R') else None
                self.call(proc, ins.address, target, args, 'FloorSwitch_RunStateScript', operand)

    def trap(self, ins, env, proc):
        # Trap_DispatchEvent appends the registered u16 W/S fields around
        # the probe's kind, box, event, and three position components.
        fields = self.callback_options(ins, env, proc, {'w': 4, 's': 4, 'p': 1})
        args = ((Values(0, 65535),) * 3 + (Values(-32768, 32767),) * 3
                + tuple(cast(v, 16, unsigned=True) for v in fields['w'] + fields['s']))
        body = ins.option('e')
        if body and body[0].kind == 'block':
            self.block(body[0].parts, call_frame(args), proc)
        elif not body and ins.option('p'):
            self.call(proc, ins.address, fields['p'][0], args, 'Trap_DispatchEvent', ins.option('p')[0])
        elif body:
            self.problems.add(f'{location(proc, ins.address)}: trap block is not a literal')

    def deferred(self, ins, env, proc):
        # The scheduler copies the first eight -a operands into an independent
        # frame, then DelayedScript_Update gives that frame to the VM.
        argc = min(len(ins.option('a')), 8)
        fields = self.callback_options(ins, env, proc, {'a': argc, 'p': 1})
        body = ins.option('e')
        if body and body[0].kind == 'block':
            self.block(body[0].parts, call_frame(fields['a']), proc)
        elif not body and ins.option('p'):
            self.call(proc, ins.address, fields['p'][0], fields['a'], 'DelayedScript_Update', ins.option('p')[0])
        elif body:
            self.problems.add(f'{location(proc, ins.address)}: deferred block is not a literal')

    def defeat_placement(self, ins, env, proc, runner):
        callback = ins.option('D')[0]
        if callback.kind not in ('proc', 'int') or callback.value == 0:
            return
        frame = env.copy()
        forget_variables(frame)
        args = [self.value(arg, frame, proc, ins.address, False) for arg in ins.option('G')[:3]]
        args.extend([UNKNOWN] * (3 - len(args)))
        self.call(proc, ins.address, constant(callback.value), (UNKNOWN,) * 3 + tuple(args) + (UNKNOWN,) * 2,
                  f'{runner} (initial placement)')

    def callback_options(self, ins, env, proc, counts):
        frame = env.copy()
        forget_variables(frame)
        return {
            key: tuple(self.value(arg, frame, proc, ins.address, False) for arg in ins.option(key)[:count])
            + (constant(0),) * max(0, count - len(ins.option(key)))
            for key, count in counts.items()
        }


def call_frame(args):
    return {Operand('arg', index): value for index, value in enumerate(args, 1)}


def forget_variables(env):
    for arg in tuple(env):
        if arg.kind not in ('local', 'arg'):
            del env[arg]


def target_key(ins):
    if ins.code in (dead_code.COMMAND, dead_code.CHARA) and ins.args and ins.args[0].kind in ('int', 'proc'):
        return ins.args[0].value
    return None


def location(proc, address):
    if not proc:
        return f'main block at {address:08X}'
    return f'call {proc} (slot {proc - 1}) at {address:08X}'


def packet_operands(block):
    """Yield operand positions, including operands in expression and keyword blocks."""
    for ins in block:
        pending = [(None, i, a) for i, a in enumerate(ins.args)]
        pending.extend((key, i, a) for key, args in ins.options for i, a in enumerate(args))
        while pending:
            key, i, operand = pending.pop()
            if operand.kind == 'block':
                yield from packet_operands(operand.parts)
            else:
                yield ins, key, i, operand
                pending.extend((key, i, part) for part in operand.parts)


def actor_parameter_sources(audit, procedures, incoming, rom, names, bindings):
    """Trace the third -G word that a later F200 takeover preserves."""
    registration = incoming['SceneActorRegistry_LinkActor']
    initialization = incoming['SceneActorTerrain_ReadScriptParameters']
    addresses = {name: address for address, name in names.items()}
    rows = defaultdict(dict)
    for row, key, callback in dead_code.registry_rows(rom):
        rows[names.get(callback & ~1)][key] = row + 4

    def entry_words(name):
        if name not in addresses:
            return []
        address = addresses[name]
        return sorted(w for value in (address, address | 1) for w in dead_code._words(rom, value))

    constructors, keys = [], {ACTOR_PROPERTIES}
    without_callers = []
    for init in sorted(registration | initialization):
        callers = incoming[init]
        if not callers:
            without_callers.append(init)
        for factory in sorted(callers):
            registry = rows[factory]
            keys.update(registry)
            extra = set(entry_words(factory)) - set(registry.values())
            constructors.append({
                'initializer': init, 'constructor': factory, 'registry_keys': [f'{key:04X}' for key in sorted(registry)],
                'constructor_code_callers': sorted(incoming[factory]),
                'other_initializer_address_words': [f'{word:08X}' for word in entry_words(init)],
                'other_constructor_address_words': [f'{word:08X}' for word in sorted(extra)],
            })
    packets = []
    for proc, block in procedures.items():
        # packet_operands includes nested callback blocks. The key is the
        # first positional operand of the packet itself.
        for ins, option, position, operand in packet_operands(block):
            key = target_key(ins)
            if key not in keys or option is not None or position != 0 or operand is not ins.args[0]:
                continue
            args = ins.option('G')
            packets.append({
                'site': location(proc, ins.address), 'routine': bindings.get(key), 'key': f'{key:04X}',
                'third_g_operand': operand_text(args[2]) if len(args) > 2 else None,
                'third_g_range': values_text(audit.value(args[2], {}, proc, ins.address, False))
                if len(args) > 2 else None,
            })
    return {
        'constructors': constructors, 'script_packets': packets,
        'initializers_missing_parameter_load': sorted(registration - initialization),
        'parameter_loaders_outside_registration': sorted(initialization - registration),
        'initializers_without_code_callers': without_callers,
    }


def callback_slots(procedures):
    """Unindexed VM variables read as a call target or in its expression."""
    return {
        (region + offset, LAYOUT.get(kind, (1, 1))[1])
        for block in procedures.values()
        for ins, keyword, position, operand in packet_operands(block)
        if ins.code == CALL and keyword is None and position == 0
        and operand.kind == 'var' and not operand.parts
        for region, offset, kind, _ in (operand.value,)
    }


def inspect_writer_entries(audit, procedures):
    """Replay observed call chains without restricting the unrestricted entry audit."""
    open_writes = {key for key, writes in audit.writes.items()
                   if not key[2].endswith('(map area)') and any(write.result.exact is None for write in writes)}
    writers = {key[0] for key in open_writes}
    slot_writers = {key[0] for (target, width, key), ranges in audit.callback_slot_writes.items()
                    if key[3] + key[4] == target and LAYOUT.get(key[5], (1, 1))[1] == width
                    and any(index == constant(0) for index, *_ in ranges)}
    writers.update(slot_writers)
    entry_procs = {proc for proc, _, _ in audit.scene_entries}
    operand_procs = {proc for (proc, *_), alternatives in audit.operand_ranges.items()
                     if any(value is not None and value.exact is None
                            for _, values in alternatives for value in values)}
    open_starts = {key for key, alternatives in audit.starts.items()
                   if any(scene.exact is None or (not shared and step.exact is None)
                          for scene, step, shared in alternatives)}
    watched = (writers | entry_procs | operand_procs | {proc for proc, _ in open_starts}
               | {proc for proc, _, _ in audit.computed_targets})
    holders = set()
    for proc, block in procedures.items():
        for ins, key, position, op in packet_operands(block):
            if op.kind != 'proc' or op.value not in watched:
                continue
            holders.add(proc)
            if op.value in writers:
                audit.callback_literals.setdefault(op.value, []).append({
                    'site': location(proc, ins.address), 'command': f'{ins.code:04X}',
                    'registry_key': f'{target_key(ins):04X}' if target_key(ins) is not None else None,
                    'keyword': key, 'operand': position + 1,
                })

    parents = defaultdict(set)
    for caller, _, target, _ in audit.calls:
        parents[target].add(caller)
    relevant = watched | holders
    pending = list(relevant)
    while pending:
        more = parents[pending.pop()] - relevant
        relevant.update(more)
        pending.extend(more)

    def relevant_frame(target, args):
        # A wrapper can receive a watched procedure as an argument and install
        # it through a registry packet even without a known outgoing edge yet.
        # Key zero holds Script_RunMainBlock. Script_Call(0) instead indexes
        # the word before the procedure table.
        return target != 0 and target in procedures and (target in relevant or any(
            arg.exact is not None and arg.exact & watched for arg in args))

    queue = deque(((caller, site, target, via), args, frozenset({caller}))
                  for (caller, site, target, via), frames in audit.calls.items()
                  for args in frames if relevant_frame(target, args))
    seen = set()
    while queue:
        edge, args, ancestors = queue.popleft()
        caller, site, target, via = edge
        frame = edge, args
        # These are witnesses for the supplied frames. Recurring call chains
        # stay represented by the unrestricted pass.
        if frame in seen or target in ancestors:
            continue
        seen.add(frame)
        replay = Audit(references=audit.references, procedure_returns=audit.procedure_returns,
                       callback_slots=audit.callback_slots if target in slot_writers else set(),
                       watched_operands=audit.watched_operands if target in operand_procs else {})
        replay.block(procedures[target], call_frame(args), target)
        for key in replay.operand_ranges.keys() & audit.operand_ranges.keys():
            for _, values in replay.operand_ranges[key]:
                audit.modeled_operands.setdefault(key, set()).add((caller, site, via, values))
        for key in replay.starts.keys() & open_starts:
            for scene, step, shared in replay.starts[key]:
                audit.modeled_starts.setdefault(key, set()).add((caller, site, via, scene, step, shared))
        for key in replay.writes.keys() & open_writes:
            for write in replay.writes[key]:
                mask = step_write_mask(key[3:], write.overlapping_indices)
                witness = (caller, site, via, write.index, len(write.overlapping_indices), mask,
                           write.operand_value, write.result)
                audit.modeled_step_writes.setdefault(key, set()).add(witness)
        for (parent, address, child, how), frames in replay.calls.items():
            key = parent, address, how
            if child is not None and key in audit.computed_targets:
                audit.modeled_call_targets.setdefault(key, set()).add((caller, site, via, constant(child)))
            queue.extend(((parent, address, child, how), values, ancestors | {target})
                         for values in frames if relevant_frame(child, values))
        for key in replay.computed_targets.keys() & audit.computed_targets.keys():
            for value, _ in replay.computed_targets[key]:
                audit.modeled_call_targets.setdefault(key, set()).add((caller, site, via, value))
        for key in replay.scene_entries.keys() & audit.scene_entries.keys():
            for value, _ in replay.scene_entries[key]:
                audit.modeled_scene_entries.setdefault(key, set()).add((caller, site, via, value))
        for key in replay.choice_callbacks.keys() & audit.choice_callbacks.keys():
            for callback, arguments in replay.choice_callbacks[key]:
                audit.modeled_choice_callbacks.setdefault(key, set()).add((caller, site, via, callback, arguments))
        for key, pairs in replay.indexed.items():
            if key not in audit.writes or key[2].endswith('(map area)'):
                continue
            region, offset, kind, bit = key[3:]
            for index, _ in pairs:
                hits = overlapping_indices((region, offset, kind, bit), index, STEP)
                result = (caller, site, via, index, tuple(sorted(hits)))
                audit.modeled_indices.setdefault(key, set()).add(result)
        for key in replay.callback_slot_writes.keys() & audit.callback_slot_writes.keys():
            for _, value, _, _ in replay.callback_slot_writes[key]:
                audit.modeled_callback_writes.setdefault(key, set()).add((caller, site, via, value))


def constant_returns(block):
    """Collect literal returns through VM if/switch blocks without interpreting conditions."""
    if len(block) == 2 and [ins.code for ins in block] == [SWITCH, RETURN]:
        switch, ret = block
        if (len(switch.args) == len(ret.args) == 1 and switch.args[0].kind == 'arg'
                and ret.args[0].kind == 'local' and switch.option('d')):
            values = set()
            for keyword, args in switch.options:
                if (keyword not in ('c', 'd') or len(args) != (2 if keyword == 'c' else 1)
                        or (keyword == 'c' and args[0].kind not in ('int', 'proc'))
                        or args[-1].kind != 'block' or len(args[-1].parts) != 1):
                    return UNKNOWN
                ins = args[-1].parts[0]
                if ins.kind != 3 or len(ins.args) != 1:
                    return UNKNOWN
                expr = ins.args[0]
                if expr.kind != 'expr' or expr.value != 22 or len(expr.parts) != 2:
                    return UNKNOWN
                dest, source = expr.parts
                if dest != ret.args[0] or source.kind not in ('int', 'proc'):
                    return UNKNOWN
                values.add(source.value)
            return Values.of(values)
    values = {0}
    for ins in block:
        if ins.kind != 6:
            continue
        if ins.code == RETURN:
            if ins.args and ins.args[0].kind not in ('int', 'proc'):
                return UNKNOWN
            values.add(ins.args[0].value if ins.args else 0)
        elif ins.code in (IF, SWITCH):
            branches = [args[-1] for _, args in ins.options]
            if ins.code == IF:
                branches.append(ins.args[-1])
            for branch in branches:
                returned = constant_returns(branch.parts)
                if returned.exact is None:
                    return UNKNOWN
                values.update(returned.exact)
        else:
            # A native callback may return 1 and stop the block with a live VM result.
            return UNKNOWN
    return Values.of(values)


def preserves_step_through_ui(procedures, bindings):
    """Recognize synchronous script tails made from the reviewed UI-only operations."""
    reviewed = {
        MESSAGE_CLEAR: (),
        HUD_MODE: (('m', (Operand('int', 7),)),),
    }
    reviewed = {key: options for key, options in reviewed.items() if bindings.get(key) == NATIVE_KEYS[key]}
    checked = {}

    def read_only(arg):
        if arg.kind == 'block' or arg.kind == 'expr' and arg.value == 22:
            return False
        return all(read_only(part) for part in arg.parts)

    def block_preserves(block, ancestors):
        for ins in block:
            if ins.kind == 3:
                expr, = ins.args
                if expr.kind != 'expr' or expr.value != 22:
                    if not read_only(expr):
                        return False
                    continue
                dest, value = expr.parts
                if not read_only(value) or dest.parts or dest.kind not in ('var', 'local'):
                    return False
                if dest.kind == 'var' and overlapping_indices(dest.value, constant(0), STEP):
                    return False
            elif ins.kind == 7:
                if not all(read_only(arg) for arg in ins.args) or not procedure_preserves(ins.code, ancestors):
                    return False
            elif ins.code in (IF, SWITCH, RETURN):
                args = (*ins.args, *(arg for _, operands in ins.options for arg in operands))
                for arg in args:
                    safe = block_preserves(arg.parts, ancestors) if arg.kind == 'block' else read_only(arg)
                    if not safe:
                        return False
            else:
                key = target_key(ins)
                if key not in reviewed or len(ins.args) != 1 or ins.options != reviewed[key]:
                    return False
        return True

    def procedure_preserves(proc, ancestors):
        if not proc or proc in ancestors or proc not in procedures:
            return False
        if proc not in checked:
            checked[proc] = block_preserves(procedures[proc], ancestors | {proc})
        return checked[proc]

    return frozenset(proc for proc in procedures if procedure_preserves(proc, set()))


def inspect_choice_step_routes(audit, procedures, bindings):
    """Replay the first two selections from a recorded menu frame through its direct continuation."""
    preserving = preserves_step_through_ui(procedures, bindings)
    starts = {proc for proc, _ in audit.starts if proc}
    writers = {proc for proc, _, writer, region, offset, kind, _ in audit.writes
               if proc and writer == 'assignment' and (region + offset, kind) == (STEP, 1)}
    frames = defaultdict(set)
    for entries in audit.modeled_choice_callbacks.values():
        for _, _, _, target, arguments in entries:
            for proc in {number & 0x7FFFFFFF for number in target.exact or ()} & writers:
                frames[proc].add(arguments)
    for proc, arguments_set in sorted(frames.items()):
        for args in sorted(arguments_set, key=repr):
            for selection in range(2):
                if args[0].within(selection, selection) is None:
                    continue
                source = Audit(references=audit.references, procedure_returns=audit.procedure_returns, step_handoffs={})
                source.block(procedures[proc], call_frame((constant(selection), *args[1:])), proc)
                for (handoff, target), entries in sorted(source.step_handoffs.items()):
                    if target not in starts:
                        continue
                    for call_args, step in entries:
                        resume = Audit(references=audit.references, procedure_returns=audit.procedure_returns,
                                       step_preserving_calls=preserving)
                        env = call_frame(call_args)
                        env[STEP_OPERAND] = step
                        resume.block(procedures[target], env, target)
                        for (owner, site), alternatives in sorted(resume.starts.items()):
                            for scene, value, shared in alternatives:
                                if (owner, site) in audit.starts and any(row[2] for row in audit.starts[owner, site]):
                                    audit.choice_step_routes.add(
                                        (proc, selection, handoff, owner, site, scene, value, shared))


def literal_scene_owners(procedures):
    """Scenes that can name a procedure through inline calls or type-8 literals.

    Follow the scene entry convention in tools/mgba/scenes.py. The result is
    evidence about typed literals and does not close computed callback edges.
    """
    def visit(block, references):
        for ins in block:
            if ins.kind == 7:
                references.add(ins.code)
            pending = list(ins.args) + [arg for _, args in ins.options for arg in args]
            while pending:
                arg = pending.pop()
                if arg.kind == 'proc':
                    references.add(arg.value)
                elif arg.kind == 'block':
                    visit(arg.parts, references)
                else:
                    pending.extend(arg.parts)

    references, roots = {}, set()
    for proc, block in procedures.items():
        references[proc] = set()
        visit(block, references[proc])
        if [(ins.kind, ins.code) for ins in block[:2]] == [(7, 861), (7, 864)]:
            roots.add(proc)
    owners = defaultdict(set)
    for scene in roots:
        seen, queue = {scene}, [scene]
        while queue:
            proc = queue.pop()
            owners[proc].add(scene)
            for child in references[proc] & procedures.keys() - seen - roots - {0}:
                seen.add(child)
                queue.append(child)
    return owners


def inspect_unmapped_calls(audit, procedures, rom):
    """Report finite targets that cannot use an ordinary procedure-table entry."""
    image = gcx.Image(rom)
    for proc, site, target, via in audit.calls:
        if target is not None and (target == 0 or target not in procedures):
            audit.unmapped_call_targets.setdefault((proc, site, via), set()).add(target)
    for key, frames in audit.modeled_call_targets.items():
        for _, _, _, value in frames:
            for target in value.exact or ():
                if target == 0 or target not in procedures:
                    audit.unmapped_call_targets.setdefault(key, set()).add(target)
    for (proc, site, via), targets in audit.unmapped_call_targets.items():
        for target in targets:
            if target == 0:
                address = ROM + image.body + (image.timestamp & 0xFFFFFF)
                problem = f'indexes the image header and resolves to {address:08X}'
            elif target <= len(image.procs):
                problem = 'uses an unmodeled alias of the offset-zero block'
            else:
                problem = 'is beyond the procedure table'
            audit.problems.add(f'{location(proc, site)}: {via} target {target} {problem}')


def scan(rom, code_path=Path('gen/code.s'), symbol_path=Path('symbols/functions.csv'), *,
         watched_operands=None, watched_slots=()):
    procedures = Decoder(rom).image()
    with symbol_path.open(newline='') as symbols:
        names = {int(row['addr'], 16): row['name'] for row in csv.DictReader(symbols)}
    bindings = native_bindings(rom, names)
    handlers = REFERENCE_WRITERS | {NATIVE_KEYS[key] for key in (WRITE, BACKUP, RESTORE)}
    audit = Audit({key: name for key, name in bindings.items() if name in handlers})
    audit.watched_operands = watched_operands or {}
    code = dead_code._code_functions(code_path)
    incoming = audit_native(audit, code, bindings)
    audit.procedure_returns = {proc: constant_returns(block) for proc, block in procedures.items()}
    audit.actor_parameter_sources = actor_parameter_sources(audit, procedures, incoming, rom, names, bindings)
    audit.scene_owners = literal_scene_owners(procedures)
    audit.callback_slots = callback_slots(procedures) | set(watched_slots)
    for proc, block in procedures.items():
        audit.block(block, {}, proc)
    inspect_writer_entries(audit, procedures)
    inspect_unmapped_calls(audit, procedures, rom)
    inspect_choice_step_routes(audit, procedures, bindings)
    return audit


def choice_message_walks(rom, scene, step):
    """Inspect the packet kinds and commands relevant to the three candidate groups."""
    commands = {
        2: dead_code.CUE_COMMANDS,
        7: dead_code.SCREEN_COMMANDS.values(),
        dead_code.SCENE_ACTOR_RECEIVER: dead_code.NIDHOGGR_DUEL_COMMANDS,
    }
    walks = []
    for scene_id in sorted(scene.exact or ()):
        for first in sorted(step.exact or ()):
            messages, failures = dead_code.cutscene_messages(rom, dead_code.CUTSCENE_TABLE, scene_id, first)
            walks.append({
                'scene': scene_id, 'first_step': first, 'message_count': len(messages), 'failures': failures,
                'candidate_commands': [
                    {'address': f'{address:08X}', 'receiver_kind': kind, 'command': command,
                     'receiver_id': struct.unpack_from('<H', rom, address - ROM)[0]}
                    for address, kind, command in messages if command in commands.get(kind, ())
                ],
            })
    return walks


def report(audit, rom):
    def halfword_ranges(writes):
        return sorted([
            {'index': values_text(write.index), 'overlapping_indices': list(write.overlapping_indices),
             'value': values_text(write.result), 'operand_value': values_text(write.operand_value),
             'source': operand_text(write.source) if write.source is not None else None}
            for write in writes
        ], key=str)

    exact = {0}  # Script_ClearLocalVariables
    scene_literals = defaultdict(set)
    for key, writes in audit.writes.items():
        if not key[2].endswith('(map area)'):
            for write in writes:
                exact.update(write.result.exact or ())
                for scene in audit.scene_owners.get(key[0], ()):
                    scene_literals[scene].update(write.result.exact or ())
    starts = []
    issues = set(audit.problems)
    shared_range = Values(*STORAGE[1]) if audit.problems else Values.of(exact)
    for (proc, site), alternatives in sorted(audit.starts.items()):
        scenes, steps, bounds = set(), set(), []
        for scene, step, shared in alternatives:
            scenes.update(scene.exact or ())
            steps.update(exact if shared else step.exact or ())
            bounds.append(shared_range if shared else step)
            if scene.exact is None or (not shared and step.exact is None):
                issues.add(f'{location(proc, site)}: cannot bound scene or step')
            if shared:
                # The global write set is only valid if all writers were bounded.
                # No adjacent-slot ownership or UI callback ordering is assumed.
                for d in scene.exact or ():
                    for c in exact:
                        _, problems = dead_code.cutscene_messages(rom, dead_code.CUTSCENE_TABLE, d, c)
                        issues.update(f'{location(proc, site)}: global step {c}: {p}' for p in problems)
        shared_step = any(shared for _, _, shared in alternatives)
        owners = audit.scene_owners.get(proc, set())
        same_scene_literals = {0}.union(*(scene_literals[owner] for owner in owners))
        starts.append({'site': location(proc, site), 'scenes': sorted(scenes), 'steps': values_text(join(bounds)),
                       'modeled_entries': sorted([
                           {'caller': location(caller, callsite), 'via': via, 'scene': values_text(scene),
                            'step': values_text(step), 'shared_step': shared}
                           for caller, callsite, via, scene, step, shared
                           in audit.modeled_starts.get((proc, site), ())
                       ], key=str),
                       'shared_step': shared_step, 'known_steps': sorted(steps),
                       'literal_scene_owners': sorted(owners),
                       'same_scene_literals': sorted(same_scene_literals) if shared_step and owners else []})
    cutscene_callbacks = [
        {'site': location(proc, site), 'tables': sorted([
            {'script_slots': [
                {'slot': i, 'message_id': values_text(message_id), 'procedure': values_text(target)}
                for i, message_id, target in mapping
             ], 'on_finish': values_text(finish)}
            for mapping, finish in alternatives
         ], key=str)}
        for (proc, site), alternatives in sorted(audit.cutscene_callbacks.items())
    ]
    choice_callbacks = [
        {'site': location(proc, address), 'frames': sorted([
            {'target': values_text(target), 'arguments': [values_text(arg) for arg in args]}
            for target, args in frames
         ], key=str), 'modeled_entries': sorted([
            {'site': location(caller, site), 'via': via, 'target': values_text(target),
             'arguments': [values_text(arg) for arg in args]}
            for caller, site, via, target, args in audit.modeled_choice_callbacks.get((proc, address), ())
         ], key=str)}
        for (proc, address), frames in sorted(audit.choice_callbacks.items())
    ]
    text_callback_tables = [
        {'site': location(proc, address), 'handler': NATIVE_KEYS[key],
         'tables': sorted([
             {'written_slots': [values_text(value) for value in values],
              'unwritten_slots': max(0, 16 - len(values)), 'overflows_table': len(values) > 16}
             for values in alternatives
         ], key=str)}
        for (proc, address, key), alternatives in sorted(audit.text_callback_tables.items())
    ]
    choice_step_routes = [
        {'choice': location(proc, handoff), 'selection': selection, 'start': location(owner, site),
         'scene': values_text(scene), 'step': values_text(value),
         'unknown': shared or scene.exact is None or value.exact is None,
         'message_walks': [] if shared else choice_message_walks(rom, scene, value)}
        for proc, selection, handoff, owner, site, scene, value, shared in audit.choice_step_routes
    ]
    for route in choice_step_routes:
        for walk in route['message_walks']:
            issues.update(f"{route['start']}: menu step {walk['first_step']}: {failure}"
                          for failure in walk['failures'])
    writes = []
    for key, ranges in sorted(audit.writes.items()):
        proc, site, writer, region, offset, kind, bit = key
        modeled = [
            {'site': location(caller, callsite), 'via': via, 'index': values_text(index), 'hits': list(hits)}
            for caller, callsite, via, index, hits in audit.modeled_indices.get(key, ())
        ]
        writes.append({'site': location(proc, site), 'writer': writer, 'offset': f'0x{region + offset:X}',
                       'type': kind, 'bit': bit, 'literal_scene_owners': sorted(audit.scene_owners.get(proc, ())),
                       'modeled_entry_indices': sorted(modeled, key=str),
                       'modeled_writes': sorted([
                           {'caller': location(caller, callsite), 'via': via, 'index': values_text(index),
                            'overlap_count': count, 'write_mask': f'0x{mask:04X}', 'operand_value': values_text(operand),
                            'value': values_text(result)}
                           for caller, callsite, via, index, count, mask, operand, result
                           in audit.modeled_step_writes.get(key, ())
                       ], key=str),
                       'ranges': halfword_ranges(ranges)})
    scene_entries = [
        {'site': location(proc, address), 'handler': handler, 'operands': sorted([
            {'source': operand_text(source) if source is not None else None, 'range': values_text(value)}
            for value, source in alternatives
         ], key=str), 'modeled_entries': sorted([
            {'site': location(caller, site), 'via': via, 'value': values_text(value)}
            for caller, site, via, value in audit.modeled_scene_entries.get((proc, address, handler), ())
         ], key=str)}
        for (proc, address, handler), alternatives in sorted(audit.scene_entries.items())
    ]
    scene_accesses = [
        {'site': location(proc, address), 'writer': writer,
         'target': 'active save field' if target == SAVED_ENTRY else 'backup save field',
         'destination_base': f'0x{region + offset:X}', 'type': kind, 'bit': bit,
         'ranges': halfword_ranges(ranges)}
        for (target, (proc, address, writer, region, offset, kind, bit)), ranges
        in sorted(audit.scene_entry_writes.items())
    ]
    indexed = []
    callback_writes = []
    writers = {key[0] for key in audit.writes}
    for (target, width, key), alternatives in sorted(audit.callback_slot_writes.items()):
        proc, site, writer, region, offset, kind, _ = key
        writers.add(proc)
        entries = audit.modeled_callback_writes.get((target, width, key), ())
        callback_writes.append({
            'slot': f'0x{target:X}', 'width': width, 'site': location(proc, site),
            'writer': writer, 'destination_base': f'0x{region + offset:X}', 'type': kind,
            'ranges': sorted([
                {'index': values_text(index), 'overlapping_indices': list(hits),
                 'value': values_text(value), 'source': operand_text(source) if source is not None else None}
                for index, value, source, hits in alternatives
            ], key=str),
            'modeled_entries': sorted([
                {'site': location(caller, callsite), 'via': via, 'value': values_text(value)}
                for caller, callsite, via, value in entries
            ], key=str),
        })
    calls = [
        {'site': location(proc, site), 'target': target, 'via': via,
         'arguments': sorted(([values_text(v) for v in args] for args in alternatives), key=str)}
        for (proc, site, target, via), alternatives in sorted(audit.calls.items(), key=lambda item: item[0][:2])
        if target in writers or target is None
    ]
    computed = [
        {'site': location(proc, site), 'via': via, 'range': values_text(value),
         'operand': operand_text(operand) if operand is not None else None}
        for (proc, site, via), alternatives in sorted(audit.computed_targets.items())
        for value, operand in sorted(alternatives, key=repr)
    ]
    modeled_targets = [
        {'site': location(proc, address), 'via': how, 'entries': sorted([
            {'site': location(caller, site), 'via': via,
             'target_ids' if value.exact is not None else 'raw_target_range': values_text(value)}
            for caller, site, via, value in entries
        ], key=str)}
        for (proc, address, how), entries in sorted(audit.modeled_call_targets.items())
    ]
    for (proc, site, writer, region, offset, kind, bit), ranges in sorted(audit.indexed.items()):
        inputs = [(operand_text(expr), values_text(value)) for value, expr in ranges]
        indexed.append({'site': location(proc, site), 'writer': writer,
                        'offset': f'0x{region + offset:X}', 'type': kind, 'bit': bit,
                        'inputs': sorted(inputs, key=str)})
    return {'starts': starts, 'writes': writes, 'indexed_writes': indexed, 'c_writers': audit.c_writers,
            'literal_or_vm_call_sites': calls, 'native_script_entry_callers': audit.native_entries,
            'writer_callback_literals': audit.callback_literals, 'unresolved_call_targets': computed,
            'modeled_call_targets': modeled_targets,
            'unmapped_call_targets': [
                {'site': location(proc, site), 'via': via, 'target_ids': sorted(targets)}
                for (proc, site, via), targets in sorted(audit.unmapped_call_targets.items())
            ],
            'registered_actor_parameter_sources': audit.actor_parameter_sources,
            'callback_slot_writes': callback_writes,
            'scene_entry_commands': scene_entries, 'saved_scene_writes': scene_accesses,
            'cutscene_callback_tables': cutscene_callbacks,
            'choice_callbacks': choice_callbacks,
            'text_callback_tables': text_callback_tables,
            'choice_step_routes': sorted(choice_step_routes, key=str),
            'failures': sorted(issues)}


def operand_text(operand):
    if operand.kind == 'var':
        region, offset, kind, bit = operand.value
        name = {GS: 'gs', RUN: 'r708', LOCAL: 'r700'}[region]
        when_bit = f'.{bit}' if kind == 4 else ''
        return f'{name}[{offset:#x}{when_bit}]:t{kind}'
    if operand.kind == 'expr':
        left, right = map(operand_text, operand.parts)
        return f'({left} {gcx.OPS.get(operand.value, operand.value)} {right})'
    if operand.kind in ('arg', 'local'):
        return f'{operand.kind}{operand.value}'
    return str(operand.value)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--rom', type=Path, default=Path('baserom.gba'))
    parser.add_argument('--code', type=Path, default=Path('gen/code.s'))
    args = parser.parse_args()
    try:
        rom = args.rom.read_bytes()
        result = report(scan(rom, args.code), rom)
    except (IndexError, OSError, ValueError, struct.error) as error:
        parser.exit(1, f'cutscene step audit: {error}\n')
    print(json.dumps(result, indent=2))
    return bool(result['failures'])


if __name__ == '__main__':
    sys.exit(main())
