"""Stable input and declarative staging schema for the coverage ledger."""


def stage_commands(movie):
    """Stage procedure calls after recorded input polls, preserving list order."""
    commands = movie.get('commands', [])
    if not isinstance(commands, list):
        raise ValueError('commands must be a list')
    previous = -1
    for command in commands:
        if not isinstance(command, dict) or set(command) != {'afterTick', 'op', 'procedure'}:
            raise ValueError('a stage command needs afterTick, op and procedure')
        tick, proc = command['afterTick'], command['procedure']
        if command['op'] != 'callproc' or type(proc) is not int or not 1 <= proc <= 65535:
            raise ValueError('callproc needs a nonzero 16-bit procedure ID')
        if type(tick) is not int or not 0 <= tick <= 0x7ffffffe or tick < previous:
            raise ValueError('commands must have nondecreasing nonnegative afterTick values')
        previous = tick
    return commands
