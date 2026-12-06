"""Stable input and declarative staging schema for the coverage ledger."""


def _position(value):
    return (isinstance(value, list) and len(value) == 3
            and all(type(coord) is int and -32768 <= coord <= 32767 for coord in value))


def _signed_pair(value):
    return (isinstance(value, list) and len(value) == 2
            and all(type(word) is int and -(1 << 31) <= word < (1 << 31) for word in value))


def _witness(movie, commands):
    witness = movie.get('stageWitness')
    if witness is None:
        if any(command.get('args') for command in commands):
            raise ValueError('scalar staging needs a stageWitness and command-omitted outcome')
        return
    if (len(commands) != 1 or not isinstance(witness, dict)
            or set(witness) != {'closeTick', 'before', 'after', 'without'}):
        raise ValueError('stageWitness needs one command, a closeTick and before, after and without observations')
    close_tick = witness['closeTick']
    if type(close_tick) is not int or not commands[0]['afterTick'] < close_tick <= 0x7ffffffe:
        raise ValueError('stageWitness closeTick must follow the staged command')
    # These are the presence-aware scalar fields of portcov-v1.
    limits = {'scene': (1, 0xffffffff), 'story': (-32768, 32767),
              'life': (-32768, 32767), 'playerLife': (0, 65535)}
    supplemental = {'position', 'storedEnergy', 'fadeLevels', 'sceneBody', 'warpCircleLift',
                    'resultMenu', 'headForeground', 'pileDriverSprite', 'stageIcon'}
    body_selectors = []
    for phase in ('before', 'after', 'without'):
        fields = witness[phase]
        if (not isinstance(fields, dict) or 'scene' not in fields
                or not fields.keys() <= limits.keys() | supplemental):
            raise ValueError('stageWitness observations need scene and use documented projection fields')
        if any(type(value) is not int or not limits[key][0] <= value <= limits[key][1]
               for key, value in fields.items() if key in limits):
            raise ValueError('invalid stageWitness observation value')
        if 'position' in fields and not _position(fields['position']):
            raise ValueError('position must be three signed 16-bit coordinates')
        if 'storedEnergy' in fields and not _signed_pair(fields['storedEnergy']):
            raise ValueError('storedEnergy must be a signed 32-bit current and maximum pair')
        if 'fadeLevels' in fields and not _signed_pair(fields['fadeLevels']):
            raise ValueError('fadeLevels must be a signed 32-bit background and object pair')
        icon = fields.get('stageIcon')
        if icon is not None and (not isinstance(icon, list) or len(icon) != 2
                or any(type(v) is not int or not 0 <= v <= limit for v, limit in zip(icon, (65535, 3)))):
            raise ValueError('stageIcon must be null or a reveal frame and indicator count')
        lift = fields.get('warpCircleLift')
        if lift is not None and (type(lift) is not int or not 0 <= lift <= 24):
            raise ValueError('warpCircleLift must be null or an integer from 0 to 24')
        menu = fields.get('resultMenu')
        if menu is not None and (not isinstance(menu, list) or len(menu) != 3
                or any(type(v) is not int or not 0 <= v <= bound for v, bound in zip(menu, (15, 15, 0xffffffff)))):
            raise ValueError('resultMenu must be null or an equipment slot, consumable slot and phase frame')
        head = fields.get('headForeground')
        if head is not None and (not isinstance(head, list) or len(head) != 3 or type(head[0]) is not bool
                or any(type(v) is not int or not -32768 <= v <= 32767 for v in head[1:])):
            raise ValueError('headForeground must be null or an enabled flag and two signed coordinates')
        pile = fields.get('pileDriverSprite')
        if pile is not None and (not isinstance(pile, list) or len(pile) != 4 or type(pile[0]) is not int
                or not 0 <= pile[0] <= 65535 or not _position(pile[1:])):
            raise ValueError('pileDriverSprite must be null or a frame and three signed coordinates')
        if 'sceneBody' in fields:
            body = fields['sceneBody']
            if (not isinstance(body, list) or len(body) != 3
                    or type(body[0]) is not int or not 1 <= body[0] <= 0xffffffff
                    or type(body[1]) is not int or not 0 <= body[1] <= 255):
                raise ValueError('sceneBody needs an id, mode and position')
            position = body[2]
            if position is not None and not _position(position):
                raise ValueError('sceneBody position must be null or three signed 16-bit coordinates')
            body_selectors.append(body[:2])
    if body_selectors and body_selectors != [body_selectors[0]] * 3:
        raise ValueError('sceneBody must select the same id and mode in before, after and without')
    if witness['after'].keys() != witness['without'].keys() or witness['after'] == witness['without']:
        raise ValueError('stageWitness after and without must compare the same fields and differ')


# Synthesized GCL blocks live in free EWRAM between gRandomTable and gGameStateStorage,
# the region measure.mjs (STAGE_BLOCKS, validBlock) and the harness's covblock use.
STAGE_BLOCKS, STAGE_BLOCKS_END = 0x0203BC00, 0x0203C400


def _runblock(command, blocks):
    """A synthesized block run through Script_RunBlock(address, 0) on both engines."""
    if command.keys() != {'afterTick', 'op', 'address', 'bytes'}:
        raise ValueError('runblock needs afterTick, op, address and bytes, and no procedure or args')
    address, data = command['address'], command['bytes']
    if type(address) is not int or address & 3 or address < STAGE_BLOCKS:
        raise ValueError('runblock address must be 4-aligned inside 0203BC00-0203C3FF')
    if (not isinstance(data, str) or not data or len(data) % 2
            or any(c not in '0123456789abcdef' for c in data)):
        raise ValueError('runblock bytes must be lowercase hex')
    end = address + len(data) // 2
    if end > STAGE_BLOCKS_END:
        raise ValueError('runblock bytes must end inside 0203BC00-0203C3FF')
    if any(address < other_end and other < end for other, other_end in blocks):
        raise ValueError('runblock blocks must not overlap')
    blocks.append((address, end))


def stage_commands(movie):
    """Stage procedure calls and synthesized blocks after recorded input polls, in list order."""
    commands = movie.get('commands', [])
    if not isinstance(commands, list):
        raise ValueError('commands must be a list')
    previous = -1
    blocks = []
    for command in commands:
        if isinstance(command, dict) and command.get('op') == 'runblock':
            _runblock(command, blocks)
        else:
            required = {'afterTick', 'op', 'procedure'}
            if not isinstance(command, dict) or not required <= command.keys() <= required | {'args'}:
                raise ValueError('a stage command needs afterTick, op and procedure, with optional args')
            proc = command['procedure']
            if command['op'] != 'callproc' or type(proc) is not int or not 1 <= proc <= 65535:
                raise ValueError('callproc needs a nonzero 16-bit procedure ID')
            args = command.get('args', [])
            if (not isinstance(args, list) or len(args) > 16
                    or any(type(arg) is not int or not -(1 << 31) <= arg < (1 << 31) for arg in args)):
                raise ValueError('callproc args must be up to 16 signed 32-bit scalar values')
        tick = command['afterTick']
        if type(tick) is not int or not 0 <= tick <= 0x7ffffffe or tick < previous:
            raise ValueError('commands must have nondecreasing nonnegative afterTick values')
        previous = tick
    _witness(movie, commands)
    return commands
