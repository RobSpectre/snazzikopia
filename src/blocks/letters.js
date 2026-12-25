// The alphabet of the street signs, one letter to a block, so somebody can
// write a name on a roof. See shape.js for the record.
import { box, pair, glow, piece } from './shape.js'
import { alphabet, strokes } from '../marquee.js'

const plate = '#2a2138', rim = '#c73359', side = '#a82a50', lamp = '#ffe29c'
function letter(id, name, glyph) {
  return piece('letter_' + id, name, 'Letters', [
    // The glyph first, because paint and pictures look for its colour. The
    // tube sits almost at the front, so a letter reads inside a wall as well.
    strokes(alphabet[glyph]).map(([x, y, n]) => box(2.75 + 2.1*x, 1.875 + 1.75*(6 - y), 13.75, 2.1*n, 1.75, 1.5, lamp, glow)),
    box(0, 0, 0, 16, 16, 13, side), box(1, 1, 13, 14, 14, .75, plate),
    pair(i => box(0, 15*i, 13, 16, 1, 2, rim)), pair(i => box(15*i, 1, 13, 1, 14, 2, rim))
  ], { color: lamp, line: 'Spell something. Be nice.' })
}
export const letters = [
  ...[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ'].map(c => letter(c.toLowerCase(), 'Letter ' + c, c)),
  letter('and', 'Letter &', '&'), letter('bang', 'Letter !', '!')
]
