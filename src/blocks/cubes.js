// Whole-cube materials and the flat pieces that go with them. The shader draws
// each finish, so a cube is a single box. The patterns line up between
// neighbours, which only works while the box fills its cell exactly.
import { box, row, pair, rim, glow, piece } from './shape.js'

const cube = (id, name, category, finish, color, line, height = 1) =>
  piece(id, name, category, [box(0, 0, 0, 16, 16 * height, 16, color, { finish })], { line, height })

const scraps = [['#c73359', { finish: 'plaid' }], ['#58b7b4', { finish: 'cable' }],
  ['#24594c', { finish: 'paper' }], ['#f2cf74', { finish: 'quilt' }]]

// The field runs to every edge and the corners hold a quarter of a medallion,
// so four rugs grow one more between them.
function persian() {
  const field = '#8e2a3c', navy = '#2b3a67', gilt = '#e8b45a', knit = { finish: 'knit' }
  return [
    box(0, 0, 0, 16, .3, 16, field, knit),
    rim(.3, .1, 2.2, 1, navy, knit), rim(.3, .1, 3.5, .35, gilt, knit),
    row(6, i => { const w = [2, 4, 6, 6, 4, 2][i]; return box(8 - w/2, .3, 5 + i, w, .1, 1, navy, knit) }),
    box(7, .4, 7, 2, .1, 2, gilt, knit),
    pair(i => pair(k => [
      box(14*i, .3, 15*k, 2, .1, 1, gilt, knit), box(15*i, .3, 1 + 13*k, 1, .1, 1, gilt, knit)
    ])),
    pair(i => [box(6.5, .3, 15.2*i, 3, .1, .8, navy, knit), box(15.2*i, .3, 6.5, .8, .1, 3, navy, knit)])
  ]
}

// Twelve panes stand in a ring like the hours on a clock.
function stained() {
  const lead = '#2b2640', colors = ['#bf1440', '#e08a1c', '#3f2a96', '#1f9a80']
  // A hair's difference in depth keeps neighbours from sharing a face.
  const pane = (x, y, w, h, color, rz, n = 0) => box(x - w/2, y - h/2, 6.6 - .03*n, w, h, 2.8 + .06*n, color, { ...glow, rz })
  return [
    pair(i => [box(0, 14.9*i, 6, 16, 1.1, 4, lead), box(14.9*i, 1.1, 6, 1.1, 13.8, 4, lead)]),
    box(1.1, 1.1, 7.2, 13.8, 13.8, 1.6, lead),
    row(12, i => {
      const a = i*Math.PI/6
      return pane(8 + 4.75*Math.sin(a), 8 + 4.75*Math.cos(a), 1.9, 3.5, colors[i%3], -a, i%2)
    }),
    pair(i => pane(8, 8, 3.2 - .1*i, 3.2 - .1*i, i ? '#ffc25a' : '#f09a2c', i*Math.PI/4, i + 2)),
    pair(i => pair(j => pane(2.35 + 11.3*i, 2.35 + 11.3*j, 1.5, 1.5, colors[3], Math.PI/4)))
  ]
}

// A grated landing with a rail, and a straight ladder that comes up through
// the hatch. Nothing leans, because what you bump into is drawn upright.
function escape() {
  const iron = '#4a4468', worn = '#6d668c'
  return [
    pair(i => box(0, 0, 15*i, 16, 1.6, 1, worn)), pair(i => box(15*i, 0, 1, 1, 1.6, 14, worn)),
    row(4, i => box(1, .4, 6 + 2.3*i, 14, .8, 1.7, iron)), row(2, i => box(7.4, .4, 1.4 + 2.3*i, 7.6, .8, 1.7, iron)),
    box(0, 8.6, 14.9, 16, 1, 1.1, worn), row(5, i => box(.1 + 3.75*i, 1.6, 15.1, .8, 7, .8, iron)),
    pair(i => box([0, 14.9][i], 8.6, 5, 1.1, 1, 9.9, worn)), pair(i => pair(j => box(.1 + 15*i, 1.6, 5.1 + 5*j, .8, 7, .8, iron))),
    pair(i => box(1.6 + 4.4*i, 0, 1.8, .8, 16, .8, worn)), row(6, i => box(2.4, 1.1 + 2.6667*i, 1.9, 3.6, .6, .6, worn)),
    box(10.6, 1.2, 10.6, 3, 2.4, 3, '#d8704c'), box(10.1, 3.6, 10.1, 4, 1.8, 4, '#4cb079'),
    box(10.6, 5.4, 11.2, 1.4, 1, 1.4, '#e8557a'), box(12.4, 5.4, 10.6, 1.2, 1.3, 1.2, '#e8557a')
  ]
}

// Strokes in fifths across and sevenths up: x, y, wide, tall, and a lean.
const strokes = {
  O: [[0,0,1,7], [4,0,1,7], [1,6,3,1], [1,0,3,1]],
  P: [[0,0,1,7], [1,6,3,1], [1,3,3,1], [4,3,1,4]],
  E: [[0,0,1,7], [1,6,4,1], [1,3,3,1], [1,0,4,1]],
  N: [[0,0,1,7], [4,0,1,7], [2,.4,1,6.2,.46]],
  L: [[0,0,1,7], [1,0,4,1]],
  A: [[0,0,1,7], [4,0,1,7], [1,6,3,1], [1,3,3,1]],
  T: [[0,6,5,1], [2,0,1,6]]
}
function openLate() {
  const board = '#2a2138', word = (text, y, color) => [...text].map((c, n) => strokes[c].map(([x, up, w, h, rz]) =>
    box(1.65 + 3.35*n + .56*x, y + .74*up, 9, .56*w, .74*h, rz ? .9 : 1, color, rz ? { ...glow, rz } : glow)))
  return [
    box(.4, .4, 7, 15.2, 14.2, 2, board), rim2('#c73359'),
    word('OPEN', 8.5, '#ff4081'), word('LATE', 1.8, '#51ffd7')
  ]
}
// The edge of a sign that hangs upright.
const rim2 = color => pair(i => [box(0, 14.4*i, 6.8, 16, .6, 2.6, color), box(15.4*i, .6, 6.8, .6, 13.8, 2.6, color)])

function icicles() {
  const long = [6, 10.5, 4.5, 13, 7.5, 11.5, 5, 8.5]
  return [
    box(0, 14.8, 12.8, 16, 1.2, 3.2, '#edf9ff', { finish: 'drift' }),
    row(8, i => {
      const h = long[i], x = 1 + 2*i, z = 14 + .5*(i%2), color = i%2 ? '#c4defa' : '#edf9ff'
      return [[1.9, .3], [1.25, .34], [.6, .36]].map(([w, part], k) =>
        box(x - w/2, 14.8 - h*([0, .3, .64][k] + part), z - w/2, w, h*part, w, color, { finish: 'gloss' }))
    })
  ]
}

// Spokes from the top left corner, with three sagging threads between them.
function cobweb() {
  const silk = '#d9d3ea', spokes = [0, .4, .78, 1.17, Math.PI/2], reach = [13.5, 12, 11.5, 12, 13.5]
  const at = (i, r) => [.3 + r*Math.cos(spokes[i]), 15.7 - r*Math.sin(spokes[i])]
  const thread = ([x0, y0], [x1, y1], z, thick) => {
    const w = Math.hypot(x1-x0, y1-y0)
    return box((x0+x1)/2 - w/2, (y0+y1)/2 - thick/2, z, w, thick, thick, silk, { rz: Math.atan2(y1-y0, x1-x0) })
  }
  return [
    spokes.map((_, i) => thread(at(i, 0), at(i, reach[i]), .2, .36)),
    [4, 7.2, 10.4].map((r, n) => row(4, i => thread(at(i, r), at(i+1, r), .3 + .04*n, .3))),
    box(8.05, 4.4, .5, .16, 4.4, .16, silk), box(6.9, 2.2, .2, 2.46, 2.3, 1.6, '#3a2d4a'),
    pair(i => box(7.3 + 1.05*i, 3.2, 1.8, .6, .75, .2, '#fff0c7')), pair(i => pair(j => box(5.8 + 3.56*i, 2.6 + 1.1*j, .7, 1.1, .4, .4, '#3a2d4a')))
  ]
}

function chocolate() {
  const dark = '#5a2f26', square = '#84492f', shine = { finish: 'gloss' }
  // n pillows with a groove between them, from one end to the other.
  const cut = (n, from, to) => row(n, i => [from + i*(to - from + .4)/n, (to - from + .4)/n - .4])
  const wide = cut(2, .4, 15.6), side = cut(2, 1.2, 14.8), deep = cut(4, .4, 15.6), tall = cut(3, .4, 14.6)
  return [
    box(1, 0, 1, 14, 15, 14, dark, shine),
    wide.map(([x, w]) => deep.map(([z, d]) => box(x, 15, z, w, 1, d, square, shine))),
    pair(i => tall.map(([y, h]) => [
      wide.map(([x, w]) => box(x, y, 15*i, w, h, 1, square, shine)),
      side.map(([z, d]) => box(15*i, y, z, 1, h, d, square, shine))
    ]))
  ]
}

function mossy() {
  const rock = '#8b89a0', turf = '#629657', stone = { finish: 'stone' }, moss = { finish: 'turf' }
  return [
    box(0, 0, 0, 16, 11, 16, rock, stone),
    box(0, 11, 0, 6, 2, 9, turf, moss), box(6, 11, 0, 10, 2, 6, rock, stone),
    box(0, 11, 9, 9, 2, 7, rock, stone), box(9, 11, 6, 7, 2, 10, turf, moss), box(6, 11, 6, 3, 2, 3, rock, stone),
    box(0, 13, 0, 7, 2.4, 7, turf, moss), box(7, 13, 0, 9, 3, 5, turf, moss), box(0, 13, 7, 5, 3, 9, turf, moss),
    box(5, 13, 7, 6, 2, 5, turf, moss), box(5, 13, 12, 6, 2.6, 4, turf, moss), box(11, 13, 5, 5, 2.2, 11, turf, moss),
    box(7, 13, 5, 4, 2.5, 2, turf, moss)
  ]
}

export const cubes = [
  cube('cobble', 'Soho cobbles', 'Masonry', 'cobbles', '#647698', 'Ankle insurance not included.'),
  cube('sootbrick', 'Soot brick', 'Masonry', 'brick', '#5a4656', 'A century of chimneys, pre-aged.'),

  cube('buttertile', 'Butter tile', 'Tile & metal', 'tile', '#f2cf74', 'Kitchen walls the color of toast.'),
  cube('seatile', 'Sea tile', 'Tile & metal', 'tile', '#58b7b4', 'Wipes clean. Unlike the sea.'),
  cube('hexfloor', 'Corner hex', 'Tile & metal', 'hex', '#b3364f', 'The floor of every good bathroom below 14th Street.'),
  cube('inkhex', 'Midnight hex', 'Tile & metal', 'hex', '#4a4380', 'Same floor, later at night.'),
  cube('confetti', 'Confetti terrazzo', 'Tile & metal', 'terrazzo', '#f2dfd0', 'Somebody swept up a party and polished it.'),
  cube('tinceiling', 'Tin ceiling', 'Tile & metal', 'tin', '#c9d3dd', 'Works on walls too. Tell no one.'),
  cube('goldtin', 'Gilded tin', 'Tile & metal', 'tin', '#d9a441', 'For rooms that expect applause.'),
  cube('corrugated', 'Corrugated copper', 'Tile & metal', 'ribs', '#c9743e', 'Rain sounds expensive on it.'),
  cube('steel', 'Brushed steel', 'Tile & metal', 'metal', '#93a3b8', 'Shows every paw print.'),
  cube('glassbrick', 'Glass brick', 'Tile & metal', 'glassbrick', '#7fd0dc', 'Lets the light in and keeps the secrets.'),

  cube('herringbone', 'Herringbone oak', 'Timber', 'herring', '#c98a4e', 'The landlord calls it original detail.'),
  cube('inkboards', 'Ink clapboard', 'Timber', 'boards', '#4a4066', 'A cottage with a record collection.'),
  cube('boardwalk', 'Boardwalk planks', 'Timber', 'boards', '#b89a7c', 'Half height. Sand sold separately.', .5),

  cube('cableknit', 'Fisherman knit', 'Textiles', 'cable', '#f3e2c4', 'A wall in a sweater.'),
  cube('berryknit', 'Raspberry knit', 'Textiles', 'cable', '#c73359', 'Same sweater, better mood.'),
  cube('tartan', 'Red tartan', 'Textiles', 'plaid', '#b32a3c', 'Three walls make a lodge.'),
  cube('pinetartan', 'Pine tartan', 'Textiles', 'plaid', '#24594c', 'Smells like a thermos.'),
  cube('tufted', 'Tufted velvet', 'Textiles', 'quilt', '#7a3f8e', 'Buttoned by hand, one hopes.'),
  cube('oxblood', 'Oxblood leather', 'Textiles', 'quilt', '#7b2b32', 'For very serious brandy.'),
  cube('leopard', 'Leopard', 'Textiles', 'leopard', '#d99a4e', 'Goes with everything except restraint.'),
  cube('moonpaper', 'Moon wallpaper', 'Textiles', 'paper', '#2c5a62', 'The pattern lines up. You’re welcome.'),
  cube('rosepaper', 'Rose wallpaper', 'Textiles', 'paper', '#a63f5c', 'Peel it and there’s more wallpaper.'),

  cube('gingerbread', 'Gingerbread', 'Sweets', 'icing', '#a85f2c', 'Load-bearing dessert.'),
  cube('peppermint', 'Peppermint', 'Sweets', 'candy', '#d8324e', 'Stripes line up around corners.'),

  // Four scraps to a side. Neighbouring patches never match, not even across
  // two quilts.
  piece('patchwork', 'Patchwork quilt', 'Textiles', pair(i => pair(j => pair(k =>
    box(8*i, 8*j, 8*k, 8, 8, 8, ...scraps[i ^ 2*j ^ 3*k])))), { line: 'Sixteen scraps and one stubborn stain.' }),
  piece('persian', 'Persian rug', 'Textiles', persian(), { solid: false, line: 'Lay four together for a big one.' }),
  piece('stained', 'Stained glass', 'Windows & doors', stained(),
    { line: 'Church colors, no dress code.', use: 'lamp', light: { color: '#ff8fa8', radius: 3, y: .6 } }),
  piece('escape', 'Fire escape', 'Windows & doors', escape(), { line: 'Room for one geranium.' }),
  piece('openlate', 'Open late', 'Signs', openLate(), { solid: false, color: '#ff4081',
    line: 'A promise and a warning.', use: 'lamp', light: { color: '#ff4081', radius: 3, y: .6 } }),
  piece('icicles', 'Icicle trim', 'Holiday', icicles(), { solid: false, line: 'Hangs from whatever is above it.' }),
  piece('cobweb', 'Corner cobweb', 'Midnight', cobweb(), { solid: false, line: 'Handmade. Please don’t dust.' }),
  piece('chocolate', 'Chocolate bar', 'Sweets', chocolate(), { line: 'Breaks along the lines. Don’t.' }),
  piece('mossy', 'Mossy stone', 'Nature', mossy(), { line: 'Was here before the grid.' }),

  // The city's own sculpts, at home sizes.
  piece('trashcan', 'Corner basket', 'City', [box(3, 0, 3, 10, 15, 10, '#2f6b57')],
    { mesh: 'prop/trash', scale: .92, line: 'Occupied. Look low.' }),
  piece('pigeon', 'Loafing pigeon', 'City', [box(4, 0, 1.5, 8, 8.5, 14, '#8fa3bd')],
    { mesh: 'prop/pigeon-loaf', scale: 2.25, at: [0, -.05, .085], solid: false, line: 'Extra large. Believes he is a hat.' }),
  piece('wreath', 'Pine wreath', 'Holiday', [
    box(1, 11, 0, 14, 4, 3, '#23685a'), box(1, 1, 0, 14, 4, 3, '#23685a'),
    pair(i => box(1 + 10*i, 5, 0, 4, 6, 3, '#23685a')), box(5, 1.5, 3, 6, 4, 1, '#c73359')
  ], { mesh: 'prop/wreath', scale: .74, at: [0, .56, -.45], solid: false, line: 'Hang it on anything with a face.' })
]
