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


SPECS = {
    # Script queries of the saved game: equipment, inventory, books, save header.
    'save-queries': {
        'checkpoint': '0033',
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
        'checkpoint': '0033',
        'steps': [
            {'block': [*changed(0, gs(0x5BC), cmd(0xDA19, i=30)),          # GameState_SetWorldMapFlagFromScript
                       *changed(1, gs(0x72C), cmd(0x194A, i=30)),          # ForgingBook_RecordWeaponDiscoveryFromScript
                       *changed(2, gs(0x724), cmd(0xB0CE, i=47)),          # ForgingBook_RecordItemDiscoveryFromScript
                       store(3, cmd(0x7CE7, s=0)),                         # Script_GetSelectedStateSlot
                       *changed(4, gs(0x5C0), cmd(0x0BFD, s=0, i=0))]},    # GameState_ClearAreaFlagFromScript
        ],
    },
}
