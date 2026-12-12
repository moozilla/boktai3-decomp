// Experiment definitions only. Coordinates are VBlank offsets from the fork.
const player = 'gPlayers[0].';
const common = {
  Mode: player + 'tetherMode',
  Phase: player + 'tetherPhase',
  Animation: player + 'animationIndex',
  Facing: player + 'facing',
  X: player + 'position.x',
  Z: player + 'position.z',
  Life: player + 'currentStatA',
  Energy: player + 'currentStatB',
  Scene: 'gGameState.unk5A4',
  Sun: 'gGameState.unk876',
};
const range = (a, b) => Array.from({ length: b - a + 1 }, (_, i) => a + i);

export const examples = {
  combo: {
    title: 'When does the third tap chain?',
    note: 'Tap B at the fork. Move the second tap across columns and the third down rows. The top row omits the third tap. Chain labels interpret the peak counter and entries into mode 3 at this checkpoint.',
    frames: 62, settle: 80,
    x: { label: 'Second tap', values: range(2, 21) },
    y: { label: 'Gap to third', values: [null, ...range(2, 12)] },
    steps: [
      { at: 0, keys: ['B'] },
      { at: 'x', keys: ['B'] },
      { at: 'x+y', keys: ['B'] },
    ],
    watch: {
      Buffer: player + 'statModifierContext.bufferedAttack',
      Combo: player + 'actionResetCounter',
      ...common,
      'Phase timer': player + 'tetherFrame',
      'Contact timer': player + 'statModifierContext.contactTimer',
      'Action flags': player + 'actionFlags',
      'Random index': 'gRandomIndex',
    },
    group: [{ field: 'Combo', op: 'max' }, { field: 'Mode', op: 'entries', value: 3 }],
    names: [
      { values: [0, 1], label: 'Single swing' },
      { values: [0, 2], label: 'Two starts' },
      { values: [1, 1], label: 'Double chain' },
      { values: [1, 2], label: 'Restart + chain' },
      { values: [2, 1], label: 'Triple chain' },
    ],
    target: [2, 1],
  },
  movement: {
    title: 'When can I move after a swing?',
    note: 'Tap B once, then try a four-frame movement at each offset. Groups use final X and Z. Check the traces for temporary movement or a return to the starting point.',
    frames: 38, settle: 80,
    x: { label: 'Move at', values: range(12, 25) },
    y: { label: 'Direction', values: [['Up'], ['Up', 'Right'], ['Right'], ['Down', 'Right'],
      ['Down'], ['Down', 'Left'], ['Left'], ['Up', 'Left']] },
    steps: [{ at: 0, keys: ['B'] }, { at: 'x', keys: 'y', frames: 4 }],
    watch: { ...common, 'X velocity': player + 'velocityX', 'Z velocity': player + 'velocityZ' },
    group: [{ field: 'X', op: 'end' }, { field: 'Z', op: 'end' }],
  },
};
