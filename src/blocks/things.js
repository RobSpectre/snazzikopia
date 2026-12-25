// Furniture and other toys sculpted in src/pieces.js. The boxes here are what
// you bump into, stack on, see as a ghost, and get if a mesh is ever missing.
// `color` is the main colour of the sculpt, because that is what paint looks for.
import { box, pair, glow, piece, iron, gold, cream, ink, walnut, oak } from './shape.js'

const thing = (id, name, category, color, line, parts, fields) =>
  piece(id, name, category, parts, { color, line, mesh: 'prop/piece-' + id, ...fields })
const stone = '#8c4a40', door = '#1f5f57', chrome = '#d7e4ee', legs = (inset, y, h, w, color) =>
  pair(i => pair(j => box(inset + i * (16 - 2*inset - w), y, inset + j * (16 - 2*inset - w), w, h, w, color)))

export const things = [
  thing('cornice', 'Tenement cornice', 'Masonry', '#7fae98', 'Put one on top and any box becomes an address.', [
    box(0, 0, 0, 16, 8, 10.5, '#7fae98'), box(0, 8, 0, 16, 4, 11.5, '#55796b'),
    box(0, 12, 0, 16, 2, 14, '#a9cdb9'), box(0, 14, 0, 16, 2, 16, '#7fae98')
  ]),
  thing('stoopdoor', 'Brownstone door', 'Windows & doors', door, 'Bottom half. The fanlight goes on top.', [
    pair(i => box(13.5*i, 0, 5, 2.5, 16, 7, stone)),
    box(2.5, 0, 6, 11, 1.25, 7, '#9b5d50'), box(2.5, 1.25, 6, 11, 14.75, 3, door),
    box(4, 8, 9, 7, 2.5, 1, gold)
  ], { use: 'knock' }),
  thing('fanlight', 'Fanlight', 'Windows & doors', door, 'Top half. Someone left the hall light on.', [
    pair(i => box(13.5*i, 0, 5, 2.5, 14.5, 7, stone)), box(0, 14.5, 5, 16, 1.5, 7.5, '#9b5d50'),
    box(2.5, 0, 6, 11, 6, 3, door), box(2.5, 6, 6, 11, 1.5, 5, cream), box(2.5, 7.5, 6, 11, 7, 3, '#ffc86a', glow)
  ], { use: 'lamp', light: { color: '#ffd98a', radius: 3, y: .65 } }),
  thing('catwindow', 'Window cat', 'Windows & doors', '#c73359', 'The cat came with the window.', [
    box(0, 0, 5, 16, 1.5, 8.5, '#fff1e0'), box(0, 14.5, 5, 16, 1.5, 4, '#fff1e0'),
    pair(i => box(14.25*i, 1.5, 5, 1.75, 13, 4, '#fff1e0')), pair(i => box(1.75 + 10*i, 1.5, 6.5, 2.5, 13, 2.5, '#c73359')),
    box(4.25, 1.5, 6, 7.5, 13, 1, '#ffc86a', glow), box(5.5, 1.5, 8, 4.5, 8.5, 4, '#332a40')
  ], { use: 'lamp', light: { color: '#ffd98a', radius: 3, y: .6 } }),
  thing('bigbed', 'Down comforter', 'Rooms', '#fff1e0', 'Two side by side make a double.', [
    box(0, 0, 0, 16, 14, 1.5, walnut), box(0, 2, 1.5, 16, 2, 12.5, walnut), box(0, 4, 1.5, 16, 5, 12.5, '#fff1e0'),
    box(0, 9, 5, 16, .5, 2.5, '#c73359'), pair(i => box(1 + 7.5*i, 9, 1.5, 6.5, 1, 3.5, '#ffffff')),
    pair(i => box(14.5*i, 0, 12, 1.5, 2, 1.5, walnut))
  ]),
  thing('tub', 'Claw-foot tub', 'Rooms', '#fff6ea', 'Rubber duck included. He was here first.', [
    legs(2.5, 0, 3, 1.5, gold), box(1, 3, 3.5, 14, 6, 9, '#fff6ea'), box(2, 9, 4.5, 12, .5, 7, '#6fd3de'),
    box(6, 9.5, 6.5, 5, 3.5, 3.5, '#ffce3a')
  ]),
  thing('floorlamp', 'Fringe lamp', 'Rooms', '#e86f7c', 'Warms the whole corner.', [
    box(5, 0, 5, 6, 1, 6, gold), box(7.5, 1, 7.5, 1, 7.5, 1, gold), box(3.5, 8.5, 3.5, 9, 2, 9, '#ffb45c', glow),
    box(4, 10.5, 4, 8, 4.5, 8, '#e86f7c')
  ], { solid: false, use: 'lamp', light: { color: '#ffc676', radius: 5, y: .6 } }),
  thing('radiator', 'Radiator', 'Tile & metal', '#d9d4cf', 'Clanks at 4 a.m. on principle.', [
    box(1, 1.5, .75, 14, 10.5, 6, '#d9d4cf'), pair(i => box(1.5 + 11.5*i, 0, 1, 1.5, 1.5, 5.5, '#a39da8')),
    box(4.5, 6, 6.75, 3, 6, .5, '#c73359')
  ]),
  thing('monstera', 'Monstera', 'Nature', '#d8704c', 'Alive, against the odds and the radiator.', [
    box(4.5, 0, 4.5, 7, 5, 7, '#d8704c'), box(7.5, 5, 7.5, 1, 4, 1, '#5fae5a'), box(3, 9, 3.5, 10, 5.5, 9, '#4cb079')
  ], { solid: false }),
  thing('gallery', 'Gallery wall', 'Rooms', '#ffb548', 'Five frames, none of them level.', [
    box(.75, 8.25, .125, 7, 6.75, .75, '#ffb548'), box(9, 10, .125, 5.5, 5, .75, ink), box(8.5, 4.75, .125, 6.75, 4.25, .75, '#e2607a'),
    box(1, 1.25, .125, 6, 6, .75, walnut), box(9.5, .5, .125, 4.25, 3.5, .75, '#f3e2c4')
  ], { solid: false }),

  thing('stove', 'Mint range', 'Kitchen', '#8fd3c4', 'Kettle’s on.', [
    box(.5, 0, 1.25, 15, 12.5, 13.5, '#8fd3c4'), box(.25, 12.5, .75, 15.5, 1, 14.5, '#fff1c9'),
    box(.5, 13.5, .875, 15, 2, 1.25, '#8fd3c4'), box(4, 3.5, 14.75, 8, 4, .5, '#ffb458', glow),
    box(9.5, 13.5, 9, 4.5, 2, 4.5, '#e2255a')
  ], { light: { color: '#ffb458', radius: 2, y: .4 } }),
  thing('fridge', 'Round-top fridge', 'Kitchen', '#f2a7a0', 'Six magnets, one menu, no mustard.', [
    box(1.25, 0, 1.5, 13.5, 13, 12, '#f2a7a0'), box(2.25, 13, 2.5, 11.5, 2, 10, '#f2a7a0'),
    box(9, 4.5, 13.5, 4, 5, .25, '#fff6e2'), box(2.5, 5, 13.5, 1, 4, 1, chrome)
  ]),
  thing('counter', 'Butcher block', 'Kitchen', '#2f7a70', 'Counters join up side by side.', [
    box(0, 0, 1.25, 16, 14, 13.5, '#2f7a70'), box(0, 14, 0, 16, 2, 16, '#e3a765'), box(10.5, 6.5, 14.75, 3, 5, .75, cream)
  ]),
  thing('stool', 'Diner stool', 'Kitchen', '#d8324e', 'Spins. In spirit.', [
    box(4.5, 0, 4.5, 7, 1, 7, chrome), box(7, 1, 7, 2, 7.5, 2, chrome), box(3.5, 8.5, 3.5, 9, 3, 9, '#d8324e')
  ], { use: 'sit', seat: .7 }),
  thing('pizza', 'Whole pie', 'Kitchen', '#f3e2c4', 'One slice missing. Ask the rat.', [
    box(.75, 0, 1, 13, 2, 13, '#f3e2c4'), box(.75, 2, .5, 13, 10.5, .75, '#f3e2c4'), box(2, 2, 2, 10, .5, 9.5, '#ffcf5a'),
    box(12, 2, 11.5, 3.25, 2.5, 3.75, '#8f86a3')
  ], { solid: false }),

  thing('globe', 'Subway globe', 'City', '#4fe0a8', 'Green means open. Mostly.', [
    box(5, 0, 5, 6, 2.5, 6, '#2f6b57'), box(7, 2.5, 7, 2, 7.5, 2, '#c73359'), box(5.25, 10, 5.25, 5.5, 5.5, 5.5, '#4fe0a8', glow)
  ], { solid: false, use: 'lamp', light: { color: '#7ff0c8', radius: 4, y: .8 } }),

  thing('neonmoon', 'Neon moon', 'Signs', '#ffd23f', 'Hums a little.', [
    box(.25, .75, 6, 15.5, 14.5, 1.75, ink), box(3.5, 5, 7.75, 1, 6, .75, '#ffd23f', glow),
    pair(i => box(4.5, 3 + 9*i, 7.75, 5, 1, .75, '#ffd23f', glow)), box(12, 9, 7.75, 2, 2, .75, '#51ffd7', glow)
  ], { solid: false, use: 'lamp', light: { color: '#ffd86b', radius: 3, y: .5 } }),
  thing('neoncat', 'Neon cat', 'Signs', '#51ffd7', 'Its tail flickers when it’s bored.', [
    box(.25, .75, 6, 15.5, 14.5, 1.75, ink), pair(i => box(4 + 4.5*i, 3, 7.75, 1, 10, .75, '#51ffd7', glow)),
    pair(i => box(5, 2.5 + 8*i, 7.75, 3.5, 1, .75, '#51ffd7', glow)), box(12.5, 3, 7.75, 1, 6.5, .75, '#51ffd7', glow),
    box(6, 8.25, 7.75, 1.5, 1, .75, '#ff5f93', glow)
  ], { solid: false, use: 'lamp', light: { color: '#51ffd7', radius: 3, y: .5 } }),

  thing('cauldron', 'Cauldron', 'Midnight', '#4a466c', 'It’s soup. Probably soup.', [
    legs(4, 0, 2, 1.5, iron), box(1.75, 2, 1.75, 12.5, 8, 12.5, '#4a466c'), box(3, 10, 3, 10, 1, 10, '#7be05a', glow),
    box(9.5, 11, 5.5, 1, 4.5, 1, oak)
  ], { light: { color: '#88ee69', radius: 3, y: .85 } }),
  thing('sheetghost', 'Sheet ghost', 'Midnight', '#f4f2ff', 'Rent-stabilized since 1911.', [
    box(3.5, .5, 3.5, 9, 8.5, 9, '#f4f2ff'), box(4.5, 9, 4.5, 7, 6, 7, '#f4f2ff'), box(.75, 8, 9.75, 2.75, 3.5, 2.5, '#f4f2ff'),
    box(12.5, 9, 9.75, 2.75, 3.5, 2.5, '#f4f2ff'), pair(i => box(5.5 + 3.5*i, 11, 11.5, 1.5, 2.5, .5, ink))
  ], { solid: false }),

  thing('turntable', 'Record player', 'Music', '#855039', 'Side B is better.', [
    legs(2, 0, 4.5, 1, walnut), box(.5, 4.5, 2.25, 15, 5, 11.5, walnut), box(2, 9.5, 4, 9, 1, 9, ink),
    box(5.5, 10.5, 7.5, 2, .25, 2, '#e2255a'), box(.5, 9.5, 1, 15, 6, 1.5, walnut)
  ], { use: 'record', tint: '#855a38' }),
  thing('radio', 'Kitchen radio', 'Music', '#e07a4f', 'Gets one station, and it’s the right one.', [
    box(1.25, 1.5, 5.25, 13.5, 8.5, 5.5, '#e07a4f'), box(2.5, 2.5, 10.75, 11, 6.5, .5, cream), box(9, 6.5, 11.25, 4, 1.5, .25, '#ffd98a', glow),
    pair(i => box(2.5 + 10*i, 0, 6.5, 1, 1.5, 3, walnut)), box(14, 10, 6, .5, 5.5, .5, chrome)
  ], { use: 'record', light: { color: '#ffd98a', radius: 1.5, y: .45 } }),
  thing('jukebox', 'Jukebox', 'Music', '#a8542f', 'Two plays for a quarter.', [
    box(1.5, 0, 2.75, 13, 10, 9, '#a8542f'), box(2.75, 10, 2.75, 10.5, 4.5, 9, '#a8542f'),
    pair(i => box(2 + 11*i, 1.5, 11.75, 1, 8.5, .5, '#ff569b', glow)), box(4.5, 6.5, 11.75, 7, 6, .5, '#ffb84a', glow)
  ], { use: 'record', light: { color: '#ff569b', radius: 3.5, y: .6 } }),
  thing('disco', 'Disco ball', 'Music', '#c3d3ea', 'Hang it high and let it judge.', [
    box(3.5, 4.5, 3.5, 9, 7, 9, '#c3d3ea'), box(5, 11.5, 5, 6, 1.75, 6, '#9fb4d6'), box(7.5, 13.25, 7.5, 1, 2.75, 1, iron)
  ], { solid: false, use: 'lamp', light: { color: '#b9a0ff', radius: 4, y: .5 } }),

  thing('fishtank', 'Fish tank', 'Pets', '#2f7fc4', 'One fish. He runs the place.', [
    pair(i => pair(j => box(1.5 + 12*i, 0, 4 + 7*j, 1, 3, 1, walnut))), box(.5, 3, 3.5, 15, 1, 9, walnut), box(.75, 4, 3.75, 14.5, 1.5, 8.5, '#f0c98a'),
    box(.75, 5.5, 3.75, 14.5, 9.5, 1, '#2f7fc4', glow), pair(i => box(.75 + 14*i, 5.5, 11.75, .5, 9.5, .5, '#3a4a66')),
    box(4.5, 8, 7.5, 6, 4, 3, '#ff7a2c')
  ], { use: 'lamp', light: { color: '#49aaff', radius: 2, y: .95 } }),
  thing('kennel', 'Ada’s brownstone', 'Pets', '#a8604f', 'Two steps, one bedroom, no cats.', [
    box(1, 0, 1, 14, 13, 11.25, '#a8604f'), box(.25, 13, .75, 15.5, 2, 12.75, '#6f9a86'), box(5.25, 0, 12.25, 5.5, 10, .5, ink),
    box(4, 0, 12.75, 8, 1.5, 2.5, '#9b5d50'), box(5, 12, 13.5, 6, 1.5, .75, '#ff5fa2')
  ], { light: { color: '#ffc676', radius: 2, y: .6 } })
]

// New meshes for the pieces that shipped first. `tint` is given where the
// sculpt's main colour is not the first box's. A colour between two makes a dye
// change both: the rim and the base of the cushion, the two woods of the piano.
const by = (id, fields) => [id, { mesh: 'prop/piece-' + id, ...fields }]
export const remodel = Object.fromEntries([
  ['gift', { mesh: 'prop/gift-cherry', alt: 'prop/piece-gift-open', scale: .8 }],
  ['mintgift', { mesh: 'prop/gift-mint', alt: 'prop/piece-mintgift-open', scale: .8 }],
  ['snowman', { mesh: 'prop/snowman', scale: .46 }],
  ['post', { mesh: 'prop/mailbox', scale: .76, tint: '#42609b' }],
  ['hydrant', { mesh: 'prop/hydrant', scale: 1.2, tint: '#d8374f' }],
  ['tree', { mesh: 'prop/tree-festive', scale: .175, tint: '#1a5a50' }],
  ['fir', { mesh: 'prop/tree', scale: .24, tint: '#206551' }],
  ...'books table fireplace planter bench tower lantern amp guitar drum cat popcorn roller hotdog witch snooze ferry cane'
    .split(' ').map(id => by(id)),
  by('pumpkin', { at: [0, -.03, 0] }), by('purse', { at: [0, -.045, 0] }),
  by('sofa', { tint: '#b83b5a' }), by('keys', { tint: '#885250' }), by('candle', { tint: '#fff0c7' }), by('mic', { tint: '#c73359' }),
  by('bowl', { alt: 'prop/piece-bowl-full' }), by('bed', { tint: '#ee89d1' }), by('hide', { tint: '#ac936e' }), by('cups', { tint: '#eb9830' })
])
