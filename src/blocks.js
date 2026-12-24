// The catalogue doubles as the source of truth for the Unreal export. Describe
// each piece on a 16-unit grid, facing +Z. Expose boxes in metres, about the
// bottom centre of their cell so rotations never change their occupied cell.
export const blocks = []
function box(x, y, z, w, h, d, color, options) {
  return {
    x: (x + w / 2 - 8) / 16, y: (y + h / 2) / 16, z: (z + d / 2 - 8) / 16,
    w: w / 16, h: h / 16, d: d / 16, color, ...options
  }
}
const row = (n, fn) => Array.from({length: n}, (_, i) => fn(i))
const pair = fn => [fn(0), fn(1)]
const glow = { glow: true }

const iron = '#293340', gold = '#f6b744', cream = '#fff0c7', ice = '#edf9ff'
const ink = '#262236', mint = '#41c5aa', red = '#d73848', pine = '#20705a'
const walnut = '#855039', oak = '#d18b4a', ash = '#7d8594', brass = '#b57236'

function piece(id, name, category, parts, solid = true) {
  parts = parts.flat(Infinity)
  blocks.push({ id, name, category, color: parts[0].color, parts, solid, height: id === 'slab' || id === 'deck' ? 0.5 : 1 })
}
// Full-size blocks use contiguous box courses. Recessed joints prevent
// coincident faces even when players fill a whole wall with the same tile.
function shade(hex, amount) {
  return '#' + hex.slice(1).match(/../g).map(s =>
    Math.max(0, Math.min(255, parseInt(s, 16) + amount)).toString(16).padStart(2, '0')
  ).join('')
}
function courses(color, texture, height = 16) {
  const seam = shade(color, texture === 'brick' ? 48 : -44)
  return row(height/4, i => {
    const y = 4*i
    const tint = shade(color, [0,-8,6,-4][i])
    const start = texture === 'roof' ? 0.5*(i%2) : 0
    const joint = texture === 'brick' ? 0.5 : 0.25
    const split = (texture === 'brick' || texture === 'roof') ? (i%2 ? 5 : 11) : 0
    const h = 4-joint
    return [
      split ? [
        box(start, y+joint, start, split-start, h, 16-2*start, tint),
        box(split, y+joint, start, joint, h, 16-2*start, seam),
        box(split+joint, y+joint, start, 16-split-joint-start, h, 16-2*start, shade(tint, 9))
      ] : box(0, y+joint, 0, 16, h, 16, tint),
      box(0.125, y, 0.125, 15.75, joint, 15.75, seam)
    ]
  })
}
function tile(id, name, category, color, texture) {
  if (['brick', 'boards', 'roof'].includes(texture))
    return piece(id, name, category, courses(color, texture))
  if (texture === 'checker' || texture === 'paver') {
    return piece(id, name, category, [
      box(0, 0, 0, 16, 14, 16, texture === 'checker' ? color : shade(color,-38)),
      pair(i => pair(j => box(i*8, 14, j*8, 7.875, 2, 7.875,
        i === j ? color : texture === 'checker' ? ink : shade(color,10))))
    ])
  }
  if (texture === 'leaf' || texture === 'holly') {
    return piece(id, name, category, [
      box(0, 0, 0, 16, 14, 16, color),
      row(3, i => row(3, j => box(0.5+5*i, 14, 0.5+5*j, 5, 2-0.5*((i+j)%2), 5, shade(color, (i*7+j*13)%32)))),
      texture === 'holly' ? [box(3, 14, 15.5, 2, 1.5, 0.5, red), box(5, 15, 15.5, 2, 1, 0.5, red),
        box(15.5, 14, 7, .5, 2, 2, red), box(15.5, 14, 9, .5, 1, 1, red)] : []
    ])
  }
  if (texture === 'bark' || texture === 'birch') {
    return piece(id, name, category, [
      box(0, 0, 0, 16, 15.5, 16, color),
      rim(15.5, .5, 0, 2, shade(color,-30)),
      rim(15.5, .5, 2, 2, shade(color,30)),
      box(4, 15.5, 4, 8, .5, 8, shade(color,10))
    ])
  }
  piece(id, name, category, [
    box(0, 0, 0, 16, 15.5, 16, color),
    box(.125, 15.5, .125, 15.75, .5, 15.75, shade(color, texture === 'frost' ? 12 : 6))
  ])
}
function steps(color) {
  return row(4, i => box(0, 0, i * 4, 16, 16 - i * 4, 4, color))
}
function rim(y, h, inset, edge, color) {
  const n = 16 - inset * 2
  return pair(i => [
    box(inset, y, inset + i * (n - edge), n, h, edge, color),
    box(inset + i * (n - edge), y, inset + edge, edge, h, n - edge * 2, color)
  ])
}
function windowFrame(color, glass) {
  return [
    pair(i => [box(2+i, 11+i, 8, 1, 1, 1, glass), box(13-i, 4-i, 8, 1, 1, 1, glass)]),
    pair(i => [
      box(0, i * 14, 6, 16, 2, 4, color),
      box(i * 14, 2, 6, 2, 12, 4, color)
    ]),
    box(7.5, 2, 9, 1, 12, 1, color),
    box(2, 7.5, 8.75, 12, 1, 1, color),
    box(7, 7, 10, 2, 2, 1, gold)
  ]
}

// Starter belt
piece('snow', 'First snow', 'Nature', [
  box(0, 0, 0, 16, 11, 16, '#835446'),
  box(0, 11, 0, 16, 5, 16, ice)
])
tile('brick', 'Village brick', 'Masonry', '#bc5040', 'brick')
tile('oak', 'Honey oak', 'Timber', '#dfa15f', 'boards')
piece('glass', 'Frosted window', 'Details', windowFrame('#d7f0ef', '#80e8ef'))
tile('roof', 'Slate shingles', 'Masonry', '#52668a', 'roof')
piece('stairs', 'Brownstone steps', 'Masonry', steps('#9b5d50'))
tile('hedge', 'Holly hedge', 'Nature', '#217557', 'holly')
piece('lantern', 'Gaslight', 'City', [
  box(3, 0, 3, 10, 2, 10, iron),
  box(4, 2.25, 4, 8, 7.5, 8, '#ffcf58', glow),
  pair(x => pair(z => box(3 + 8*x, 2, 3 + 8*z, 2, 8, 2, iron))),
  box(2, 10, 2, 12, 1, 12, gold),
  box(2, 11, 2, 12, 1, 12, iron),
  box(4, 12, 4, 8, 2, 8, iron),
  box(6, 14, 6, 4, 2, 4, brass)
], false)
function gift(wrap, ribbon) {
  return [
    box(1, 0, 1, 14, 10, 14, wrap),
    box(0, 10, 0, 16, 2, 16, wrap),
    pair(i => [
      box(6.5, 0, i * 15, 3, 10, 1, ribbon),
      box(i * 15, 0, 6.5, 1, 10, 3, ribbon),
      box(3 + 7*i, 13, 6, 3, 2, 4, ribbon)
    ]),
    box(0, 12, 6.5, 16, 1, 3, ribbon),
    box(6.5, 12.125, 0, 3, 0.75, 16, ribbon),
    box(6, 13, 6, 4, 3, 4, ribbon),
    box(11, 6, 15, 3, 4, 1, cream)
  ]
}
piece('gift', 'A little something', 'Holiday', gift(red, gold))

// Stackable architecture
tile('brownstone', 'Brownstone', 'Masonry', '#9b5d50', 'stone')
tile('marble', 'Museum marble', 'Masonry', '#eee3c7', 'marble')
tile('asphalt', 'Asphalt', 'Masonry', '#46495c', 'stone')
tile('paver', 'Bluestone pavers', 'Masonry', '#8896af', 'paver')
tile('subway', 'Subway tile', 'Masonry', '#d6ede6', 'brick')
tile('copper', 'Verdigris roof', 'Masonry', '#489f91', 'roof')
tile('checker', 'Diner floor', 'Masonry', '#faf1cd', 'checker')
tile('clay', 'Terracotta', 'Masonry', '#db784e', 'roof')
tile('concrete', 'Limestone', 'Masonry', '#e1c7a4', 'stone')
tile('rose', 'Rose brick', 'Masonry', '#c98891', 'brick')
piece('slab', 'Stone slab', 'Masonry', [box(0, 0, 0, 16, 8, 16, '#8997ae')])
piece('column', 'Library column', 'Masonry', [
  box(2, 2, 2, 12, 12, 12, '#f9ecd8'),
  pair(i => box(0, 14 * i, 0, 16, 2, 16, '#f2d5a2'))
])
tile('walnut', 'Black walnut', 'Timber', walnut, 'boards')
tile('cedar', 'Cedar log', 'Timber', '#985c3a', 'bark')
tile('birch', 'Birch log', 'Timber', '#fcecd3', 'birch')
tile('blue', 'Robin egg blue', 'Timber', '#54b8c6', 'boards')
tile('pink', 'Cotton candy', 'Timber', '#eb91a3', 'boards')
tile('cream', 'Vanilla siding', 'Timber', '#ffebc4', 'boards')
piece('deck', 'Decking', 'Timber', courses('#dfa15f', 'boards', 8))
piece('woodsteps', 'Oak stairs', 'Timber', steps('#dfa15f'))
piece('crate', 'Market crate', 'Timber', [
  box(1, .5, 1, 14, 15, 14, '#9d623c'),
  rim(0, 2, 0, 2, oak), rim(14, 2, 0, 2, oak),
  pair(x => pair(z => box(13*x, 2, 13*z, 3, 12, 3, oak))),
  row(4, i => box(3 + i * 2.5, 2 + 3*i, 15, 2.5, 3, 1, oak))
])
piece('picket', 'Picket fence', 'Timber', [
  row(4, i => [
    box(1 + i*4, 0, 8, 3, 12, 2, cream),
    box(2 + i*4, 12, 8, 1, 1, 2, cream)
  ]),
  pair(i => box(0, 2 + i * 6, 6, 16, 2, 2, '#dbc3a4'))
])
piece('fence', 'Ranch rail', 'Timber', [
  box(6, 0, 6, 4, 16, 4, walnut),
  pair(i => box(0, 4 + i * 7, 7, 16, 2, 2, oak))
])
piece('clear', 'Sea glass', 'Details', [
  pair(i => [
    rim(15*i, 1, 0, 1, '#92ddec'),
    pair(j => box(15*i, 1, 15*j, 1, 14, 1, '#92ddec')),
    box(1+i, 11+i, 15, 1, 1, 1, ice), box(15, 4-i, 1+i, 1, 1, 1, ice)
  ])
])
piece('brass', 'Brass casement', 'Details', windowFrame(brass, '#ffdf81'))
piece('balcony', 'Juliet railing', 'Details', [
  pair(i => box(0, 12*i, 6, 16, 2, 4, iron)),
  row(4, i => [
    box(1 + 4*i, 2, 7, 2, 10, 2, iron),
    box(.75 + 4*i, 6, 6, 2.5, 2, 4, gold)
  ])
])
piece('books', 'Rare books', 'Details', [
  box(0, 0, 0, 16, 16, 12, walnut),
  row(3, i => box(0, 7*i, 12, 16, 2, 4, walnut)),
  pair(i => box(.125+14*i, .125, 12.25, 1.75, 15.75, 3, walnut)),
  pair(j => row(6, i => {
    const h = 5 - (i+j)%2
    return box(2 + 2*i, 2 + j*7, 12, 2, h, 3,
      [mint, '#a43332', '#d1953d', '#257999', '#77325c', '#368658'][(i + j*3) % 6])
  }))
])
piece('sofa', 'Velvet chair', 'Details', [
  box(1, 2, 1, 14, 4, 14, '#88294f'),
  box(1, 6, 1, 14, 9, 4, '#b83b5a'),
  box(3, 6, 5, 10, 2, 10, '#dc515d'),
  pair(i => [
    box(14*i, 5, 4, 2, 5, 12, '#b83b5a'),
    pair(j => box(2 + 10*i, 0, 2 + 10*j, 2, 2, 2, walnut))
  ])
])
piece('table', 'Café table', 'Details', [
  box(0, 10, 0, 16, 2, 16, '#fae7bc'),
  box(6, 2, 6, 4, 8, 4, '#655043'),
  box(3, 0, 3, 10, 2, 10, brass)
])
piece('rug', 'Plum rug', 'Details', [box(0, 0, 0, 16, 0.5, 16, '#ae4268')], false)
piece('fireplace', 'Hearth', 'Details', [
  box(0, 0, 1, 16, 13, 7, '#b75243'),
  box(3, 0, 8, 10, 10, 1, ink),
  pair(i => box(13*i, 0, 8, 3, 13, 6, '#aa4b32')),
  box(3, 10, 8, 10, 3, 6, '#aa4b32'),
  box(0, 13, 0, 16, 3, 16, walnut),
  box(3, 0, 9, 10, 2, 5, walnut),
  row(3, i => box(5 + 2*i, 2, 10, 2, [4, 7, 5][i], 3, '#ff8332', glow))
])

// Landscaping
tile('grass', 'Prospect turf', 'Nature', '#629657', 'leaf')
tile('ice', 'Rink ice', 'Nature', '#99cce9', 'frost')
tile('leaves', 'Spruce needles', 'Nature', pine, 'leaf')
tile('powder', 'Powder snow', 'Nature', ice, 'frost')
tile('soil', 'Potting soil', 'Nature', '#835446', 'earth')
piece('planter', 'Winter pansies', 'Nature', [
  box(1, 0, 3, 14, 5, 10, '#b76048'),
  box(0, 5, 2, 16, 2, 12, '#e18d5b'),
  box(1, 7, 3, 14, 1, 10, '#563937'),
  row(3, i => [
    box(3 + 4*i, 8, 7, 1, 3 + 2*(i%2), 2, pine),
    box(1 + i*4, 9 + i%2, 7, 2, 1, 1, '#73b44c'),
    box(2 + i*4, 11 + 2*(i%2), 6, 3, 3, 3, ['#f97293', '#b593ea', '#f1aa44'][i]),
    box(3 + i*4, 12 + 2*(i%2), 9, 1, 1, 1, cream)
  ])
], false)
piece('fir', 'Snowy fir', 'Nature', [
  box(6, 0, 6, 4, 4, 4, walnut),
  row(3, i => [
    box(1 + i*2, 3 + i*4, 1 + i*2, 14 - 4*i, 3, 14 - 4*i, pine),
    box(1 + i*2, 6 + i*4, 1 + i*2, 14 - 4*i, 1, 14 - 4*i, ice)
  ]),
  box(7, 15, 7, 2, 1, 2, ice)
], false)

// Holidays
const bulbs = ['#ff3969', '#ffa833', '#46ffd6', '#ba65f3', '#faf393']
piece('tree', 'Christmas tree', 'Holiday', [
  box(6, 0, 6, 4, 3, 4, walnut),
  row(3, i => [
    box(1 + i*2, 2 + i*3, 1 + i*2, 14 - 4*i, 3, 14 - 4*i, [pine, '#188665', '#2d996f'][i]),
    row(4-i, j => box(2 + i*2 + 3*j, 3 + i*3, 15 - i*2, 1, 1, 1, bulbs[(j+i*2)%5], glow)),
    pair(j => box(15 - i*2, 3 + i*3, 3 + i*2 + 3*j, 1, 1, 1, bulbs[(j+i)%5], glow))
  ]),
  box(7, 11, 7, 2, 5, 2, gold, glow),
  box(5, 13, 7.25, 6, 1, 1.5, gold, glow)
], false)
piece('lights', 'Fairy lights', 'Holiday', [
  box(0, 13, 7, 16, 1, 1, ink),
  row(5, i => [
    box(1 + 3*i, 12 - i%2*2, 7, 1, 1 + i%2*2, 1, iron),
    box(1 + i*3, 10 - i%2*2, 7, 2, 2, 2, bulbs[i], glow)
  ])
], false)
piece('snowman', 'Mister Frost', 'Holiday', [
  box(3, 0, 3, 10, 6, 10, ice),
  box(3, 6, 3, 10, 2, 10, red),
  box(4, 3, 13, 2, 5, 1, red),
  box(4, 8, 4, 8, 5, 8, '#ffffff'),
  pair(i => box(6 + i*3, 11, 12, 1, 1, 1, ink)),
  box(7, 9, 12, 2, 1, 3, '#ff8132'),
  box(3, 13, 3, 10, 1, 10, ink), box(5, 14, 5, 6, 2, 6, ink)
], false)
piece('candle', 'Votive candle', 'Holiday', [
  box(2, 0, 2, 12, 2, 12, brass),
  box(4, 2, 4, 8, 9, 8, cream), box(7, 11, 7, 2, 4, 2, gold, glow),
  box(6, 12, 6, 4, 2, 4, '#ff8f22', glow)
], false)
piece('cane', 'Candy cane', 'Holiday', [
  row(7, i => box(3, 2*i, 6, 4, 2, 4, i%2 ? cream : red)),
  box(5, 14, 6, 7, 2, 4, cream), box(9, 11, 6, 4, 3, 4, red),
  box(9, 9, 6, 4, 2, 4, cream)
], false)
piece('mintgift', 'Secret present', 'Holiday', gift(mint, '#ee5794'))

// Street furniture
piece('hydrant', 'Fire hydrant', 'City', [
  box(4, 0, 4, 8, 2, 8, '#931e3a'), box(5, 2, 5, 6, 9, 6, red),
  box(2, 6, 6, 12, 3, 4, '#a82030'), box(6, 6, 11, 4, 4, 2, gold),
  box(4, 11, 4, 8, 1, 8, iron), box(5, 12, 5, 6, 2, 6, red),
  box(7, 14, 7, 2, 2, 2, brass)
])
piece('bench', 'Park bench', 'City', [
  row(3, i => box(0, 6, 4 + 3*i, 16, 1, 2.75, oak)),
  pair(i => [
    box(1 + 12*i, 0, 3, 2, 6, 10, iron),
    box(1 + 12*i, 6, 3, 2, 8, 1, iron),
    box(0, 8 + i*3, 4, 16, 2.75, 1, oak)
  ])
])
piece('post', 'Midnight mail', 'City', [
  box(2, 4, 2, 12, 11, 12, '#2865bd'), box(3, 15, 3, 10, 1, 10, '#347bca'),
  pair(i => pair(j => box(2 + 10*i, 0, 2 + 10*j, 2, 4, 2, iron))),
  box(3, 11, 14, 10, 2, 1, ink), box(3, 10, 14, 10, 1, 2, '#649ace'),
  box(5, 5, 14, 6, 4, 1, ice), box(6, 6, 15, 4, 2, 0.5, red)
])
piece('tower', 'Rooftop tank', 'City', [
  box(2, 5, 2, 12, 8, 12, oak), pair(i => [
    rim(6 + 5*i, 1, 1, 1, iron),
    pair(j => box(3 + 8*i, 0, 3 + 8*j, 2, 5, 2, iron))
  ]),
  box(1, 13, 1, 14, 1, 14, '#53647b'), box(3, 14, 3, 10, 1, 10, iron),
  box(5, 15, 5, 6, 1, 6, iron)
])
piece('awning', 'Coney stripes', 'City', [
  row(8, i => [
    box(2*i, 14, 0, 2, 2, 16, i%2 ? red : cream),
    box(2*i, 11, 15, 2, 3, 1, i%2 ? red : cream)
  ])
])
piece('neon', 'Neon heart', 'City', [
  box(0, 1, 6, 16, 14, 2, ink),
  pair(i => [
    box(3 + i*6, 12, 8, 4, 1, 1, '#ff4081', glow),
    box(2 + i*11, 8, 8, 1, 4, 1, '#ff4081', glow),
    row(5, j => box(3 + (1-i)*j + i*(9-j), 7-j, 8, 1, 1, 1, '#ff4081', glow))
  ]),
  box(7, 11, 8, 2, 1, 1, '#ff4081', glow)
], false)

// Backline and stage equipment
piece('amp', 'Tube amp', 'Music', [
  box(0, 0, 3, 16, 14, 10, ink), box(1, 1, 13, 14, 9, 1, '#665360'),
  row(5, i => box(1, 1 + i*2, 14, 14, 1, 0.5, '#352e40')),
  box(1, 11, 13, 14, 2, 1, brass),
  row(4, i => box(2 + 3*i, 11.5, 14, 1, 1, 1, cream)),
  box(5, 14, 6, 6, 1, 3, ash)
])
piece('keys', 'Upright piano', 'Music', [
  box(0, 0, 2, 16, 15, 6, '#52313d'), box(0, 15, 1, 16, 1, 8, walnut),
  box(0, 7, 8, 16, 2, 6, walnut), pair(i => box(i*14, 0, 11, 2, 7, 2, walnut)),
  row(7, i => box(1 + 2*i, 9, 8, 1.9, 1, 6, cream)),
  [2,4,8,10,12].map(x => box(x, 10, 8, 1, 1, 3, ink))
])
piece('guitar', 'Cherry electric', 'Music', [
  box(4, 0, 6, 8, 5, 4, red), box(5, 5, 6, 6, 2, 4, red),
  box(7, 6, 7, 2, 7, 2, oak), box(6, 13, 7, 4, 3, 2, walnut),
  box(6, 2, 10, 4, 4, 1, cream), box(7, 3, 11, 2, 1, 1, ink),
  row(3, i => box(7, 8 + 2*i, 9, 2, 0.5, 1, gold))
], false)
piece('drum', 'Snare drum', 'Music', [
  box(2, 7, 2, 12, 6, 12, '#ca3263'), box(7, 1, 7, 2, 6, 2, ash),
  box(3, 0, 3, 10, 1, 10, iron), box(2, 13, 2, 12, 1, 12, cream),
  pair(i => rim(7 + 6*i, 1, 1, 1, ash))
])
piece('stage', 'Footlights', 'Music', [
  box(0, 0, 0, 16, 10, 16, ink), box(0, 10, 0, 15.5, 2, 15.5, iron),
  box(0, 12, 0, 16, 4, 16, ink),
  row(4, i => [
    box(1 + i*4, 10, 15.5, 2, 2, 0.5, bulbs[i], glow),
    box(15.5, 10, 1 + i*4, 0.5, 2, 2, bulbs[i], glow)
  ])
])
piece('mic', 'Open mic', 'Music', [
  box(4, 0, 4, 8, 1, 8, iron), box(7.5, 1, 7.5, 1, 12, 1, ash),
  box(7, 13, 5, 2, 2, 5, iron), box(6, 12, 10, 4, 4, 3, ash),
  box(6, 13, 13, 4, 1, 0.5, iron)
], false)

// Pets
piece('bowl', 'Ada’s dish', 'Pets', [
  box(2, 0, 2, 12, 2, 12, '#ee5374'), rim(2, 2, 2, 2, '#ee5374'),
  box(4, 2, 4, 8, 1, 8, '#5ee2f3'), box(6, 1, 1, 4, 2, 1, cream)
], false)
piece('bed', 'Fleur’s cushion', 'Pets', [
  box(1, 0, 1, 14, 3, 14, '#92508e'), rim(3, 2, 1, 2, '#ef90bc'),
  box(3, 3, 3, 10, 1, 10, '#fedac0')
], false)
piece('cat', 'Molly’s perch', 'Pets', [
  box(2, 0, 2, 12, 2, 12, '#4aa7aa'), box(6, 2, 6, 4, 10, 4, '#e7b67b'),
  row(4, i => rim(3 + 2*i, 1, 5, 1, '#bf8849')),
  box(1, 12, 1, 14, 2, 14, '#4aa7aa'), box(2, 14, 2, 12, 1, 12, '#a1d9ca')
])
piece('hide', 'Spookerton’s cave', 'Pets', [
  box(1, 0, 2, 14, 8, 8, '#8d7768'), pair(i => box(1 + i*10, 0, 10, 4, 8, 4, '#ac936e')),
  box(5, 0, 10, 6, 5, 1, ink), box(5, 5, 10, 6, 3, 4, '#ac936e'),
  box(3, 8, 4, 10, 2, 8, '#d7ad7d'), box(6, 10, 7, 4, 1, 2, gold)
])

// Date-night keepsakes
piece('pumpkin', 'Jack-o’-lantern', 'Holiday', [
  box(3, 1, 2, 10, 11, 12, '#f77923'), box(4, 0, 3, 8, 1, 10, '#d65618'),
  box(4, 12, 3, 8, 1, 10, '#ff9b33'), box(7, 13, 6, 3, 2, 3, pine),
  box(6, 15, 6, 3, 1, 3, '#77a33c'), box(9, 13, 9, 4, 1, 2, '#85bc46'),
  pair(i => [
    box(1 + 12*i, 2, 3, 2, 9, 10, '#d95e1a'),
    box(4 + 5*i, 7, 14, 3, 2, 1, '#ffcf45', glow),
    box(4 + 7*i, 9, 14, 1, 1, 1, cream, glow),
    box(3 + 9*i, 4, 14, 1, 2, 1, gold, glow),
    box(4 + 6*i, 3, 14, 2, 2, 1, gold, glow)
  ]),
  box(7, 6, 14, 2, 1, 1, cream, glow), box(6, 3, 14, 4, 1, 1, '#ffdb50', glow),
  box(8, 4, 14, 2, 1, 1, gold, glow)
], false)

piece('cups', 'Two of Cups', 'Details', [
  box(0, 0, 2, 16, 1, 12, '#633d91'),
  pair(i => [
    box(0, 1, 2 + 11*i, 16, 0.5, 1, gold),
    box(1 + 8*i, 1, 5, 6, 1, 6, gold),
    box(3 + 8*i, 2, 7, 2, 3, 2, brass),
    box(2 + 8*i, 5, 6, 4, 1, 4, gold),
    box(1 + 8*i, 6, 5, 6, 3, 6, '#eb9830'),
    box(0.5 + 8*i, 9, 4.5, 7, 1, 7, '#ffdf76'),
    box(1.5 + 8*i, 10, 5.5, 5, 0.4, 5, '#9a2852'),
    box(3 + 8*i, 7, 11, 2, 1, 0.5, i ? mint : '#f54786', glow),
    box(5 + 4*i, 15, 7, 2, 1, 2, '#ff5287', glow)
  ]),
  box(5, 14, 7, 6, 1, 2, '#ff5287', glow), box(6, 13, 7, 4, 1, 2, '#ff5287', glow),
  box(7, 12, 7, 2, 1, 2, '#ff5287', glow)
], false)

piece('popcorn', 'Extra butter', 'City', [
  box(3, 0, 3, 10, 1, 10, red), box(2, 1, 2, 12, 9, 12, cream),
  row(3, i => [
    box(2 + 4*i, 1, 14, 2, 9, 0.5, red), box(4 + 4*i, 1, 1.5, 2, 9, 0.5, red),
    box(14, 1, 4 + 4*i, 0.5, 9, 2, red), box(1.5, 1, 2 + 4*i, 0.5, 9, 2, red)
  ]),
  box(1, 10, 1, 14, 1, 14, red),
  row(4, i => row(4, j => box(1.5 + 3.25*i, 11, 1.5 + 3.25*j, 3.25,
    1.5 + ((2*i + 3*j) % 4)*0.6 + (i%3 && j%3 ? 1 : 0), 3.25,
    [cream, '#ffda72', ice, '#ffef99'][(i + 3*j) % 4])))
], false)

piece('purse', 'Bottomless handpurse', 'Details', [
  box(1, 1, 4, 14, 7, 8, '#191622'), box(2, 0, 4, 12, 1, 8, ink),
  box(2, 8, 4, 12, 2, 8, '#302836'), box(3, 10, 6, 10, 0.5, 4, '#0e0d17'),
  box(3, 4, 12, 10, 4, 0.5, ink), box(6, 5, 12.5, 4, 2, 1, gold),
  box(7, 5.5, 13.5, 2, 1, 0.5, brass),
  pair(i => [
    box(15*i, 2, 5, 1, 5, 6, ink),
    box(3, 15, 4 + 6*i, 10, 1, 2, '#191622'),
    pair(j => [
      box(3 + 8*j, 10, 4 + 6*i, 2, 1, 2, gold),
      box(3 + 8*j, 11, 4 + 6*i, 2, 4, 2, '#191622')
    ])
  ]),
  row(6, i => box(2.5 + 2*i, 2, 12, 1, 1, 0.5, ash))
], false)

piece('roller', 'Steamroller', 'City', [
  box(1, 4, 0, 14, 3, 8, gold), box(3, 2, 1, 10, 2, 6, iron),
  box(3, 7, 1, 10, 5, 6, '#40779d'), box(2, 12, 0, 12, 1, 8, gold),
  box(7, 13, 3, 2, 2, 2, '#ff682e', glow),
  pair(i => [
    box(1 + 12*i, 0, 1, 2, 4, 5, ink), box(15*i, 1, 2, 1, 2, 3, ash),
    box(2 + 11*i, 7, 1, 1, 5, 6, iron),
    box(14*i, 3, 8, 2, 2, 6, gold),
    box(14*i, 5, 8, 2, 1, 1, cream, glow)
  ]),
  box(2, 0, 10, 12, 1, 4, '#596473'), box(2, 1, 9, 12, 5, 6, ash),
  box(2, 2, 15, 12, 3, 1, '#9dabb9'), box(2, 6, 10, 12, 1, 4, '#b9c8ce'),
  row(4, i => box(4 + 2*i, 4, 8, 1, 3, 0.5, ink))
])

piece('hotdog', 'Boardwalk hot dog', 'City', [
  box(0, 0, 2, 16, 1, 12, '#47bcb6'), box(1, 1, 3, 14, 1, 10, cream),
  box(1, 2, 3, 14, 2, 10, oak), box(0, 4, 6, 16, 3, 4, '#cd4d32'),
  pair(i => [
    box(1, 4, 3 + 7*i, 14, 2, 3, '#efa14c'),
    box(2, 6, 3.5 + 7*i, 12, 1, 2, '#ffca79'),
    row(4, j => box(3 + 3*j, 7, 4 + 7*i, 1, 0.5, 0.5, cream))
  ]),
  row(7, i => [
    box(1 + 2*i, 7, 6.5 + 2*(i%2), 2, 0.75, 1, '#ffdf23'),
    box(2 + 2*i, 7, 7.5, 1, 0.75, 1, '#ffdf23')
  ])
], false)

piece('witch', 'Witching hour', 'Holiday', [
  box(0, 0, 3, 16, 1, 10, '#493669'), pair(i => box(3, 0, 13*i, 10, 1, 3, ink)),
  box(2, 1, 2, 12, 2, 12, ink), box(3, 3, 3, 10, 3, 10, '#bc3976'),
  box(6, 3, 13, 4, 3, 1, gold), box(7, 4, 14, 2, 1, 0.5, ink),
  box(4, 6, 4, 8, 3, 8, '#493669'), box(5, 9, 5, 6, 3, 6, '#382852'),
  box(5, 12, 6, 4, 2, 4, '#493669'), box(3, 14, 7, 4, 2, 2, ink),
  box(2, 13, 7, 2, 1, 2, ink), box(2, 11, 7, 1, 2, 1, gold, glow),
  box(8, 7, 12, 1, 1, 0.5, cream, glow), box(6, 10, 11, 1, 1, 0.5, gold, glow)
], false)

piece('snooze', 'Five more minutes', 'Details', [
  box(2, 3, 5, 12, 8, 6, '#ed4863'), box(4, 1, 5, 8, 2, 6, red),
  box(4, 11, 5, 8, 1, 6, red), box(3, 3, 11, 10, 8, 1, cream),
  pair(i => [
    box(3 + 8*i, 0, 6, 2, 1, 4, iron), box(4 + 6*i, 12, 7, 2, 1, 2, ash),
    box(1 + 9*i, 13, 5, 5, 2, 6, '#ed4863'), box(2 + 9*i, 15, 6, 3, 1, 4, red),
    box(7.5, 3 + 7*i, 12, 1, 1, 0.5, iron), box(3 + 9*i, 6.5, 12, 1, 1, 0.5, iron)
  ]),
  box(7, 12, 7, 2, 2, 2, iron), box(7.5, 6.5, 12, 1, 3, 0.5, ink),
  box(8.5, 6.5, 12, 2, 1, 0.5, ink), box(7.5, 6.5, 12.5, 1, 1, 0.5, red)
], false)

piece('ferry', 'Tiny Staten Island ferry', 'City', [
  box(2, 2, 3, 12, 3, 10, '#ff7f28'), box(3, 0, 4, 10, 2, 8, '#253755'),
  pair(i => [
    box(1 + 13*i, 3, 4, 1, 2, 8, '#ef6124'),
    box(15*i, 4, 5, 1, 1, 6, '#253755'),
    box(3, 5, 3 + 9*i, 10, 1, 1, cream),
    row(5, j => box(3 + 2*j, 6, 3.5 + 8.5*i, 1, 2, 0.5, '#ffcc68', glow)),
    box(6 + 3*i, 11, 7, 1, 3, 2, iron)
  ]),
  box(2, 5, 4, 12, 3, 8, '#253755'), box(1, 8, 3, 14, 1, 10, '#ff7f28'),
  box(4, 9, 5, 8, 2, 6, cream), box(5, 9, 11, 6, 1, 0.5, '#40779d'),
  box(3, 11, 5, 3, 1, 6, '#ef6124'), box(10, 11, 5, 3, 1, 6, '#ef6124')
], false)
