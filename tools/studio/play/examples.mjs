// Source examples are editable guest function bodies, never host code.
export const examples = [
  {
    name: 'Trade places',
    about: 'Tap Select (left Shift) to leave a double. Walk away, then tap again to swap places. The double stays in this room.',
    options: { color: '#68f3ef' },
    source: `const p = game.player
if (!p?.position) return
api.consume("select")
if (game.scene !== state.room) {
  state.room = game.scene
  state.double = null
}

if (game.pressed.select) {
  if (state.double) {
    const { x, y, z } = state.double
    api.move(p, x, z, y)
    state.glow = 6
  }
  state.double = p.position
}
if (state.double) {
  api.ghost(p, state.double, options.color, 0.76)
  api.note("Select to trade places")
} else {
  api.note("Select to leave a double")
}
if (state.glow > 0) {
  api.tint(options.color, state.glow-- / 18)
}`,
  },
  {
    name: 'Slipstream',
    about: 'Hold Select (left Shift) and move to leave a trail. Release to let your shadow catch up.',
    options: { color: '#ffdc64' },
    source: `const p = game.player
if (!p?.position) return
api.consume("select")
if (state.room !== game.scene) {
  state.trail = []
  state.room = game.scene
}
if (game.keys.select) state.trail.push(p.position)
else state.trail.splice(0, 2)
if (state.trail.length > 26) state.trail.shift()
state.trail.forEach((point, i) => {
  if (i % 5 === 0) {
    api.ghost(p, point, options.color, 0.1 + i / 44)
  }
})`,
  },
  {
    name: 'Find the player',
    about: 'A little marker follows the player, even in crowds. Edit the pixels directly in the code.',
    options: { palette: ['#311a2e', '#f27353', '#fff3a3', '#fffdf6'] },
    source: `const p = game.player
if (!p?.anchor) return
const marker = [
  ".0000000.",
  "013332210",
  "012222210",
  ".0122210.",
  "..01210..",
  "...010...",
  "....0....",
]
const bob = Math.round(2 * Math.sin(game.age / 8))
const y = Math.max(2, (p.box?.[1] ?? p.anchor.y - 26) - 11)
api.sprite(marker, options.palette, p.anchor.x - 4, y + bob)
api.note("X " + p.position.x + "   Z " + p.position.z)`,
  },
];
