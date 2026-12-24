// Rows run west to east, centred on the anchor. North and east count metres,
// levels count half-metres. Turn 0 faces south toward the front of the scene.
function kit(id, name, build) {
  const members = []
  function put(block, north, east, level = 0, turn = 0) {
    members.push([block, north, east, level, turn])
  }
  function row(north, level, ...blocks) {
    const middle = (blocks.length - 1) / 2
    blocks.forEach((block, i) => {
      if (block) put(block, north, i - middle, level)
    })
  }
  build(put, row)
  members.sort((a, b) => a[3] - b[3])
  return {id, name, members}
}

export const kits = [
  kit('kit_heart', 'Pink Heart', (put) => {
    // Same bottom-up silhouette and colour change as the end of the gift reel.
    const rows = ['...#...', '..###..', '.#####.', '#######', '###.###', '.##.##.']
    rows.forEach((line, i) => {
      for (let x = 0; x < line.length; ++x)
        if (line[x] === '#') put(i < 4 ? 'rose' : 'pink', 0, x - 3, 2 * i)
    })
  }),

  kit('kit_brownstone', 'Brownstone', (put, row) => {
    // A two-storey cutaway. The middle door stays open above the stoop.
    row(-1, 0, 'hedge', 'stairs', 'hedge')
    row(-1, 2, 'lantern', null, 'lantern')
    row(0, 0, 'brownstone', 'brownstone', 'oak', 'brownstone', 'brownstone')
    row(1, 0, 'brownstone', 'oak', 'oak', 'oak', 'brownstone')
    for (const level of [2, 4]) row(0, level, 'brick', 'brass', null, 'brass', 'brick')
    for (const level of [2, 4, 6, 8]) row(1, level, 'brick', null, null, null, 'brick')
    put('fireplace', 1, -1, 2)
    put('books', 1, 1, 2)
    row(0, 6, 'brownstone', 'concrete', 'brownstone', 'concrete', 'brownstone')
    row(-1, 6, 'slab', 'slab', 'slab')
    row(-1, 7, 'balcony', 'planter', 'balcony')
    row(0, 8, 'brick', 'brass', 'brass', 'brass', 'brick')
    for (const n of [0, 1]) row(n, 10, 'copper', 'copper', 'copper', 'copper', 'copper')
    put('tower', 1, -1, 12)
  }),

  kit('kit_stage', 'Punk Stage', (put, row) => {
    row(-2, 0, 'balcony', 'balcony', 'woodsteps', 'balcony', 'balcony')
    for (const n of [-1, 1]) row(n, 0, 'stage', 'stage', 'stage', 'stage', 'stage')
    row(0, 0, 'checker', 'checker', 'checker', 'checker', 'checker')
    row(-1, 2, 'guitar', 'mic', null)
    row(0, 2, 'amp', null, null, 'drum', 'amp')
    put('keys', 1, -1, 2)
    for (const east of [-2, 2]) {
      put('amp', 1, east, 2)
      put('amp', 1, east, 4)
      put('stage', 1, east, 6)
      put('stage', 1, east, 8)
    }
    row(1, 8, 'lights', 'neon', 'lights')
    row(1, 10, 'stage', 'stage', 'stage', 'stage', 'stage')
  }),

  kit('kit_holiday', 'Snow Day', (put, row) => {
    // A stepped spruce in a little snow bank. The lower boughs overhang the gifts.
    for (const n of [-2, 2]) row(n, 0, 'powder', 'powder', 'powder')
    for (const n of [-1, 0, 1]) row(n, 0, 'snow', 'snow', 'snow', 'snow', 'snow')
    row(-2, 2, 'snowman', null, 'mintgift')
    row(-1, 2, 'cane', 'gift', null, 'gift', null)
    put('cane', -1, 2, 2, 2)
    put('cedar', 0, 0, 2)
    row(1, 2, 'fir', null, null, null, 'fir')
    row(0, 4, 'hedge', 'leaves', 'hedge', 'leaves', 'hedge')
    for (const n of [-1, 1]) row(n, 4, 'leaves', 'hedge', 'leaves')
    row(-2, 4, 'lights', 'lights', 'lights')
    row(0, 6, 'hedge', 'leaves', 'hedge')
    row(-1, 6, 'lantern', 'leaves', 'lantern')
    put('leaves', 1, 0, 6)
    put('hedge', 0, 0, 8)
    put('tree', 0, 0, 10)
  }),

  kit('kit_pets', 'Pet Room', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, 'deck', 'deck', 'deck', 'deck', 'deck')
    row(1, 1, 'blue', 'cream', 'pink', 'cream', 'blue')
    row(1, 3, 'blue', 'glass', 'neon', 'glass', 'blue')
    row(1, 5, 'deck', 'deck', 'deck', 'deck', 'deck')
    row(0, 1, 'hide', 'bed', null, 'cat', 'bowl')
    put('rug', -1, 0, 1)
    row(1, 6, 'snooze', 'planter', null, 'planter', 'fir')
  }),

  kit('kit_brandy', 'Table for Two', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, 'deck', 'deck', 'deck', 'deck', 'deck')
    row(1, 1, 'books', 'walnut', 'fireplace', 'walnut', 'books')
    row(1, 3, 'books', 'candle', 'cups', 'candle', 'books')
    row(1, 5, 'lantern', null, null, null, 'lantern')
    put('table', 0, 0, 1)
    put('sofa', 0, -1, 1, 3)
    put('sofa', 0, 1, 1, 1)
    row(-1, 1, 'planter', null, 'rug', null, 'planter')
  })
]
