// Rows run west to east, centred on the anchor. North and east count metres,
// levels count half-metres. Turn 0 faces south toward the front of the scene.
function kit(id, name, build, line) {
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
  return line ? {id, name, line, members} : {id, name, members}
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
  }),

  // One wall of each room is missing, because that is where you look in.
  kit('kit_kitchen', 'Tiny Kitchen', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('boardwalk'))
    row(1, 1, 'counter', 'counter', 'stove', 'counter', 'fridge')
    row(1, 3, 'buttertile', 'glass', 'buttertile', 'glass', 'buttertile')
    row(1, 5, 'tinceiling', 'tinceiling', 'tinceiling', 'tinceiling', 'tinceiling')
    row(0, 1, 'stool', 'table', 'stool', null, null)
    put('pizza', 0, -1, 3)
    row(-1, 1, 'crate', null, 'persian', 'persian', 'monstera')
    put('radio', -1, -2, 3)
  }, 'Dinner for two. Room for one and a half.'),

  kit('kit_parlor', 'Velvet Parlor', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('slab'))
    row(1, 1, 'tufted', 'coffinbooks', 'fireplace', 'books', 'tufted')
    row(1, 3, 'rosepaper', 'rosepaper', 'rosepaper', 'rosepaper', 'rosepaper')
    // Pictures hang in the cell in front of their wall.
    row(0, 3, null, 'gallery', 'mirror', 'wreath', null)
    row(1, 5, 'goldtin', 'goldtin', 'goldtin', 'goldtin', 'goldtin')
    put('floorlamp', 0, -2, 1)
    put('sofa', 0, -1, 1, 3)
    put('sofa', 0, 2, 1, 1)
    row(0, 1, null, null, 'persian', 'persian', null)
    row(-1, 1, null, null, 'persian', 'persian', 'monstera')
  }, 'Speak softly. Sit carefully.'),

  kit('kit_bath', 'Claw-foot Bath', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, 'hexfloor', 'hexfloor', 'hexfloor')
    row(1, 2, 'seatile', 'radiator', 'seatile')
    row(1, 4, 'seatile', 'porthole', 'seatile')
    put('mirror', 0, 1, 4)
    row(1, 6, 'seatile', 'seatile', 'seatile')
    row(0, 2, 'monstera', 'tub', 'candelabra')
    put('yarn', -1, -1, 2)
  }, 'Occupied until spring.'),

  kit('kit_vinyl', 'Listening Room', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('boardwalk'))
    row(1, 1, 'amp', 'turntable', 'jukebox', 'books', 'amp')
    row(1, 3, 'amp', 'moonpaper', 'moonpaper', 'moonpaper', 'amp')
    put('neonmoon', 0, 1, 3)
    row(1, 5, 'moonpaper', 'moonpaper', 'moonpaper', 'moonpaper', 'moonpaper')
    put('cello', 0, -2, 1)
    row(0, 1, null, null, 'persian', 'persian', null)
    put('sofa', 0, 2, 1, 1)
    put('floorlamp', -1, 2, 1)
    // The ball hangs from a beam.
    put('disco', 0, 0, 5)
    for (const n of [0, 1]) put('deck', n, 0, 7)
  }, 'No talking during Side B.'),

  kit('kit_stoop', 'Stoop Life', (put, row) => {
    row(-1, 0, 'escape', null, 'stairs', null, 'trashcan')
    row(0, 0, 'brownstone', 'brownstone', 'brownstone', 'brownstone', 'brownstone')
    row(0, 2, 'brick', 'catwindow', 'stoopdoor', 'catwindow', 'brick')
    row(0, 4, 'brick', 'brick', 'fanlight', 'brick', 'brick')
    row(0, 6, 'cornice', 'cornice', 'cornice', 'cornice', 'cornice')
    put('escape', -1, -2, 2)
    put('escape', -1, -2, 4)
    put('pigeon', 0, 1, 8)
    put('globe', -1, 1, 0)
    put('pumpkin', -1, 2, 2)
  }, 'Three steps and no buzzer.'),

  kit('kit_ginger', 'Ginger House', (put, row) => {
    row(-1, 0, 'gingerbread', 'gingerbread', 'stoopdoor', 'gingerbread', 'gingerbread')
    for (const n of [0, 1]) row(n, 0, ...Array(5).fill('gingerbread'))
    row(-1, 2, 'gingerbread', 'porthole', 'fanlight', 'porthole', 'gingerbread')
    for (const n of [0, 1]) row(n, 2, 'gingerbread', null, null, null, 'gingerbread')
    row(1, 2, null, 'gingerbread', 'gingerbread', 'gingerbread', null)
    for (const n of [-1, 0, 1]) row(n, 4, ...Array(5).fill('frosting'))
    row(0, 6, null, 'gingerbread', 'gingerbread', 'gingerbread', null)
    row(0, 8, null, 'frosting', 'frosting', 'frosting', null)
    put('peppermint', 1, 1, 6)
    row(-2, 0, 'lollipop', 'gumdrops', null, 'gumdrops', 'lollipop')
    put('cane', -1, -2, 6)
    put('cane', -1, 2, 6, 2)
  }, 'Please don’t eat the listing.'),

  kit('kit_crypt', 'Midnight Crypt', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('mossy'))
    row(1, 2, 'sootbrick', 'coffinbooks', 'stained', 'coffinbooks', 'sootbrick')
    row(1, 4, 'sootbrick', 'stained', 'stained', 'stained', 'sootbrick')
    row(1, 6, 'cornice', 'cornice', 'cornice', 'cornice', 'cornice')
    row(0, 2, 'candelabra', 'sheetghost', 'cauldron', 'witch', 'candelabra')
    row(-1, 2, 'tombstone', null, null, 'mushrooms', 'pumpkin')
    put('cobweb', 0, -2, 4)
  }, 'Open late. Very late.'),

  kit('kit_diner', 'Corner Diner', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('checker'))
    row(1, 2, 'fridge', 'counter', 'stove', 'jukebox', 'steel')
    row(1, 4, 'glassbrick', 'glassbrick', 'glassbrick', 'glassbrick', 'glassbrick')
    row(1, 6, 'steel', 'steel', 'steel', 'steel', 'steel')
    row(0, 2, 'counter', 'counter', 'counter', 'counter', 'counter')
    row(0, 4, 'cakestand', 'espresso', null, 'pizza', 'cups')
    put('openlate', 0, 0, 6)
    row(-1, 2, null, 'stool', 'stool', 'stool', null)
  }, 'Bottomless coffee, hard limits on pie.'),

  kit('kit_subway', 'Uptown Side', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('paver'))
    row(1, 2, 'subway', 'subway', 'subway', 'subway', 'subway')
    row(1, 4, 'subway', 'letter_n', 'letter_y', 'letter_c', 'subway')
    row(1, 6, 'copper', 'copper', 'copper', 'copper', 'copper')
    row(0, 2, 'newsbox', null, 'bench', 'cello', 'trashcan')
    row(-1, 2, 'globe', null, 'pigeon', null, 'globe')
  }, 'The next train is a rumor.'),

  kit('kit_garden', 'Rose Garden', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('grass'))
    row(1, 2, 'hedge', 'roses', 'roses', 'roses', 'hedge')
    row(1, 4, 'lantern', null, null, null, 'lantern')
    row(0, 2, 'blossom', null, 'bench', null, 'sunflowers')
    row(-1, 2, 'mushrooms', 'picket', null, 'picket', 'planter')
  }, 'It’s December. Nobody told it.'),

  kit('kit_palace', 'Pet Palace', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('tufted'))
    row(1, 2, 'cableknit', 'fishtank', 'catwindow', 'cat', 'cableknit')
    row(1, 4, 'cableknit', 'cableknit', 'neoncat', 'cableknit', 'cableknit')
    row(1, 6, 'cornice', 'cornice', 'cornice', 'cornice', 'cornice')
    row(0, 2, 'kennel', 'bed', null, null, 'heatrock')
    row(-1, 2, 'bowl', 'yarn', null, 'scratcher', null)
    put('hide', -1, 2, 2, 3)
  }, 'You may visit.'),

  kit('kit_bedroom', 'Bedroom', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('deck'))
    for (const level of [1, 3]) row(1, level, 'moonpaper', 'moonpaper', 'moonpaper', 'moonpaper', level > 1 ? 'catwindow' : 'moonpaper')
    row(1, 5, 'goldtin', 'goldtin', 'goldtin', 'goldtin', 'goldtin')
    row(0, 1, 'floorlamp', 'bigbed', 'bigbed', null, 'radiator')
    put('gallery', 0, -1, 3)
    put('neonmoon', 0, 0, 3)
    row(-1, 1, 'books', 'persian', 'persian', null, 'monstera')
  }, 'Sleeps two. The cats counted differently.'),

  kit('kit_fort', 'Sweater Fort', (put, row) => {
    for (const n of [-1, 0, 1]) row(n, 0, ...Array(5).fill('boardwalk'))
    row(1, 1, 'cableknit', 'tartan', 'bigbed', 'tartan', 'cableknit')
    row(1, 3, 'berryknit', 'patchwork', 'patchwork', 'patchwork', 'berryknit')
    // Open on the side the evening comes in from.
    put('cableknit', 0, -2, 1)
    row(0, 3, 'berryknit', 'lights', 'lights', 'lights', 'lights')
    for (const n of [0, 1]) row(n, 5, ...Array(5).fill('patchwork'))
    row(0, 1, null, 'floorlamp', 'persian', 'persian', null)
    row(-1, 1, 'chocolate', 'yarn', null, null, null)
  }, 'Password required. It’s ‘blanket’.'),

  kit('kit_sills', 'Two Windowsills', (put, row) => {
    for (const level of [0, 4]) row(0, level, 'brick', 'brick', 'brick')
    row(0, 2, 'brass', 'moonpaper', 'brass')
    row(-1, 0, 'sill_fleur', null, 'sill_molly')
  }, 'One each. This was negotiated.'),

  kit('kit_couch', 'The Couch', (put, row) => {
    row(0, 0, 'couchL', 'couch', 'couchR')
  }, 'Three pieces. No stairwell was harmed.')
]
