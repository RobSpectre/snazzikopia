// A windowsill for each cat, and the couch. See shape.js for the record.
// The sculpts are in src/pieces2.js.
import { box, pair, gold, piece } from './shape.js'

const teal = '#2f7f86', seat = '#58b7b4'

// Screwed to the wall behind it, at a height that suits somebody who is above
// all this. The cushion's top is where she sits.
const sill = (id, name, line, frame, cushion) => piece(id, name, 'Pets', [
  box(0, 12, 0, 16, 1.75, 12.5, frame), box(1.25, 13.75, 1.5, 13.5, 1.25, 10, cushion),
  pair(i => box(2 + 10.5*i, 5, 0, 1.5, 7, 7, frame)), box(6, 9.5, 11.5, 4, 2.5, .75, gold)
], { color: frame, line, mesh: 'prop/piece-' + id.replace('_', '-') })

// Three pieces that meet cushion to cushion. An arm only where the couch ends.
const couch = (id, name, line, arm) => piece(id, name, 'Rooms', [
  box(0, 1.25, .75, 16, 3.75, 13.75, teal), box(0, 5, 4.5, 16, 3, 10.5, seat), box(0, 5, .75, 16, 10, 3.75, teal),
  arm === undefined ? [] : box(arm ? 12.75 : 0, 8, 4.5, 3.25, 3, 10, teal)
], { color: teal, line, use: 'sit', seat: .5, mesh: 'prop/piece-couch' + ['-left', '-right', ''][arm ?? 2] })

export const home = [
  sill('sill_fleur', 'Fleur’s windowsill', 'Hers. The brass letter settles it.', '#8040ad', '#d398ff'),
  sill('sill_molly', 'Molly’s windowsill', 'Same size as Fleur’s. She measured.', '#38cbbb', '#96ffdf'),
  couch('couchL', 'Couch, left end', 'One arm, already claimed by a cat.', 0),
  couch('couch', 'Couch, middle', 'Add another. Ada takes up two.'),
  couch('couchR', 'Couch, right end', 'The good end. Ask anyone.', 1)
]
