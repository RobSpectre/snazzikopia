// Helpers for the building catalogue. Describe a piece on a 16-unit grid,
// facing +Z. box() returns metres about the bottom centre of its cell, so
// rotations never change the occupied cell.
export function box(x, y, z, w, h, d, color, options) {
  return {
    x: (x + w / 2 - 8) / 16, y: (y + h / 2) / 16, z: (z + d / 2 - 8) / 16,
    w: w / 16, h: h / 16, d: d / 16, color, ...options
  }
}
export const row = (n, fn) => Array.from({length: n}, (_, i) => fn(i))
export const pair = fn => [fn(0), fn(1)]
export const glow = { glow: true }

export const iron = '#293340', gold = '#f6b744', cream = '#fff0c7', ice = '#edf9ff'
export const ink = '#262236', mint = '#41c5aa', red = '#d73848', pine = '#20705a'
export const walnut = '#855039', oak = '#d18b4a', ash = '#7d8594', brass = '#b57236'

export function shade(hex, amount) {
  return '#' + hex.slice(1).match(/../g).map(s =>
    Math.max(0, Math.min(255, parseInt(s, 16) + amount)).toString(16).padStart(2, '0')
  ).join('')
}
// Four bars around the edge of a cell, inset by some units.
export function rim(y, h, inset, edge, color, options) {
  const n = 16 - inset * 2
  return pair(i => [
    box(inset, y, inset + i * (n - edge), n, h, edge, color, options),
    box(inset + i * (n - edge), y, inset + edge, edge, h, n - edge * 2, color, options)
  ])
}
// One catalogue record. `parts` may be nested. They are the collision, the
// stacking bounds, the ghost and the picture when a piece has no mesh.
// Optional fields: solid (true), height (1 or .5), color, line (one dry
// sentence for the shelf), use (tag), seat (metres, .5), light {color, radius,
// y} in metres, keepsake (true = must be earned), and for a sculpted piece
// mesh, alt (its mesh for State 1), scale (1), at ([x,y,z] metres), tint (the
// colour a dye looks for when it isn't `color`). `color` must be the main
// colour that really appears on the piece.
export function piece(id, name, category, parts, fields = {}) {
  parts = parts.flat(Infinity)
  return { id, name, category, color: parts[0].color, parts, solid: true, height: 1, ...fields }
}
